#ifndef NVXK_INTERNAL_H
#define NVXK_INTERNAL_H

#include <nvxk.h>
#include <cmath>

namespace xk_internal {

XK_Workspace& default_thread_workspace();

// Statistics helper shared by the calibration probes and the unit tests.
// Sorts a copy, discards Tukey IQR outliers ([Q1 - 1.5*IQR, Q3 + 1.5*IQR])
// and returns the median of the retained samples. Fewer than 4 samples or a
// degenerate IQR (all values equal) keep every sample.
// out_iqr_over_median (optional) reports the dispersion of the unfiltered
// samples (0 when the median is <= 0).
double iqr_filtered_median(std::vector<double> samples,
                           double* out_iqr_over_median = nullptr);

// ---------------------------------------------------------------------------
// Fused epilogue helpers (shared by scalar and AVX2 kernels)
// ---------------------------------------------------------------------------
template <typename T>
inline bool epilogue_is_active(const XK_EpilogueDesc<T>& epi) {
    return epi.op != XK_EpilogueOp::None ||
           epi.bias_mode != XK_BiasMode::None ||
           epi.scale != T(1);
}

template <typename T>
inline T epilogue_activate(T v, XK_EpilogueOp op) {
    switch (op) {
        case XK_EpilogueOp::Relu:
            return v > T(0) ? v : T(0);
        case XK_EpilogueOp::Gelu: {
            // Same tanh approximation as the Highway backend:
            // 0.5 * v * (1 + tanh(sqrt(2/pi) * (v + 0.044715 * v^3)))
            const T c = static_cast<T>(0.7978845608028654);
            return T(0.5) * v *
                   (T(1) + std::tanh(c * (v + T(0.044715) * v * v * v)));
        }
        case XK_EpilogueOp::Silu:
            return v / (T(1) + std::exp(-v));
        default:
            return v;
    }
}

// Apply the epilogue to one C tile [rows x cols] at C(row0.., col0..) with row
// stride ldc. Called exactly once per tile, after the final K-block.
void apply_epilogue_tile_f32(float* C, size_t ldc, size_t rows, size_t cols,
                             const XK_EpilogueDesc<float>& epilogue,
                             size_t row0, size_t col0);

void apply_epilogue_tile_f64(double* C, size_t ldc, size_t rows, size_t cols,
                             const XK_EpilogueDesc<double>& epilogue,
                             size_t row0, size_t col0);

// Portable scalar kernels (src/nvxk_kernels_scalar.cpp)
void scalar_gemm_f32(const float* A, const float* B, float* C,
                     size_t M, size_t K, size_t N, int threads,
                     int* actual_thread_count);

void scalar_gemm_f64(const double* A, const double* B, double* C,
                     size_t M, size_t K, size_t N, int threads,
                     int* actual_thread_count);

void scalar_gemm_blas_f32(XK_Transpose trans_a, XK_Transpose trans_b,
                          size_t M, size_t N, size_t K,
                          float alpha, const float* A, size_t lda,
                          const float* B, size_t ldb,
                          float beta, float* C, size_t ldc,
                          int threads, int* actual_thread_count,
                          const XK_EpilogueDesc<float>* epilogue = nullptr);

void scalar_gemm_blas_f64(XK_Transpose trans_a, XK_Transpose trans_b,
                          size_t M, size_t N, size_t K,
                          double alpha, const double* A, size_t lda,
                          const double* B, size_t ldb,
                          double beta, double* C, size_t ldc,
                          int threads, int* actual_thread_count,
                          const XK_EpilogueDesc<double>* epilogue = nullptr);

void scalar_gemm_i32_i64(const int32_t* A, const int32_t* B, int64_t* C,
                         size_t M, size_t K, size_t N);

// AVX2+FMA runtime-dispatched kernels (src/nvxk_kernels_avx2.cpp)
bool has_avx2_only();

void vector_add_avx2_f32_dispatch(const float* a, const float* b, float* c, size_t n);
void vector_add_avx2_f64_dispatch(const double* a, const double* b, double* c, size_t n);

void gemm_avx2_blis_f32(const float* A, const float* B, float* C,
                        size_t M, size_t K, size_t N,
                        size_t MC, size_t KC, size_t NC,
                        XK_Workspace& ws, bool use_asm_kernel);

void gemm_avx2_blis_f32_omp(const float* A, const float* B, float* C,
                            size_t M, size_t K, size_t N,
                            size_t MC, size_t KC, size_t NC,
                            int thread_count, XK_ParallelAxis axis,
                            XK_Workspace& ws, int* actual_thread_count,
                            bool use_asm_kernel);

void gemm_avx2_thin_m_f32(const float* A, const float* B, float* C,
                          size_t M, size_t K, size_t N,
                          int thread_count, int* actual_thread_count);

// Avx2GemvRow1 (M=1): C = alpha * A(1xK) * B(KxN) + beta * C, tight row-major.
void gemm_avx2_gemv_row1_f32(const float* A, const float* B, float* C,
                            size_t K, size_t N, float alpha, float beta,
                            int thread_count, int* actual_thread_count);

void gemm_avx2_thin_m_f64(const double* A, const double* B, double* C,
                          size_t M, size_t K, size_t N,
                          int thread_count, int* actual_thread_count);

void gemm_avx2_thin_n_f32(const float* A, const float* B, float* C,
                          size_t M, size_t K, size_t N,
                          int thread_count, int* actual_thread_count);

void gemm_avx2_blis_blas_f32(XK_Transpose trans_a, XK_Transpose trans_b,
                             size_t M, size_t N, size_t K,
                             float alpha, const float* A, size_t lda,
                             const float* B, size_t ldb,
                             float beta, float* C, size_t ldc,
                             size_t MC, size_t KC, size_t NC,
                             int thread_count, XK_ParallelAxis axis,
                             XK_Workspace& ws, int* actual_thread_count,
                             bool use_asm_kernel,
                             const XK_EpilogueDesc<float>* epilogue = nullptr);

// f32 BLIS driver with a caller-owned, pre-packed B operand (see
// XK_PackedMatrixB). kc_packed is the slab stride stored in B_packed. The
// AVX2 path never packs B and needs no B scratchpad; without AVX2 the wrapper
// expands B_packed and falls back to the scalar BLAS kernel.
void gemm_avx2_blis_blas_f32_packed_b(
    XK_Transpose trans_a,
    size_t M, size_t N, size_t K,
    float alpha, const float* A, size_t lda,
    float beta, float* C, size_t ldc,
    const float* B_packed, size_t kc_packed,
    size_t MC, size_t NC,
    int thread_count, XK_ParallelAxis axis,
    XK_Workspace& ws, int* actual_thread_count,
    bool use_asm_kernel,
    const XK_EpilogueDesc<float>* epilogue);

void gemm_avx2_blis_blas_f64(XK_Transpose trans_a, XK_Transpose trans_b,
                             size_t M, size_t N, size_t K,
                             double alpha, const double* A, size_t lda,
                             const double* B, size_t ldb,
                             double beta, double* C, size_t ldc,
                             size_t MC, size_t KC, size_t NC,
                             int thread_count, XK_ParallelAxis axis,
                             XK_Workspace& ws, int* actual_thread_count,
                             bool use_asm_kernel = false,
                             const XK_EpilogueDesc<double>* epilogue = nullptr);

void gemm_avx2_blis_f64(const double* A, const double* B, double* C,
                        size_t M, size_t K, size_t N,
                        size_t MC, size_t KC, size_t NC,
                        XK_Workspace& ws,
                        bool use_asm_kernel = false);

void gemm_avx2_blis_f64_omp(const double* A, const double* B, double* C,
                            size_t M, size_t K, size_t N,
                            size_t MC, size_t KC, size_t NC,
                            int thread_count, XK_ParallelAxis axis,
                            XK_Workspace& ws, int* actual_thread_count,
                            bool use_asm_kernel = false);

}  // namespace xk_internal

#endif