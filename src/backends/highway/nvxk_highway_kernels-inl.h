// Google Highway 1.4.0 SIMD Kernels for NVXK Unified Computing Engine v5
// Compiled across all supported ISA targets via hwy/foreach_target.h for runtime dispatch.

#if defined(NVXK_HIGHWAY_KERNELS_INL_H_) == defined(HWY_TARGET_TOGGLE)
#ifdef NVXK_HIGHWAY_KERNELS_INL_H_
#undef NVXK_HIGHWAY_KERNELS_INL_H_
#else
#define NVXK_HIGHWAY_KERNELS_INL_H_
#endif

#include <cmath>
#include <nvxk/config.hpp>
#include <nvxk.h>
#if defined(_OPENMP)
#include <omp.h>
#endif
#include <cstddef>
#include <limits>
#include "hwy/highway.h"
#include "hwy/contrib/math/math-inl.h"

HWY_BEFORE_NAMESPACE();
namespace nvxk {
namespace simd {
namespace HWY_NAMESPACE {

namespace hn = hwy::HWY_NAMESPACE;

size_t GetLanesF32() {
    const hn::ScalableTag<float> d;
    return hn::Lanes(d);
}

size_t GetLanesF64() {
    const hn::ScalableTag<double> d;
    return hn::Lanes(d);
}

template <typename T>
void VecAddImpl(const T* HWY_RESTRICT a, const T* HWY_RESTRICT b,
                T* HWY_RESTRICT c, size_t n) {
    const hn::ScalableTag<T> d;
    const size_t N = hn::Lanes(d);
    size_t i = 0;
    for (; i + N <= n; i += N) {
        hn::StoreU(hn::Add(hn::LoadU(d, a + i), hn::LoadU(d, b + i)), d, c + i);
    }
    for (; i < n; ++i) c[i] = a[i] + b[i];
}

void VecAddF32(const float* a, const float* b, float* c, size_t n) { VecAddImpl(a, b, c, n); }
void VecAddF64(const double* a, const double* b, double* c, size_t n) { VecAddImpl(a, b, c, n); }

template <typename T>
void VecSubImpl(const T* HWY_RESTRICT a, const T* HWY_RESTRICT b,
                T* HWY_RESTRICT c, size_t n) {
    const hn::ScalableTag<T> d;
    const size_t N = hn::Lanes(d);
    size_t i = 0;
    for (; i + N <= n; i += N) {
        hn::StoreU(hn::Sub(hn::LoadU(d, a + i), hn::LoadU(d, b + i)), d, c + i);
    }
    for (; i < n; ++i) c[i] = a[i] - b[i];
}

void VecSubF32(const float* a, const float* b, float* c, size_t n) { VecSubImpl(a, b, c, n); }
void VecSubF64(const double* a, const double* b, double* c, size_t n) { VecSubImpl(a, b, c, n); }

template <typename T>
void VecMulImpl(const T* HWY_RESTRICT a, const T* HWY_RESTRICT b,
                T* HWY_RESTRICT c, size_t n) {
    const hn::ScalableTag<T> d;
    const size_t N = hn::Lanes(d);
    size_t i = 0;
    for (; i + N <= n; i += N) {
        hn::StoreU(hn::Mul(hn::LoadU(d, a + i), hn::LoadU(d, b + i)), d, c + i);
    }
    for (; i < n; ++i) c[i] = a[i] * b[i];
}

void VecMulF32(const float* a, const float* b, float* c, size_t n) { VecMulImpl(a, b, c, n); }
void VecMulF64(const double* a, const double* b, double* c, size_t n) { VecMulImpl(a, b, c, n); }

template <typename T>
void VecAxpyImpl(T alpha, const T* HWY_RESTRICT x, T* HWY_RESTRICT y, size_t n) {
    const hn::ScalableTag<T> d;
    const size_t N = hn::Lanes(d);
    const auto va = hn::Set(d, alpha);
    size_t i = 0;
    for (; i + N <= n; i += N) {
        hn::StoreU(hn::MulAdd(va, hn::LoadU(d, x + i), hn::LoadU(d, y + i)), d, y + i);
    }
    for (; i < n; ++i) y[i] = alpha * x[i] + y[i];
}

void VecAxpyF32(float alpha, const float* x, float* y, size_t n) { VecAxpyImpl(alpha, x, y, n); }
void VecAxpyF64(double alpha, const double* x, double* y, size_t n) { VecAxpyImpl(alpha, x, y, n); }

template <typename T>
void VecScaleImpl(T alpha, const T* HWY_RESTRICT x, T* HWY_RESTRICT y, size_t n) {
    const hn::ScalableTag<T> d;
    const size_t N = hn::Lanes(d);
    const auto va = hn::Set(d, alpha);
    size_t i = 0;
    for (; i + N <= n; i += N) {
        hn::StoreU(hn::Mul(va, hn::LoadU(d, x + i)), d, y + i);
    }
    for (; i < n; ++i) y[i] = alpha * x[i];
}

void VecScaleF32(float alpha, const float* x, float* y, size_t n) { VecScaleImpl(alpha, x, y, n); }
void VecScaleF64(double alpha, const double* x, double* y, size_t n) { VecScaleImpl(alpha, x, y, n); }

template <typename T>
T DotImpl(const T* HWY_RESTRICT a, const T* HWY_RESTRICT b, size_t n) {
    const hn::ScalableTag<T> d;
    const size_t N = hn::Lanes(d);
    auto acc0 = hn::Zero(d);
    auto acc1 = hn::Zero(d);
    auto acc2 = hn::Zero(d);
    auto acc3 = hn::Zero(d);
    size_t i = 0;
    for (; i + 4 * N <= n; i += 4 * N) {
        acc0 = hn::MulAdd(hn::LoadU(d, a + i), hn::LoadU(d, b + i), acc0);
        acc1 = hn::MulAdd(hn::LoadU(d, a + i + N), hn::LoadU(d, b + i + N), acc1);
        acc2 = hn::MulAdd(hn::LoadU(d, a + i + 2 * N), hn::LoadU(d, b + i + 2 * N), acc2);
        acc3 = hn::MulAdd(hn::LoadU(d, a + i + 3 * N), hn::LoadU(d, b + i + 3 * N), acc3);
    }
    acc0 = hn::Add(hn::Add(acc0, acc1), hn::Add(acc2, acc3));
    for (; i + N <= n; i += N) {
        acc0 = hn::MulAdd(hn::LoadU(d, a + i), hn::LoadU(d, b + i), acc0);
    }
    T total = hn::ReduceSum(d, acc0);
    for (; i < n; ++i) total += a[i] * b[i];
    return total;
}

float DotF32(const float* a, const float* b, size_t n) { return DotImpl(a, b, n); }
double DotF64(const double* a, const double* b, size_t n) { return DotImpl(a, b, n); }

template <typename T>
T SumImpl(const T* HWY_RESTRICT x, size_t n) {
    const hn::ScalableTag<T> d;
    const size_t N = hn::Lanes(d);
    auto acc0 = hn::Zero(d);
    auto acc1 = hn::Zero(d);
    auto acc2 = hn::Zero(d);
    auto acc3 = hn::Zero(d);
    size_t i = 0;
    for (; i + 4 * N <= n; i += 4 * N) {
        acc0 = hn::Add(acc0, hn::LoadU(d, x + i));
        acc1 = hn::Add(acc1, hn::LoadU(d, x + i + N));
        acc2 = hn::Add(acc2, hn::LoadU(d, x + i + 2 * N));
        acc3 = hn::Add(acc3, hn::LoadU(d, x + i + 3 * N));
    }
    acc0 = hn::Add(hn::Add(acc0, acc1), hn::Add(acc2, acc3));
    for (; i + N <= n; i += N) {
        acc0 = hn::Add(acc0, hn::LoadU(d, x + i));
    }
    T total = hn::ReduceSum(d, acc0);
    for (; i < n; ++i) total += x[i];
    return total;
}

float SumF32(const float* x, size_t n) { return SumImpl(x, n); }
double SumF64(const double* x, size_t n) { return SumImpl(x, n); }

template <typename T>
T MaxValImpl(const T* HWY_RESTRICT x, size_t n) {
    if (n == 0) return -std::numeric_limits<T>::infinity();
    const hn::ScalableTag<T> d;
    const size_t N = hn::Lanes(d);
    size_t i = 0;
    T best = x[0];
    if (n >= N) {
        auto vmax = hn::LoadU(d, x);
        i = N;
        for (; i + N <= n; i += N) {
            vmax = hn::Max(vmax, hn::LoadU(d, x + i));
        }
        best = hn::ReduceMax(d, vmax);
    }
    for (; i < n; ++i) {
        if (x[i] > best) best = x[i];
    }
    return best;
}

float MaxValF32(const float* x, size_t n) { return MaxValImpl(x, n); }
double MaxValF64(const double* x, size_t n) { return MaxValImpl(x, n); }

void ReluF32(const float* HWY_RESTRICT x, float* HWY_RESTRICT y, size_t n) {
    const hn::ScalableTag<float> d;
    const size_t N = hn::Lanes(d);
    const auto vzero = hn::Zero(d);
    size_t i = 0;
    for (; i + N <= n; i += N) {
        hn::StoreU(hn::Max(hn::LoadU(d, x + i), vzero), d, y + i);
    }
    for (; i < n; ++i) y[i] = (x[i] > 0.0f) ? x[i] : 0.0f;
}

void VecExpF32(const float* HWY_RESTRICT x, float* HWY_RESTRICT y, size_t n) {
    const hn::ScalableTag<float> d;
    const size_t N = hn::Lanes(d);
    size_t i = 0;
    for (; i + N <= n; i += N) {
        hn::StoreU(hn::Exp(d, hn::LoadU(d, x + i)), d, y + i);
    }
    for (; i < n; ++i) y[i] = std::exp(x[i]);
}

void VecSigmoidF32(const float* HWY_RESTRICT x, float* HWY_RESTRICT y, size_t n) {
    const hn::ScalableTag<float> d;
    const size_t N = hn::Lanes(d);
    const auto vone = hn::Set(d, 1.0f);
    size_t i = 0;
    for (; i + N <= n; i += N) {
        const auto vx = hn::LoadU(d, x + i);
        const auto eneg = hn::Exp(d, hn::Neg(vx));
        hn::StoreU(hn::Div(vone, hn::Add(vone, eneg)), d, y + i);
    }
    for (; i < n; ++i) y[i] = 1.0f / (1.0f + std::exp(-x[i]));
}

void GeluApproxF32(const float* HWY_RESTRICT x, float* HWY_RESTRICT y, size_t n) {
    const hn::ScalableTag<float> d;
    const size_t N = hn::Lanes(d);
    const auto vhalf = hn::Set(d, 0.5f);
    const auto vone = hn::Set(d, 1.0f);
    const auto vsqrt2pi = hn::Set(d, 0.7978845608028654f);
    const auto vcoeff = hn::Set(d, 0.044715f);
    size_t i = 0;
    for (; i + N <= n; i += N) {
        const auto vx = hn::LoadU(d, x + i);
        const auto vx3 = hn::Mul(hn::Mul(vx, vx), vx);
        const auto inner = hn::Mul(vsqrt2pi, hn::MulAdd(vcoeff, vx3, vx));
        const auto th = hn::Tanh(d, inner);
        hn::StoreU(hn::Mul(hn::Mul(vhalf, vx), hn::Add(vone, th)), d, y + i);
    }
    for (; i < n; ++i) {
        const float v = x[i];
        const float inner = 0.7978845608028654f * (v + 0.044715f * v * v * v);
        y[i] = 0.5f * v * (1.0f + std::tanh(inner));
    }
}

void SoftmaxF32(const float* HWY_RESTRICT x, float* HWY_RESTRICT y, size_t n) {
    if (n == 0) return;
    const float m = MaxValImpl(x, n);
    if (!std::isfinite(m)) {
        if (std::isnan(m)) {
            for (size_t i = 0; i < n; ++i) y[i] = m;
        } else if (m < 0.0f) {
            for (size_t i = 0; i < n; ++i) y[i] = 0.0f;
        } else {
            size_t inf_cnt = 0;
            for (size_t i = 0; i < n; ++i) {
                if (x[i] == m) ++inf_cnt;
            }
            const float val = (inf_cnt > 0) ? (1.0f / static_cast<float>(inf_cnt)) : 0.0f;
            for (size_t i = 0; i < n; ++i) y[i] = (x[i] == m) ? val : 0.0f;
        }
        return;
    }
    const hn::ScalableTag<float> d;
    const size_t N = hn::Lanes(d);
    const auto vm = hn::Set(d, m);
    auto vsum = hn::Zero(d);
    size_t i = 0;
    for (; i + N <= n; i += N) {
        const auto ve = hn::Exp(d, hn::Sub(hn::LoadU(d, x + i), vm));
        hn::StoreU(ve, d, y + i);
        vsum = hn::Add(vsum, ve);
    }
    double total = static_cast<double>(hn::ReduceSum(d, vsum));
    for (; i < n; ++i) {
        const float e = std::exp(x[i] - m);
        y[i] = e;
        total += static_cast<double>(e);
    }
    if (std::isfinite(total) && total > 0.0) {
        const float inv = static_cast<float>(1.0 / total);
        const auto vinv = hn::Set(d, inv);
        size_t j = 0;
        for (; j + N <= n; j += N) {
            hn::StoreU(hn::Mul(hn::LoadU(d, y + j), vinv), d, y + j);
        }
        for (; j < n; ++j) y[j] *= inv;
    } else {
        for (size_t j = 0; j < n; ++j) y[j] = 0.0f;
    }
}

void LayerNormF32(const float* HWY_RESTRICT x, float* HWY_RESTRICT y, size_t n,
                  float eps, const float* gamma, const float* beta) {
    if (n == 0) return;
    const hn::ScalableTag<float> d;
    const size_t N = hn::Lanes(d);
    // Shifted-center 1-pass stats (2 total passes instead of 3) with double reduction
    const float x0 = x[0];
    const auto vx0 = hn::Set(d, x0);
    double sum_dx = 0.0;
    double sum_dx2 = 0.0;
    size_t i = 0;
    constexpr size_t kChunk = 256;
    while (i < n) {
        const size_t chunk_end = (i + kChunk < n) ? (i + kChunk) : n;
        auto vsum = hn::Zero(d);
        auto vsq  = hn::Zero(d);
        for (; i + N <= chunk_end; i += N) {
            const auto dx = hn::Sub(hn::LoadU(d, x + i), vx0);
            vsum = hn::Add(vsum, dx);
            vsq  = hn::MulAdd(dx, dx, vsq);
        }
        sum_dx  += static_cast<double>(hn::ReduceSum(d, vsum));
        sum_dx2 += static_cast<double>(hn::ReduceSum(d, vsq));
        for (; i < chunk_end; ++i) {
            const double dx = static_cast<double>(x[i]) - static_cast<double>(x0);
            sum_dx  += dx;
            sum_dx2 += dx * dx;
        }
    }
    const double dn = static_cast<double>(n);
    double mean_d = 0.0;
    double var_d = 0.0;
    if (std::isfinite(sum_dx) && std::isfinite(sum_dx2)) {
        const double mean_dx = sum_dx / dn;
        mean_d = static_cast<double>(x0) + mean_dx;
        var_d = (sum_dx2 / dn) - (mean_dx * mean_dx);
    } else {
        // Fallback to exact double-precision two-pass stats when float dx*dx overflows (>1e19)
        double macc = 0.0;
        for (size_t k = 0; k < n; ++k) macc += static_cast<double>(x[k]);
        mean_d = macc / dn;
        double vacc = 0.0;
        for (size_t k = 0; k < n; ++k) {
            const double diff = static_cast<double>(x[k]) - mean_d;
            vacc += diff * diff;
        }
        var_d = vacc / dn;
    }
    if (var_d < 0.0) var_d = 0.0;
    const double denom = var_d + static_cast<double>(eps);
    const float mean = static_cast<float>(mean_d);
    const float inv_std = (denom > 0.0 && std::isfinite(denom)) ? static_cast<float>(1.0 / std::sqrt(denom)) : 0.0f;
    const auto vmean = hn::Set(d, mean);
    const auto vinv = hn::Set(d, inv_std);

    i = 0;
    if (gamma && beta) {
        for (; i + N <= n; i += N) {
            const auto norm = hn::Mul(hn::Sub(hn::LoadU(d, x + i), vmean), vinv);
            hn::StoreU(hn::MulAdd(norm, hn::LoadU(d, gamma + i), hn::LoadU(d, beta + i)), d, y + i);
        }
        for (; i < n; ++i) y[i] = ((x[i] - mean) * inv_std) * gamma[i] + beta[i];
    } else if (gamma) {
        for (; i + N <= n; i += N) {
            const auto norm = hn::Mul(hn::Sub(hn::LoadU(d, x + i), vmean), vinv);
            hn::StoreU(hn::Mul(norm, hn::LoadU(d, gamma + i)), d, y + i);
        }
        for (; i < n; ++i) y[i] = ((x[i] - mean) * inv_std) * gamma[i];
    } else if (beta) {
        for (; i + N <= n; i += N) {
            const auto norm = hn::Mul(hn::Sub(hn::LoadU(d, x + i), vmean), vinv);
            hn::StoreU(hn::Add(norm, hn::LoadU(d, beta + i)), d, y + i);
        }
        for (; i < n; ++i) y[i] = (x[i] - mean) * inv_std + beta[i];
    } else {
        for (; i + N <= n; i += N) {
            hn::StoreU(hn::Mul(hn::Sub(hn::LoadU(d, x + i), vmean), vinv), d, y + i);
        }
        for (; i < n; ++i) y[i] = (x[i] - mean) * inv_std;
    }
}

static inline void Gemv4RowsF32(const float* HWY_RESTRICT a0, const float* HWY_RESTRICT a1,
                                const float* HWY_RESTRICT a2, const float* HWY_RESTRICT a3,
                                const float* HWY_RESTRICT x, size_t K,
                                float alpha, float beta, float* y0) {
    const hn::ScalableTag<float> d;
    const size_t N = hn::Lanes(d);
    auto acc0 = hn::Zero(d);
    auto acc1 = hn::Zero(d);
    auto acc2 = hn::Zero(d);
    auto acc3 = hn::Zero(d);
    size_t k = 0;
    for (; k + N <= K; k += N) {
        const auto vx = hn::LoadU(d, x + k);
        acc0 = hn::MulAdd(hn::LoadU(d, a0 + k), vx, acc0);
        acc1 = hn::MulAdd(hn::LoadU(d, a1 + k), vx, acc1);
        acc2 = hn::MulAdd(hn::LoadU(d, a2 + k), vx, acc2);
        acc3 = hn::MulAdd(hn::LoadU(d, a3 + k), vx, acc3);
    }
    float s0 = hn::ReduceSum(d, acc0);
    float s1 = hn::ReduceSum(d, acc1);
    float s2 = hn::ReduceSum(d, acc2);
    float s3 = hn::ReduceSum(d, acc3);
    for (; k < K; ++k) {
        const float xv = x[k];
        s0 += a0[k] * xv;
        s1 += a1[k] * xv;
        s2 += a2[k] * xv;
        s3 += a3[k] * xv;
    }
    if (beta == 0.0f) {
        y0[0] = alpha * s0;
        y0[1] = alpha * s1;
        y0[2] = alpha * s2;
        y0[3] = alpha * s3;
    } else {
        y0[0] = alpha * s0 + beta * y0[0];
        y0[1] = alpha * s1 + beta * y0[1];
        y0[2] = alpha * s2 + beta * y0[2];
        y0[3] = alpha * s3 + beta * y0[3];
    }
}

void GemvF32(size_t M, size_t K, float alpha, const float* A, size_t lda,
             const float* x, float beta, float* y, int max_threads_override) {
    const int cfg_max_t = (max_threads_override > 0)
                              ? max_threads_override
                              : nvxk::get_runtime_config().max_threads;
    const size_t m4 = M / 4;
#if defined(_OPENMP)
    const bool allow_omp = (cfg_max_t != 1);
    const bool use_omp = allow_omp && (M >= 64 &&
                          M <= static_cast<size_t>(std::numeric_limits<std::ptrdiff_t>::max()) &&
                          K > 0 && M >= 65536 / K);
    const int phys_cores = std::max(1, ::XK_get_active_profile().hw.physical_cores);
    const int auto_t = std::max(1, std::min(omp_get_max_threads(), phys_cores));
    const int nth = (cfg_max_t > 1) ? std::min(cfg_max_t, omp_get_max_threads()) : auto_t;
    const std::ptrdiff_t m4_signed = static_cast<std::ptrdiff_t>(m4);
#pragma omp parallel for schedule(static) num_threads(nth) if(use_omp)
    for (std::ptrdiff_t b = 0; b < m4_signed; ++b) {
        const size_t i = static_cast<size_t>(b) * 4;
        Gemv4RowsF32(A + i * lda, A + (i + 1) * lda, A + (i + 2) * lda, A + (i + 3) * lda,
                     x, K, alpha, beta, y + i);
    }
#else
    (void)cfg_max_t;
    for (size_t b = 0; b < m4; ++b) {
        const size_t i = b * 4;
        Gemv4RowsF32(A + i * lda, A + (i + 1) * lda, A + (i + 2) * lda, A + (i + 3) * lda,
                     x, K, alpha, beta, y + i);
    }
#endif
    for (size_t i = m4 * 4; i < M; ++i) {
        const float dot_val = DotImpl(A + i * lda, x, K);
        y[i] = (beta == 0.0f) ? (alpha * dot_val) : (alpha * dot_val + beta * y[i]);
    }
}

void GemvF64(size_t M, size_t K, double alpha, const double* A, size_t lda,
             const double* x, double beta, double* y, int max_threads_override) {
    const int cfg_max_t = (max_threads_override > 0)
                              ? max_threads_override
                              : nvxk::get_runtime_config().max_threads;
#if defined(_OPENMP)
    const bool allow_omp = (cfg_max_t != 1);
    const bool use_omp = allow_omp && (M >= 64 &&
                          M <= static_cast<size_t>(std::numeric_limits<std::ptrdiff_t>::max()) &&
                          K > 0 && M >= 65536 / K);
    const int phys_cores = std::max(1, ::XK_get_active_profile().hw.physical_cores);
    const int auto_t = std::max(1, std::min(omp_get_max_threads(), phys_cores));
    const int nth = (cfg_max_t > 1) ? std::min(cfg_max_t, omp_get_max_threads()) : auto_t;
    const std::ptrdiff_t m_signed = static_cast<std::ptrdiff_t>(M);
#pragma omp parallel for schedule(static) num_threads(nth) if(use_omp)
    for (std::ptrdiff_t i_s = 0; i_s < m_signed; ++i_s) {
        const size_t i = static_cast<size_t>(i_s);
        const double dot_val = DotImpl(A + i * lda, x, K);
        y[i] = (beta == 0.0) ? (alpha * dot_val) : (alpha * dot_val + beta * y[i]);
    }
#else
    (void)cfg_max_t;
    for (size_t i = 0; i < M; ++i) {
        const double dot_val = DotImpl(A + i * lda, x, K);
        y[i] = (beta == 0.0) ? (alpha * dot_val) : (alpha * dot_val + beta * y[i]);
    }
#endif
}

}  // namespace HWY_NAMESPACE
}  // namespace simd
}  // namespace nvxk
HWY_AFTER_NAMESPACE();

#endif  // NVXK_HIGHWAY_KERNELS_INL_H_