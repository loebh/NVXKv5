#include "nvxk_internal.h"
#include <nvxk_c.h>
#include <nvxk/blas_backend.hpp>
#include <nvxk/simd.hpp>
#include <algorithm>
#include <cstring>
#include <vector>
#include <new>
#include <stdexcept>
#include <string>

#ifdef NVXK_USE_OPENBLAS
#include <cblas.h>
#include <climits>
#endif

namespace xk_internal {

XK_Workspace& default_thread_workspace() {
    static thread_local XK_Workspace tl_ws(64 * 1024 * 1024);
    return tl_ws;
}

}  // namespace xk_internal

namespace {

thread_local std::string g_last_c_error;

void set_c_error(const char* msg) {
    g_last_c_error = msg ? msg : "";
}

template <typename T>
XK_EpilogueDesc<T> make_epilogue_from_c(int op, const T* bias, int bias_mode,
                                        T scale) {
    if (op < NVXK_EPI_NONE || op > NVXK_EPI_SCALE) {
        throw std::invalid_argument("invalid epilogue_op enum");
    }
    if (bias_mode < NVXK_BIAS_NONE || bias_mode > NVXK_BIAS_ROW) {
        throw std::invalid_argument("invalid bias_mode enum");
    }
    if (bias_mode != NVXK_BIAS_NONE && bias == nullptr) {
        throw std::invalid_argument("bias is null while bias_mode != NVXK_BIAS_NONE");
    }
    XK_EpilogueOp op_cpp = XK_EpilogueOp::None;
    switch (op) {
        case NVXK_EPI_RELU: op_cpp = XK_EpilogueOp::Relu; break;
        case NVXK_EPI_GELU: op_cpp = XK_EpilogueOp::Gelu; break;
        case NVXK_EPI_SILU: op_cpp = XK_EpilogueOp::Silu; break;
        case NVXK_EPI_SCALE: op_cpp = XK_EpilogueOp::Scale; break;
        default: op_cpp = XK_EpilogueOp::None; break;
    }
    const XK_BiasMode mode_cpp = (bias_mode == NVXK_BIAS_COL)
                                     ? XK_BiasMode::Col
                                     : ((bias_mode == NVXK_BIAS_ROW)
                                            ? XK_BiasMode::Row
                                            : XK_BiasMode::None);
    return XK_EpilogueDesc<T>(op_cpp, bias, mode_cpp, scale);
}

size_t resolve_effective_budget(size_t workload_budget, const XK_Workspace& ws) {
    const size_t ws_budget = ws.memory_budget_bytes();
    if (workload_budget == 0) return ws_budget;
    if (ws_budget == 0) return workload_budget;
    return std::min(workload_budget, ws_budget);
}

}  // namespace

// ============================================================================
// Vector Add APIs
// ============================================================================
void vector_add_avx2(const float* a, const float* b, float* c, size_t n) {
    if (n == 0) return;
    if (a == nullptr || b == nullptr || c == nullptr) {
        throw std::invalid_argument("vector_add_avx2: null vector pointer");
    }
    xk_internal::vector_add_avx2_f32_dispatch(a, b, c, n);
}

void vector_add_avx2(const double* a, const double* b, double* c, size_t n) {
    if (n == 0) return;
    if (a == nullptr || b == nullptr || c == nullptr) {
        throw std::invalid_argument("vector_add_avx2: null vector pointer");
    }
    xk_internal::vector_add_avx2_f64_dispatch(a, b, c, n);
}

// ============================================================================
// Adaptive Execution Entrypoints (f32 & f64)
// ============================================================================
XK_ExecutionPlan XK_gemm_ex(const float* A, const float* B, float* C,
                            const XK_WorkloadDesc& workload,
                            XK_Workspace* workspace,
                            const XK_HardwareProfile* profile,
                            int* actual_thread_count) {
    const size_t M = workload.M;
    const size_t K = workload.K;
    const size_t N = workload.N;
    xk_detail::checked_element_count(M, K);
    xk_detail::checked_element_count(K, N);
    const size_t c_count = xk_detail::checked_element_count(M, N);
    if (actual_thread_count != nullptr) *actual_thread_count = 1;

    XK_Workspace& ws = workspace ? *workspace : xk_internal::default_thread_workspace();
    XK_WorkloadDesc eff_desc = workload;
    eff_desc.elem_bytes = sizeof(float);
    eff_desc.memory_budget_bytes =
        resolve_effective_budget(workload.memory_budget_bytes, ws);

    const XK_HardwareProfile active =
        profile ? *profile : XK_get_active_profile();
    XK_ExecutionPlan plan = XK_plan_gemm(eff_desc, active);

    if (M == 0 || N == 0) return plan;
    xk_detail::validate_ptrs(A, B, C, M, K, N, "XK_gemm_ex");
    xk_detail::validate_no_aliasing(A, B, C, M, K, N,
                                    sizeof(float), sizeof(float), sizeof(float),
                                    "XK_gemm_ex");
    if (K == 0) {
        for (size_t i = 0; i < c_count; ++i) C[i] = 0.0f;
        return plan;
    }

    if (plan.kernel == XK_KernelKind::Avx2ThinM && XK_has_avx2_fma()) {
        xk_internal::gemm_avx2_thin_m_f32(A, B, C, M, K, N, plan.threads,
                                          actual_thread_count);
        return plan;
    }

    if (plan.kernel == XK_KernelKind::Avx2ThinN && XK_has_avx2_fma()) {
        xk_internal::gemm_avx2_thin_n_f32(A, B, C, M, K, N, plan.threads,
                                          actual_thread_count);
        return plan;
    }

    if ((plan.kernel == XK_KernelKind::Avx2Blis6x16 ||
         plan.kernel == XK_KernelKind::Avx2Blis6x16Asm) &&
        XK_has_avx2_fma()) {
        const bool use_asm = (plan.kernel == XK_KernelKind::Avx2Blis6x16Asm);
        if (plan.threads > 1) {
            xk_internal::gemm_avx2_blis_f32_omp(
                A, B, C, M, K, N, plan.mc, plan.kc, plan.nc,
                plan.threads, plan.axis, ws, actual_thread_count, use_asm);
        } else {
            xk_internal::gemm_avx2_blis_f32(
                A, B, C, M, K, N, plan.mc, plan.kc, plan.nc, ws, use_asm);
        }
        return plan;
    }

    xk_internal::scalar_gemm_f32(A, B, C, M, K, N, plan.threads, actual_thread_count);
    return plan;
}

XK_ExecutionPlan XK_gemm_f64_ex(const double* A, const double* B, double* C,
                                const XK_WorkloadDesc& workload,
                                XK_Workspace* workspace,
                                const XK_HardwareProfile* profile,
                                int* actual_thread_count) {
    const size_t M = workload.M;
    const size_t K = workload.K;
    const size_t N = workload.N;
    xk_detail::checked_element_count(M, K);
    xk_detail::checked_element_count(K, N);
    const size_t c_count = xk_detail::checked_element_count(M, N);
    if (actual_thread_count != nullptr) *actual_thread_count = 1;

    XK_Workspace& ws = workspace ? *workspace : xk_internal::default_thread_workspace();
    XK_WorkloadDesc eff_desc = workload;
    eff_desc.elem_bytes = sizeof(double);
    eff_desc.memory_budget_bytes =
        resolve_effective_budget(workload.memory_budget_bytes, ws);

    const XK_HardwareProfile active =
        profile ? *profile : XK_get_active_profile();
    XK_ExecutionPlan plan = XK_plan_gemm(eff_desc, active);

    if (M == 0 || N == 0) return plan;
    xk_detail::validate_ptrs(A, B, C, M, K, N, "XK_gemm_f64_ex");
    xk_detail::validate_no_aliasing(A, B, C, M, K, N,
                                    sizeof(double), sizeof(double), sizeof(double),
                                    "XK_gemm_f64_ex");
    if (K == 0) {
        for (size_t i = 0; i < c_count; ++i) C[i] = 0.0;
        return plan;
    }

    if (plan.kernel == XK_KernelKind::Avx2ThinM && XK_has_avx2_fma()) {
        xk_internal::gemm_avx2_thin_m_f64(A, B, C, M, K, N, plan.threads,
                                          actual_thread_count);
        return plan;
    }

    if ((plan.kernel == XK_KernelKind::Avx2Blis6x16 ||
         plan.kernel == XK_KernelKind::Avx2Blis6x16Asm) &&
        XK_has_avx2_fma()) {
        const bool use_asm = eff_desc.prefer_asm_kernel && XK_has_avx2_asm_kernel();
        if (plan.threads > 1) {
            xk_internal::gemm_avx2_blis_f64_omp(
                A, B, C, M, K, N, plan.mc, plan.kc, plan.nc,
                plan.threads, plan.axis, ws, actual_thread_count, use_asm);
        } else {
            xk_internal::gemm_avx2_blis_f64(
                A, B, C, M, K, N, plan.mc, plan.kc, plan.nc, ws, use_asm);
        }
        return plan;
    }

    xk_internal::scalar_gemm_f64(A, B, C, M, K, N, plan.threads, actual_thread_count);
    return plan;
}


// ============================================================================
// Generalized BLAS-Style GEMM (v3.0+): C = alpha * op(A) * op(B) + beta * C
// ============================================================================
namespace {

size_t checked_strided_span_bytes(size_t outer_dim, size_t inner_dim,
                                  size_t ld, size_t elem_bytes,
                                  const char* label) {
    if (outer_dim == 0 || inner_dim == 0) return 0;
    if (ld < inner_dim) {
        throw std::invalid_argument(std::string(label) + ": leading dimension is smaller than inner dimension");
    }
    const size_t full_rows = xk_detail::checked_element_count(outer_dim - 1, ld);
    if (full_rows > std::numeric_limits<size_t>::max() - inner_dim) {
        throw std::length_error(std::string(label) + ": matrix strided span overflows size_t");
    }
    const size_t span_elems = full_rows + inner_dim;
    return xk_detail::checked_element_count(span_elems, elem_bytes);
}

template <typename T, typename U>
const XK_EpilogueDesc<U>* retype_epilogue(const XK_EpilogueDesc<T>* epi,
                                         XK_EpilogueDesc<U>& storage) {
    if (epi == nullptr) return nullptr;
    storage.op = epi->op;
    storage.bias = reinterpret_cast<const U*>(epi->bias);
    storage.bias_mode = epi->bias_mode;
    storage.scale = static_cast<U>(epi->scale);
    return &storage;
}

template <typename T>
XK_ExecutionPlan gemm_blas_impl(XK_Layout layout,
                                XK_Transpose trans_a,
                                XK_Transpose trans_b,
                                size_t M, size_t N, size_t K,
                                T alpha, const T* A, size_t lda,
                                const T* B, size_t ldb,
                                T beta, T* C, size_t ldc,
                                const XK_EpilogueDesc<T>* epilogue,
                                const XK_WorkloadDesc* opts,
                                XK_Workspace* workspace,
                                const XK_HardwareProfile* profile,
                                int* actual_thread_count,
                                const XK_PackedMatrixB* b_packed = nullptr) {
    if (actual_thread_count != nullptr) *actual_thread_count = 1;

    if (epilogue != nullptr &&
        epilogue->bias_mode != XK_BiasMode::None && epilogue->bias == nullptr) {
        throw std::invalid_argument(
            "XK_gemm_fused: null bias pointer with a non-NONE bias mode");
    }
    if (b_packed != nullptr) {
        if constexpr (!std::is_same<T, float>::value) {
            throw std::invalid_argument(
                "XK_gemm_fused: XK_PackedMatrixB is f32-only");
        }
        if (layout != XK_Layout::RowMajor) {
            throw std::invalid_argument(
                "XK_gemm_fused: only XK_Layout::RowMajor is supported with a "
                "pre-packed B");
        }
        if (trans_b != XK_Transpose::NoTrans) {
            throw std::invalid_argument(
                "XK_gemm_fused: trans_b must be NoTrans (B is already packed)");
        }
        if (b_packed->rows() != K || b_packed->cols() != N) {
            throw std::invalid_argument(
                "XK_gemm_fused: B_packed dimensions do not match K and N");
        }
        if (K > 0 && N > 0 && (b_packed->empty() || b_packed->k_block() == 0)) {
            throw std::invalid_argument(
                "XK_gemm_fused: B_packed is empty or has no K-block");
        }
    }
    const bool epilogue_active =
        epilogue != nullptr && xk_internal::epilogue_is_active(*epilogue);

    // Canonicalize ColMajor into equivalent RowMajor via:
    //   C^T = alpha * op(B)^T * op(A)^T + beta * C^T
    // The logical C space is transposed too, so Col bias becomes Row bias.
    if (layout == XK_Layout::ColMajor) {
        XK_EpilogueDesc<T> swapped;
        const XK_EpilogueDesc<T>* swapped_ptr = nullptr;
        if (epilogue != nullptr) {
            swapped.op = epilogue->op;
            swapped.bias = epilogue->bias;
            swapped.scale = epilogue->scale;
            swapped.bias_mode = (epilogue->bias_mode == XK_BiasMode::Col)
                                    ? XK_BiasMode::Row
                                    : ((epilogue->bias_mode == XK_BiasMode::Row)
                                           ? XK_BiasMode::Col
                                           : XK_BiasMode::None);
            swapped_ptr = &swapped;
        }
        return gemm_blas_impl<T>(XK_Layout::RowMajor,
                                 trans_b, trans_a,
                                 N, M, K,
                                 alpha, B, ldb,
                                 A, lda,
                                 beta, C, ldc,
                                 swapped_ptr,
                                 opts, workspace, profile, actual_thread_count);
    }

    // Now layout is strictly RowMajor.
    const bool ta = (trans_a == XK_Transpose::Trans);
    const bool tb = (trans_b == XK_Transpose::Trans);
    const size_t a_rows = ta ? K : M;
    const size_t a_cols = ta ? M : K;
    const size_t b_rows = tb ? N : K;
    const size_t b_cols = tb ? K : N;

    // Validate leading dimensions even when M==0 or N==0 if positive inner dim
    if (a_rows > 0 && a_cols > 0 && lda < a_cols) {
        throw std::invalid_argument("XK_gemm_blas: lda is smaller than required minimum");
    }
    if (b_packed == nullptr && b_rows > 0 && b_cols > 0 && ldb < b_cols) {
        throw std::invalid_argument("XK_gemm_blas: ldb is smaller than required minimum");
    }
    if (M > 0 && N > 0 && ldc < N) {
        throw std::invalid_argument("XK_gemm_blas: ldc is smaller than N");
    }

    XK_WorkloadDesc wd = opts ? *opts : XK_WorkloadDesc(M, K, N, sizeof(T));
    wd.M = M;
    wd.K = K;
    wd.N = N;
    wd.elem_bytes = sizeof(T);
    if (b_packed != nullptr && K > 0 && N > 0) {
        // The pre-packed operand fixes the K-block size used by the kernel.
        wd.manual_kc = b_packed->k_block();
    }

    const XK_HardwareProfile active =
        profile ? *profile : XK_get_active_profile();
    XK_Workspace& ws = workspace ? *workspace : xk_internal::default_thread_workspace();
    XK_WorkloadDesc eff_wd = wd;
    eff_wd.memory_budget_bytes = resolve_effective_budget(wd.memory_budget_bytes, ws);
    XK_ExecutionPlan plan = XK_plan_gemm(eff_wd, active);

    if (M == 0 || N == 0) return plan;

    if (C == nullptr) {
        throw std::invalid_argument("XK_gemm_blas: null output matrix C");
    }

    const size_t c_bytes = checked_strided_span_bytes(M, N, ldc, sizeof(T), "XK_gemm_blas(C)");

    // Handle K == 0 or alpha == 0 cleanly (NaN-safe when beta == 0)
    const T zero = static_cast<T>(0);
    const T one = static_cast<T>(1);
    if (K == 0 || alpha == zero) {
        if (beta == zero) {
            for (size_t i = 0; i < M; ++i) {
                T* c_row = C + i * ldc;
                for (size_t j = 0; j < N; ++j) c_row[j] = zero;
            }
        } else if (beta != one) {
            for (size_t i = 0; i < M; ++i) {
                T* c_row = C + i * ldc;
                for (size_t j = 0; j < N; ++j) c_row[j] *= beta;
            }
        }
        if (epilogue_active) {
            for (size_t i = 0; i < M; ++i) {
                T* c_row = C + i * ldc;
                for (size_t j = 0; j < N; ++j) {
                    T v = c_row[j] * epilogue->scale;
                    if (epilogue->bias_mode == XK_BiasMode::Col) v += epilogue->bias[j];
                    else if (epilogue->bias_mode == XK_BiasMode::Row) v += epilogue->bias[i];
                    c_row[j] = xk_internal::epilogue_activate<T>(v, epilogue->op);
                }
            }
        }
        return plan;
    }

    if (A == nullptr || (B == nullptr && b_packed == nullptr)) {
        throw std::invalid_argument("XK_gemm_blas: null input matrix A or B");
    }

    const size_t a_bytes = checked_strided_span_bytes(a_rows, a_cols, lda, sizeof(T), "XK_gemm_blas(A)");
    const size_t b_bytes =
        (b_packed != nullptr)
            ? xk_detail::checked_element_count(b_packed->packed_floats(), sizeof(float))
            : checked_strided_span_bytes(b_rows, b_cols, ldb, sizeof(T), "XK_gemm_blas(B)");
    const void* b_span = (b_packed != nullptr)
                             ? static_cast<const void*>(b_packed->data())
                             : static_cast<const void*>(B);
    if (xk_detail::ranges_overlap(C, c_bytes, A, a_bytes) ||
        xk_detail::ranges_overlap(C, c_bytes, b_span, b_bytes)) {
        throw std::invalid_argument("XK_gemm_blas: output matrix C must not alias A or B");
    }

    // Zero-overhead fast-path: RowMajor, NoTrans, NoTrans, alpha=1, beta=0, tight ld
    // Reuse already-computed `plan` instead of re-invoking XK_plan_gemm (ARC-01).
    // A non-trivial epilogue must not take this path (it would silently skip it),
    // and a pre-packed B has no plain B pointer (it has its own path below).
    if (b_packed == nullptr && !epilogue_active &&
        !ta && !tb && alpha == one && beta == zero &&
        lda == K && ldb == N && ldc == N) {
        if (sizeof(T) == sizeof(float)) {
            const float* af = reinterpret_cast<const float*>(A);
            const float* bf = reinterpret_cast<const float*>(B);
            float* cf = reinterpret_cast<float*>(C);
            if (plan.kernel == XK_KernelKind::Avx2ThinM && XK_has_avx2_fma()) {
                xk_internal::gemm_avx2_thin_m_f32(af, bf, cf, M, K, N, plan.threads, actual_thread_count);
            } else if (plan.kernel == XK_KernelKind::Avx2ThinN && XK_has_avx2_fma()) {
                xk_internal::gemm_avx2_thin_n_f32(af, bf, cf, M, K, N, plan.threads, actual_thread_count);
            } else if ((plan.kernel == XK_KernelKind::Avx2Blis6x16 ||
                        plan.kernel == XK_KernelKind::Avx2Blis6x16Asm) && XK_has_avx2_fma()) {
                const bool use_asm = (plan.kernel == XK_KernelKind::Avx2Blis6x16Asm);
                if (plan.threads > 1) {
                    xk_internal::gemm_avx2_blis_f32_omp(
                        af, bf, cf, M, K, N, plan.mc, plan.kc, plan.nc,
                        plan.threads, plan.axis, ws, actual_thread_count, use_asm);
                } else {
                    xk_internal::gemm_avx2_blis_f32(
                        af, bf, cf, M, K, N, plan.mc, plan.kc, plan.nc, ws, use_asm);
                }
            } else {
                xk_internal::scalar_gemm_f32(af, bf, cf, M, K, N, plan.threads, actual_thread_count);
            }
            return plan;
        } else {
            const double* ad = reinterpret_cast<const double*>(A);
            const double* bd = reinterpret_cast<const double*>(B);
            double* cd = reinterpret_cast<double*>(C);
            if (plan.kernel == XK_KernelKind::Avx2ThinM && XK_has_avx2_fma()) {
                xk_internal::gemm_avx2_thin_m_f64(ad, bd, cd, M, K, N, plan.threads, actual_thread_count);
            } else if ((plan.kernel == XK_KernelKind::Avx2Blis6x16 ||
                 plan.kernel == XK_KernelKind::Avx2Blis6x16Asm) && XK_has_avx2_fma()) {
                const bool use_asm = eff_wd.prefer_asm_kernel && XK_has_avx2_asm_kernel();
                if (plan.threads > 1) {
                    xk_internal::gemm_avx2_blis_f64_omp(
                        ad, bd, cd, M, K, N, plan.mc, plan.kc, plan.nc,
                        plan.threads, plan.axis, ws, actual_thread_count, use_asm);
                } else {
                    xk_internal::gemm_avx2_blis_f64(
                        ad, bd, cd, M, K, N, plan.mc, plan.kc, plan.nc, ws, use_asm);
                }
            } else {
                xk_internal::scalar_gemm_f64(ad, bd, cd, M, K, N, plan.threads, actual_thread_count);
            }
            return plan;
        }
    }

    // M == 1 GEMV (RowMajor, NoTrans B, tight lds): the register-resident
    // Avx2GemvRow1 kernel needs 0 KiB workspace and handles any alpha/beta.
    if (sizeof(T) == sizeof(float) && M == 1 && !ta && !tb &&
        ldb == N && ldc == N && XK_has_avx2_fma()) {
        xk_internal::gemm_avx2_gemv_row1_f32(
            reinterpret_cast<const float*>(A), reinterpret_cast<const float*>(B),
            reinterpret_cast<float*>(C), K, N,
            static_cast<float>(alpha), static_cast<float>(beta),
            plan.threads, actual_thread_count);
        return plan;
    }

    // Pre-packed B: the B scratchpad and its packing barriers are gone, so this
    // path always uses the 6x16 BLIS driver (fused epilogue hooked at the final
    // K-block) and lets the driver pick AVX2 or the scalar fallback.
    if (b_packed != nullptr) {
        if constexpr (std::is_same<T, float>::value) {
            const XK_EpilogueDesc<float>* active_epi = epilogue_active ? epilogue : nullptr;
            const bool use_asm =
                (plan.kernel == XK_KernelKind::Avx2Blis6x16Asm) ||
                (eff_wd.prefer_asm_kernel && XK_has_avx2_asm_kernel());
            plan.kernel = XK_has_avx2_fma()
                              ? (use_asm ? XK_KernelKind::Avx2Blis6x16Asm
                                         : XK_KernelKind::Avx2Blis6x16)
                              : XK_KernelKind::ScalarIkj;
            plan.kc = b_packed->k_block();
            XK_EpilogueDesc<float> epi_storage;
            const XK_EpilogueDesc<float>* epi_f = retype_epilogue(active_epi, epi_storage);
            xk_internal::gemm_avx2_blis_blas_f32_packed_b(
                trans_a, M, N, K,
                static_cast<float>(alpha), reinterpret_cast<const float*>(A), lda,
                static_cast<float>(beta), reinterpret_cast<float*>(C), ldc,
                b_packed->data(), b_packed->k_block(),
                plan.mc, plan.nc, plan.threads, plan.axis, ws,
                actual_thread_count, use_asm, epi_f);
            return plan;
        }
    }

    // Enforce workspace budget when general BLAS path uses packed BLIS kernels on Thin-M/Thin-N shapes
    if (XK_has_avx2_fma() &&
        (plan.kernel == XK_KernelKind::Avx2ThinM || plan.kernel == XK_KernelKind::Avx2ThinN)) {
        const size_t mr = 6;
        const size_t nr = (sizeof(T) == sizeof(double)) ? 8 : 16;
        const size_t align_elems = (sizeof(T) >= 64) ? 1 : (64 / sizeof(T));
        auto calc_ws = [&](size_t mc_v, size_t kc_v, size_t nc_v, int th) -> size_t {
            const size_t mc_c = xk_detail::checked_round_up(std::min(M, mc_v), mr);
            const size_t kc_c = std::min(K, kc_v);
            const size_t nc_c = xk_detail::checked_round_up(std::min(N, nc_v), nr);
            const size_t b_elems = xk_detail::checked_element_count(kc_c, nc_c);
            const size_t b_slots = (th > 1) ? 2 : 1;  // AxisM double-buffered B_packed
            const size_t b_slot_elems =
                (b_slots > 1) ? xk_detail::checked_round_up(b_elems, 16) : b_elems;
            const size_t b_b = xk_detail::checked_element_count(
                xk_detail::checked_element_count(b_slot_elems, b_slots), sizeof(T));
            const size_t a_slot = xk_detail::checked_round_up(
                xk_detail::checked_element_count(mc_c, kc_c), align_elems);
            const size_t a_b = xk_detail::checked_element_count(
                xk_detail::checked_element_count(a_slot, static_cast<size_t>(std::max(1, th))), sizeof(T));
            return (b_b > std::numeric_limits<size_t>::max() - a_b)
                       ? std::numeric_limits<size_t>::max()
                       : (b_b + a_b);
        };
        plan.kernel = (eff_wd.prefer_asm_kernel && sizeof(T) == sizeof(float) && XK_has_avx2_asm_kernel())
                          ? XK_KernelKind::Avx2Blis6x16Asm
                          : XK_KernelKind::Avx2Blis6x16;
        if (eff_wd.memory_budget_bytes > 0) {
            bool fits = true;
            while (calc_ws(plan.mc, plan.kc, plan.nc, plan.threads) > eff_wd.memory_budget_bytes) {
                plan.explanation.budget_clamped = true;
                if (plan.nc > nr) {
                    plan.nc = std::max(nr, ((plan.nc / 2) / nr) * nr);
                } else if (plan.mc > mr) {
                    plan.mc = std::max(mr, ((plan.mc / 2) / mr) * mr);
                } else if (plan.kc > 16) {
                    plan.kc = std::max(static_cast<size_t>(16), ((plan.kc / 2) / 16) * 16);
                } else if (plan.kc > 1) {
                    plan.kc = std::max(static_cast<size_t>(1), plan.kc / 2);
                } else if (plan.threads > 1) {
                    plan.threads = std::max(1, plan.threads / 2);
                } else {
                    fits = false;
                    break;
                }
            }
            if (!fits) {
                plan.kernel = XK_KernelKind::ScalarIkj;
                plan.required_workspace_bytes = 0;
            } else {
                plan.required_workspace_bytes = calc_ws(plan.mc, plan.kc, plan.nc, plan.threads);
            }
        } else {
            plan.required_workspace_bytes = calc_ws(plan.mc, plan.kc, plan.nc, plan.threads);
        }
    }

    // Zero-staging stride-aware AVX2+FMA BLIS path for general Trans/strided/alpha/beta:
    // Eliminates full-matrix staging copies (0 extra heap allocation beyond XK_Workspace).
    if (XK_has_avx2_fma() && plan.kernel != XK_KernelKind::ScalarIkj) {
        const bool use_asm = (plan.kernel == XK_KernelKind::Avx2Blis6x16Asm) ||
                             (eff_wd.prefer_asm_kernel && XK_has_avx2_asm_kernel());
        const XK_EpilogueDesc<T>* active_epi = epilogue_active ? epilogue : nullptr;
        if (sizeof(T) == sizeof(float)) {
            XK_EpilogueDesc<float> epi_storage;
            const XK_EpilogueDesc<float>* epi_f = retype_epilogue(active_epi, epi_storage);
            xk_internal::gemm_avx2_blis_blas_f32(
                trans_a, trans_b, M, N, K,
                static_cast<float>(alpha), reinterpret_cast<const float*>(A), lda,
                reinterpret_cast<const float*>(B), ldb,
                static_cast<float>(beta), reinterpret_cast<float*>(C), ldc,
                plan.mc, plan.kc, plan.nc, plan.threads, plan.axis, ws,
                actual_thread_count, use_asm, epi_f);
        } else {
            const bool use_asm_f64 = eff_wd.prefer_asm_kernel && XK_has_avx2_asm_kernel();
            XK_EpilogueDesc<double> epi_storage;
            const XK_EpilogueDesc<double>* epi_d = retype_epilogue(active_epi, epi_storage);
            xk_internal::gemm_avx2_blis_blas_f64(
                trans_a, trans_b, M, N, K,
                static_cast<double>(alpha), reinterpret_cast<const double*>(A), lda,
                reinterpret_cast<const double*>(B), ldb,
                static_cast<double>(beta), reinterpret_cast<double*>(C), ldc,
                plan.mc, plan.kc, plan.nc, plan.threads, plan.axis, ws,
                actual_thread_count, use_asm_f64, epi_d);
        }
        return plan;
    }

    // Zero-allocation portable scalar BLAS fallback
    plan.kernel = XK_KernelKind::ScalarIkj;
    plan.required_workspace_bytes = 0;
    {
        const XK_EpilogueDesc<T>* active_epi = epilogue_active ? epilogue : nullptr;
        if (sizeof(T) == sizeof(float)) {
            XK_EpilogueDesc<float> epi_storage;
            const XK_EpilogueDesc<float>* epi_f = retype_epilogue(active_epi, epi_storage);
            xk_internal::scalar_gemm_blas_f32(
                trans_a, trans_b, M, N, K,
                static_cast<float>(alpha), reinterpret_cast<const float*>(A), lda,
                reinterpret_cast<const float*>(B), ldb,
                static_cast<float>(beta), reinterpret_cast<float*>(C), ldc,
                plan.threads, actual_thread_count, epi_f);
        } else {
            XK_EpilogueDesc<double> epi_storage;
            const XK_EpilogueDesc<double>* epi_d = retype_epilogue(active_epi, epi_storage);
            xk_internal::scalar_gemm_blas_f64(
                trans_a, trans_b, M, N, K,
                static_cast<double>(alpha), reinterpret_cast<const double*>(A), lda,
                reinterpret_cast<const double*>(B), ldb,
                static_cast<double>(beta), reinterpret_cast<double*>(C), ldc,
                plan.threads, actual_thread_count, epi_d);
        }
    }
    return plan;
}

}  // namespace

const char* XK_version_string() {
    return "5.0.0";
}

XK_ExecutionPlan XK_gemm_blas(XK_Layout layout,
                              XK_Transpose trans_a,
                              XK_Transpose trans_b,
                              size_t M, size_t N, size_t K,
                              float alpha, const float* A, size_t lda,
                              const float* B, size_t ldb,
                              float beta, float* C, size_t ldc,
                              const XK_WorkloadDesc* opts,
                              XK_Workspace* workspace,
                              const XK_HardwareProfile* profile,
                              int* actual_thread_count) {
    return gemm_blas_impl<float>(layout, trans_a, trans_b, M, N, K,
                                 alpha, A, lda, B, ldb, beta, C, ldc,
                                 nullptr,
                                 opts, workspace, profile, actual_thread_count);
}

XK_ExecutionPlan XK_gemm_blas(XK_Layout layout,
                              XK_Transpose trans_a,
                              XK_Transpose trans_b,
                              size_t M, size_t N, size_t K,
                              double alpha, const double* A, size_t lda,
                              const double* B, size_t ldb,
                              double beta, double* C, size_t ldc,
                              const XK_WorkloadDesc* opts,
                              XK_Workspace* workspace,
                              const XK_HardwareProfile* profile,
                              int* actual_thread_count) {
    return gemm_blas_impl<double>(layout, trans_a, trans_b, M, N, K,
                                  alpha, A, lda, B, ldb, beta, C, ldc,
                                  nullptr,
                                  opts, workspace, profile, actual_thread_count);
}

XK_ExecutionPlan XK_gemm_fused(XK_Layout layout,
                               XK_Transpose trans_a,
                               XK_Transpose trans_b,
                               size_t M, size_t N, size_t K,
                               float alpha, const float* A, size_t lda,
                               const float* B, size_t ldb,
                               float beta, float* C, size_t ldc,
                               const XK_EpilogueDesc<float>& epilogue,
                               const XK_WorkloadDesc* opts,
                               XK_Workspace* workspace,
                               const XK_HardwareProfile* profile,
                               int* actual_thread_count) {
    return gemm_blas_impl<float>(layout, trans_a, trans_b, M, N, K,
                                 alpha, A, lda, B, ldb, beta, C, ldc,
                                 &epilogue,
                                 opts, workspace, profile, actual_thread_count);
}

XK_ExecutionPlan XK_gemm_fused(XK_Layout layout,
                               XK_Transpose trans_a,
                               XK_Transpose trans_b,
                               size_t M, size_t N, size_t K,
                               double alpha, const double* A, size_t lda,
                               const double* B, size_t ldb,
                               double beta, double* C, size_t ldc,
                               const XK_EpilogueDesc<double>& epilogue,
                               const XK_WorkloadDesc* opts,
                               XK_Workspace* workspace,
                               const XK_HardwareProfile* profile,
                               int* actual_thread_count) {
    return gemm_blas_impl<double>(layout, trans_a, trans_b, M, N, K,
                                  alpha, A, lda, B, ldb, beta, C, ldc,
                                  &epilogue,
                                  opts, workspace, profile, actual_thread_count);
}

// ============================================================================
// Pre-packed B operand (f32)
// ============================================================================
XK_PackedMatrixB XK_pack_matrix_b_f32(XK_Transpose trans_b, size_t K, size_t N,
                                      const float* B, size_t ldb, size_t kc) {
    if (kc == 0) {
        throw std::invalid_argument("XK_pack_matrix_b_f32: kc must be >= 1");
    }
    const size_t b_rows = (trans_b == XK_Transpose::NoTrans) ? K : N;
    const size_t b_cols = (trans_b == XK_Transpose::NoTrans) ? N : K;
    if (b_rows > 0 && b_cols > 0) {
        if (B == nullptr) {
            throw std::invalid_argument("XK_pack_matrix_b_f32: null matrix B");
        }
        if (ldb < b_cols) {
            throw std::invalid_argument(
                "XK_pack_matrix_b_f32: ldb is smaller than the inner dimension");
        }
    }

    XK_PackedMatrixB out;
    out.k_ = K;
    out.n_ = N;
    out.kc_ = kc;
    out.trans_ = trans_b;
    if (K == 0 || N == 0) return out;

    const size_t n_slabs = (N + 15) / 16;
    const size_t k_blocks = (K + kc - 1) / kc;
    const size_t total = xk_detail::checked_element_count(
        xk_detail::checked_element_count(k_blocks, n_slabs),
        xk_detail::checked_element_count(kc, static_cast<size_t>(16)));
    // 32-byte aligned storage (Chunk is alignas(32)): value-initialized so the
    // unused tail of the last chunk stays zero.
    out.chunks_.resize((total + 7) / 8);
    out.count_ = total;
    float* const base = reinterpret_cast<float*>(out.chunks_.data());

    const size_t rsb = (trans_b == XK_Transpose::NoTrans) ? ldb : 1;
    const size_t csb = (trans_b == XK_Transpose::NoTrans) ? 1 : ldb;
    for (size_t pb = 0; pb < k_blocks; ++pb) {
        const size_t k0 = pb * kc;
        const size_t kc_act = std::min(kc, K - k0);
        for (size_t s = 0; s < n_slabs; ++s) {
            const size_t n0 = s * 16;
            const size_t nc_act = std::min(static_cast<size_t>(16), N - n0);
            float* slab = base + (pb * n_slabs + s) * kc * 16;
            for (size_t k = 0; k < kc_act; ++k) {
                float* dst = slab + k * 16;
                const float* src = B + (k0 + k) * rsb + n0 * csb;
                if (csb == 1) {
                    for (size_t c = 0; c < nc_act; ++c) dst[c] = src[c];
                } else {
                    for (size_t c = 0; c < nc_act; ++c) dst[c] = src[c * csb];
                }
                // dst[nc_act..15] stays zero (tail padding).
            }
        }
    }
    return out;
}

XK_ExecutionPlan XK_gemm_fused(XK_Layout layout,
                               XK_Transpose trans_a,
                               size_t M, size_t N, size_t K,
                               float alpha, const float* A, size_t lda,
                               float beta, float* C, size_t ldc,
                               const XK_EpilogueDesc<float>& epilogue,
                               const XK_PackedMatrixB& B_packed,
                               const XK_WorkloadDesc* opts,
                               XK_Workspace* workspace,
                               const XK_HardwareProfile* profile,
                               int* actual_thread_count) {
    return gemm_blas_impl<float>(layout, trans_a, XK_Transpose::NoTrans,
                                 M, N, K, alpha, A, lda,
                                 nullptr, N, beta, C, ldc,
                                 &epilogue, opts, workspace, profile,
                                 actual_thread_count, &B_packed);
}

// ============================================================================
// Public Square APIs (100% Backward-Compatible)
// ============================================================================
void XK_naive(const float* A, const float* B, float* C, size_t N) {
    XK_gemm_naive(A, B, C, N, N, N);
}

void XK_ikj(const float* A, const float* B, float* C, size_t N) {
    XK_gemm_ikj(A, B, C, N, N, N);
}

void XK_avx2(const float* A, const float* B, float* C, size_t N) {
    XK_gemm_avx2(A, B, C, N, N, N);
}

void XK_auto(const float* A, const float* B, float* C, size_t N) {
    XK_gemm(A, B, C, N, N, N);
}

void XK_blocked(const float* A, const float* B, float* C, size_t N) {
    XK_gemm_blocked(A, B, C, N, N, N, 64);
}

void XK_blocked(const float* A, const float* B, float* C, size_t N, size_t block_size) {
    XK_gemm_blocked(A, B, C, N, N, N, block_size);
}

void XK_avx2_omp(const float* A, const float* B, float* C, size_t N,
                 int thread_count, int* actual_thread_count) {
    XK_gemm_omp(A, B, C, N, N, N, thread_count, actual_thread_count);
}

void XK_avx2_omp(const float* A, const float* B, float* C, size_t N, int thread_count) {
    XK_gemm_omp(A, B, C, N, N, N, thread_count, 0);
}

void XK_omp(const float* A, const float* B, float* C, size_t N, int thread_count) {
    XK_gemm_omp(A, B, C, N, N, N, thread_count, 0);
}

void XK_omp(const float* A, const float* B, float* C, size_t N,
            int thread_count, int* actual_thread_count) {
    XK_gemm_omp(A, B, C, N, N, N, thread_count, actual_thread_count);
}

// ============================================================================
// Public Rectangular GEMM APIs
// ============================================================================
void XK_gemm_avx2(const float* A, const float* B, float* C,
                  size_t M, size_t K, size_t N) {
    xk_detail::checked_element_count(M, K);
    xk_detail::checked_element_count(K, N);
    const size_t c_count = xk_detail::checked_element_count(M, N);
    if (M == 0 || N == 0) return;
    xk_detail::validate_ptrs(A, B, C, M, K, N, "XK_gemm_avx2");
    xk_detail::validate_no_aliasing(A, B, C, M, K, N,
                                    sizeof(float), sizeof(float), sizeof(float),
                                    "XK_gemm_avx2");
    if (K == 0) {
        for (size_t i = 0; i < c_count; ++i) C[i] = 0.0f;
        return;
    }
    XK_Workspace& ws = xk_internal::default_thread_workspace();
    XK_WorkloadDesc wd(M, K, N, sizeof(float));
    wd.mode = XK_ExecMode::Manual; wd.manual_threads = 1; wd.prefer_asm_kernel = false;
    wd.memory_budget_bytes = resolve_effective_budget(0, ws);
    const XK_ExecutionPlan p = XK_plan_gemm(wd, XK_get_active_profile());
    xk_internal::gemm_avx2_blis_f32(A, B, C, M, K, N, p.mc, p.kc, p.nc, ws, false);
}

void XK_gemm_avx2_asm(const float* A, const float* B, float* C,
                      size_t M, size_t K, size_t N) {
    xk_detail::checked_element_count(M, K);
    xk_detail::checked_element_count(K, N);
    const size_t c_count = xk_detail::checked_element_count(M, N);
    if (M == 0 || N == 0) return;
    xk_detail::validate_ptrs(A, B, C, M, K, N, "XK_gemm_avx2_asm");
    xk_detail::validate_no_aliasing(A, B, C, M, K, N,
                                    sizeof(float), sizeof(float), sizeof(float),
                                    "XK_gemm_avx2_asm");
    if (K == 0) {
        for (size_t i = 0; i < c_count; ++i) C[i] = 0.0f;
        return;
    }
    XK_Workspace& ws = xk_internal::default_thread_workspace();
    XK_WorkloadDesc wd(M, K, N, sizeof(float));
    wd.mode = XK_ExecMode::Manual; wd.manual_threads = 1; wd.prefer_asm_kernel = true;
    wd.memory_budget_bytes = resolve_effective_budget(0, ws);
    const XK_ExecutionPlan p = XK_plan_gemm(wd, XK_get_active_profile());
    xk_internal::gemm_avx2_blis_f32(A, B, C, M, K, N, p.mc, p.kc, p.nc, ws, true);
}

void XK_gemm_avx2(const double* A, const double* B, double* C,
                  size_t M, size_t K, size_t N) {
    xk_detail::checked_element_count(M, K);
    xk_detail::checked_element_count(K, N);
    const size_t c_count = xk_detail::checked_element_count(M, N);
    if (M == 0 || N == 0) return;
    xk_detail::validate_ptrs(A, B, C, M, K, N, "XK_gemm_avx2");
    xk_detail::validate_no_aliasing(A, B, C, M, K, N,
                                    sizeof(double), sizeof(double), sizeof(double),
                                    "XK_gemm_avx2");
    if (K == 0) {
        for (size_t i = 0; i < c_count; ++i) C[i] = 0.0;
        return;
    }
    XK_Workspace& ws = xk_internal::default_thread_workspace();
    XK_WorkloadDesc wd(M, K, N, sizeof(double));
    wd.mode = XK_ExecMode::Manual; wd.manual_threads = 1; wd.prefer_asm_kernel = false;
    wd.memory_budget_bytes = resolve_effective_budget(0, ws);
    const XK_ExecutionPlan p = XK_plan_gemm(wd, XK_get_active_profile());
    xk_internal::gemm_avx2_blis_f64(A, B, C, M, K, N, p.mc, p.kc, p.nc, ws, false);
}

void XK_gemm(const float* A, const float* B, float* C,
             size_t M, size_t K, size_t N) {
    XK_WorkloadDesc desc(M, K, N, sizeof(float));
    desc.mode = XK_ExecMode::Auto;
    XK_gemm_ex(A, B, C, desc);
}

void XK_gemm(const double* A, const double* B, double* C,
             size_t M, size_t K, size_t N) {
    XK_WorkloadDesc desc(M, K, N, sizeof(double));
    desc.mode = XK_ExecMode::Auto;
    XK_gemm_f64_ex(A, B, C, desc);
}

void XK_gemm_i32_i64(const int32_t* A, const int32_t* B, int64_t* C,
                     size_t M, size_t K, size_t N) {
    xk_detail::checked_element_count(M, K);
    xk_detail::checked_element_count(K, N);
    xk_detail::checked_element_count(M, N);
    if (M == 0 || N == 0) return;
    xk_detail::validate_ptrs(A, B, C, M, K, N, "XK_gemm_i32_i64");
    xk_detail::validate_no_aliasing(A, B, C, M, K, N,
                                    sizeof(int32_t), sizeof(int32_t), sizeof(int64_t),
                                    "XK_gemm_i32_i64");
    xk_internal::scalar_gemm_i32_i64(A, B, C, M, K, N);
}

void XK_gemm_blocked(const float* A, const float* B, float* C,
                     size_t M, size_t K, size_t N, size_t block_size) {
    if (block_size == 0) throw std::invalid_argument("block size must be positive");
    xk_detail::checked_element_count(M, K);
    xk_detail::checked_element_count(K, N);
    const size_t c_count = xk_detail::checked_element_count(M, N);
    if (M == 0 || N == 0) return;
    xk_detail::validate_ptrs(A, B, C, M, K, N, "XK_gemm_blocked");
    xk_detail::validate_no_aliasing(A, B, C, M, K, N,
                                    sizeof(float), sizeof(float), sizeof(float),
                                    "XK_gemm_blocked");
    if (K == 0) {
        for (size_t i = 0; i < c_count; ++i) C[i] = 0.0f;
        return;
    }
    size_t mc = std::max(static_cast<size_t>(6), (block_size / 6) * 6);
    size_t kc = std::max(static_cast<size_t>(1), block_size);
    size_t nc = std::max(static_cast<size_t>(16),
                         xk_detail::checked_round_up(block_size, 16));
    XK_Workspace& ws = xk_internal::default_thread_workspace();
    const size_t budget = ws.memory_budget_bytes();
    if (budget > 0) {
        auto need_bytes = [&](size_t c_mc, size_t c_kc, size_t c_nc) -> size_t {
            const size_t mc_cap = xk_detail::checked_round_up(std::min(M, c_mc), 6);
            const size_t kc_cap = std::min(K, c_kc);
            const size_t nc_cap = xk_detail::checked_round_up(std::min(N, c_nc), 16);
            const size_t b_b = xk_detail::checked_element_count(
                xk_detail::checked_element_count(kc_cap, nc_cap), sizeof(float));
            const size_t a_slot = xk_detail::checked_round_up(
                xk_detail::checked_element_count(mc_cap, kc_cap), 16);
            const size_t a_b = xk_detail::checked_element_count(a_slot, sizeof(float));
            if (b_b > std::numeric_limits<size_t>::max() - a_b) {
                return std::numeric_limits<size_t>::max();
            }
            return b_b + a_b;
        };
        while (need_bytes(mc, kc, nc) > budget) {
            if (nc > 16) nc = std::max(static_cast<size_t>(16), ((nc / 2) / 16) * 16);
            else if (mc > 6) mc = std::max(static_cast<size_t>(6), ((mc / 2) / 6) * 6);
            else if (kc > 1) kc = std::max(static_cast<size_t>(1), kc / 2);
            else {
                xk_internal::scalar_gemm_f32(A, B, C, M, K, N, 1, nullptr);
                return;
            }
        }
    }
    xk_internal::gemm_avx2_blis_f32(A, B, C, M, K, N, mc, kc, nc, ws, false);
}

void XK_gemm_omp(const float* A, const float* B, float* C,
                 size_t M, size_t K, size_t N, int thread_count,
                 int* actual_thread_count) {
    // Route through the adaptive entry point so the OpenMP team size is the
    // planner-approved p.threads, never the raw caller-supplied count.
    XK_WorkloadDesc wd(M, K, N, sizeof(float));
    wd.mode = XK_ExecMode::Manual;
    wd.manual_threads = (thread_count < 1) ? 1 : thread_count;
    wd.prefer_asm_kernel = false;
    XK_gemm_ex(A, B, C, wd, nullptr, nullptr, actual_thread_count);
}

void XK_gemm_omp(const float* A, const float* B, float* C,
                 size_t M, size_t K, size_t N, int thread_count) {
    XK_gemm_omp(A, B, C, M, K, N, thread_count, 0);
}

void XK_gemm_packed_omp(const float* A, const float* B, float* C,
                        size_t M, size_t K, size_t N, int thread_count,
                        int* actual_thread_count) {
    XK_gemm_omp(A, B, C, M, K, N, thread_count, actual_thread_count);
}

#ifdef NVXK_USE_OPENBLAS
void XK_cblas_sgemm(const float* A, const float* B, float* C,
                    size_t M, size_t K, size_t N) {
    if (M > static_cast<size_t>(INT_MAX) ||
        K > static_cast<size_t>(INT_MAX) ||
        N > static_cast<size_t>(INT_MAX)) {
        throw std::length_error("OpenBLAS dimensions exceed the CBLAS integer range");
    }
    xk_detail::checked_element_count(M, K);
    xk_detail::checked_element_count(K, N);
    const size_t c_count = xk_detail::checked_element_count(M, N);
    if (M == 0 || N == 0) return;
    xk_detail::validate_ptrs(A, B, C, M, K, N, "XK_cblas_sgemm");
    xk_detail::validate_no_aliasing(A, B, C, M, K, N,
                                    sizeof(float), sizeof(float), sizeof(float),
                                    "XK_cblas_sgemm");
    if (K == 0) {
        for (size_t i = 0; i < c_count; ++i) C[i] = 0.0f;
        return;
    }
    cblas_sgemm(CblasRowMajor, CblasNoTrans, CblasNoTrans,
                static_cast<int>(M), static_cast<int>(N), static_cast<int>(K),
                1.0f, A, static_cast<int>(K), B, static_cast<int>(N),
                0.0f, C, static_cast<int>(N));
}
#endif

// ============================================================================
// Stable C ABI Implementation (Zero-Overhead FFI)
// ============================================================================
extern "C" {

NVXK_API int nvxk_version_major(void) { return NVXK_VERSION_MAJOR; }
NVXK_API int nvxk_version_minor(void) { return NVXK_VERSION_MINOR; }
NVXK_API int nvxk_version_patch(void) { return NVXK_VERSION_PATCH; }
NVXK_API const char* nvxk_version_string(void) { return XK_version_string(); }

NVXK_API int nvxk_get_hw_info(nvxk_hw_info_t* out_info) {
    if (out_info == nullptr) {
        set_c_error("nvxk_get_hw_info: out_info is null");
        return NVXK_ERR_INVALID_ARG;
    }
    try {
        XK_HardwareInfo hw = XK_detect_hardware();
        std::memset(out_info, 0, sizeof(nvxk_hw_info_t));
        out_info->physical_cores = hw.physical_cores;
        out_info->logical_threads = hw.logical_threads;
        out_info->l1d_bytes = hw.l1d_bytes;
        out_info->l2_bytes = hw.l2_bytes;
        out_info->l3_bytes = hw.l3_bytes;
        out_info->has_avx2 = hw.has_avx2 ? 1 : 0;
        out_info->has_fma = hw.has_fma ? 1 : 0;
        out_info->has_avx512f = hw.has_avx512f ? 1 : 0;
        out_info->has_neon = hw.has_neon ? 1 : 0;
        out_info->has_asm_kernel = XK_has_avx2_asm_kernel() ? 1 : 0;
        std::strncpy(out_info->vendor, hw.vendor.c_str(), sizeof(out_info->vendor) - 1);
        std::strncpy(out_info->brand, hw.brand.c_str(), sizeof(out_info->brand) - 1);
        set_c_error("");
        return NVXK_OK;
    } catch (const std::exception& e) {
        set_c_error(e.what());
        return NVXK_ERR_INTERNAL;
    } catch (...) {
        set_c_error("unknown error");
        return NVXK_ERR_INTERNAL;
    }
}

NVXK_API int nvxk_sgemm_ex(int layout, int trans_a, int trans_b,
                           size_t M, size_t N, size_t K,
                           float alpha, const float* A, size_t lda,
                           const float* B, size_t ldb,
                           float beta, float* C, size_t ldc,
                           int threads, int* out_threads_used) {
    try {
        if (layout != NVXK_ROW_MAJOR && layout != NVXK_COL_MAJOR) {
            throw std::invalid_argument("nvxk_sgemm_ex: invalid layout enum");
        }
        if (trans_a != NVXK_NO_TRANS && trans_a != NVXK_TRANS) {
            throw std::invalid_argument("nvxk_sgemm_ex: invalid trans_a enum");
        }
        if (trans_b != NVXK_NO_TRANS && trans_b != NVXK_TRANS) {
            throw std::invalid_argument("nvxk_sgemm_ex: invalid trans_b enum");
        }
        XK_WorkloadDesc wd(M, K, N, sizeof(float));
        if (threads > 0) {
            wd.mode = XK_ExecMode::Manual;
            wd.manual_threads = threads;
        } else {
            wd.mode = XK_ExecMode::Auto;
        }
        XK_gemm_blas(layout == NVXK_COL_MAJOR ? XK_Layout::ColMajor : XK_Layout::RowMajor,
                     trans_a == NVXK_TRANS ? XK_Transpose::Trans : XK_Transpose::NoTrans,
                     trans_b == NVXK_TRANS ? XK_Transpose::Trans : XK_Transpose::NoTrans,
                     M, N, K, alpha, A, lda, B, ldb, beta, C, ldc,
                     &wd, nullptr, nullptr, out_threads_used);
        set_c_error("");
        return NVXK_OK;
    } catch (const std::invalid_argument& e) {
        set_c_error(e.what());
        return NVXK_ERR_INVALID_ARG;
    } catch (const std::length_error& e) {
        set_c_error(e.what());
        return NVXK_ERR_LENGTH;
    } catch (const std::bad_alloc& e) {
        set_c_error(e.what());
        return NVXK_ERR_OOM;
    } catch (const std::exception& e) {
        set_c_error(e.what());
        return NVXK_ERR_INTERNAL;
    } catch (...) {
        set_c_error("unknown error");
        return NVXK_ERR_INTERNAL;
    }
}

NVXK_API int nvxk_dgemm_ex(int layout, int trans_a, int trans_b,
                           size_t M, size_t N, size_t K,
                           double alpha, const double* A, size_t lda,
                           const double* B, size_t ldb,
                           double beta, double* C, size_t ldc,
                           int threads, int* out_threads_used) {
    try {
        if (layout != NVXK_ROW_MAJOR && layout != NVXK_COL_MAJOR) {
            throw std::invalid_argument("nvxk_dgemm_ex: invalid layout enum");
        }
        if (trans_a != NVXK_NO_TRANS && trans_a != NVXK_TRANS) {
            throw std::invalid_argument("nvxk_dgemm_ex: invalid trans_a enum");
        }
        if (trans_b != NVXK_NO_TRANS && trans_b != NVXK_TRANS) {
            throw std::invalid_argument("nvxk_dgemm_ex: invalid trans_b enum");
        }
        XK_WorkloadDesc wd(M, K, N, sizeof(double));
        if (threads > 0) {
            wd.mode = XK_ExecMode::Manual;
            wd.manual_threads = threads;
        } else {
            wd.mode = XK_ExecMode::Auto;
        }
        XK_gemm_blas(layout == NVXK_COL_MAJOR ? XK_Layout::ColMajor : XK_Layout::RowMajor,
                     trans_a == NVXK_TRANS ? XK_Transpose::Trans : XK_Transpose::NoTrans,
                     trans_b == NVXK_TRANS ? XK_Transpose::Trans : XK_Transpose::NoTrans,
                     M, N, K, alpha, A, lda, B, ldb, beta, C, ldc,
                     &wd, nullptr, nullptr, out_threads_used);
        set_c_error("");
        return NVXK_OK;
    } catch (const std::invalid_argument& e) {
        set_c_error(e.what());
        return NVXK_ERR_INVALID_ARG;
    } catch (const std::length_error& e) {
        set_c_error(e.what());
        return NVXK_ERR_LENGTH;
    } catch (const std::bad_alloc& e) {
        set_c_error(e.what());
        return NVXK_ERR_OOM;
    } catch (const std::exception& e) {
        set_c_error(e.what());
        return NVXK_ERR_INTERNAL;
    } catch (...) {
        set_c_error("unknown error");
        return NVXK_ERR_INTERNAL;
    }
}

NVXK_API int nvxk_has_avx2_fma(void) {
    return XK_has_avx2_fma() ? 1 : 0;
}

NVXK_API int nvxk_sgemm_fused(const float* A, const float* B, float* C,
                              size_t M, size_t K, size_t N,
                              int epilogue_op, const float* bias, int bias_mode,
                              float scale, int threads, int* out_threads_used) {
    try {
        const XK_EpilogueDesc<float> epi =
            make_epilogue_from_c<float>(epilogue_op, bias, bias_mode, scale);
        XK_WorkloadDesc wd(M, K, N, sizeof(float));
        if (threads > 0) {
            wd.mode = XK_ExecMode::Manual;
            wd.manual_threads = threads;
        } else {
            wd.mode = XK_ExecMode::Auto;
        }
        XK_gemm_fused(XK_Layout::RowMajor, XK_Transpose::NoTrans, XK_Transpose::NoTrans,
                      M, N, K, 1.0f, A, K, B, N, 0.0f, C, N, epi,
                      &wd, nullptr, nullptr, out_threads_used);
        set_c_error("");
        return NVXK_OK;
    } catch (const std::invalid_argument& e) {
        set_c_error(e.what());
        return NVXK_ERR_INVALID_ARG;
    } catch (const std::length_error& e) {
        set_c_error(e.what());
        return NVXK_ERR_LENGTH;
    } catch (const std::bad_alloc& e) {
        set_c_error(e.what());
        return NVXK_ERR_OOM;
    } catch (const std::exception& e) {
        set_c_error(e.what());
        return NVXK_ERR_INTERNAL;
    } catch (...) {
        set_c_error("unknown error");
        return NVXK_ERR_INTERNAL;
    }
}

NVXK_API int nvxk_dgemm_fused(const double* A, const double* B, double* C,
                              size_t M, size_t K, size_t N,
                              int epilogue_op, const double* bias, int bias_mode,
                              double scale, int threads, int* out_threads_used) {
    try {
        const XK_EpilogueDesc<double> epi =
            make_epilogue_from_c<double>(epilogue_op, bias, bias_mode, scale);
        XK_WorkloadDesc wd(M, K, N, sizeof(double));
        if (threads > 0) {
            wd.mode = XK_ExecMode::Manual;
            wd.manual_threads = threads;
        } else {
            wd.mode = XK_ExecMode::Auto;
        }
        XK_gemm_fused(XK_Layout::RowMajor, XK_Transpose::NoTrans, XK_Transpose::NoTrans,
                      M, N, K, 1.0, A, K, B, N, 0.0, C, N, epi,
                      &wd, nullptr, nullptr, out_threads_used);
        set_c_error("");
        return NVXK_OK;
    } catch (const std::invalid_argument& e) {
        set_c_error(e.what());
        return NVXK_ERR_INVALID_ARG;
    } catch (const std::length_error& e) {
        set_c_error(e.what());
        return NVXK_ERR_LENGTH;
    } catch (const std::bad_alloc& e) {
        set_c_error(e.what());
        return NVXK_ERR_OOM;
    } catch (const std::exception& e) {
        set_c_error(e.what());
        return NVXK_ERR_INTERNAL;
    } catch (...) {
        set_c_error("unknown error");
        return NVXK_ERR_INTERNAL;
    }
}

NVXK_API int nvxk_calibrate(double budget_ms) {
    try {
        XK_HardwareProfile p = XK_calibrate_hardware(budget_ms);
        XK_set_active_profile(p);
        set_c_error("");
        return NVXK_OK;
    } catch (const std::exception& e) {
        set_c_error(e.what());
        return NVXK_ERR_INTERNAL;
    } catch (...) {
        set_c_error("unknown error");
        return NVXK_ERR_INTERNAL;
    }
}

NVXK_API int nvxk_sgemm(const float* A, const float* B, float* C,
                        size_t M, size_t K, size_t N,
                        int* out_threads_used) {
    try {
        XK_WorkloadDesc wd(M, K, N, sizeof(float));
        wd.mode = XK_ExecMode::Auto;
        XK_gemm_ex(A, B, C, wd, nullptr, nullptr, out_threads_used);
        set_c_error("");
        return NVXK_OK;
    } catch (const std::invalid_argument& e) {
        set_c_error(e.what());
        return NVXK_ERR_INVALID_ARG;
    } catch (const std::length_error& e) {
        set_c_error(e.what());
        return NVXK_ERR_LENGTH;
    } catch (const std::bad_alloc& e) {
        set_c_error(e.what());
        return NVXK_ERR_OOM;
    } catch (const std::exception& e) {
        set_c_error(e.what());
        return NVXK_ERR_INTERNAL;
    } catch (...) {
        set_c_error("unknown error");
        return NVXK_ERR_INTERNAL;
    }
}

NVXK_API int nvxk_sgemm_manual(const float* A, const float* B, float* C,
                               size_t M, size_t K, size_t N,
                               int threads, int* out_threads_used) {
    try {
        XK_WorkloadDesc wd(M, K, N, sizeof(float));
        wd.mode = XK_ExecMode::Manual;
        wd.manual_threads = threads;
        XK_gemm_ex(A, B, C, wd, nullptr, nullptr, out_threads_used);
        set_c_error("");
        return NVXK_OK;
    } catch (const std::invalid_argument& e) {
        set_c_error(e.what());
        return NVXK_ERR_INVALID_ARG;
    } catch (const std::length_error& e) {
        set_c_error(e.what());
        return NVXK_ERR_LENGTH;
    } catch (const std::bad_alloc& e) {
        set_c_error(e.what());
        return NVXK_ERR_OOM;
    } catch (const std::exception& e) {
        set_c_error(e.what());
        return NVXK_ERR_INTERNAL;
    } catch (...) {
        set_c_error("unknown error");
        return NVXK_ERR_INTERNAL;
    }
}

NVXK_API int nvxk_dgemm(const double* A, const double* B, double* C,
                        size_t M, size_t K, size_t N,
                        int* out_threads_used) {
    try {
        XK_WorkloadDesc wd(M, K, N, sizeof(double));
        wd.mode = XK_ExecMode::Auto;
        XK_gemm_f64_ex(A, B, C, wd, nullptr, nullptr, out_threads_used);
        set_c_error("");
        return NVXK_OK;
    } catch (const std::invalid_argument& e) {
        set_c_error(e.what());
        return NVXK_ERR_INVALID_ARG;
    } catch (const std::length_error& e) {
        set_c_error(e.what());
        return NVXK_ERR_LENGTH;
    } catch (const std::bad_alloc& e) {
        set_c_error(e.what());
        return NVXK_ERR_OOM;
    } catch (const std::exception& e) {
        set_c_error(e.what());
        return NVXK_ERR_INTERNAL;
    } catch (...) {
        set_c_error("unknown error");
        return NVXK_ERR_INTERNAL;
    }
}

NVXK_API int nvxk_gemm_i32_i64(const int32_t* A, const int32_t* B, int64_t* C,
                               size_t M, size_t K, size_t N) {
    try {
        XK_gemm_i32_i64(A, B, C, M, K, N);
        set_c_error("");
        return NVXK_OK;
    } catch (const std::invalid_argument& e) {
        set_c_error(e.what());
        return NVXK_ERR_INVALID_ARG;
    } catch (const std::length_error& e) {
        set_c_error(e.what());
        return NVXK_ERR_LENGTH;
    } catch (const std::overflow_error& e) {
        set_c_error(e.what());
        return NVXK_ERR_OVERFLOW;
    } catch (const std::exception& e) {
        set_c_error(e.what());
        return NVXK_ERR_INTERNAL;
    } catch (...) {
        set_c_error("unknown error");
        return NVXK_ERR_INTERNAL;
    }
}

NVXK_API int nvxk_ssyrk(int uplo, int trans, size_t N, size_t K,
                        float alpha, const float* A, size_t lda,
                        float beta, float* C, size_t ldc, int threads) {
    try {
        if ((uplo != NVXK_LOWER && uplo != NVXK_UPPER) ||
            (trans != NVXK_NO_TRANS && trans != NVXK_TRANS)) {
            throw std::invalid_argument("nvxk_ssyrk: invalid uplo or trans flag");
        }
        const XK_Transpose tr = (trans == NVXK_TRANS) ? XK_Transpose::Trans : XK_Transpose::NoTrans;
        nvxk::blas::syrk_f32(uplo == NVXK_UPPER, tr, N, K, alpha, A, lda, beta, C, ldc,
                             threads > 0 ? threads : 1);
        set_c_error("");
        return NVXK_OK;
    } catch (const std::invalid_argument& e) {
        set_c_error(e.what()); return NVXK_ERR_INVALID_ARG;
    } catch (const std::length_error& e) {
        set_c_error(e.what()); return NVXK_ERR_LENGTH;
    } catch (const std::bad_alloc& e) {
        set_c_error(e.what()); return NVXK_ERR_OOM;
    } catch (const std::exception& e) {
        set_c_error(e.what()); return NVXK_ERR_INTERNAL;
    } catch (...) {
        set_c_error("unknown error"); return NVXK_ERR_INTERNAL;
    }
}

NVXK_API int nvxk_dsyrk(int uplo, int trans, size_t N, size_t K,
                        double alpha, const double* A, size_t lda,
                        double beta, double* C, size_t ldc, int threads) {
    try {
        if ((uplo != NVXK_LOWER && uplo != NVXK_UPPER) ||
            (trans != NVXK_NO_TRANS && trans != NVXK_TRANS)) {
            throw std::invalid_argument("nvxk_dsyrk: invalid uplo or trans flag");
        }
        const XK_Transpose tr = (trans == NVXK_TRANS) ? XK_Transpose::Trans : XK_Transpose::NoTrans;
        nvxk::blas::syrk_f64(uplo == NVXK_UPPER, tr, N, K, alpha, A, lda, beta, C, ldc,
                             threads > 0 ? threads : 1);
        set_c_error("");
        return NVXK_OK;
    } catch (const std::invalid_argument& e) {
        set_c_error(e.what()); return NVXK_ERR_INVALID_ARG;
    } catch (const std::length_error& e) {
        set_c_error(e.what()); return NVXK_ERR_LENGTH;
    } catch (const std::bad_alloc& e) {
        set_c_error(e.what()); return NVXK_ERR_OOM;
    } catch (const std::exception& e) {
        set_c_error(e.what()); return NVXK_ERR_INTERNAL;
    } catch (...) {
        set_c_error("unknown error"); return NVXK_ERR_INTERNAL;
    }
}

NVXK_API int nvxk_strsm_lower_left(int unit_diag, size_t M, size_t N,
                                   float alpha, const float* L, size_t ldl,
                                   float* B, size_t ldb, int threads) {
    try {
        if (unit_diag != NVXK_NON_UNIT && unit_diag != NVXK_UNIT) {
            throw std::invalid_argument("nvxk_strsm_lower_left: invalid unit_diag flag");
        }
        nvxk::blas::trsm_lower_left_f32(unit_diag == NVXK_UNIT, M, N, alpha, L, ldl, B, ldb,
                                        threads > 0 ? threads : 1);
        set_c_error("");
        return NVXK_OK;
    } catch (const std::invalid_argument& e) {
        set_c_error(e.what()); return NVXK_ERR_INVALID_ARG;
    } catch (const std::exception& e) {
        set_c_error(e.what()); return NVXK_ERR_INTERNAL;
    } catch (...) {
        set_c_error("unknown error"); return NVXK_ERR_INTERNAL;
    }
}

NVXK_API int nvxk_dtrsm_lower_left(int unit_diag, size_t M, size_t N,
                                   double alpha, const double* L, size_t ldl,
                                   double* B, size_t ldb, int threads) {
    try {
        if (unit_diag != NVXK_NON_UNIT && unit_diag != NVXK_UNIT) {
            throw std::invalid_argument("nvxk_dtrsm_lower_left: invalid unit_diag flag");
        }
        nvxk::blas::trsm_lower_left_f64(unit_diag == NVXK_UNIT, M, N, alpha, L, ldl, B, ldb,
                                        threads > 0 ? threads : 1);
        set_c_error("");
        return NVXK_OK;
    } catch (const std::invalid_argument& e) {
        set_c_error(e.what()); return NVXK_ERR_INVALID_ARG;
    } catch (const std::exception& e) {
        set_c_error(e.what()); return NVXK_ERR_INTERNAL;
    } catch (...) {
        set_c_error("unknown error"); return NVXK_ERR_INTERNAL;
    }
}

NVXK_API int nvxk_svec_add(const float* a, const float* b, float* out, size_t n) {
    try {
        nvxk::simd::vec_add(a, b, out, n);
        set_c_error("");
        return NVXK_OK;
    } catch (const std::invalid_argument& e) {
        set_c_error(e.what()); return NVXK_ERR_INVALID_ARG;
    } catch (const std::exception& e) {
        set_c_error(e.what()); return NVXK_ERR_INTERNAL;
    } catch (...) {
        set_c_error("unknown error"); return NVXK_ERR_INTERNAL;
    }
}

NVXK_API int nvxk_svec_dot(const float* a, const float* b, size_t n, float* out_dot) {
    try {
        if (!out_dot) throw std::invalid_argument("nvxk_svec_dot: out_dot is null");
        *out_dot = nvxk::simd::dot(a, b, n);
        set_c_error("");
        return NVXK_OK;
    } catch (const std::invalid_argument& e) {
        set_c_error(e.what()); return NVXK_ERR_INVALID_ARG;
    } catch (const std::exception& e) {
        set_c_error(e.what()); return NVXK_ERR_INTERNAL;
    } catch (...) {
        set_c_error("unknown error"); return NVXK_ERR_INTERNAL;
    }
}

NVXK_API int nvxk_sgelu(const float* x, float* y, size_t n) {
    try {
        nvxk::simd::gelu_approx(x, y, n);
        set_c_error("");
        return NVXK_OK;
    } catch (const std::invalid_argument& e) {
        set_c_error(e.what()); return NVXK_ERR_INVALID_ARG;
    } catch (const std::exception& e) {
        set_c_error(e.what()); return NVXK_ERR_INTERNAL;
    } catch (...) {
        set_c_error("unknown error"); return NVXK_ERR_INTERNAL;
    }
}

NVXK_API int nvxk_ssoftmax(const float* x, float* y, size_t n) {
    try {
        nvxk::simd::softmax(x, y, n);
        set_c_error("");
        return NVXK_OK;
    } catch (const std::invalid_argument& e) {
        set_c_error(e.what()); return NVXK_ERR_INVALID_ARG;
    } catch (const std::exception& e) {
        set_c_error(e.what()); return NVXK_ERR_INTERNAL;
    } catch (...) {
        set_c_error("unknown error"); return NVXK_ERR_INTERNAL;
    }
}

NVXK_API int nvxk_slayernorm(const float* x, float* y, size_t n, float eps,
                             const float* gamma, const float* beta) {
    try {
        nvxk::simd::layernorm(x, y, n, eps, gamma, beta);
        set_c_error("");
        return NVXK_OK;
    } catch (const std::invalid_argument& e) {
        set_c_error(e.what()); return NVXK_ERR_INVALID_ARG;
    } catch (const std::exception& e) {
        set_c_error(e.what()); return NVXK_ERR_INTERNAL;
    } catch (...) {
        set_c_error("unknown error"); return NVXK_ERR_INTERNAL;
    }
}

NVXK_API int nvxk_sgemv(size_t M, size_t K, float alpha, const float* A, size_t lda,
                        const float* x, float beta, float* y) {
    try {
        nvxk::simd::gemv(M, K, alpha, A, lda, x, beta, y);
        set_c_error("");
        return NVXK_OK;
    } catch (const std::invalid_argument& e) {
        set_c_error(e.what()); return NVXK_ERR_INVALID_ARG;
    } catch (const std::exception& e) {
        set_c_error(e.what()); return NVXK_ERR_INTERNAL;
    } catch (...) {
        set_c_error("unknown error"); return NVXK_ERR_INTERNAL;
    }
}

NVXK_API const char* nvxk_last_error(void) {
    return g_last_c_error.c_str();
}

}  // extern "C"