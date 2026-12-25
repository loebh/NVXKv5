#include <nvxk.h>
#include <nvxk_c.h>
#include "nvxk_internal.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <limits>
#include <new>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>
#if defined(_OPENMP)
#include <omp.h>
#endif

// ASan aborts on allocation failure unless allocator_may_return_null is set,
// so the impossible-allocation path is exercised only in regular builds.
#if defined(__SANITIZE_ADDRESS__)
#define NVXK_TEST_ASAN 1
#elif defined(__has_feature)
#if __has_feature(address_sanitizer)
#define NVXK_TEST_ASAN 1
#endif
#endif
#ifndef NVXK_TEST_ASAN
#define NVXK_TEST_ASAN 0
#endif

#define XK_CHECK(cond)                                                     \
    do {                                                                   \
        if (!(cond)) {                                                     \
            std::cerr << "[FAIL] " << __FILE__ << ":" << __LINE__          \
                      << " — Check failed: " << #cond << "\n";             \
            std::exit(EXIT_FAILURE);                                       \
        }                                                                  \
    } while (0)

#define XK_EXPECT_THROW(expr, ExType)                                      \
    do {                                                                   \
        bool caught_expected = false;                                      \
        try {                                                              \
            (void)(expr);                                                  \
        } catch (const ExType&) {                                          \
            caught_expected = true;                                        \
        } catch (const std::exception& e) {                                \
            std::cerr << "[FAIL] " << __FILE__ << ":" << __LINE__          \
                      << " — Unexpected exception for " << #expr << ": "   \
                      << e.what() << "\n";                                 \
            std::exit(EXIT_FAILURE);                                       \
        } catch (...) {                                                    \
            std::cerr << "[FAIL] " << __FILE__ << ":" << __LINE__          \
                      << " — Unknown exception for " << #expr << "\n";     \
            std::exit(EXIT_FAILURE);                                       \
        }                                                                  \
        if (!caught_expected) {                                            \
            std::cerr << "[FAIL] " << __FILE__ << ":" << __LINE__          \
                      << " — Expected " << #ExType << " for: " << #expr    \
                      << "\n";                                             \
            std::exit(EXIT_FAILURE);                                       \
        }                                                                  \
    } while (0)

template <typename T>
void fill_nan(std::vector<T>& v) {
    std::fill(v.begin(), v.end(), std::numeric_limits<T>::quiet_NaN());
}

void compute_ref_f64(const std::vector<float>& A, const std::vector<float>& B,
                     std::vector<double>& C_ref, size_t M, size_t K, size_t N) {
    C_ref.assign(M * N, 0.0);
    for (size_t i = 0; i < M; ++i) {
        for (size_t k = 0; k < K; ++k) {
            const double a_ik = static_cast<double>(A[i * K + k]);
            for (size_t j = 0; j < N; ++j) {
                C_ref[i * N + j] += a_ik * static_cast<double>(B[k * N + j]);
            }
        }
    }
}

void check_gemm_f32_close(const std::vector<double>& ref,
                          const std::vector<float>& got,
                          size_t K, double tol_scale = 1.0) {
    XK_CHECK(ref.size() == got.size());
    const double abs_tol = 1e-4 * tol_scale;
    const double rel_tol = (1e-4 + 1e-6 * static_cast<double>(K)) * tol_scale;
    for (size_t i = 0; i < got.size(); ++i) {
        XK_CHECK(std::isfinite(got[i]));
        const double diff = std::fabs(ref[i] - static_cast<double>(got[i]));
        const double scale = std::max(1.0, std::fabs(ref[i]));
        XK_CHECK(diff <= abs_tol + rel_tol * scale);
    }
}

void check_gemm_f64_close(const std::vector<double>& ref,
                          const std::vector<double>& got,
                          size_t K) {
    XK_CHECK(ref.size() == got.size());
    const double abs_tol = 1e-11;
    const double rel_tol = 1e-11 + 1e-13 * static_cast<double>(K);
    for (size_t i = 0; i < got.size(); ++i) {
        XK_CHECK(std::isfinite(got[i]));
        const double diff = std::fabs(ref[i] - got[i]);
        const double scale = std::max(1.0, std::fabs(ref[i]));
        XK_CHECK(diff <= abs_tol + rel_tol * scale);
    }
}

template <typename T>
void test_vector_add(const size_t* sizes, size_t size_count) {
    for (size_t s = 0; s < size_count; ++s) {
        const size_t count = sizes[s];
        std::vector<T> a(count), b(count), result(count);
        fill_nan(result);
        for (size_t i = 0; i < count; ++i) {
            a[i] = static_cast<T>(static_cast<int>(i % 23) - 11) / static_cast<T>(3);
            b[i] = static_cast<T>(static_cast<int>(i % 19) - 9) / static_cast<T>(5);
        }
        vector_add_avx2(a.data(), b.data(), result.data(), count);
        for (size_t i = 0; i < count; ++i) {
            const T expected = a[i] + b[i];
            const T scale = std::max(static_cast<T>(1), std::fabs(expected));
            const T tolerance = static_cast<T>(4) *
                                std::numeric_limits<T>::epsilon() * scale;
            XK_CHECK(std::isfinite(result[i]));
            XK_CHECK(std::fabs(result[i] - expected) <= tolerance);
        }
    }
    vector_add_avx2(static_cast<const T*>(nullptr),
                    static_cast<const T*>(nullptr),
                    static_cast<T*>(nullptr), 0);
    T buf[4] = {1, 2, 3, 4};
    XK_EXPECT_THROW(vector_add_avx2(static_cast<const T*>(nullptr), buf, buf, 4),
                    std::invalid_argument);
    XK_EXPECT_THROW(vector_add_avx2(buf, static_cast<const T*>(nullptr), buf, 4),
                    std::invalid_argument);
    XK_EXPECT_THROW(vector_add_avx2(buf, buf, static_cast<T*>(nullptr), 4),
                    std::invalid_argument);
}

void test_odd_and_large_k_gemm_f32() {
    struct Shape { size_t M, K, N; };
    const Shape shapes[] = {
        {1, 1, 1},
        {3, 5, 11},
        {6, 16, 16},
        {7, 13, 19},
        {13, 17, 23},
        {131, 263, 149}
    };

    for (size_t s = 0; s < sizeof(shapes) / sizeof(shapes[0]); ++s) {
        const size_t M = shapes[s].M;
        const size_t K = shapes[s].K;
        const size_t N = shapes[s].N;

        std::vector<float> A(M * K), B(K * N), C(M * N);
        for (size_t i = 0; i < M * K; ++i) {
            A[i] = static_cast<float>(static_cast<int>(i % 13) - 6) * 0.25f;
        }
        for (size_t i = 0; i < K * N; ++i) {
            B[i] = static_cast<float>(static_cast<int>(i % 11) - 5) * 0.25f;
        }

        std::vector<double> ref;
        compute_ref_f64(A, B, ref, M, K, N);

        fill_nan(C);
        XK_gemm_naive(A.data(), B.data(), C.data(), M, K, N);
        check_gemm_f32_close(ref, C, K);

        fill_nan(C);
        XK_gemm_ikj(A.data(), B.data(), C.data(), M, K, N);
        check_gemm_f32_close(ref, C, K);

        fill_nan(C);
        XK_gemm_avx2(A.data(), B.data(), C.data(), M, K, N);
        check_gemm_f32_close(ref, C, K);

        fill_nan(C);
        XK_gemm_avx2_asm(A.data(), B.data(), C.data(), M, K, N);
        check_gemm_f32_close(ref, C, K);

        fill_nan(C);
        XK_gemm(A.data(), B.data(), C.data(), M, K, N);
        check_gemm_f32_close(ref, C, K);

        fill_nan(C);
        XK_gemm_blocked(A.data(), B.data(), C.data(), M, K, N, 7);
        check_gemm_f32_close(ref, C, K);

        fill_nan(C);
        XK_gemm_blocked(A.data(), B.data(), C.data(), M, K, N, 64);
        check_gemm_f32_close(ref, C, K);

        int actual_threads = 0;
        fill_nan(C);
        XK_gemm_omp(A.data(), B.data(), C.data(), M, K, N, 2, &actual_threads);
        check_gemm_f32_close(ref, C, K);
        XK_CHECK(actual_threads >= 1 && actual_threads <= 2);
    }
}

void test_odd_and_large_k_gemm_f64() {
    struct Shape { size_t M, K, N; };
    const Shape shapes[] = {
        {1, 1, 1},
        {3, 5, 7},
        {6, 8, 8},
        {7, 13, 19},
        {67, 137, 73},
        {132, 260, 140}
    };

    for (size_t s = 0; s < sizeof(shapes) / sizeof(shapes[0]); ++s) {
        const size_t M = shapes[s].M;
        const size_t K = shapes[s].K;
        const size_t N = shapes[s].N;

        std::vector<double> A(M * K), B(K * N), C_ref(M * N), C_opt(M * N);
        for (size_t i = 0; i < M * K; ++i) {
            A[i] = static_cast<double>(static_cast<int>(i % 13) - 6) * 0.125;
        }
        for (size_t i = 0; i < K * N; ++i) {
            B[i] = static_cast<double>(static_cast<int>(i % 11) - 5) * 0.25;
        }

        XK_gemm_ikj(A.data(), B.data(), C_ref.data(), M, K, N);

        fill_nan(C_opt);
        XK_gemm_avx2(A.data(), B.data(), C_opt.data(), M, K, N);
        check_gemm_f64_close(C_ref, C_opt, K);

        fill_nan(C_opt);
        XK_gemm(A.data(), B.data(), C_opt.data(), M, K, N);
        check_gemm_f64_close(C_ref, C_opt, K);

        // Explicit OpenMP f64 test via XK_gemm_f64_ex
        XK_WorkloadDesc wd(M, K, N, sizeof(double));
        wd.mode = XK_ExecMode::Manual;
        wd.manual_threads = 2;
        int used = 0;
        fill_nan(C_opt);
        XK_gemm_f64_ex(A.data(), B.data(), C_opt.data(), wd, nullptr, nullptr, &used);
        check_gemm_f64_close(C_ref, C_opt, K);
    }
}

void test_thin_m_streaming_and_n_axis() {
    struct Shape { size_t M, K, N; };
    const Shape shapes[] = {
        {1, 137, 149},
        {2, 260, 257},
        {3, 73, 193},
        {4, 512, 512},
        {4, 33, 63},
        {5, 73, 193}
    };
    const int threads[] = {1, 2, 4};

    XK_Workspace ws(32 * 1024 * 1024);
    for (size_t s = 0; s < sizeof(shapes) / sizeof(shapes[0]); ++s) {
        const size_t M = shapes[s].M, K = shapes[s].K, N = shapes[s].N;
        std::vector<float> A(M * K), B(K * N), C(M * N);
        for (size_t i = 0; i < M * K; ++i) {
            A[i] = static_cast<float>(static_cast<int>(i % 13) - 6) * 0.25f;
        }
        for (size_t i = 0; i < K * N; ++i) {
            B[i] = static_cast<float>(static_cast<int>(i % 11) - 5) * 0.25f;
        }
        std::vector<double> ref;
        compute_ref_f64(A, B, ref, M, K, N);

        // Auto mode (selects Avx2ThinM for M<=4 on AVX2 CPUs)
        {
            XK_WorkloadDesc desc(M, K, N);
            desc.mode = XK_ExecMode::Auto;
            int used = 0;
            fill_nan(C);
            XK_ExecutionPlan p = XK_gemm_ex(A.data(), B.data(), C.data(), desc, &ws, nullptr, &used);
            check_gemm_f32_close(ref, C, K);
            if (XK_has_avx2_fma() && M <= 4 && N >= 16 && K >= 8) {
                XK_CHECK(p.kernel == XK_KernelKind::Avx2ThinM);
                XK_CHECK(p.required_workspace_bytes == 0);
            }
        }

        // Manual AxisN with explicit KC (exercises BLIS AxisN path)
        for (size_t ti = 0; ti < sizeof(threads) / sizeof(threads[0]); ++ti) {
            XK_WorkloadDesc desc(M, K, N);
            desc.mode = XK_ExecMode::Manual;
            desc.manual_threads = threads[ti];
            desc.manual_axis = XK_ParallelAxis::AxisN;
            desc.manual_kc = 384;

            int used = 0;
            fill_nan(C);
            XK_ExecutionPlan plan =
                XK_gemm_ex(A.data(), B.data(), C.data(), desc, &ws, nullptr, &used);
            check_gemm_f32_close(ref, C, K);
            XK_CHECK(used >= 1 && used <= threads[ti]);
#if defined(_OPENMP)
            if (threads[ti] > 1) {
                XK_CHECK(plan.axis == XK_ParallelAxis::AxisN);
            }
#endif
        }
    }
}

void test_iqr_filtered_median() {
    // Uniform samples: the median is kept.
    XK_CHECK(std::fabs(xk_internal::iqr_filtered_median({5.0, 5.0, 5.0, 5.0}) - 5.0) < 1e-12);
    // A single huge outlier is rejected by the Tukey fence.
    double ratio = 0.0;
    const double med = xk_internal::iqr_filtered_median(
        {10.0, 10.1, 9.9, 10.2, 9.8, 1000.0, 10.05, 9.95, 10.15}, &ratio);
    XK_CHECK(med >= 9.8 && med <= 10.2);
    XK_CHECK(ratio > 0.0);
    // Fewer than 4 elements: no filtering, plain median.
    XK_CHECK(std::fabs(xk_internal::iqr_filtered_median({3.0, 1.0, 2.0}) - 2.0) < 1e-12);
    // Even count without outliers: mean of the two middle values.
    XK_CHECK(std::fabs(xk_internal::iqr_filtered_median({4.0, 1.0, 3.0, 2.0}) - 2.5) < 1e-12);
    // Empty input.
    XK_CHECK(xk_internal::iqr_filtered_median({}) == 0.0);
    // Two-sided outliers are both rejected.
    const double med2 = xk_internal::iqr_filtered_median(
        {1.0, 1.1, 0.9, 1.05, 0.95, -500.0, 500.0, 1.02, 0.98});
    XK_CHECK(med2 >= 0.9 && med2 <= 1.1);
    std::cout << "[OK] IQR-filtered median (outliers, uniform, small, empty)\n";
}

void test_gemv_row1_register_kernel() {
    // Avx2GemvRow1 (M=1): odd N/K tails, 64-wide register tile boundaries
    // (N % 64), alpha/beta accumulation and the NaN-safe beta == 0 contract.
    struct Shape { size_t K, N; };
    const Shape shapes[] = {
        {13, 17}, {257, 65}, {137, 149}, {64, 1000}, {512, 1024}
    };
    XK_Workspace ws(8 * 1024 * 1024);
    for (const Shape& s : shapes) {
        std::vector<float> A(s.K), B(s.K * s.N), C(s.N);
        for (size_t i = 0; i < s.K; ++i) {
            A[i] = static_cast<float>(static_cast<int>(i % 9) - 4) * 0.5f;
        }
        for (size_t i = 0; i < s.K * s.N; ++i) {
            B[i] = static_cast<float>(static_cast<int>(i % 7) - 3) * 0.25f;
        }
        std::vector<double> ref;
        compute_ref_f64(A, B, ref, 1, s.K, s.N);

        // Auto planner path (M=1 selects Avx2ThinM on AVX2 CPUs)
        {
            XK_WorkloadDesc desc(1, s.K, s.N);
            desc.mode = XK_ExecMode::Auto;
            int used = 0;
            fill_nan(C);
            XK_ExecutionPlan p =
                XK_gemm_ex(A.data(), B.data(), C.data(), desc, &ws, nullptr, &used);
            check_gemm_f32_close(ref, C, s.K);
            XK_CHECK(p.required_workspace_bytes == 0);
            if (XK_has_avx2_fma() && s.N >= 16 && s.K >= 8) {
                XK_CHECK(p.kernel == XK_KernelKind::Avx2ThinM);
            }
        }

        // Manual multi-thread plan (exercises the barrier-free N-axis strip split)
        for (int t : {2, 4}) {
            XK_WorkloadDesc desc(1, s.K, s.N);
            desc.mode = XK_ExecMode::Manual;
            desc.manual_threads = t;
            int used = 0;
            fill_nan(C);
            XK_gemm_ex(A.data(), B.data(), C.data(), desc, &ws, nullptr, &used);
            check_gemm_f32_close(ref, C, s.K);
            XK_CHECK(used >= 1 && used <= t);
        }

        // Generalized BLAS path: alpha/beta accumulation with a padded A stride
        // (lda != K still uses Avx2GemvRow1 because ldb == N and ldc == N).
        {
            const size_t lda = s.K + 3;
            std::vector<float> Ap(lda), Cp(s.N);
            for (size_t i = 0; i < s.K; ++i) Ap[i] = A[i];
            for (size_t i = s.K; i < lda; ++i) Ap[i] = 99.0f;  // padding canaries
            std::vector<double> c_init(s.N);
            for (size_t j = 0; j < s.N; ++j) {
                Cp[j] = static_cast<float>(static_cast<int>(j % 5) - 2) * 0.125f;
                c_init[j] = static_cast<double>(Cp[j]);
            }
            const float alpha = 1.5f, beta = -0.5f;
            XK_gemm_blas(XK_Layout::RowMajor, XK_Transpose::NoTrans,
                         XK_Transpose::NoTrans, 1, s.N, s.K,
                         alpha, Ap.data(), lda, B.data(), s.N,
                         beta, Cp.data(), s.N);
            for (size_t j = 0; j < s.N; ++j) {
                const double expect = static_cast<double>(alpha) * ref[j] +
                                      static_cast<double>(beta) * c_init[j];
                const double tol = 1e-3 + (1e-4 + 1e-6 * static_cast<double>(s.K)) *
                                             std::max(1.0, std::fabs(expect));
                XK_CHECK(std::isfinite(Cp[j]));
                XK_CHECK(std::fabs(static_cast<double>(Cp[j]) - expect) <= tol);
            }
        }

        // beta == 0 must ignore (possibly NaN) C
        {
            fill_nan(C);
            XK_gemm_blas(XK_Layout::RowMajor, XK_Transpose::NoTrans,
                         XK_Transpose::NoTrans, 1, s.N, s.K,
                         2.0f, A.data(), s.K, B.data(), s.N,
                         0.0f, C.data(), s.N);
            std::vector<double> ref2(ref.size());
            for (size_t j = 0; j < s.N; ++j) ref2[j] = 2.0 * ref[j];
            check_gemm_f32_close(ref2, C, s.K);
        }

        // Padded ldb/ldc must safely fall back to the general BLIS path.
        {
            const size_t ldb = s.N + 5, ldc = s.N + 4;
            std::vector<float> Bp(s.K * ldb, 0.0f), Cp(ldc, -7.0f);
            for (size_t k = 0; k < s.K; ++k) {
                for (size_t j = 0; j < s.N; ++j) Bp[k * ldb + j] = B[k * s.N + j];
            }
            XK_gemm_blas(XK_Layout::RowMajor, XK_Transpose::NoTrans,
                         XK_Transpose::NoTrans, 1, s.N, s.K,
                         1.0f, A.data(), s.K, Bp.data(), ldb,
                         0.0f, Cp.data(), ldc);
            for (size_t j = 0; j < s.N; ++j) {
                const double tol = 1e-3 + (1e-4 + 1e-6 * static_cast<double>(s.K)) *
                                             std::max(1.0, std::fabs(ref[j]));
                XK_CHECK(std::isfinite(Cp[j]));
                XK_CHECK(std::fabs(static_cast<double>(Cp[j]) - ref[j]) <= tol);
            }
            XK_CHECK(Cp[s.N] == -7.0f);  // ldc padding untouched
        }
    }
}

void test_planner_gemv_mt_threshold() {
#if defined(_OPENMP)
    if (omp_get_max_threads() < 2) return;
    // The 1T lock keys on the AVX2 Thin-M (Avx2GemvRow1) regime; under the
    // portable scalar fallback the planner has no such stream to model.
    if (!XK_has_avx2_fma()) return;
    // i7-7700-like profile with calibrated 1T peak, DRAM bandwidth and the
    // measured OpenMP sync costs (fork ~42 us, barrier ~47 us -> tau ~90 us).
    XK_HardwareProfile i7;
    i7.hw.vendor = "GenuineIntel";
    i7.hw.brand = "Intel(R) Core(TM) i7-7700 CPU @ 3.60GHz";
    i7.hw.physical_cores = 4;
    i7.hw.logical_threads = 8;
    i7.hw.l1d_bytes = 32 * 1024;
    i7.hw.l2_bytes = 256 * 1024;
    i7.hw.l3_bytes = 8 * 1024 * 1024;
    i7.hw.has_avx2 = true;
    i7.hw.has_fma = true;
    i7.calibrated = true;
    i7.peak_gflops_1t = 110.0;
    i7.mem_bandwidth_gbs = 18.0;
    i7.omp_fork_overhead_us = 42.0;
    i7.omp_barrier_overhead_us = 47.0;
    i7.smt_efficiency = 0.10;

    auto plan = [&](size_t M, size_t K, size_t N) {
        XK_WorkloadDesc wd(M, K, N);
        wd.mode = XK_ExecMode::Auto;
        wd.max_threads = 4;
        return XK_plan_gemm(wd, i7);
    };

    // B = 512*2048*4 = 4 MiB fits L3: MT would only pay tau_sync.
    const XK_ExecutionPlan p_small = plan(1, 512, 2048);
    XK_CHECK(p_small.threads == 1);
    XK_CHECK(p_small.explanation.reason.find("fits L3") != std::string::npos);

    // B = 9 MiB (768*3072*4) and 9 MiB (3072*768*4) exceed L3: MT wins.
    XK_CHECK(plan(1, 768, 3072).threads > 1);
    XK_CHECK(plan(1, 3072, 768).threads > 1);
#endif
}

void test_planner_small_m_wide_n_axis() {
#if defined(_OPENMP)
    if (omp_get_max_threads() < 2) return;  // planner caps threads to the OMP limit
    if (!XK_has_avx2_fma()) return;  // axis choice only matters on the AVX2 BLIS path
    const XK_HardwareProfile prof = XK_get_active_profile();
    struct Case { size_t M, K, N; int threads; };
    // Measured small-M / wide-N AI shapes: AxisN wins on 2/4/8 threads.
    const Case wide_n[] = {
        {64, 1024, 1024, 4}, {64, 1024, 1024, 8},
        {128, 768, 3072, 4}, {128, 3072, 768, 8},
        {128, 512, 512, 2}
    };
    for (const Case& c : wide_n) {
        XK_WorkloadDesc wd(c.M, c.K, c.N);
        wd.mode = XK_ExecMode::Manual;
        wd.manual_threads = c.threads;
        const XK_ExecutionPlan p = XK_plan_gemm(wd, prof);
        XK_CHECK(p.axis == XK_ParallelAxis::AxisN);
    }
    // Medium square: the AxisM barrier cost exceeds the duplicated A packing,
    // so the cost model must prefer AxisN (measured 0.1468 vs 0.2690 ms).
    {
        XK_WorkloadDesc wd(256, 256, 256);
        wd.mode = XK_ExecMode::Manual;
        wd.manual_threads = 4;
        const XK_ExecutionPlan p = XK_plan_gemm(wd, prof);
        XK_CHECK(p.axis == XK_ParallelAxis::AxisN);
        XK_CHECK(p.explanation.reason.find("AxisN") != std::string::npos);
    }
    {
        // Large square: compute dominates tau_sync, so AxisM (shared A packing)
        // is kept - measured as fast or faster in interleaved runs.
        XK_WorkloadDesc wd(1024, 1024, 1024);
        wd.mode = XK_ExecMode::Manual;
        wd.manual_threads = 4;
        XK_CHECK(XK_plan_gemm(wd, prof).axis == XK_ParallelAxis::AxisM);
    }
    {
        // Existing measured 4T 512^2 case stays AxisN.
        XK_WorkloadDesc wd(512, 512, 512);
        wd.mode = XK_ExecMode::Manual;
        wd.manual_threads = 4;
        XK_CHECK(XK_plan_gemm(wd, prof).axis == XK_ParallelAxis::AxisN);
    }
#endif
}

void test_differential_randomized_shapes() {
    std::mt19937 rng(20261124);
    std::uniform_real_distribution<float> dist(-2.0f, 2.0f);
    std::uniform_int_distribution<size_t> dim_dist(1, 140);

    XK_Workspace ws(2 * 1024 * 1024);  // tight 2 MiB budget tests graceful clamping too
    for (int trial = 0; trial < 25; ++trial) {
        const size_t M = dim_dist(rng);
        const size_t K = dim_dist(rng);
        const size_t N = dim_dist(rng);

        std::vector<float> A(M * K), B(K * N), C_auto(M * N), C_asm(M * N);
        for (float& x : A) x = dist(rng);
        for (float& x : B) x = dist(rng);

        std::vector<double> ref;
        compute_ref_f64(A, B, ref, M, K, N);

        XK_WorkloadDesc wd(M, K, N);
        wd.mode = XK_ExecMode::Auto;
        fill_nan(C_auto);
        XK_gemm_ex(A.data(), B.data(), C_auto.data(), wd, &ws);
        check_gemm_f32_close(ref, C_auto, K);

        wd.prefer_asm_kernel = true;
        fill_nan(C_asm);
        XK_gemm_ex(A.data(), B.data(), C_asm.data(), wd, &ws);
        check_gemm_f32_close(ref, C_asm, K);
    }
}

void test_graceful_memory_budget_clamping() {
    // Custom workspace with tight 128 KiB budget must NOT throw on 256^3 when using XK_gemm_ex
    const size_t N = 256;
    std::vector<float> A(N * N, 0.25f), B(N * N, 0.5f), C(N * N, 0.0f);
    std::vector<double> ref;
    compute_ref_f64(A, B, ref, N, N, N);

    XK_Workspace tight_ws(128 * 1024);
    XK_WorkloadDesc wd(N, N, N);
    wd.mode = XK_ExecMode::Manual;
    wd.manual_threads = 1;
    XK_ExecutionPlan p = XK_gemm_ex(A.data(), B.data(), C.data(), wd, &tight_ws);
    check_gemm_f32_close(ref, C, N);
    XK_CHECK(tight_ws.allocated_bytes() <= 128 * 1024);
    if (XK_has_avx2_fma()) {
        XK_CHECK(p.explanation.budget_clamped);
    }
}

void test_gemm_omp_respects_plan() {
    const size_t M = 384, K = 384, N = 384;
    std::vector<float> A(M * K), B(K * N), C(M * N);
    for (size_t i = 0; i < M * K; ++i) A[i] = static_cast<float>(static_cast<int>(i % 13) - 6) * 0.25f;
    for (size_t i = 0; i < K * N; ++i) B[i] = static_cast<float>(static_cast<int>(i % 11) - 5) * 0.25f;
    std::vector<double> ref;
    compute_ref_f64(A, B, ref, M, K, N);

    // K == 0 must still report one thread and zero the output.
    {
        std::vector<float> Cz(M * N, 7.0f);
        int used = 0;
        XK_gemm_omp(A.data(), B.data(), Cz.data(), M, 0, N, 4, &used);
        XK_CHECK(used == 1);
        for (float v : Cz) XK_CHECK(v == 0.0f);
    }

#if defined(_OPENMP)
    // Requesting far more threads than the planner allows must still execute
    // with p.threads (never the raw caller-supplied count).
    const int requested = 1024;
    int used = 0;
    fill_nan(C);
    XK_gemm_omp(A.data(), B.data(), C.data(), M, K, N, requested, &used);
    check_gemm_f32_close(ref, C, K);

    XK_WorkloadDesc probe(M, K, N, sizeof(float));
    probe.mode = XK_ExecMode::Manual;
    probe.manual_threads = requested;
    probe.prefer_asm_kernel = false;
    probe.memory_budget_bytes = 64 * 1024 * 1024;  // default thread-local workspace budget
    const XK_ExecutionPlan p = XK_plan_gemm(probe, XK_get_active_profile());
    XK_CHECK(p.threads >= 1);
    XK_CHECK(p.threads <= omp_get_max_threads());
    XK_CHECK(used >= 1);
    XK_CHECK(used <= p.threads);
#endif
}

void test_double_buffered_workspace_budget() {
    // The AxisM OpenMP driver double-buffers B_packed. Reserving exactly the
    // planner's worst-case footprint must keep the real allocation within
    // memory_budget_bytes.
    const size_t M = 512, K = 1024, N = 512;
    std::vector<float> A(M * K), B(K * N), C(M * N);
    for (size_t i = 0; i < M * K; ++i) A[i] = static_cast<float>(static_cast<int>(i % 13) - 6) * 0.125f;
    for (size_t i = 0; i < K * N; ++i) B[i] = static_cast<float>(static_cast<int>(i % 11) - 5) * 0.25f;
    std::vector<double> ref;
    compute_ref_f64(A, B, ref, M, K, N);

    XK_WorkloadDesc probe(M, K, N, sizeof(float));
    probe.mode = XK_ExecMode::Manual;
    probe.manual_threads = 8;
    probe.prefer_asm_kernel = false;
    probe.memory_budget_bytes = 8 * 1024 * 1024;
    const XK_ExecutionPlan p0 = XK_plan_gemm(probe, XK_get_active_profile());
    const size_t exact = p0.required_workspace_bytes;
    if (p0.kernel == XK_KernelKind::Avx2Blis6x16 ||
        p0.kernel == XK_KernelKind::Avx2Blis6x16Asm) {
        XK_CHECK(exact > 0);

        XK_Workspace ws(8 * 1024 * 1024);
        probe.memory_budget_bytes = exact;
        fill_nan(C);
        int used = 0;
        XK_gemm_ex(A.data(), B.data(), C.data(), probe, &ws, nullptr, &used);
        XK_CHECK(used >= 1 && used <= p0.threads);
        XK_CHECK(ws.allocated_bytes() <= exact);
        check_gemm_f32_close(ref, C, K);
    }

    // Ultra-tight budget: planner must shrink tiles/threads (or fall back to
    // the scalar kernel) without throwing or exceeding the budget.
    {
        const size_t m = 128, k = 128, n = 128;
        std::vector<float> At(m * k), Bt(k * n), Ct(m * n);
        for (size_t i = 0; i < m * k; ++i) At[i] = static_cast<float>(static_cast<int>(i % 7) - 3) * 0.5f;
        for (size_t i = 0; i < k * n; ++i) Bt[i] = static_cast<float>(static_cast<int>(i % 5) - 2) * 0.25f;
        std::vector<double> ref_t;
        compute_ref_f64(At, Bt, ref_t, m, k, n);

        XK_Workspace tiny(4 * 1024);
        XK_WorkloadDesc wd(m, k, n);
        wd.mode = XK_ExecMode::Manual;
        wd.manual_threads = 8;
        fill_nan(Ct);
        int used_t = 0;
        XK_gemm_ex(At.data(), Bt.data(), Ct.data(), wd, &tiny, nullptr, &used_t);
        XK_CHECK(used_t >= 1 && used_t <= 8);
        XK_CHECK(tiny.allocated_bytes() <= 4 * 1024);
        check_gemm_f32_close(ref_t, Ct, k);
    }
}

void test_workspace_reuse_after_failure() {
    // Rejecting a request that exceeds the budget must leave the workspace in a
    // consistent state; a subsequent valid prepare must still succeed.
    {
        XK_Workspace ws(64 * 1024);
        ws.prepare_f32(4 * 1024, 4 * 1024, 1);  // 16 KiB B + 16 KiB A
        XK_CHECK(ws.allocated_bytes() == 32 * 1024);
        XK_CHECK(ws.b_packed() != nullptr);
        XK_CHECK(ws.a_packed_for_thread(0) != nullptr);

        XK_EXPECT_THROW(ws.prepare_f32(20 * 1024, 4 * 1024, 1), std::length_error);
        XK_CHECK(ws.allocated_bytes() <= 64 * 1024);
        XK_CHECK(ws.b_packed() != nullptr);

        ws.prepare_f32(8 * 1024, 8 * 1024, 1);  // 32 KiB B + 32 KiB A = 64 KiB
        XK_CHECK(ws.allocated_bytes() == 64 * 1024);
        XK_CHECK(ws.b_packed() != nullptr);
        XK_CHECK(ws.a_packed_for_thread(0) != nullptr);
        ws.b_packed()[0] = 3.5f;
        ws.a_packed_for_thread(0)[0] = -1.25f;
        XK_CHECK(ws.b_packed()[0] == 3.5f);
        XK_CHECK(ws.a_packed_for_thread(0)[0] == -1.25f);
    }

    // A failed grow must have released the old scratchpad first: the workspace
    // is left empty (no leak, no dangling pointer) and can be reused afterwards.
#if !NVXK_TEST_ASAN
    {
        XK_Workspace unlimited(0);  // 0 = unlimited budget
        unlimited.prepare_f32(1024, 256, 2);
        XK_CHECK(unlimited.allocated_bytes() > 0);
        XK_CHECK(unlimited.b_packed() != nullptr);
        XK_CHECK(unlimited.a_packed_for_thread(1) != nullptr);

        const size_t impossible_floats =
            std::numeric_limits<size_t>::max() / sizeof(float) - 1;
        XK_EXPECT_THROW(unlimited.prepare_f32(impossible_floats, 0, 1), std::bad_alloc);
        XK_CHECK(unlimited.allocated_bytes() == 0);
        XK_CHECK(unlimited.b_packed() == nullptr);
        XK_CHECK(unlimited.a_packed_for_thread(0) == nullptr);

        unlimited.prepare_f32(64, 16, 2);
        XK_CHECK(unlimited.allocated_bytes() == (64 + 32) * sizeof(float));
        XK_CHECK(unlimited.b_packed() != nullptr);
        XK_CHECK(unlimited.a_packed_for_thread(0) != nullptr);
        XK_CHECK(unlimited.a_packed_for_thread(1) != nullptr);
        unlimited.b_packed()[0] = 9.0f;
        unlimited.a_packed_for_thread(1)[0] = 4.0f;
        XK_CHECK(unlimited.b_packed()[0] == 9.0f);
        XK_CHECK(unlimited.a_packed_for_thread(1)[0] == 4.0f);
    }
#endif
}

void test_c_abi() {
    const size_t M = 19, K = 23, N = 29;
    std::vector<float> A(M * K, 1.5f), B(K * N, -0.5f), C(M * N, 0.0f);
    int used = 0;
    XK_CHECK(nvxk_sgemm(A.data(), B.data(), C.data(), M, K, N, &used) == NVXK_OK);
    XK_CHECK(used >= 1);
    for (float v : C) {
        XK_CHECK(std::fabs(v - (-17.25f)) < 1e-4f);
    }

    // Error handling through C ABI (aliasing must return NVXK_ERR_INVALID_ARG)
    XK_CHECK(nvxk_sgemm(A.data(), B.data(), A.data(), 4, 4, 4, &used) == NVXK_ERR_INVALID_ARG);
    XK_CHECK(nvxk_last_error()[0] != '\0');

    // Double precision C ABI
    std::vector<double> Ad(M * K, 2.0), Bd(K * N, 0.25), Cd(M * N, 0.0);
    XK_CHECK(nvxk_dgemm(Ad.data(), Bd.data(), Cd.data(), M, K, N, &used) == NVXK_OK);
    for (double v : Cd) {
        XK_CHECK(std::fabs(v - 11.5) < 1e-12);
    }

    // Integer overflow through C ABI
    const int32_t big32 = std::numeric_limits<int32_t>::max();
    const int32_t ba[3] = {big32, big32, big32};
    const int32_t bb[3] = {big32, big32, big32};
    int64_t bc[1] = {0};
    XK_CHECK(nvxk_gemm_i32_i64(ba, bb, bc, 1, 3, 1) == NVXK_ERR_OVERFLOW);
}

void test_aliasing_rejection() {
    float buf[64] = {};
    float other[64] = {};
    XK_EXPECT_THROW(XK_gemm_naive(buf, other, buf, 4, 4, 4), std::invalid_argument);
    XK_EXPECT_THROW(XK_gemm_ikj(other, buf, buf, 4, 4, 4), std::invalid_argument);
    XK_EXPECT_THROW(XK_gemm_avx2(buf, other, buf, 4, 4, 4), std::invalid_argument);
    XK_EXPECT_THROW(XK_gemm_blocked(other, buf, buf, 4, 4, 4, 8), std::invalid_argument);
    XK_EXPECT_THROW(XK_gemm_omp(buf, other, buf, 8, 4, 4, 2), std::invalid_argument);
    XK_EXPECT_THROW(XK_gemm(buf, buf, buf, 4, 4, 4), std::invalid_argument);
    XK_EXPECT_THROW(XK_gemm_avx2(buf, other, buf + 4, 4, 4, 4), std::invalid_argument);

    int32_t ibuf[16] = {};
    XK_EXPECT_THROW(
        XK_gemm_i32_i64(ibuf, ibuf, reinterpret_cast<int64_t*>(ibuf), 2, 2, 2),
        std::invalid_argument);
}

void test_integer_gemm_and_overflow() {
    const int32_t ia[] = {100000, 100000};
    const int32_t ib[] = {100000, -100000, 100000, -100000};
    int64_t ic[2] = {};
    XK_gemm_i32_i64(ia, ib, ic, 1, 2, 2);
    XK_CHECK(ic[0] == INT64_C(20000000000));
    XK_CHECK(ic[1] == -INT64_C(20000000000));

    const int32_t big32 = std::numeric_limits<int32_t>::max();
    const int32_t big_a[3] = {big32, big32, big32};
    const int32_t big_b[3] = {big32, big32, big32};
    int64_t big_out[1] = {};
    XK_EXPECT_THROW(XK_gemm_i32_i64(big_a, big_b, big_out, 1, 3, 1),
                    std::overflow_error);

    const int16_t s16_a[] = {200, 200};
    const int16_t s16_b[] = {200, 200};
    int16_t s16_c[1] = {};
    XK_EXPECT_THROW(XK_gemm_naive(s16_a, s16_b, s16_c, 1, 2, 1), std::overflow_error);
    XK_EXPECT_THROW(XK_gemm_ikj(s16_a, s16_b, s16_c, 1, 2, 1), std::overflow_error);
}

void test_phase5_hardware_planner_workspace_profile() {
    const XK_HardwareInfo hw = XK_detect_hardware();
    XK_CHECK(hw.physical_cores >= 1);
    XK_CHECK(hw.logical_threads >= hw.physical_cores);
    XK_CHECK(hw.l1d_bytes >= 16 * 1024);
    XK_CHECK(hw.l2_bytes >= 64 * 1024);

    XK_HardwareProfile i7;
    i7.hw.vendor = "GenuineIntel";
    i7.hw.brand = "Intel(R) Core(TM) i7-7700 CPU @ 3.60GHz";
    i7.hw.physical_cores = 4;
    i7.hw.logical_threads = 8;
    i7.hw.l1d_bytes = 32 * 1024;
    i7.hw.l2_bytes = 256 * 1024;
    i7.hw.l3_bytes = 8 * 1024 * 1024;
    i7.hw.has_avx2 = true;
    i7.hw.has_fma = true;
    i7.calibrated = true;
    i7.peak_gflops_1t = 105.0;
    i7.mem_bandwidth_gbs = 28.0;
    i7.omp_fork_overhead_us = 60.0;
    i7.omp_barrier_overhead_us = 8.0;
    i7.smt_efficiency = 0.10;

    const XK_ExecutionPlan p128 = XK_plan_gemm(XK_WorkloadDesc(128, 128, 128), i7);
    XK_CHECK(p128.threads == 1);
    XK_CHECK(!p128.explanation.reason.empty());

    XK_WorkloadDesc thin(4, 1024, 1024);
    thin.mode = XK_ExecMode::Manual;
    thin.manual_threads = 4;
    const XK_ExecutionPlan p_thin = XK_plan_gemm(thin, i7);
    if (p_thin.threads > 1) {
        XK_CHECK(p_thin.axis == XK_ParallelAxis::AxisN);
    }

    XK_WorkloadDesc man(256, 256, 256);
    man.mode = XK_ExecMode::Manual;
    man.manual_threads = 1;
    man.manual_mc = 48;
    man.manual_kc = 128;
    man.manual_nc = 256;
    const XK_ExecutionPlan p_man = XK_plan_gemm(man, i7);
    XK_CHECK(p_man.threads == 1);
    XK_CHECK(p_man.mc == 48 && p_man.kc == 128 && p_man.nc == 256);

    XK_Workspace tight_ws(1024);
    XK_EXPECT_THROW(tight_ws.prepare_f32(1024, 1024, 2), std::length_error);
    tight_ws.release();
    XK_CHECK(tight_ws.allocated_bytes() == 0);

    const std::string tmp_path = "nvxk_test_profile.cfg";
    XK_CHECK(XK_save_hardware_profile(i7, tmp_path));
    XK_HardwareProfile loaded;
    XK_CHECK(XK_load_hardware_profile(tmp_path, loaded));
    XK_CHECK(loaded.hw.brand == i7.hw.brand);
    XK_CHECK(loaded.hw.physical_cores == 4);
    XK_CHECK(loaded.hw.l2_bytes == 256 * 1024);
    XK_CHECK(std::fabs(loaded.peak_gflops_1t - 105.0) < 1e-6);
    std::remove(tmp_path.c_str());

    const XK_HardwareProfile cal = XK_calibrate_hardware(100.0);
    XK_CHECK(cal.calibrated);
    XK_CHECK(cal.peak_gflops_1t > 0.0);
    XK_CHECK(cal.mem_bandwidth_gbs > 0.0);
}

void test_empty_and_null_checks() {
    float buf[16] = {};
    float other[16] = {};
    XK_gemm_avx2(static_cast<const float*>(nullptr), static_cast<const float*>(nullptr),
                 static_cast<float*>(nullptr), 0, 5, 7);
    XK_EXPECT_THROW(XK_gemm_avx2(static_cast<const float*>(nullptr), buf, other, 2, 2, 2),
                    std::invalid_argument);
    XK_EXPECT_THROW(XK_gemm_blocked(buf, buf, other, 2, 2, 2, 0), std::invalid_argument);
    const size_t huge = std::numeric_limits<size_t>::max() / 2 + 1;
    XK_EXPECT_THROW(XK_gemm_avx2(buf, buf, other, huge, 2, 2), std::length_error);
}


template <typename T>
void compute_blas_ref_f64(XK_Layout layout, XK_Transpose ta, XK_Transpose tb,
                          size_t M, size_t N, size_t K,
                          double alpha, const T* A, size_t lda,
                          const T* B, size_t ldb,
                          double beta, const std::vector<double>& C_init, size_t ldc,
                          std::vector<double>& C_ref) {
    C_ref = C_init;
    auto get_a = [&](size_t i, size_t k) -> double {
        if (layout == XK_Layout::RowMajor) {
            return (ta == XK_Transpose::NoTrans)
                       ? static_cast<double>(A[i * lda + k])
                       : static_cast<double>(A[k * lda + i]);
        } else {
            return (ta == XK_Transpose::NoTrans)
                       ? static_cast<double>(A[k * lda + i])
                       : static_cast<double>(A[i * lda + k]);
        }
    };
    auto get_b = [&](size_t k, size_t j) -> double {
        if (layout == XK_Layout::RowMajor) {
            return (tb == XK_Transpose::NoTrans)
                       ? static_cast<double>(B[k * ldb + j])
                       : static_cast<double>(B[j * ldb + k]);
        } else {
            return (tb == XK_Transpose::NoTrans)
                       ? static_cast<double>(B[j * ldb + k])
                       : static_cast<double>(B[k * ldb + j]);
        }
    };
    for (size_t i = 0; i < M; ++i) {
        for (size_t j = 0; j < N; ++j) {
            const size_t idx = (layout == XK_Layout::RowMajor) ? (i * ldc + j) : (j * ldc + i);
            double sum = 0.0;
            for (size_t k = 0; k < K; ++k) {
                sum += get_a(i, k) * get_b(k, j);
            }
            if (beta == 0.0) {
                C_ref[idx] = alpha * sum;
            } else {
                C_ref[idx] = alpha * sum + beta * C_init[idx];
            }
        }
    }
}

void test_generalized_blas_gemm() {
    std::mt19937 rng(20260301u);
    std::uniform_real_distribution<double> dist(-1.5, 1.5);

    struct Shape { size_t M, N, K; };
    const Shape shapes[] = {
        {1, 1, 1}, {3, 5, 7}, {17, 23, 19}, {65, 49, 73}
    };
    const XK_Layout layouts[] = {XK_Layout::RowMajor, XK_Layout::ColMajor};
    const XK_Transpose trans_opts[] = {XK_Transpose::NoTrans, XK_Transpose::Trans};

    for (const auto& s : shapes) {
        for (auto layout : layouts) {
            for (auto ta : trans_opts) {
                for (auto tb : trans_opts) {
                    const size_t a_rows = (layout == XK_Layout::RowMajor)
                                              ? (ta == XK_Transpose::NoTrans ? s.M : s.K)
                                              : (ta == XK_Transpose::NoTrans ? s.K : s.M);
                    const size_t a_cols = (layout == XK_Layout::RowMajor)
                                              ? (ta == XK_Transpose::NoTrans ? s.K : s.M)
                                              : (ta == XK_Transpose::NoTrans ? s.M : s.K);
                    const size_t b_rows = (layout == XK_Layout::RowMajor)
                                              ? (tb == XK_Transpose::NoTrans ? s.K : s.N)
                                              : (tb == XK_Transpose::NoTrans ? s.N : s.K);
                    const size_t b_cols = (layout == XK_Layout::RowMajor)
                                              ? (tb == XK_Transpose::NoTrans ? s.N : s.K)
                                              : (tb == XK_Transpose::NoTrans ? s.K : s.N);
                    const size_t c_rows = (layout == XK_Layout::RowMajor) ? s.M : s.N;
                    const size_t c_cols = (layout == XK_Layout::RowMajor) ? s.N : s.M;

                    const size_t lda = a_cols + 3;
                    const size_t ldb = b_cols + 5;
                    const size_t ldc = c_cols + 4;

                    std::vector<float> Af(a_rows * lda, 0.0f), Bf(b_rows * ldb, 0.0f);
                    std::vector<double> Ad(a_rows * lda, 0.0), Bd(b_rows * ldb, 0.0);
                    for (size_t r = 0; r < a_rows; ++r) {
                        for (size_t c = 0; c < a_cols; ++c) {
                            const double v = dist(rng);
                            Af[r * lda + c] = static_cast<float>(v);
                            Ad[r * lda + c] = v;
                        }
                    }
                    for (size_t r = 0; r < b_rows; ++r) {
                        for (size_t c = 0; c < b_cols; ++c) {
                            const double v = dist(rng);
                            Bf[r * ldb + c] = static_cast<float>(v);
                            Bd[r * ldb + c] = v;
                        }
                    }

                    // Case 1: alpha=2.25, beta=-0.75 (general accumulation)
                    std::vector<float> Cf(c_rows * ldc, 777.0f);
                    std::vector<double> Cd(c_rows * ldc, 777.0);
                    std::vector<double> C_init_f(c_rows * ldc, 777.0), C_init_d(c_rows * ldc, 777.0);
                    for (size_t r = 0; r < c_rows; ++r) {
                        for (size_t c = 0; c < c_cols; ++c) {
                            const double v = dist(rng);
                            Cf[r * ldc + c] = static_cast<float>(v);
                            C_init_f[r * ldc + c] = static_cast<double>(Cf[r * ldc + c]);
                            Cd[r * ldc + c] = v;
                            C_init_d[r * ldc + c] = v;
                        }
                    }
                    std::vector<double> ref_f, ref_d;
                    compute_blas_ref_f64(layout, ta, tb, s.M, s.N, s.K,
                                         2.25, Af.data(), lda, Bf.data(), ldb,
                                         -0.75, C_init_f, ldc, ref_f);
                    compute_blas_ref_f64(layout, ta, tb, s.M, s.N, s.K,
                                         2.25, Ad.data(), lda, Bd.data(), ldb,
                                         -0.75, C_init_d, ldc, ref_d);

                    XK_gemm_blas(layout, ta, tb, s.M, s.N, s.K,
                                 2.25f, Af.data(), lda, Bf.data(), ldb,
                                 -0.75f, Cf.data(), ldc);
                    XK_gemm_blas(layout, ta, tb, s.M, s.N, s.K,
                                 2.25, Ad.data(), lda, Bd.data(), ldb,
                                 -0.75, Cd.data(), ldc);

                    // Check values & padding canary untouched
                    for (size_t r = 0; r < c_rows; ++r) {
                        for (size_t c = 0; c < c_cols; ++c) {
                            const size_t idx = r * ldc + c;
                            const double tol_f = 1e-3 + (1e-4 + 1e-6 * static_cast<double>(s.K)) * std::max(1.0, std::fabs(ref_f[idx]));
                            XK_CHECK(std::isfinite(Cf[idx]));
                            XK_CHECK(std::fabs(static_cast<double>(Cf[idx]) - ref_f[idx]) <= tol_f);
                            const double tol_d = 1e-10 + 1e-12 * static_cast<double>(s.K) * std::max(1.0, std::fabs(ref_d[idx]));
                            XK_CHECK(std::isfinite(Cd[idx]));
                            XK_CHECK(std::fabs(Cd[idx] - ref_d[idx]) <= tol_d);
                        }
                        for (size_t c = c_cols; c < ldc; ++c) {
                            XK_CHECK(Cf[r * ldc + c] == 777.0f);
                            XK_CHECK(Cd[r * ldc + c] == 777.0);
                        }
                    }

                    // Case 2: NaN-safe beta == 0.0 (C pre-filled with NaN)
                    fill_nan(Cf);
                    compute_blas_ref_f64(layout, ta, tb, s.M, s.N, s.K,
                                         1.5, Af.data(), lda, Bf.data(), ldb,
                                         0.0, C_init_f, ldc, ref_f);
                    XK_gemm_blas(layout, ta, tb, s.M, s.N, s.K,
                                 1.5f, Af.data(), lda, Bf.data(), ldb,
                                 0.0f, Cf.data(), ldc);
                    for (size_t r = 0; r < c_rows; ++r) {
                        for (size_t c = 0; c < c_cols; ++c) {
                            const size_t idx = r * ldc + c;
                            XK_CHECK(std::isfinite(Cf[idx]));
                            const double tol_f = 1e-3 + (1e-4 + 1e-6 * static_cast<double>(s.K)) * std::max(1.0, std::fabs(ref_f[idx]));
                            XK_CHECK(std::fabs(static_cast<double>(Cf[idx]) - ref_f[idx]) <= tol_f);
                        }
                    }
                }
            }
        }
    }

    // Case 3: alpha == 0 with beta == 0 (NaN-safe zero) and alpha == 0 with beta == 3.0
    std::vector<float> C_nan(12, std::numeric_limits<float>::quiet_NaN());
    XK_gemm_blas(XK_Layout::RowMajor, XK_Transpose::NoTrans, XK_Transpose::NoTrans,
                 3, 4, 5, 0.0f, nullptr, 5, nullptr, 4, 0.0f, C_nan.data(), 4);
    for (float v : C_nan) XK_CHECK(v == 0.0f);

    std::vector<float> C_scale(12, 2.5f);
    XK_gemm_blas(XK_Layout::RowMajor, XK_Transpose::NoTrans, XK_Transpose::NoTrans,
                 3, 4, 5, 0.0f, nullptr, 5, nullptr, 4, 3.0f, C_scale.data(), 4);
    for (float v : C_scale) XK_CHECK(std::fabs(v - 7.5f) < 1e-6f);

    // Case 4: Invalid leading dimensions throw std::invalid_argument
    std::vector<float> dummy(16, 1.0f);
    XK_EXPECT_THROW(
        XK_gemm_blas(XK_Layout::RowMajor, XK_Transpose::NoTrans, XK_Transpose::NoTrans,
                     4, 4, 4, 1.0f, dummy.data(), 3, dummy.data(), 4, 0.0f, dummy.data(), 4),
        std::invalid_argument);
}

void test_c_abi_v3() {
    XK_CHECK(nvxk_version_major() == NVXK_VERSION_MAJOR);
    XK_CHECK(nvxk_version_minor() == NVXK_VERSION_MINOR);
    XK_CHECK(nvxk_version_patch() == NVXK_VERSION_PATCH);
    XK_CHECK(std::string(nvxk_version_string()) == "5.0.0");

    nvxk_hw_info_t hw;
    XK_CHECK(nvxk_get_hw_info(&hw) == NVXK_OK);
    XK_CHECK(hw.physical_cores >= 1);
    XK_CHECK(hw.logical_threads >= hw.physical_cores);
    XK_CHECK(nvxk_get_hw_info(nullptr) == NVXK_ERR_INVALID_ARG);

    // Generalized C ABI sgemm_ex & dgemm_ex with TransB and alpha/beta
    const size_t M = 11, N = 13, K = 9;
    std::vector<float> Af(M * K, 1.0f), Bf(N * K, 2.0f), Cf(M * N, 5.0f);
    int t_used = 0;
    XK_CHECK(nvxk_sgemm_ex(NVXK_ROW_MAJOR, NVXK_NO_TRANS, NVXK_TRANS,
                           M, N, K, 0.5f, Af.data(), K, Bf.data(), K,
                           2.0f, Cf.data(), N, 0, &t_used) == NVXK_OK);
    XK_CHECK(t_used >= 1);
    // Expected: 0.5 * (9 * 1 * 2) + 2.0 * 5.0 = 9.0 + 10.0 = 19.0
    for (float v : Cf) XK_CHECK(std::fabs(v - 19.0f) < 1e-4f);

    std::vector<double> Ad(M * K, 1.0), Bd(N * K, 2.0), Cd(M * N, 5.0);
    XK_CHECK(nvxk_dgemm_ex(NVXK_ROW_MAJOR, NVXK_NO_TRANS, NVXK_TRANS,
                           M, N, K, 0.5, Ad.data(), K, Bd.data(), K,
                           2.0, Cd.data(), N, 1, &t_used) == NVXK_OK);
    for (double v : Cd) XK_CHECK(std::fabs(v - 19.0) < 1e-11);

    // Invalid enum returns NVXK_ERR_INVALID_ARG
    XK_CHECK(nvxk_sgemm_ex(99, NVXK_NO_TRANS, NVXK_NO_TRANS,
                           M, N, K, 1.0f, Af.data(), K, Bf.data(), N,
                           0.0f, Cf.data(), N, 0, nullptr) == NVXK_ERR_INVALID_ARG);
    XK_CHECK(std::string(nvxk_last_error()).size() > 0);
}

void test_randomized_stress() {
    std::mt19937 rng(987654u);
    std::uniform_real_distribution<float> dist(-1.0f, 1.0f);
    for (int iter = 0; iter < 15; ++iter) {
        const size_t M = 1 + (rng() % 47);
        const size_t K = 1 + (rng() % 53);
        const size_t N = 1 + (rng() % 49);
        std::vector<float> A(M * K), B(K * N), C(M * N);
        for (float& x : A) x = dist(rng);
        for (float& x : B) x = dist(rng);
        std::vector<double> ref;
        compute_ref_f64(A, B, ref, M, K, N);
        fill_nan(C);
        XK_gemm(A.data(), B.data(), C.data(), M, K, N);
        check_gemm_f32_close(ref, C, K, 1.5);
    }
}

// ============================================================================
// Fused epilogue tests & benchmark (v5)
// ============================================================================
double ref_activate_f64(double v, XK_EpilogueOp op) {
    switch (op) {
        case XK_EpilogueOp::Relu:
            return v > 0.0 ? v : 0.0;
        case XK_EpilogueOp::Gelu:
            // Same tanh approximation as the Highway backend.
            return 0.5 * v *
                   (1.0 + std::tanh(0.7978845608028654 *
                                    (v + 0.044715 * v * v * v)));
        case XK_EpilogueOp::Silu:
            return v / (1.0 + std::exp(-v));
        default:
            return v;
    }
}

template <typename T>
void apply_epilogue_ref(std::vector<T>& C, size_t M, size_t N,
                        const XK_EpilogueDesc<T>& epi) {
    for (size_t i = 0; i < M; ++i) {
        for (size_t j = 0; j < N; ++j) {
            double v = static_cast<double>(C[i * N + j]) *
                       static_cast<double>(epi.scale);
            if (epi.bias_mode == XK_BiasMode::Col) {
                v += static_cast<double>(epi.bias[j]);
            } else if (epi.bias_mode == XK_BiasMode::Row) {
                v += static_cast<double>(epi.bias[i]);
            }
            C[i * N + j] = static_cast<T>(ref_activate_f64(v, epi.op));
        }
    }
}

// Differential test: Fused AVX2 GEMM+epilogue vs the same GEMM followed by a
// scalar reference epilogue pass. Shapes include tails and K > KC so the
// epilogue must run exactly once, on the last K-block only.
template <typename T>
void test_fused_epilogue(const char* label, double tol_plain, double tol_smooth) {
    struct Shape { size_t M, N, K, kc; };
    const Shape shapes[] = {
        {37, 53, 600, 64},   // M%6, N%16 tails + 10 K-blocks
        {7, 13, 19, 0},      // single K-block, tiny tails
        {129, 33, 260, 32}   // large M tail + 9 K-blocks
    };
    const XK_EpilogueOp ops[] = {XK_EpilogueOp::None, XK_EpilogueOp::Relu,
                                 XK_EpilogueOp::Gelu, XK_EpilogueOp::Silu,
                                 XK_EpilogueOp::Scale};
    const char* op_names[] = {"NONE", "RELU", "GELU", "SILU", "SCALE"};
    const XK_BiasMode modes[] = {XK_BiasMode::None, XK_BiasMode::Col,
                                 XK_BiasMode::Row};
    const char* mode_names[] = {"nullptr", "COL", "ROW"};
    const T scales[] = {T(1), T(1.7)};
    const T betas[] = {T(0), T(0.5)};
    const int thread_opts[] = {1, 4};

    std::mt19937 rng(20261223u);
    std::uniform_real_distribution<double> dist(-0.5, 0.5);
    double worst_abs = 0.0;
    double worst_rel = 0.0;

    for (const Shape& s : shapes) {
        const size_t M = s.M, N = s.N, K = s.K;
        std::vector<T> A(M * K), B(K * N), C_init(M * N);
        for (T& x : A) x = static_cast<T>(dist(rng));
        for (T& x : B) x = static_cast<T>(dist(rng));
        for (T& x : C_init) x = static_cast<T>(dist(rng));
        std::vector<T> bias_col(N), bias_row(M);
        for (T& x : bias_col) x = static_cast<T>(dist(rng));
        for (T& x : bias_row) x = static_cast<T>(dist(rng));

        for (int threads : thread_opts) {
            const int axis_variants = (threads > 1) ? 2 : 1;
            for (int axis_mode = 0; axis_mode < axis_variants; ++axis_mode) {
                for (int oi = 0; oi < 5; ++oi) {
                    for (int mi = 0; mi < 3; ++mi) {
                        for (int si = 0; si < 2; ++si) {
                            for (int bi = 0; bi < 2; ++bi) {
                                const T* bias = (mi == 0)
                                                    ? nullptr
                                                    : ((mi == 1) ? bias_col.data()
                                                                 : bias_row.data());
                                const XK_EpilogueDesc<T> epi(ops[oi], bias, modes[mi],
                                                             scales[si]);
                                XK_WorkloadDesc wd(M, K, N, sizeof(T));
                                wd.mode = XK_ExecMode::Manual;
                                wd.manual_threads = threads;
                                if (s.kc != 0) wd.manual_kc = s.kc;
                                if (axis_mode == 1) wd.manual_axis = XK_ParallelAxis::AxisN;

                                std::vector<T> C_unf = C_init;
                                XK_gemm_blas(XK_Layout::RowMajor, XK_Transpose::NoTrans,
                                             XK_Transpose::NoTrans, M, N, K,
                                             T(1), A.data(), K, B.data(), N,
                                             betas[bi], C_unf.data(), N, &wd);
                                apply_epilogue_ref(C_unf, M, N, epi);

                                std::vector<T> C_fus = C_init;
                                int used = 0;
                                XK_gemm_fused(XK_Layout::RowMajor, XK_Transpose::NoTrans,
                                              XK_Transpose::NoTrans, M, N, K,
                                              T(1), A.data(), K, B.data(), N,
                                              betas[bi], C_fus.data(), N, epi, &wd,
                                              nullptr, nullptr, &used);
                                XK_CHECK(used >= 1);

                                double max_abs = 0.0;
                                double max_rel = 0.0;
                                for (size_t i = 0; i < M * N; ++i) {
                                    const double diff = std::fabs(
                                        static_cast<double>(C_fus[i]) -
                                        static_cast<double>(C_unf[i]));
                                    const double denom = std::max(
                                        1.0, std::fabs(static_cast<double>(C_unf[i])));
                                    max_abs = std::max(max_abs, diff);
                                    max_rel = std::max(max_rel, diff / denom);
                                }
                                const double tol =
                                    (ops[oi] == XK_EpilogueOp::Gelu ||
                                     ops[oi] == XK_EpilogueOp::Silu)
                                        ? tol_smooth
                                        : tol_plain;
                                worst_abs = std::max(worst_abs, max_abs);
                                worst_rel = std::max(worst_rel, max_rel);
                                if (!(max_abs <= tol && max_rel <= tol)) {
                                    std::cerr << "[FAIL] fused epilogue " << label
                                              << " M=" << M << " N=" << N
                                              << " K=" << K
                                              << " threads=" << threads
                                              << " axisN=" << axis_mode
                                              << " op=" << op_names[oi]
                                              << " bias=" << mode_names[mi]
                                              << " scale=" << scales[si]
                                              << " beta=" << betas[bi]
                                              << " max_abs=" << max_abs
                                              << " max_rel=" << max_rel
                                              << " tol=" << tol << "\n";
                                    std::exit(EXIT_FAILURE);
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    std::cout << "[OK] fused epilogue differential " << label
              << " (worst max_abs=" << worst_abs
              << ", worst max_rel=" << worst_rel << ")\n";
}

// A per-K-block epilogue bug would scale C 2^10 times instead of once.
template <typename T>
void test_fused_epilogue_single_application(const char* label) {
    const size_t M = 37, N = 53, K = 600;
    std::vector<T> A(M * K, T(1)), B(K * N, T(1)), C(M * N, T(0));
    const XK_EpilogueDesc<T> epi(XK_EpilogueOp::Scale, nullptr,
                                XK_BiasMode::None, T(2));
    XK_WorkloadDesc wd(M, K, N, sizeof(T));
    wd.mode = XK_ExecMode::Manual;
    wd.manual_threads = 1;
    wd.manual_kc = 64;  // 10 K-blocks
    XK_gemm_fused(XK_Layout::RowMajor, XK_Transpose::NoTrans,
                  XK_Transpose::NoTrans, M, N, K, T(1), A.data(), K, B.data(), N,
                  T(0), C.data(), N, epi, &wd);
    for (size_t i = 0; i < M * N; ++i) {
        XK_CHECK(std::fabs(static_cast<double>(C[i]) - 2.0 * static_cast<double>(K)) <= 1e-3);
    }
    std::cout << "[OK] fused epilogue applied exactly once on last K-block "
              << label << "\n";
}

// Differential test for XK_gemm_fused with a pre-packed B: the packed path
// must match both the unpacked fused GEMM and a double-precision reference,
// across epilogue ops, bias modes, beta=0/1, multi-K-block shapes and 1T/4T.
void test_fused_packed_b() {
    struct Shape { size_t M, N, K, kc; };
    const Shape shapes[] = {
        {37, 53, 600, 64},   // M/N tails + 10 K-blocks
        {129, 33, 260, 32},  // large M tail + 9 K-blocks
        {64, 128, 512, 256}  // exact K-block multiples
    };
    const XK_EpilogueOp ops[] = {XK_EpilogueOp::None, XK_EpilogueOp::Relu,
                                 XK_EpilogueOp::Gelu, XK_EpilogueOp::Silu,
                                 XK_EpilogueOp::Scale};
    const char* op_names[] = {"NONE", "RELU", "GELU", "SILU", "SCALE"};
    const XK_BiasMode modes[] = {XK_BiasMode::None, XK_BiasMode::Col,
                                 XK_BiasMode::Row};
    const char* mode_names[] = {"nullptr", "COL", "ROW"};
    const float scales[] = {1.0f, 1.7f};
    const float betas[] = {0.0f, 1.0f};
    const int thread_opts[] = {1, 4};

    std::mt19937 rng(20261224u);
    std::uniform_real_distribution<double> dist(-0.5, 0.5);
    double worst_packed_vs_unpacked = 0.0;
    double worst_packed_vs_ref = 0.0;

    for (const Shape& s : shapes) {
        const size_t M = s.M, N = s.N, K = s.K;
        std::vector<float> A(M * K), B(K * N), C_init(M * N);
        for (float& x : A) x = static_cast<float>(dist(rng));
        for (float& x : B) x = static_cast<float>(dist(rng));
        for (float& x : C_init) x = static_cast<float>(dist(rng));
        std::vector<float> bias_col(N), bias_row(M);
        for (float& x : bias_col) x = static_cast<float>(dist(rng));
        for (float& x : bias_row) x = static_cast<float>(dist(rng));

        const XK_PackedMatrixB packed =
            XK_pack_matrix_b_f32(XK_Transpose::NoTrans, K, N, B.data(), N, s.kc);
        // The AVX2 6x16 microkernel uses aligned B loads.
        XK_CHECK(reinterpret_cast<uintptr_t>(packed.data()) % 32 == 0);
        XK_CHECK(packed.rows() == K && packed.cols() == N);
        XK_CHECK(packed.k_block() == s.kc);
        XK_CHECK(!packed.empty());

        for (int oi = 0; oi < 5; ++oi) {
            for (int mi = 0; mi < 3; ++mi) {
                for (int si = 0; si < 2; ++si) {
                    for (int bi = 0; bi < 2; ++bi) {
                        const float* bias = (mi == 0)
                                                ? nullptr
                                                : ((mi == 1) ? bias_col.data()
                                                             : bias_row.data());
                        const XK_EpilogueDesc<float> epi(ops[oi], bias, modes[mi],
                                                         scales[si]);
                        // Independent double-precision reference, computed once.
                        std::vector<double> ref(M * N);
                        for (size_t i = 0; i < M; ++i) {
                            for (size_t j = 0; j < N; ++j) {
                                double acc = 0.0;
                                for (size_t k = 0; k < K; ++k) {
                                    acc += static_cast<double>(A[i * K + k]) *
                                           static_cast<double>(B[k * N + j]);
                                }
                                if (betas[bi] != 0.0f) {
                                    acc += static_cast<double>(betas[bi]) *
                                           static_cast<double>(C_init[i * N + j]);
                                }
                                acc *= static_cast<double>(scales[si]);
                                if (mi == 1) acc += static_cast<double>(bias_col[j]);
                                else if (mi == 2) acc += static_cast<double>(bias_row[i]);
                                ref[i * N + j] = ref_activate_f64(acc, ops[oi]);
                            }
                        }

                        for (int threads : thread_opts) {
                            XK_WorkloadDesc wd(M, K, N, sizeof(float));
                            wd.mode = XK_ExecMode::Manual;
                            wd.manual_threads = threads;
                            wd.manual_kc = s.kc;

                            std::vector<float> C_unf = C_init;
                            XK_gemm_fused(XK_Layout::RowMajor, XK_Transpose::NoTrans,
                                          XK_Transpose::NoTrans, M, N, K, 1.0f,
                                          A.data(), K, B.data(), N, betas[bi],
                                          C_unf.data(), N, epi, &wd);

                            std::vector<float> C_pak = C_init;
                            int used = 0;
                            XK_gemm_fused(XK_Layout::RowMajor, XK_Transpose::NoTrans,
                                          M, N, K, 1.0f, A.data(), K, betas[bi],
                                          C_pak.data(), N, epi, packed, &wd, nullptr,
                                          nullptr, &used);
                            XK_CHECK(used >= 1);

                            for (size_t idx = 0; idx < M * N; ++idx) {
                                const double d_ref = std::fabs(
                                    static_cast<double>(C_pak[idx]) - ref[idx]);
                                const double d_unf = std::fabs(
                                    static_cast<double>(C_pak[idx]) -
                                    static_cast<double>(C_unf[idx]));
                                worst_packed_vs_ref = std::max(worst_packed_vs_ref, d_ref);
                                worst_packed_vs_unpacked =
                                    std::max(worst_packed_vs_unpacked, d_unf);
                                if (d_ref > 2e-3 || d_unf > 1e-5) {
                                    std::cerr << "[FAIL] fused packed-B M=" << M
                                              << " N=" << N << " K=" << K
                                              << " threads=" << threads
                                              << " op=" << op_names[oi]
                                              << " bias=" << mode_names[mi]
                                              << " scale=" << scales[si]
                                              << " beta=" << betas[bi]
                                              << " vs_ref=" << d_ref
                                              << " vs_unpacked=" << d_unf << "\n";
                                    std::exit(EXIT_FAILURE);
                                }
                            }
                        }
                    }
                }
            }
        }

        // Packing a column-major (N x K) B must produce identical packed data.
        std::vector<float> Bt(N * K);
        for (size_t k = 0; k < K; ++k) {
            for (size_t j = 0; j < N; ++j) Bt[j * K + k] = B[k * N + j];
        }
        const XK_PackedMatrixB packed_t =
            XK_pack_matrix_b_f32(XK_Transpose::Trans, K, N, Bt.data(), K, s.kc);
        XK_CHECK(packed_t.rows() == K && packed_t.cols() == N);
        XK_CHECK(packed_t.k_block() == s.kc);
        XK_CHECK(packed_t.packed_floats() == packed.packed_floats());
        XK_CHECK(std::equal(packed.data(), packed.data() + packed.packed_floats(),
                            packed_t.data()));
    }

    // TransA + general alpha/beta on the packed operand (A stored as K x M).
    {
        const size_t M = 23, N = 71, K = 130, kc = 32;
        std::vector<float> A(M * K), B(K * N), At(K * M), C_init(M * N);
        for (size_t i = 0; i < A.size(); ++i) A[i] = static_cast<float>(static_cast<int>(i % 9) - 4) * 0.25f;
        for (size_t i = 0; i < B.size(); ++i) B[i] = static_cast<float>(static_cast<int>(i % 7) - 3) * 0.5f;
        for (size_t i = 0; i < C_init.size(); ++i) C_init[i] = static_cast<float>(static_cast<int>(i % 5) - 2) * 0.125f;
        for (size_t i = 0; i < M; ++i) {
            for (size_t k = 0; k < K; ++k) At[k * M + i] = A[i * K + k];
        }
        const float alpha = 0.75f, beta = 0.5f;
        std::vector<float> bias(N);
        for (size_t j = 0; j < N; ++j) bias[j] = static_cast<float>(static_cast<int>(j % 3) - 1) * 0.25f;
        const XK_EpilogueDesc<float> epi(XK_EpilogueOp::Silu, bias.data(),
                                         XK_BiasMode::Col, 1.3f);
        const XK_PackedMatrixB packed =
            XK_pack_matrix_b_f32(XK_Transpose::NoTrans, K, N, B.data(), N, kc);
        std::vector<float> C = C_init;
        XK_gemm_fused(XK_Layout::RowMajor, XK_Transpose::Trans, M, N, K,
                      alpha, At.data(), M, beta, C.data(), N, epi, packed);
        for (size_t i = 0; i < M; ++i) {
            for (size_t j = 0; j < N; ++j) {
                double acc = 0.0;
                for (size_t k = 0; k < K; ++k) {
                    acc += static_cast<double>(A[i * K + k]) * B[k * N + j];
                }
                acc = alpha * acc + beta * C_init[i * N + j];
                acc = acc * 1.3 + bias[j];
                const double expect = ref_activate_f64(acc, XK_EpilogueOp::Silu);
                const double tol = 2e-3 + (1e-4 + 1e-6 * K) * std::max(1.0, std::fabs(expect));
                XK_CHECK(std::isfinite(C[i * N + j]));
                XK_CHECK(std::fabs(static_cast<double>(C[i * N + j]) - expect) <= tol);
            }
        }
    }

    std::cout << "[OK] fused packed-B differential f32 (worst vs unpacked="
              << worst_packed_vs_unpacked << ", worst vs scalar ref="
              << worst_packed_vs_ref << ")\n";
}

void test_fused_packed_b_validation() {
    const size_t M = 16, K = 64, N = 32;
    std::vector<float> A(M * K, 0.1f), B(K * N, 0.2f), C(M * N, 0.0f);
    const XK_EpilogueDesc<float> epi;
    XK_WorkloadDesc wd(M, K, N, sizeof(float));
    wd.mode = XK_ExecMode::Manual;
    wd.manual_threads = 1;

    XK_EXPECT_THROW(XK_pack_matrix_b_f32(XK_Transpose::NoTrans, K, N, nullptr, N, 32),
                    std::invalid_argument);
    XK_EXPECT_THROW(XK_pack_matrix_b_f32(XK_Transpose::NoTrans, K, N, B.data(), N, 0),
                    std::invalid_argument);
    XK_EXPECT_THROW(XK_pack_matrix_b_f32(XK_Transpose::NoTrans, K, N, B.data(), N / 2, 32),
                    std::invalid_argument);

    const XK_PackedMatrixB packed =
        XK_pack_matrix_b_f32(XK_Transpose::NoTrans, K, N, B.data(), N, 32);
    XK_CHECK(!packed.empty() && packed.rows() == K && packed.cols() == N);

    // Matching dimensions must succeed.
    XK_gemm_fused(XK_Layout::RowMajor, XK_Transpose::NoTrans, M, N, K,
                  1.0f, A.data(), K, 0.0f, C.data(), N, epi, packed, &wd);

    // K mismatch.
    std::vector<float> A_big(M * (K + 16)), C_big(M * N);
    XK_EXPECT_THROW(XK_gemm_fused(XK_Layout::RowMajor, XK_Transpose::NoTrans,
                                 M, N, K + 16, 1.0f, A_big.data(), K + 16,
                                 0.0f, C_big.data(), N, epi, packed, &wd),
                    std::invalid_argument);

    // N mismatch.
    std::vector<float> C_wide(M * (N + 16));
    XK_EXPECT_THROW(XK_gemm_fused(XK_Layout::RowMajor, XK_Transpose::NoTrans,
                                 M, N + 16, K, 1.0f, A.data(), K,
                                 0.0f, C_wide.data(), N + 16, epi, packed, &wd),
                    std::invalid_argument);

    // Empty packed operand.
    XK_EXPECT_THROW(XK_gemm_fused(XK_Layout::RowMajor, XK_Transpose::NoTrans,
                                 M, N, K, 1.0f, A.data(), K, 0.0f, C.data(), N,
                                 epi, XK_PackedMatrixB(), &wd),
                    std::invalid_argument);

    // ColMajor is not supported for a pre-packed B.
    XK_EXPECT_THROW(XK_gemm_fused(XK_Layout::ColMajor, XK_Transpose::NoTrans,
                                 M, N, K, 1.0f, A.data(), K, 0.0f, C.data(), N,
                                 epi, packed, &wd),
                    std::invalid_argument);

    // Null bias with a non-NONE bias mode.
    const XK_EpilogueDesc<float> bad_epi(XK_EpilogueOp::Relu, nullptr,
                                         XK_BiasMode::Col, 1.0f);
    XK_EXPECT_THROW(XK_gemm_fused(XK_Layout::RowMajor, XK_Transpose::NoTrans,
                                 M, N, K, 1.0f, A.data(), K, 0.0f, C.data(), N,
                                 bad_epi, packed, &wd),
                    std::invalid_argument);

    std::cout << "[OK] fused packed-B validation (dim mismatch, empty, ColMajor, bias)\n";
}

void test_fused_c_abi() {
    const size_t M = 19, K = 23, N = 29;
    std::vector<float> A(M * K), B(K * N), C(M * N, 0.0f), bias(N);
    for (size_t i = 0; i < A.size(); ++i) A[i] = static_cast<float>((i % 13) - 6) * 0.125f;
    for (size_t i = 0; i < B.size(); ++i) B[i] = static_cast<float>((i % 11) - 5) * 0.25f;
    for (size_t i = 0; i < bias.size(); ++i) bias[i] = static_cast<float>((i % 7) - 3) * 0.5f;
    int used = 0;

    // Null bias with a non-NONE bias mode must fail with a negative code.
    XK_CHECK(nvxk_sgemm_fused(A.data(), B.data(), C.data(), M, K, N,
                              NVXK_EPI_RELU, nullptr, NVXK_BIAS_COL, 1.0f, 1,
                              &used) < 0);
    XK_CHECK(nvxk_last_error()[0] != '\0');

    // Invalid enums must also fail.
    XK_CHECK(nvxk_sgemm_fused(A.data(), B.data(), C.data(), M, K, N, 99,
                              nullptr, NVXK_BIAS_NONE, 1.0f, 1,
                              &used) == NVXK_ERR_INVALID_ARG);
    XK_CHECK(nvxk_sgemm_fused(A.data(), B.data(), C.data(), M, K, N,
                              NVXK_EPI_RELU, bias.data(), 99, 1.0f, 1,
                              &used) == NVXK_ERR_INVALID_ARG);

    // Happy path vs a double-precision reference.
    XK_CHECK(nvxk_sgemm_fused(A.data(), B.data(), C.data(), M, K, N,
                              NVXK_EPI_GELU, bias.data(), NVXK_BIAS_COL, 1.0f,
                              1, &used) == NVXK_OK);
    XK_CHECK(used >= 1);
    for (size_t i = 0; i < M; ++i) {
        for (size_t j = 0; j < N; ++j) {
            double ref = 0.0;
            for (size_t k = 0; k < K; ++k) {
                ref += static_cast<double>(A[i * K + k]) * B[k * N + j];
            }
            ref = ref_activate_f64(ref + static_cast<double>(bias[j]), XK_EpilogueOp::Gelu);
            XK_CHECK(std::fabs(static_cast<double>(C[i * N + j]) - ref) <= 5e-4);
        }
    }

    // Double precision C ABI.
    std::vector<double> Ad(M * K), Bd(K * N), Cd(M * N, 0.0), biasd(N);
    for (size_t i = 0; i < Ad.size(); ++i) Ad[i] = static_cast<double>((i % 13) - 6) * 0.125;
    for (size_t i = 0; i < Bd.size(); ++i) Bd[i] = static_cast<double>((i % 11) - 5) * 0.25;
    for (size_t i = 0; i < biasd.size(); ++i) biasd[i] = static_cast<double>((i % 7) - 3) * 0.5;
    XK_CHECK(nvxk_dgemm_fused(Ad.data(), Bd.data(), Cd.data(), M, K, N,
                              NVXK_EPI_SILU, biasd.data(), NVXK_BIAS_COL, 1.0,
                              1, &used) == NVXK_OK);
    for (size_t i = 0; i < M; ++i) {
        for (size_t j = 0; j < N; ++j) {
            double ref = 0.0;
            for (size_t k = 0; k < K; ++k) {
                ref += Ad[i * K + k] * Bd[k * N + j];
            }
            ref = ref_activate_f64(ref + biasd[j], XK_EpilogueOp::Silu);
            XK_CHECK(std::fabs(Cd[i * N + j] - ref) <= 1e-10);
        }
    }
    XK_CHECK(nvxk_dgemm_fused(Ad.data(), Bd.data(), Cd.data(), M, K, N,
                              NVXK_EPI_GELU, nullptr, NVXK_BIAS_ROW, 1.0, 1,
                              &used) < 0);
    std::cout << "[OK] fused C ABI (nvxk_sgemm_fused / nvxk_dgemm_fused)\n";
}

// Differential test for ColMajor: the logical (M x N) epilogue space is
// transposed internally, so a Col bias must behave like a Row bias (and
// vice versa). This would catch a broken bias-mode swap.
template <typename T>
void test_fused_epilogue_colmajor(const char* label, double tol) {
    const size_t M = 23, N = 31, K = 100;
    const size_t lda = M + 3, ldb = K + 2, ldc = M + 5;
    std::mt19937 rng(42u);
    std::uniform_real_distribution<double> dist(-0.5, 0.5);
    std::vector<T> A(lda * K), B(ldb * N), C_init(ldc * N), C_fus(ldc * N);
    for (T& x : A) x = static_cast<T>(dist(rng));
    for (T& x : B) x = static_cast<T>(dist(rng));
    for (T& x : C_init) x = static_cast<T>(dist(rng));
    std::vector<T> bias_col(N), bias_row(M);
    for (T& x : bias_col) x = static_cast<T>(dist(rng));
    for (T& x : bias_row) x = static_cast<T>(dist(rng));

    const T* biases[] = {nullptr, bias_col.data(), bias_row.data()};
    const XK_BiasMode modes[] = {XK_BiasMode::None, XK_BiasMode::Col,
                                 XK_BiasMode::Row};
    for (int mi = 0; mi < 3; ++mi) {
        const XK_EpilogueDesc<T> epi(XK_EpilogueOp::Gelu, biases[mi], modes[mi],
                                     T(1.3));
        C_fus = C_init;
        XK_WorkloadDesc wd(M, K, N, sizeof(T));
        wd.mode = XK_ExecMode::Manual;
        wd.manual_threads = 4;
        XK_gemm_fused(XK_Layout::ColMajor, XK_Transpose::NoTrans,
                      XK_Transpose::NoTrans, M, N, K, T(1), A.data(), lda,
                      B.data(), ldb, T(0.5), C_fus.data(), ldc, epi, &wd);
        for (size_t j = 0; j < N; ++j) {
            for (size_t i = 0; i < M; ++i) {
                double ref = 0.0;
                for (size_t k = 0; k < K; ++k) {
                    ref += static_cast<double>(A[i + k * lda]) *
                           static_cast<double>(B[k + j * ldb]);
                }
                ref += 0.5 * static_cast<double>(C_init[j * ldc + i]);
                ref *= 1.3;
                if (mi == 1) ref += static_cast<double>(bias_col[j]);
                else if (mi == 2) ref += static_cast<double>(bias_row[i]);
                ref = ref_activate_f64(ref, XK_EpilogueOp::Gelu);
                XK_CHECK(std::fabs(static_cast<double>(C_fus[j * ldc + i]) - ref) <= tol);
            }
        }
    }
    std::cout << "[OK] fused epilogue ColMajor bias-swap " << label << "\n";
}

template <typename Fn>
double bench_ms(Fn&& fn, int warmup, int reps) {
    for (int i = 0; i < warmup; ++i) fn();
    double best = std::numeric_limits<double>::infinity();
    for (int i = 0; i < reps; ++i) {
        const auto t0 = std::chrono::steady_clock::now();
        fn();
        const auto t1 = std::chrono::steady_clock::now();
        best = std::min(best,
                        std::chrono::duration<double, std::milli>(t1 - t0).count());
    }
    return best;
}

void bench_fused_vs_unfused() {
    struct Case { size_t M, N, K; XK_EpilogueOp op; const char* op_name; };
    const Case cases[] = {
        {512, 2048, 512, XK_EpilogueOp::Gelu, "GELU"},
        {512, 2048, 512, XK_EpilogueOp::Silu, "SILU"},
        {1024, 1024, 1024, XK_EpilogueOp::Relu, "RELU"}
    };
    std::mt19937 rng(7u);
    std::uniform_real_distribution<float> dist(-1.0f, 1.0f);
    std::cout << "\n[fused-bench] Fused vs Unfused (unfused = GEMM + separate "
                 "scalar bias/activation pass), f32, 4T\n";
    for (const Case& c : cases) {
        const size_t M = c.M, N = c.N, K = c.K;
        const size_t ldc = N + 8;  // non-tight ldc: same general BLAS driver both sides
        std::vector<float> A(M * K), B(K * N), bias(N);
        std::vector<float> Cu(M * ldc, 0.0f), Cf(M * ldc, 0.0f);
        for (float& x : A) x = dist(rng);
        for (float& x : B) x = dist(rng);
        for (float& x : bias) x = dist(rng);

        const XK_EpilogueDesc<float> epi(c.op, bias.data(), XK_BiasMode::Col, 1.0f);
        XK_WorkloadDesc wd(M, K, N, sizeof(float));
        wd.mode = XK_ExecMode::Manual;
        wd.manual_threads = 4;

        const int reps = (M * N * K >= 1000000000ull) ? 5 : 8;
        const double t_unfused = bench_ms([&]() {
            XK_gemm_blas(XK_Layout::RowMajor, XK_Transpose::NoTrans,
                         XK_Transpose::NoTrans, M, N, K, 1.0f, A.data(), K,
                         B.data(), N, 0.0f, Cu.data(), ldc, &wd);
            for (size_t i = 0; i < M; ++i) {
                float* row = Cu.data() + i * ldc;
                for (size_t j = 0; j < N; ++j) {
                    row[j] = static_cast<float>(
                        ref_activate_f64(static_cast<double>(row[j]) +
                                             static_cast<double>(bias[j]), c.op));
                }
            }
        }, 2, reps);
        int used = 0;
        const double t_fused = bench_ms([&]() {
            XK_gemm_fused(XK_Layout::RowMajor, XK_Transpose::NoTrans,
                          XK_Transpose::NoTrans, M, N, K, 1.0f, A.data(), K,
                          B.data(), N, 0.0f, Cf.data(), ldc, epi, &wd, nullptr,
                          nullptr, &used);
        }, 2, reps);

        double max_diff = 0.0;
        for (size_t i = 0; i < M; ++i) {
            for (size_t j = 0; j < N; ++j) {
                max_diff = std::max(max_diff,
                                    std::fabs(static_cast<double>(Cu[i * ldc + j]) -
                                              static_cast<double>(Cf[i * ldc + j])));
            }
        }
        const double gflops = 2.0 * static_cast<double>(M) * static_cast<double>(N) *
                              static_cast<double>(K);
        const double gu = gflops / (t_unfused * 1e6);
        const double gf = gflops / (t_fused * 1e6);
        const double speedup = (t_unfused - t_fused) / t_unfused * 100.0;
        std::cout << "  M=" << M << " N=" << N << " K=" << K
                  << " op=" << c.op_name << " bias=COL threads=" << used << "\n"
                  << "    unfused: " << t_unfused << " ms  (" << gu << " GFLOPS)\n"
                  << "    fused  : " << t_fused << " ms  (" << gf << " GFLOPS)  speedup "
                  << (speedup >= 0 ? "+" : "") << speedup << "%\n"
                  << "    max_abs_diff(fused, unfused) = " << max_diff << "\n";
        XK_CHECK(max_diff <= 5e-4);
    }
}

int main() {
#if defined(_OPENMP)
    omp_set_dynamic(0);
#endif
    const size_t vector_sizes[] = {0, 1, 3, 4, 7, 8, 9, 17, 257};
    test_vector_add<float>(vector_sizes, sizeof(vector_sizes) / sizeof(vector_sizes[0]));
    test_vector_add<double>(vector_sizes, sizeof(vector_sizes) / sizeof(vector_sizes[0]));

    test_odd_and_large_k_gemm_f32();
    test_odd_and_large_k_gemm_f64();
    test_thin_m_streaming_and_n_axis();
    test_gemv_row1_register_kernel();
    test_iqr_filtered_median();
    test_planner_gemv_mt_threshold();
    test_planner_small_m_wide_n_axis();
    test_differential_randomized_shapes();
    test_graceful_memory_budget_clamping();
    test_gemm_omp_respects_plan();
    test_double_buffered_workspace_budget();
    test_workspace_reuse_after_failure();
    test_c_abi();
    test_aliasing_rejection();
    test_integer_gemm_and_overflow();
    test_phase5_hardware_planner_workspace_profile();
    test_empty_and_null_checks();

    // Regression C2: XK_Workspace watermark must never exceed budget across alternating shapes
    {
        XK_Workspace ws(128 * 1024);
        ws.prepare_f32(25 * 1024, 5 * 1024, 1);  // B=100 KiB, A=20 KiB -> 120 KiB
        XK_CHECK(ws.allocated_bytes() <= 128 * 1024);
        ws.prepare_f32(5 * 1024, 25 * 1024, 1);  // B=20 KiB, A=100 KiB -> must reallocate, not 200 KiB
        XK_CHECK(ws.allocated_bytes() <= 128 * 1024);
    }

    // Regression C3 & L2: Ultra-tight budgets (including Manual overrides) degrade gracefully without throwing
    {
        const size_t M = 64, K = 64, N = 64;
        std::vector<float> A(M * K, 0.5f), B(K * N, 0.25f), C(M * N, 0.0f);
        std::vector<double> ref;
        compute_ref_f64(A, B, ref, M, K, N);

        // 16 KiB budget with Manual 2T & oversized manual blocks -> must clamp & succeed
        XK_Workspace ws16(16 * 1024);
        XK_WorkloadDesc wd(M, K, N);
        wd.mode = XK_ExecMode::Manual;
        wd.manual_threads = 2;
        wd.manual_mc = 120;
        wd.manual_kc = 256;
        wd.manual_nc = 1024;
        fill_nan(C);
        XK_ExecutionPlan p16 = XK_gemm_ex(A.data(), B.data(), C.data(), wd, &ws16);
        check_gemm_f32_close(ref, C, K);
        XK_CHECK(ws16.allocated_bytes() <= 16 * 1024);
        if (XK_has_avx2_fma()) XK_CHECK(p16.explanation.budget_clamped);

        // Extreme 64-byte budget -> must degrade to ScalarIkj (0 workspace) without throwing
        XK_Workspace ws_tiny(64);
        wd.mode = XK_ExecMode::Auto;
        fill_nan(C);
        XK_ExecutionPlan p_tiny = XK_gemm_ex(A.data(), B.data(), C.data(), wd, &ws_tiny);
        check_gemm_f32_close(ref, C, K);
        XK_CHECK(p_tiny.kernel == XK_KernelKind::ScalarIkj);
        XK_CHECK(ws_tiny.allocated_bytes() == 0);
    }

    // Regression C6: XK_gemm_blocked with large block_size must not throw length_error
    {
        const size_t M = 32, K = 32, N = 32;
        std::vector<float> A(M * K, 0.5f), B(K * N, 0.5f), C(M * N, 0.0f);
        std::vector<double> ref;
        compute_ref_f64(A, B, ref, M, K, N);
        XK_gemm_blocked(A.data(), B.data(), C.data(), M, K, N, 8192);
        check_gemm_f32_close(ref, C, K);
    }

    // Regression L1: XK_load_hardware_profile must reject corrupted/invalid profile values
    {
        const std::string bad_path = "nvxk_bad_profile.cfg";
        {
            std::ofstream out(bad_path.c_str());
            out << "nvxk_profile_version=1\n"
                << "physical_cores=-2\n"
                << "logical_threads=0\n"
                << "l1d_bytes=0\n"
                << "peak_gflops_1t=nan\n";
        }
        XK_HardwareProfile loaded;
        XK_CHECK(!XK_load_hardware_profile(bad_path, loaded));
        std::remove(bad_path.c_str());
    }

    // Wave 1 Regressions (CRIT-01, CRIT-03, MED-05, MED-10)
    {
        // 1. Avx2ThinN differential check (N=4 and N=3)
        for (size_t N : {size_t(4), size_t(3)}) {
            const size_t M = 128, K = 96;
            std::vector<float> A(M * K), B(K * N), C(M * N, 0.0f);
            for (size_t i = 0; i < M * K; ++i) A[i] = static_cast<float>((i * 17) % 29 - 14) * 0.1f;
            for (size_t i = 0; i < K * N; ++i) B[i] = static_cast<float>((i * 13) % 23 - 11) * 0.1f;
            std::vector<double> ref;
            compute_ref_f64(A, B, ref, M, K, N);
            XK_WorkloadDesc wd(M, K, N);
            wd.mode = XK_ExecMode::Auto;
            int used_t = 0;
            XK_ExecutionPlan p = XK_gemm_ex(A.data(), B.data(), C.data(), wd, nullptr, nullptr, &used_t);
            XK_CHECK(used_t >= 1);
            if (XK_has_avx2_fma()) XK_CHECK(p.kernel == XK_KernelKind::Avx2ThinN);
            check_gemm_f32_close(ref, C, K);
        }

        // 2. CRIT-01: XK_gemm_blas AxisN (f32 & f64) with thin M and wide N
        {
            const size_t M = 4, K = 64, N = 256;
            std::vector<float> A(M * K), B(K * N), C(M * N, 0.25f), Cref(M * N, 0.25f);
            for (size_t i = 0; i < M * K; ++i) A[i] = static_cast<float>((i % 19) - 9) * 0.1f;
            for (size_t i = 0; i < K * N; ++i) B[i] = static_cast<float>((i % 17) - 8) * 0.1f;
            for (size_t i = 0; i < M; ++i) {
                for (size_t j = 0; j < N; ++j) {
                    double s = 0.0;
                    for (size_t k = 0; k < K; ++k) s += static_cast<double>(A[i * K + k]) * B[k * N + j];
                    Cref[i * N + j] = static_cast<float>(1.5 * s + 0.5 * Cref[i * N + j]);
                }
            }
            XK_WorkloadDesc wd(M, K, N);
            wd.mode = XK_ExecMode::Manual;
            wd.manual_threads = 4;
            wd.manual_axis = XK_ParallelAxis::AxisN;
            int used_t = 0;
            XK_gemm_blas(XK_Layout::RowMajor, XK_Transpose::NoTrans, XK_Transpose::NoTrans,
                         M, N, K, 1.5f, A.data(), K, B.data(), N, 0.5f, C.data(), N,
                         &wd, nullptr, nullptr, &used_t);
            for (size_t i = 0; i < M * N; ++i) {
                XK_CHECK(std::fabs(C[i] - Cref[i]) <= 1e-4f * (1.0f + std::fabs(Cref[i])));
            }
        }

        // 3. CRIT-03: XK_gemm_blas Thin-M under tight 64 KiB budget must not throw
        {
            const size_t M = 4, K = 512, N = 512;
            std::vector<float> A(M * K, 0.2f), B(K * N, 0.3f), C(M * N, 1.0f);
            XK_Workspace ws(64 * 1024);
            XK_WorkloadDesc wd(M, K, N);
            wd.mode = XK_ExecMode::Auto;
            wd.memory_budget_bytes = 64 * 1024;
            int used_t = 0;
            XK_gemm_blas(XK_Layout::RowMajor, XK_Transpose::NoTrans, XK_Transpose::NoTrans,
                         M, N, K, 2.0f, A.data(), K, B.data(), N, 1.0f, C.data(), N,
                         &wd, &ws, nullptr, &used_t);
            XK_CHECK(ws.allocated_bytes() <= 64 * 1024);
            XK_CHECK(std::fabs(C[0] - (2.0f * 512.0f * 0.06f + 1.0f)) < 1e-2f);
        }

        // 4. MED-05: XK_gemm_blas early return sets actual_thread_count = 1
        {
            std::vector<float> C(16, 2.0f);
            int used_t = -1;
            XK_gemm_blas(XK_Layout::RowMajor, XK_Transpose::NoTrans, XK_Transpose::NoTrans,
                         4, 4, 0, 1.0f, nullptr, 1, nullptr, 4, 0.0f, C.data(), 4,
                         nullptr, nullptr, nullptr, &used_t);
            XK_CHECK(used_t == 1);
            XK_CHECK(C[0] == 0.0f);
        }
    }

    test_generalized_blas_gemm();
    test_c_abi_v3();
    test_randomized_stress();

    // Fused epilogue (v5): differential, single-application, C ABI & bench
    test_fused_epilogue<float>("f32", 1e-4, 5e-4);
    test_fused_epilogue<double>("f64", 1e-10, 1e-10);
    test_fused_epilogue_colmajor<float>("f32", 5e-4);
    test_fused_epilogue_colmajor<double>("f64", 1e-10);
    test_fused_epilogue_single_application<float>("f32");
    test_fused_epilogue_single_application<double>("f64");
    test_fused_packed_b();
    test_fused_packed_b_validation();
    test_fused_c_abi();
    bench_fused_vs_unfused();

    std::cout << "[PASS] All NVXK unit, differential, C ABI, and hardening tests succeeded.\n";
    return EXIT_SUCCESS;
}