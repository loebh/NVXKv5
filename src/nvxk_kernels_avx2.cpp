#include "nvxk_internal.h"
#include <algorithm>
#include <cstring>
#include <vector>

#if defined(_OPENMP)
#include <omp.h>
#endif

#if !defined(XK_FORCE_SCALAR_FALLBACK) && \
    (defined(__GNUC__) || defined(__clang__)) && \
    (defined(__i386__) || defined(__x86_64__))
#define XK_ENABLE_X86_AVX2_DISPATCH 1
#include <immintrin.h>
#define XK_TARGET_AVX2 __attribute__((target("avx2")))
#define XK_TARGET_AVX2_FMA __attribute__((target("avx2,fma")))
#else
#define XK_ENABLE_X86_AVX2_DISPATCH 0
#define XK_TARGET_AVX2
#define XK_TARGET_AVX2_FMA
#endif

#if XK_ENABLE_X86_AVX2_DISPATCH && defined(__x86_64__) && \
    (defined(__GNUC__) || defined(__clang__))
#define XK_ENABLE_X86_64_ASM_KERNEL 1
#else
#define XK_ENABLE_X86_64_ASM_KERNEL 0
#endif

#if defined(__GNUC__) || defined(__clang__)
#define XK_RESTRICT __restrict__
#define XK_ALWAYS_INLINE __attribute__((always_inline)) inline
#elif defined(_MSC_VER)
#define XK_RESTRICT __restrict
#define XK_ALWAYS_INLINE __forceinline
#else
#define XK_RESTRICT
#define XK_ALWAYS_INLINE inline
#endif

bool XK_has_avx2_fma() {
#if XK_ENABLE_X86_AVX2_DISPATCH
    static const bool supported = []() {
        __builtin_cpu_init();
        return (__builtin_cpu_supports("avx2") != 0) &&
               (__builtin_cpu_supports("fma") != 0);
    }();
    return supported;
#else
    return false;
#endif
}

bool XK_has_avx2_asm_kernel() {
#if XK_ENABLE_X86_64_ASM_KERNEL
    return XK_has_avx2_fma();
#else
    return false;
#endif
}

namespace xk_internal {

static inline bool can_double_buffer_b_panel(size_t elem_size,
                                             size_t b_slot_elems,
                                             size_t a_need_per_thread,
                                             int thread_count,
                                             size_t budget_bytes) {
    if (thread_count <= 1 || b_slot_elems == 0) return false;
    const size_t align_elems = (elem_size >= 64) ? 1 : (64 / elem_size);
    const size_t a_slot = xk_detail::checked_round_up(a_need_per_thread, align_elems);
    if (b_slot_elems > std::numeric_limits<size_t>::max() / 2) return false;
    const size_t b2_elems = b_slot_elems * 2;
    if (b2_elems > std::numeric_limits<size_t>::max() / elem_size) return false;
    const size_t b2_bytes = b2_elems * elem_size;
    if (a_slot > std::numeric_limits<size_t>::max() / static_cast<size_t>(thread_count)) return false;
    const size_t a_total_elems = a_slot * static_cast<size_t>(thread_count);
    if (a_total_elems > std::numeric_limits<size_t>::max() / elem_size) return false;
    const size_t a_bytes = a_total_elems * elem_size;
    if (budget_bytes == 0) return true;
    return b2_bytes <= budget_bytes && a_bytes <= (budget_bytes - b2_bytes);
}


bool has_avx2_only() {
#if XK_ENABLE_X86_AVX2_DISPATCH
    static const bool supported = []() {
        __builtin_cpu_init();
        return __builtin_cpu_supports("avx2") != 0;
    }();
    return supported;
#else
    return false;
#endif
}

#if XK_ENABLE_X86_AVX2_DISPATCH

static XK_TARGET_AVX2 void vector_add_avx2_f32_impl(
    const float* XK_RESTRICT a, const float* XK_RESTRICT b,
    float* XK_RESTRICT c, size_t n) {
    size_t i = 0;
    for (; i + 31 < n; i += 32) {
        _mm256_storeu_ps(&c[i + 0],  _mm256_add_ps(_mm256_loadu_ps(&a[i + 0]),  _mm256_loadu_ps(&b[i + 0])));
        _mm256_storeu_ps(&c[i + 8],  _mm256_add_ps(_mm256_loadu_ps(&a[i + 8]),  _mm256_loadu_ps(&b[i + 8])));
        _mm256_storeu_ps(&c[i + 16], _mm256_add_ps(_mm256_loadu_ps(&a[i + 16]), _mm256_loadu_ps(&b[i + 16])));
        _mm256_storeu_ps(&c[i + 24], _mm256_add_ps(_mm256_loadu_ps(&a[i + 24]), _mm256_loadu_ps(&b[i + 24])));
    }
    for (; i + 7 < n; i += 8) {
        _mm256_storeu_ps(&c[i], _mm256_add_ps(_mm256_loadu_ps(&a[i]), _mm256_loadu_ps(&b[i])));
    }
    for (; i < n; ++i) c[i] = a[i] + b[i];
}

static XK_TARGET_AVX2 void vector_add_avx2_f64_impl(
    const double* XK_RESTRICT a, const double* XK_RESTRICT b,
    double* XK_RESTRICT c, size_t n) {
    size_t i = 0;
    for (; i + 15 < n; i += 16) {
        _mm256_storeu_pd(&c[i + 0],  _mm256_add_pd(_mm256_loadu_pd(&a[i + 0]),  _mm256_loadu_pd(&b[i + 0])));
        _mm256_storeu_pd(&c[i + 4],  _mm256_add_pd(_mm256_loadu_pd(&a[i + 4]),  _mm256_loadu_pd(&b[i + 4])));
        _mm256_storeu_pd(&c[i + 8],  _mm256_add_pd(_mm256_loadu_pd(&a[i + 8]),  _mm256_loadu_pd(&b[i + 8])));
        _mm256_storeu_pd(&c[i + 12], _mm256_add_pd(_mm256_loadu_pd(&a[i + 12]), _mm256_loadu_pd(&b[i + 12])));
    }
    for (; i + 3 < n; i += 4) {
        _mm256_storeu_pd(&c[i], _mm256_add_pd(_mm256_loadu_pd(&a[i]), _mm256_loadu_pd(&b[i])));
    }
    for (; i < n; ++i) c[i] = a[i] + b[i];
}

// ============================================================================
// Fused Epilogue (bias + activation) on a C tile
// ============================================================================
// Vectorized exp(x) via range reduction + Cephes polynomial (~2 ulp f32).
static XK_TARGET_AVX2_FMA inline __m256 exp256_ps(__m256 x) {
    x = _mm256_min_ps(_mm256_max_ps(x, _mm256_set1_ps(-88.0f)),
                      _mm256_set1_ps(88.0f));
    const __m256 fx = _mm256_floor_ps(
        _mm256_fmadd_ps(x, _mm256_set1_ps(1.44269504088896341f),
                        _mm256_set1_ps(0.5f)));
    const __m256 r = _mm256_fnmadd_ps(fx, _mm256_set1_ps(0.6931471805599453f), x);
    __m256 y = _mm256_set1_ps(1.9875691500e-4f);
    y = _mm256_fmadd_ps(y, r, _mm256_set1_ps(1.3981999507e-3f));
    y = _mm256_fmadd_ps(y, r, _mm256_set1_ps(8.3334519073e-3f));
    y = _mm256_fmadd_ps(y, r, _mm256_set1_ps(4.1665795894e-2f));
    y = _mm256_fmadd_ps(y, r, _mm256_set1_ps(1.6666665459e-1f));
    y = _mm256_fmadd_ps(y, r, _mm256_set1_ps(5.0000001201e-1f));
    y = _mm256_fmadd_ps(y, r, _mm256_set1_ps(1.0f));
    y = _mm256_fmadd_ps(y, r, _mm256_set1_ps(1.0f));
    const __m256i e = _mm256_cvtps_epi32(fx);
    const __m256 pow2 = _mm256_castsi256_ps(
        _mm256_slli_epi32(_mm256_add_epi32(e, _mm256_set1_epi32(127)), 23));
    return _mm256_mul_ps(y, pow2);
}

// tanh(x) = sign(x) * (2 / (1 + exp(-2|x|)) - 1), stable for |x| large.
static XK_TARGET_AVX2_FMA inline __m256 tanh256_ps(__m256 x) {
    const __m256 ax = _mm256_andnot_ps(_mm256_set1_ps(-0.0f), x);
    const __m256 e = exp256_ps(_mm256_mul_ps(_mm256_set1_ps(-2.0f), ax));
    const __m256 t = _mm256_sub_ps(
        _mm256_div_ps(_mm256_set1_ps(2.0f), _mm256_add_ps(_mm256_set1_ps(1.0f), e)),
        _mm256_set1_ps(1.0f));
    return _mm256_or_ps(t, _mm256_and_ps(x, _mm256_set1_ps(-0.0f)));
}

static XK_TARGET_AVX2_FMA inline __m256 epilogue_act_avx2_f32(__m256 v,
                                                             XK_EpilogueOp op) {
    switch (op) {
        case XK_EpilogueOp::Relu:
            return _mm256_max_ps(v, _mm256_setzero_ps());
        case XK_EpilogueOp::Gelu: {
            // Same tanh approximation as the Highway backend.
            const __m256 v3 = _mm256_mul_ps(_mm256_mul_ps(v, v), v);
            const __m256 inner = _mm256_mul_ps(
                _mm256_set1_ps(0.7978845608028654f),
                _mm256_fmadd_ps(_mm256_set1_ps(0.044715f), v3, v));
            return _mm256_mul_ps(
                _mm256_mul_ps(_mm256_set1_ps(0.5f), v),
                _mm256_add_ps(_mm256_set1_ps(1.0f), tanh256_ps(inner)));
        }
        case XK_EpilogueOp::Silu: {
            const __m256 e = exp256_ps(_mm256_sub_ps(_mm256_setzero_ps(), v));
            return _mm256_div_ps(v, _mm256_add_ps(_mm256_set1_ps(1.0f), e));
        }
        default:
            return v;
    }
}

static XK_TARGET_AVX2_FMA void apply_epilogue_tile_avx2_f32(
    float* C, size_t ldc, size_t rows, size_t cols,
    const XK_EpilogueDesc<float>& epi, size_t row0, size_t col0) {
    const __m256 vscale = _mm256_set1_ps(epi.scale);
    for (size_t r = 0; r < rows; ++r) {
        float* row = C + r * ldc;
        const __m256 vbrow = _mm256_set1_ps(
            epi.bias_mode == XK_BiasMode::Row ? epi.bias[row0 + r] : 0.0f);
        size_t j = 0;
        if (epi.bias_mode == XK_BiasMode::Col) {
            for (; j + 7 < cols; j += 8) {
                const __m256 v = _mm256_fmadd_ps(
                    _mm256_loadu_ps(row + j), vscale,
                    _mm256_loadu_ps(epi.bias + col0 + j));
                _mm256_storeu_ps(row + j, epilogue_act_avx2_f32(v, epi.op));
            }
        } else if (epi.bias_mode == XK_BiasMode::Row) {
            for (; j + 7 < cols; j += 8) {
                const __m256 v = _mm256_fmadd_ps(
                    _mm256_loadu_ps(row + j), vscale, vbrow);
                _mm256_storeu_ps(row + j, epilogue_act_avx2_f32(v, epi.op));
            }
        } else {
            for (; j + 7 < cols; j += 8) {
                const __m256 v = _mm256_mul_ps(_mm256_loadu_ps(row + j), vscale);
                _mm256_storeu_ps(row + j, epilogue_act_avx2_f32(v, epi.op));
            }
        }
        for (; j < cols; ++j) {
            float v = row[j] * epi.scale;
            if (epi.bias_mode == XK_BiasMode::Col) v += epi.bias[col0 + j];
            else if (epi.bias_mode == XK_BiasMode::Row) v += epi.bias[row0 + r];
            row[j] = epilogue_activate<float>(v, epi.op);
        }
    }
}

static XK_TARGET_AVX2_FMA void apply_epilogue_tile_avx2_f64(
    double* C, size_t ldc, size_t rows, size_t cols,
    const XK_EpilogueDesc<double>& epi, size_t row0, size_t col0) {
    const __m256d vscale = _mm256_set1_pd(epi.scale);
    const __m256d vzero = _mm256_setzero_pd();
    for (size_t r = 0; r < rows; ++r) {
        double* row = C + r * ldc;
        const double brow =
            (epi.bias_mode == XK_BiasMode::Row) ? epi.bias[row0 + r] : 0.0;
        const __m256d vbrow = _mm256_set1_pd(brow);
        size_t j = 0;
        if (epi.bias_mode == XK_BiasMode::Col) {
            for (; j + 3 < cols; j += 4) {
                _mm256_storeu_pd(
                    row + j,
                    _mm256_fmadd_pd(_mm256_loadu_pd(row + j), vscale,
                                    _mm256_loadu_pd(epi.bias + col0 + j)));
            }
        } else if (epi.bias_mode == XK_BiasMode::Row) {
            for (; j + 3 < cols; j += 4) {
                _mm256_storeu_pd(
                    row + j,
                    _mm256_fmadd_pd(_mm256_loadu_pd(row + j), vscale, vbrow));
            }
        } else {
            for (; j + 3 < cols; j += 4) {
                _mm256_storeu_pd(
                    row + j,
                    _mm256_mul_pd(_mm256_loadu_pd(row + j), vscale));
            }
        }
        for (; j < cols; ++j) {
            double v = row[j] * epi.scale;
            if (epi.bias_mode == XK_BiasMode::Col) v += epi.bias[col0 + j];
            else if (epi.bias_mode == XK_BiasMode::Row) v += brow;
            row[j] = v;
        }
        switch (epi.op) {
            case XK_EpilogueOp::Relu:
                j = 0;
                for (; j + 3 < cols; j += 4) {
                    _mm256_storeu_pd(
                        row + j,
                        _mm256_max_pd(_mm256_loadu_pd(row + j), vzero));
                }
                for (; j < cols; ++j) row[j] = row[j] > 0.0 ? row[j] : 0.0;
                break;
            case XK_EpilogueOp::Gelu:
                for (size_t jj = 0; jj < cols; ++jj) {
                    const double v = row[jj];
                    row[jj] = 0.5 * v *
                              (1.0 + std::tanh(0.7978845608028654 *
                                               (v + 0.044715 * v * v * v)));
                }
                break;
            case XK_EpilogueOp::Silu:
                for (size_t jj = 0; jj < cols; ++jj) {
                    row[jj] = row[jj] / (1.0 + std::exp(-row[jj]));
                }
                break;
            default:
                break;
        }
    }
}


// ============================================================================
// SIMD-Accelerated Panel Packing (f32)
// ============================================================================
static XK_TARGET_AVX2_FMA void pack_a_panel_6_f32(
    size_t mr, size_t kc, const float* XK_RESTRICT A, size_t lda,
    float* XK_RESTRICT A_packed) {
    if (mr == 6) {
        const float* a0 = A;
        const float* a1 = A + lda;
        const float* a2 = A + 2 * lda;
        const float* a3 = A + 3 * lda;
        const float* a4 = A + 4 * lda;
        const float* a5 = A + 5 * lda;
        size_t k = 0;
        for (; k + 7 < kc; k += 8) {
            __m256 r0 = _mm256_loadu_ps(a0 + k);
            __m256 r1 = _mm256_loadu_ps(a1 + k);
            __m256 r2 = _mm256_loadu_ps(a2 + k);
            __m256 r3 = _mm256_loadu_ps(a3 + k);
            __m256 t0 = _mm256_unpacklo_ps(r0, r1);
            __m256 t1 = _mm256_unpackhi_ps(r0, r1);
            __m256 t2 = _mm256_unpacklo_ps(r2, r3);
            __m256 t3 = _mm256_unpackhi_ps(r2, r3);
            __m256 c04 = _mm256_shuffle_ps(t0, t2, _MM_SHUFFLE(1, 0, 1, 0));
            __m256 c15 = _mm256_shuffle_ps(t0, t2, _MM_SHUFFLE(3, 2, 3, 2));
            __m256 c26 = _mm256_shuffle_ps(t1, t3, _MM_SHUFFLE(1, 0, 1, 0));
            __m256 c37 = _mm256_shuffle_ps(t1, t3, _MM_SHUFFLE(3, 2, 3, 2));

            __m256 r4 = _mm256_loadu_ps(a4 + k);
            __m256 r5 = _mm256_loadu_ps(a5 + k);
            __m256 lo45 = _mm256_unpacklo_ps(r4, r5);
            __m256 hi45 = _mm256_unpackhi_ps(r4, r5);

            __m128 lo45_0 = _mm256_castps256_ps128(lo45);
            __m128 hi45_0 = _mm256_castps256_ps128(hi45);
            _mm_storeu_ps(A_packed + 0, _mm256_castps256_ps128(c04));
            _mm_storel_pi(reinterpret_cast<__m64*>(A_packed + 4), lo45_0);
            _mm_storeu_ps(A_packed + 6, _mm256_castps256_ps128(c15));
            _mm_storeh_pi(reinterpret_cast<__m64*>(A_packed + 10), lo45_0);
            _mm_storeu_ps(A_packed + 12, _mm256_castps256_ps128(c26));
            _mm_storel_pi(reinterpret_cast<__m64*>(A_packed + 16), hi45_0);
            _mm_storeu_ps(A_packed + 18, _mm256_castps256_ps128(c37));
            _mm_storeh_pi(reinterpret_cast<__m64*>(A_packed + 22), hi45_0);

            __m128 lo45_1 = _mm256_extractf128_ps(lo45, 1);
            __m128 hi45_1 = _mm256_extractf128_ps(hi45, 1);
            _mm_storeu_ps(A_packed + 24, _mm256_extractf128_ps(c04, 1));
            _mm_storel_pi(reinterpret_cast<__m64*>(A_packed + 28), lo45_1);
            _mm_storeu_ps(A_packed + 30, _mm256_extractf128_ps(c15, 1));
            _mm_storeh_pi(reinterpret_cast<__m64*>(A_packed + 34), lo45_1);
            _mm_storeu_ps(A_packed + 36, _mm256_extractf128_ps(c26, 1));
            _mm_storel_pi(reinterpret_cast<__m64*>(A_packed + 40), hi45_1);
            _mm_storeu_ps(A_packed + 42, _mm256_extractf128_ps(c37, 1));
            _mm_storeh_pi(reinterpret_cast<__m64*>(A_packed + 46), hi45_1);

            A_packed += 48;
        }
        for (; k + 3 < kc; k += 4) {
            __m128 r0 = _mm_loadu_ps(a0 + k);
            __m128 r1 = _mm_loadu_ps(a1 + k);
            __m128 r2 = _mm_loadu_ps(a2 + k);
            __m128 r3 = _mm_loadu_ps(a3 + k);
            _MM_TRANSPOSE4_PS(r0, r1, r2, r3);

            __m128 r4 = _mm_loadu_ps(a4 + k);
            __m128 r5 = _mm_loadu_ps(a5 + k);
            __m128 lo45 = _mm_unpacklo_ps(r4, r5);  // [a4[0], a5[0], a4[1], a5[1]]
            __m128 hi45 = _mm_unpackhi_ps(r4, r5);  // [a4[2], a5[2], a4[3], a5[3]]

            _mm_storeu_ps(A_packed + 0, r0);
            _mm_storel_pi(reinterpret_cast<__m64*>(A_packed + 4), lo45);

            _mm_storeu_ps(A_packed + 6, r1);
            _mm_storeh_pi(reinterpret_cast<__m64*>(A_packed + 10), lo45);

            _mm_storeu_ps(A_packed + 12, r2);
            _mm_storel_pi(reinterpret_cast<__m64*>(A_packed + 16), hi45);

            _mm_storeu_ps(A_packed + 18, r3);
            _mm_storeh_pi(reinterpret_cast<__m64*>(A_packed + 22), hi45);

            A_packed += 24;
        }
        for (; k < kc; ++k) {
            A_packed[0] = a0[k];
            A_packed[1] = a1[k];
            A_packed[2] = a2[k];
            A_packed[3] = a3[k];
            A_packed[4] = a4[k];
            A_packed[5] = a5[k];
            A_packed += 6;
        }
    } else {
        for (size_t k = 0; k < kc; ++k) {
            for (size_t r = 0; r < mr; ++r) A_packed[r] = A[r * lda + k];
            for (size_t r = mr; r < 6; ++r) A_packed[r] = 0.0f;
            A_packed += 6;
        }
    }
}

static XK_TARGET_AVX2_FMA void pack_b_slab_16_f32(
    size_t kc, size_t nr, const float* XK_RESTRICT B, size_t ldb,
    float* XK_RESTRICT B_packed) {
    if (nr == 16) {
        size_t k = 0;
        for (; k + 3 < kc; k += 4) {
            const float* b0p = &B[(k + 0) * ldb];
            const float* b1p = &B[(k + 1) * ldb];
            const float* b2p = &B[(k + 2) * ldb];
            const float* b3p = &B[(k + 3) * ldb];
            _mm256_store_ps(B_packed + 0,  _mm256_loadu_ps(b0p));
            _mm256_store_ps(B_packed + 8,  _mm256_loadu_ps(b0p + 8));
            _mm256_store_ps(B_packed + 16, _mm256_loadu_ps(b1p));
            _mm256_store_ps(B_packed + 24, _mm256_loadu_ps(b1p + 8));
            _mm256_store_ps(B_packed + 32, _mm256_loadu_ps(b2p));
            _mm256_store_ps(B_packed + 40, _mm256_loadu_ps(b2p + 8));
            _mm256_store_ps(B_packed + 48, _mm256_loadu_ps(b3p));
            _mm256_store_ps(B_packed + 56, _mm256_loadu_ps(b3p + 8));
            B_packed += 64;
        }
        for (; k < kc; ++k) {
            const float* bp = &B[k * ldb];
            _mm256_store_ps(B_packed + 0, _mm256_loadu_ps(bp));
            _mm256_store_ps(B_packed + 8, _mm256_loadu_ps(bp + 8));
            B_packed += 16;
        }
    } else {
        for (size_t k = 0; k < kc; ++k) {
            for (size_t c = 0; c < nr; ++c) B_packed[c] = B[k * ldb + c];
            for (size_t c = nr; c < 16; ++c) B_packed[c] = 0.0f;
            B_packed += 16;
        }
    }
}

// ============================================================================
// Optimized 6x16 f32 Microkernel (4x K-unrolled, dual-broadcast, prefetch)
// ============================================================================
#define XK_FMA_STEP_6x16_F32(ap, bp)                      \
    do {                                                  \
        const __m256 b0 = _mm256_load_ps((bp) + 0);       \
        const __m256 b1 = _mm256_load_ps((bp) + 8);       \
        __m256 a0 = _mm256_broadcast_ss((ap) + 0);        \
        c00 = _mm256_fmadd_ps(a0, b0, c00);               \
        c01 = _mm256_fmadd_ps(a0, b1, c01);               \
        a0 = _mm256_broadcast_ss((ap) + 1);               \
        c10 = _mm256_fmadd_ps(a0, b0, c10);               \
        c11 = _mm256_fmadd_ps(a0, b1, c11);               \
        a0 = _mm256_broadcast_ss((ap) + 2);               \
        c20 = _mm256_fmadd_ps(a0, b0, c20);               \
        c21 = _mm256_fmadd_ps(a0, b1, c21);               \
        a0 = _mm256_broadcast_ss((ap) + 3);               \
        c30 = _mm256_fmadd_ps(a0, b0, c30);               \
        c31 = _mm256_fmadd_ps(a0, b1, c31);               \
        a0 = _mm256_broadcast_ss((ap) + 4);               \
        c40 = _mm256_fmadd_ps(a0, b0, c40);               \
        c41 = _mm256_fmadd_ps(a0, b1, c41);               \
        a0 = _mm256_broadcast_ss((ap) + 5);               \
        c50 = _mm256_fmadd_ps(a0, b0, c50);               \
        c51 = _mm256_fmadd_ps(a0, b1, c51);               \
    } while (0)

static XK_TARGET_AVX2_FMA void micro_6x16_full_f32(
    size_t kc, bool init_c,
    const float* XK_RESTRICT A_packed,
    const float* XK_RESTRICT B_packed,
    float* XK_RESTRICT C, size_t ldc) {
    __m256 c00, c01, c10, c11, c20, c21, c30, c31, c40, c41, c50, c51;

    if (init_c) {
        c00 = _mm256_setzero_ps(); c01 = _mm256_setzero_ps();
        c10 = _mm256_setzero_ps(); c11 = _mm256_setzero_ps();
        c20 = _mm256_setzero_ps(); c21 = _mm256_setzero_ps();
        c30 = _mm256_setzero_ps(); c31 = _mm256_setzero_ps();
        c40 = _mm256_setzero_ps(); c41 = _mm256_setzero_ps();
        c50 = _mm256_setzero_ps(); c51 = _mm256_setzero_ps();
    } else {
        c00 = _mm256_loadu_ps(&C[0 * ldc]); c01 = _mm256_loadu_ps(&C[0 * ldc + 8]);
        c10 = _mm256_loadu_ps(&C[1 * ldc]); c11 = _mm256_loadu_ps(&C[1 * ldc + 8]);
        c20 = _mm256_loadu_ps(&C[2 * ldc]); c21 = _mm256_loadu_ps(&C[2 * ldc + 8]);
        c30 = _mm256_loadu_ps(&C[3 * ldc]); c31 = _mm256_loadu_ps(&C[3 * ldc + 8]);
        c40 = _mm256_loadu_ps(&C[4 * ldc]); c41 = _mm256_loadu_ps(&C[4 * ldc + 8]);
        c50 = _mm256_loadu_ps(&C[5 * ldc]); c51 = _mm256_loadu_ps(&C[5 * ldc + 8]);
    }

    size_t k = 0;
    for (; k + 3 < kc; k += 4) {

        XK_FMA_STEP_6x16_F32(A_packed + 0,  B_packed + 0);
        XK_FMA_STEP_6x16_F32(A_packed + 6,  B_packed + 16);
        XK_FMA_STEP_6x16_F32(A_packed + 12, B_packed + 32);
        XK_FMA_STEP_6x16_F32(A_packed + 18, B_packed + 48);

        A_packed += 24;
        B_packed += 64;
    }
    for (; k < kc; ++k) {
        XK_FMA_STEP_6x16_F32(A_packed, B_packed);
        A_packed += 6;
        B_packed += 16;
    }

    _mm256_storeu_ps(&C[0 * ldc], c00); _mm256_storeu_ps(&C[0 * ldc + 8], c01);
    _mm256_storeu_ps(&C[1 * ldc], c10); _mm256_storeu_ps(&C[1 * ldc + 8], c11);
    _mm256_storeu_ps(&C[2 * ldc], c20); _mm256_storeu_ps(&C[2 * ldc + 8], c21);
    _mm256_storeu_ps(&C[3 * ldc], c30); _mm256_storeu_ps(&C[3 * ldc + 8], c31);
    _mm256_storeu_ps(&C[4 * ldc], c40); _mm256_storeu_ps(&C[4 * ldc + 8], c41);
    _mm256_storeu_ps(&C[5 * ldc], c50); _mm256_storeu_ps(&C[5 * ldc + 8], c51);
}

static XK_TARGET_AVX2_FMA void micro_6x16_edge_f32(
    size_t kc, bool init_c,
    const float* XK_RESTRICT A_packed,
    const float* XK_RESTRICT B_packed,
    float* XK_RESTRICT C, size_t ldc,
    size_t mr, size_t nr) {
    __m256 c00, c01, c10, c11, c20, c21, c30, c31, c40, c41, c50, c51;

    if (init_c) {
        c00 = _mm256_setzero_ps(); c01 = _mm256_setzero_ps();
        c10 = _mm256_setzero_ps(); c11 = _mm256_setzero_ps();
        c20 = _mm256_setzero_ps(); c21 = _mm256_setzero_ps();
        c30 = _mm256_setzero_ps(); c31 = _mm256_setzero_ps();
        c40 = _mm256_setzero_ps(); c41 = _mm256_setzero_ps();
        c50 = _mm256_setzero_ps(); c51 = _mm256_setzero_ps();
    } else {
        alignas(32) static const int32_t kMaskTable[24] = {
            -1,-1,-1,-1,-1,-1,-1,-1,
            -1,-1,-1,-1,-1,-1,-1,-1,
             0, 0, 0, 0, 0, 0, 0, 0
        };
        const size_t nr_lo = (nr >= 8) ? 8 : nr;
        const size_t nr_hi = (nr > 8) ? (nr - 8) : 0;
        const __m256i m0 = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(kMaskTable + 16 - nr_lo));
        const __m256i m1 = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(kMaskTable + 16 - nr_hi));
        c00 = (mr > 0) ? _mm256_maskload_ps(&C[0 * ldc], m0) : _mm256_setzero_ps();
        c01 = (mr > 0 && nr_hi) ? _mm256_maskload_ps(&C[0 * ldc + 8], m1) : _mm256_setzero_ps();
        c10 = (mr > 1) ? _mm256_maskload_ps(&C[1 * ldc], m0) : _mm256_setzero_ps();
        c11 = (mr > 1 && nr_hi) ? _mm256_maskload_ps(&C[1 * ldc + 8], m1) : _mm256_setzero_ps();
        c20 = (mr > 2) ? _mm256_maskload_ps(&C[2 * ldc], m0) : _mm256_setzero_ps();
        c21 = (mr > 2 && nr_hi) ? _mm256_maskload_ps(&C[2 * ldc + 8], m1) : _mm256_setzero_ps();
        c30 = (mr > 3) ? _mm256_maskload_ps(&C[3 * ldc], m0) : _mm256_setzero_ps();
        c31 = (mr > 3 && nr_hi) ? _mm256_maskload_ps(&C[3 * ldc + 8], m1) : _mm256_setzero_ps();
        c40 = (mr > 4) ? _mm256_maskload_ps(&C[4 * ldc], m0) : _mm256_setzero_ps();
        c41 = (mr > 4 && nr_hi) ? _mm256_maskload_ps(&C[4 * ldc + 8], m1) : _mm256_setzero_ps();
        c50 = (mr > 5) ? _mm256_maskload_ps(&C[5 * ldc], m0) : _mm256_setzero_ps();
        c51 = (mr > 5 && nr_hi) ? _mm256_maskload_ps(&C[5 * ldc + 8], m1) : _mm256_setzero_ps();
    }

    size_t k = 0;
    for (; k + 3 < kc; k += 4) {
        XK_FMA_STEP_6x16_F32(A_packed + 0,  B_packed + 0);
        XK_FMA_STEP_6x16_F32(A_packed + 6,  B_packed + 16);
        XK_FMA_STEP_6x16_F32(A_packed + 12, B_packed + 32);
        XK_FMA_STEP_6x16_F32(A_packed + 18, B_packed + 48);
        A_packed += 24;
        B_packed += 64;
    }
    for (; k < kc; ++k) {
        XK_FMA_STEP_6x16_F32(A_packed, B_packed);
        A_packed += 6;
        B_packed += 16;
    }

    alignas(32) static const int32_t kMaskTableS[24] = {
        -1,-1,-1,-1,-1,-1,-1,-1,
        -1,-1,-1,-1,-1,-1,-1,-1,
         0, 0, 0, 0, 0, 0, 0, 0
    };
    const size_t nr_lo = (nr >= 8) ? 8 : nr;
    const size_t nr_hi = (nr > 8) ? (nr - 8) : 0;
    const __m256i m0 = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(kMaskTableS + 16 - nr_lo));
    const __m256i m1 = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(kMaskTableS + 16 - nr_hi));
    if (mr > 0) { _mm256_maskstore_ps(&C[0 * ldc], m0, c00); if (nr_hi) _mm256_maskstore_ps(&C[0 * ldc + 8], m1, c01); }
    if (mr > 1) { _mm256_maskstore_ps(&C[1 * ldc], m0, c10); if (nr_hi) _mm256_maskstore_ps(&C[1 * ldc + 8], m1, c11); }
    if (mr > 2) { _mm256_maskstore_ps(&C[2 * ldc], m0, c20); if (nr_hi) _mm256_maskstore_ps(&C[2 * ldc + 8], m1, c21); }
    if (mr > 3) { _mm256_maskstore_ps(&C[3 * ldc], m0, c30); if (nr_hi) _mm256_maskstore_ps(&C[3 * ldc + 8], m1, c31); }
    if (mr > 4) { _mm256_maskstore_ps(&C[4 * ldc], m0, c40); if (nr_hi) _mm256_maskstore_ps(&C[4 * ldc + 8], m1, c41); }
    if (mr > 5) { _mm256_maskstore_ps(&C[5 * ldc], m0, c50); if (nr_hi) _mm256_maskstore_ps(&C[5 * ldc + 8], m1, c51); }
}

#undef XK_FMA_STEP_6x16_F32

// ============================================================================
// Experimental Hand-Tuned x86-64 AVX2+FMA Inline Assembly 6x16 Microkernel
// Explicit register allocation: ymm4..ymm15 accumulators, ymm0..ymm1 B,
// ymm2..ymm3 alternating A broadcasts, 4x K-unrolled with software prefetch.
// ============================================================================
#if XK_ENABLE_X86_64_ASM_KERNEL
static XK_TARGET_AVX2_FMA void micro_6x16_full_asm_f32(
    size_t kc, bool init_c,
    const float* XK_RESTRICT A_packed,
    const float* XK_RESTRICT B_packed,
    float* XK_RESTRICT C, size_t ldc) {
    const size_t ldc_bytes = ldc * sizeof(float);
    const size_t k_quads = kc >> 2;
    const size_t k_rem = kc & 3;
    const uint64_t init_flag = init_c ? 1ULL : 0ULL;

    if (!init_c) {
        _mm_prefetch(reinterpret_cast<const char*>(C + 0 * ldc), _MM_HINT_T0);
        _mm_prefetch(reinterpret_cast<const char*>(C + 1 * ldc), _MM_HINT_T0);
        _mm_prefetch(reinterpret_cast<const char*>(C + 2 * ldc), _MM_HINT_T0);
        _mm_prefetch(reinterpret_cast<const char*>(C + 3 * ldc), _MM_HINT_T0);
        _mm_prefetch(reinterpret_cast<const char*>(C + 4 * ldc), _MM_HINT_T0);
        _mm_prefetch(reinterpret_cast<const char*>(C + 5 * ldc), _MM_HINT_T0);
    }
    const float* a_ptr = A_packed;
    const float* b_ptr = B_packed;
    float* c_ptr = C;
    size_t cnt = k_quads;
    size_t rem = k_rem;

    __asm__ __volatile__(
        // Load or zero C accumulators (ymm4..ymm15)
        "testq %[init_f], %[init_f]\n\t"
        "jz 1f\n\t"
        "vxorps %%ymm4,  %%ymm4,  %%ymm4\n\t"
        "vxorps %%ymm5,  %%ymm5,  %%ymm5\n\t"
        "vxorps %%ymm6,  %%ymm6,  %%ymm6\n\t"
        "vxorps %%ymm7,  %%ymm7,  %%ymm7\n\t"
        "vxorps %%ymm8,  %%ymm8,  %%ymm8\n\t"
        "vxorps %%ymm9,  %%ymm9,  %%ymm9\n\t"
        "vxorps %%ymm10, %%ymm10, %%ymm10\n\t"
        "vxorps %%ymm11, %%ymm11, %%ymm11\n\t"
        "vxorps %%ymm12, %%ymm12, %%ymm12\n\t"
        "vxorps %%ymm13, %%ymm13, %%ymm13\n\t"
        "vxorps %%ymm14, %%ymm14, %%ymm14\n\t"
        "vxorps %%ymm15, %%ymm15, %%ymm15\n\t"
        "jmp 2f\n\t"
        "1:\n\t"
        "movq %[c], %%rax\n\t"
        "vmovups   (%%rax), %%ymm4\n\t"
        "vmovups 32(%%rax), %%ymm5\n\t"
        "addq %[ldcb], %%rax\n\t"
        "vmovups   (%%rax), %%ymm6\n\t"
        "vmovups 32(%%rax), %%ymm7\n\t"
        "addq %[ldcb], %%rax\n\t"
        "vmovups   (%%rax), %%ymm8\n\t"
        "vmovups 32(%%rax), %%ymm9\n\t"
        "addq %[ldcb], %%rax\n\t"
        "vmovups   (%%rax), %%ymm10\n\t"
        "vmovups 32(%%rax), %%ymm11\n\t"
        "addq %[ldcb], %%rax\n\t"
        "vmovups   (%%rax), %%ymm12\n\t"
        "vmovups 32(%%rax), %%ymm13\n\t"
        "addq %[ldcb], %%rax\n\t"
        "vmovups   (%%rax), %%ymm14\n\t"
        "vmovups 32(%%rax), %%ymm15\n\t"

        // Main 4x K-unrolled loop
        "2:\n\t"
        "testq %[cnt], %[cnt]\n\t"
        "jz 4f\n\t"
        ".p2align 4\n\t"
        "3:\n\t"

        // Software prefetch ahead for L1d/L2 streaming on large K / cold cache
        "prefetcht0 384(%[a])\n\t"
        "prefetcht0 512(%[b])\n\t"
        "prefetcht0 576(%[b])\n\t"

        // k + 0
        "vmovaps    0(%[b]), %%ymm0\n\t"
        "vmovaps   32(%[b]), %%ymm1\n\t"
        "vbroadcastss  0(%[a]), %%ymm2\n\t"
        "vbroadcastss  4(%[a]), %%ymm3\n\t"
        "vfmadd231ps %%ymm0, %%ymm2, %%ymm4\n\t"
        "vfmadd231ps %%ymm1, %%ymm2, %%ymm5\n\t"
        "vbroadcastss  8(%[a]), %%ymm2\n\t"
        "vfmadd231ps %%ymm0, %%ymm3, %%ymm6\n\t"
        "vfmadd231ps %%ymm1, %%ymm3, %%ymm7\n\t"
        "vbroadcastss 12(%[a]), %%ymm3\n\t"
        "vfmadd231ps %%ymm0, %%ymm2, %%ymm8\n\t"
        "vfmadd231ps %%ymm1, %%ymm2, %%ymm9\n\t"
        "vbroadcastss 16(%[a]), %%ymm2\n\t"
        "vfmadd231ps %%ymm0, %%ymm3, %%ymm10\n\t"
        "vfmadd231ps %%ymm1, %%ymm3, %%ymm11\n\t"
        "vbroadcastss 20(%[a]), %%ymm3\n\t"
        "vfmadd231ps %%ymm0, %%ymm2, %%ymm12\n\t"
        "vfmadd231ps %%ymm1, %%ymm2, %%ymm13\n\t"
        "vfmadd231ps %%ymm0, %%ymm3, %%ymm14\n\t"
        "vfmadd231ps %%ymm1, %%ymm3, %%ymm15\n\t"

        // k + 1
        "vmovaps   64(%[b]), %%ymm0\n\t"
        "vmovaps   96(%[b]), %%ymm1\n\t"
        "vbroadcastss 24(%[a]), %%ymm2\n\t"
        "vbroadcastss 28(%[a]), %%ymm3\n\t"
        "vfmadd231ps %%ymm0, %%ymm2, %%ymm4\n\t"
        "vfmadd231ps %%ymm1, %%ymm2, %%ymm5\n\t"
        "vbroadcastss 32(%[a]), %%ymm2\n\t"
        "vfmadd231ps %%ymm0, %%ymm3, %%ymm6\n\t"
        "vfmadd231ps %%ymm1, %%ymm3, %%ymm7\n\t"
        "vbroadcastss 36(%[a]), %%ymm3\n\t"
        "vfmadd231ps %%ymm0, %%ymm2, %%ymm8\n\t"
        "vfmadd231ps %%ymm1, %%ymm2, %%ymm9\n\t"
        "vbroadcastss 40(%[a]), %%ymm2\n\t"
        "vfmadd231ps %%ymm0, %%ymm3, %%ymm10\n\t"
        "vfmadd231ps %%ymm1, %%ymm3, %%ymm11\n\t"
        "vbroadcastss 44(%[a]), %%ymm3\n\t"
        "vfmadd231ps %%ymm0, %%ymm2, %%ymm12\n\t"
        "vfmadd231ps %%ymm1, %%ymm2, %%ymm13\n\t"
        "vfmadd231ps %%ymm0, %%ymm3, %%ymm14\n\t"
        "vfmadd231ps %%ymm1, %%ymm3, %%ymm15\n\t"

        // k + 2
        "vmovaps  128(%[b]), %%ymm0\n\t"
        "vmovaps  160(%[b]), %%ymm1\n\t"
        "vbroadcastss 48(%[a]), %%ymm2\n\t"
        "vbroadcastss 52(%[a]), %%ymm3\n\t"
        "vfmadd231ps %%ymm0, %%ymm2, %%ymm4\n\t"
        "vfmadd231ps %%ymm1, %%ymm2, %%ymm5\n\t"
        "vbroadcastss 56(%[a]), %%ymm2\n\t"
        "vfmadd231ps %%ymm0, %%ymm3, %%ymm6\n\t"
        "vfmadd231ps %%ymm1, %%ymm3, %%ymm7\n\t"
        "vbroadcastss 60(%[a]), %%ymm3\n\t"
        "vfmadd231ps %%ymm0, %%ymm2, %%ymm8\n\t"
        "vfmadd231ps %%ymm1, %%ymm2, %%ymm9\n\t"
        "vbroadcastss 64(%[a]), %%ymm2\n\t"
        "vfmadd231ps %%ymm0, %%ymm3, %%ymm10\n\t"
        "vfmadd231ps %%ymm1, %%ymm3, %%ymm11\n\t"
        "vbroadcastss 68(%[a]), %%ymm3\n\t"
        "vfmadd231ps %%ymm0, %%ymm2, %%ymm12\n\t"
        "vfmadd231ps %%ymm1, %%ymm2, %%ymm13\n\t"
        "vfmadd231ps %%ymm0, %%ymm3, %%ymm14\n\t"
        "vfmadd231ps %%ymm1, %%ymm3, %%ymm15\n\t"

        // k + 3
        "vmovaps  192(%[b]), %%ymm0\n\t"
        "vmovaps  224(%[b]), %%ymm1\n\t"
        "vbroadcastss 72(%[a]), %%ymm2\n\t"
        "vbroadcastss 76(%[a]), %%ymm3\n\t"
        "vfmadd231ps %%ymm0, %%ymm2, %%ymm4\n\t"
        "vfmadd231ps %%ymm1, %%ymm2, %%ymm5\n\t"
        "vbroadcastss 80(%[a]), %%ymm2\n\t"
        "vfmadd231ps %%ymm0, %%ymm3, %%ymm6\n\t"
        "vfmadd231ps %%ymm1, %%ymm3, %%ymm7\n\t"
        "vbroadcastss 84(%[a]), %%ymm3\n\t"
        "vfmadd231ps %%ymm0, %%ymm2, %%ymm8\n\t"
        "vfmadd231ps %%ymm1, %%ymm2, %%ymm9\n\t"
        "vbroadcastss 88(%[a]), %%ymm2\n\t"
        "vfmadd231ps %%ymm0, %%ymm3, %%ymm10\n\t"
        "vfmadd231ps %%ymm1, %%ymm3, %%ymm11\n\t"
        "vbroadcastss 92(%[a]), %%ymm3\n\t"
        "vfmadd231ps %%ymm0, %%ymm2, %%ymm12\n\t"
        "vfmadd231ps %%ymm1, %%ymm2, %%ymm13\n\t"
        "vfmadd231ps %%ymm0, %%ymm3, %%ymm14\n\t"
        "vfmadd231ps %%ymm1, %%ymm3, %%ymm15\n\t"

        "addq $96,  %[a]\n\t"
        "addq $256, %[b]\n\t"
        "decq %[cnt]\n\t"
        "jnz 3b\n\t"

        // Remainder loop (0..3)
        "4:\n\t"
        "testq %[rem], %[rem]\n\t"
        "jz 6f\n\t"
        "5:\n\t"
        "vmovaps   0(%[b]), %%ymm0\n\t"
        "vmovaps  32(%[b]), %%ymm1\n\t"
        "vbroadcastss  0(%[a]), %%ymm2\n\t"
        "vbroadcastss  4(%[a]), %%ymm3\n\t"
        "vfmadd231ps %%ymm0, %%ymm2, %%ymm4\n\t"
        "vfmadd231ps %%ymm1, %%ymm2, %%ymm5\n\t"
        "vbroadcastss  8(%[a]), %%ymm2\n\t"
        "vfmadd231ps %%ymm0, %%ymm3, %%ymm6\n\t"
        "vfmadd231ps %%ymm1, %%ymm3, %%ymm7\n\t"
        "vbroadcastss 12(%[a]), %%ymm3\n\t"
        "vfmadd231ps %%ymm0, %%ymm2, %%ymm8\n\t"
        "vfmadd231ps %%ymm1, %%ymm2, %%ymm9\n\t"
        "vbroadcastss 16(%[a]), %%ymm2\n\t"
        "vfmadd231ps %%ymm0, %%ymm3, %%ymm10\n\t"
        "vfmadd231ps %%ymm1, %%ymm3, %%ymm11\n\t"
        "vbroadcastss 20(%[a]), %%ymm3\n\t"
        "vfmadd231ps %%ymm0, %%ymm2, %%ymm12\n\t"
        "vfmadd231ps %%ymm1, %%ymm2, %%ymm13\n\t"
        "vfmadd231ps %%ymm0, %%ymm3, %%ymm14\n\t"
        "vfmadd231ps %%ymm1, %%ymm3, %%ymm15\n\t"
        "addq $24, %[a]\n\t"
        "addq $64, %[b]\n\t"
        "decq %[rem]\n\t"
        "jnz 5b\n\t"

        // Store C accumulators
        "6:\n\t"
        "movq %[c], %%rax\n\t"
        "vmovups %%ymm4,    (%%rax)\n\t"
        "vmovups %%ymm5,  32(%%rax)\n\t"
        "addq %[ldcb], %%rax\n\t"
        "vmovups %%ymm6,    (%%rax)\n\t"
        "vmovups %%ymm7,  32(%%rax)\n\t"
        "addq %[ldcb], %%rax\n\t"
        "vmovups %%ymm8,    (%%rax)\n\t"
        "vmovups %%ymm9,  32(%%rax)\n\t"
        "addq %[ldcb], %%rax\n\t"
        "vmovups %%ymm10,   (%%rax)\n\t"
        "vmovups %%ymm11, 32(%%rax)\n\t"
        "addq %[ldcb], %%rax\n\t"
        "vmovups %%ymm12,   (%%rax)\n\t"
        "vmovups %%ymm13, 32(%%rax)\n\t"
        "addq %[ldcb], %%rax\n\t"
        "vmovups %%ymm14,   (%%rax)\n\t"
        "vmovups %%ymm15, 32(%%rax)\n\t"
        : [a] "+r"(a_ptr), [b] "+r"(b_ptr), [cnt] "+r"(cnt), [rem] "+r"(rem)
        : [c] "r"(c_ptr), [ldcb] "r"(ldc_bytes), [init_f] "r"(init_flag)
        : "rax", "cc", "memory",
          "ymm0", "ymm1", "ymm2", "ymm3",
          "ymm4", "ymm5", "ymm6", "ymm7",
          "ymm8", "ymm9", "ymm10", "ymm11",
          "ymm12", "ymm13", "ymm14", "ymm15");
}
#endif

// ============================================================================
// Avx2GemvRow1: M=1 f32 GEMV micro-kernel (AVX2+FMA, 0 KiB workspace, no packing)
// Register-resident output accumulators (8 YMM = 64 columns per tile) stream B
// row-major along k: each B cache line is consumed exactly once, C is touched
// only once per tile (no load/store in the k loop) and no store-to-load 4K
// aliasing is possible because the k loop performs no stores.
// ============================================================================
static XK_TARGET_AVX2_FMA void gemv_row1_strip_f32(
    const float* XK_RESTRICT A, const float* XK_RESTRICT B, float* XK_RESTRICT C,
    size_t K, size_t N, float alpha, float beta,
    size_t j_begin, size_t j_end) {
    const __m256 valpha = _mm256_set1_ps(alpha);
    const __m256 vbeta = _mm256_set1_ps(beta);
    size_t j = j_begin;
    for (; j + 63 < j_end; j += 64) {
        __m256 c0 = _mm256_setzero_ps(), c1 = _mm256_setzero_ps(),
               c2 = _mm256_setzero_ps(), c3 = _mm256_setzero_ps(),
               c4 = _mm256_setzero_ps(), c5 = _mm256_setzero_ps(),
               c6 = _mm256_setzero_ps(), c7 = _mm256_setzero_ps();
        const float* bp = B + j;
        for (size_t k = 0; k < K; ++k) {
            const __m256 a = _mm256_broadcast_ss(A + k);
            c0 = _mm256_fmadd_ps(a, _mm256_loadu_ps(bp + 0), c0);
            c1 = _mm256_fmadd_ps(a, _mm256_loadu_ps(bp + 8), c1);
            c2 = _mm256_fmadd_ps(a, _mm256_loadu_ps(bp + 16), c2);
            c3 = _mm256_fmadd_ps(a, _mm256_loadu_ps(bp + 24), c3);
            c4 = _mm256_fmadd_ps(a, _mm256_loadu_ps(bp + 32), c4);
            c5 = _mm256_fmadd_ps(a, _mm256_loadu_ps(bp + 40), c5);
            c6 = _mm256_fmadd_ps(a, _mm256_loadu_ps(bp + 48), c6);
            c7 = _mm256_fmadd_ps(a, _mm256_loadu_ps(bp + 56), c7);
            bp += N;
        }
        if (beta == 0.0f) {
            _mm256_storeu_ps(C + j + 0, _mm256_mul_ps(c0, valpha));
            _mm256_storeu_ps(C + j + 8, _mm256_mul_ps(c1, valpha));
            _mm256_storeu_ps(C + j + 16, _mm256_mul_ps(c2, valpha));
            _mm256_storeu_ps(C + j + 24, _mm256_mul_ps(c3, valpha));
            _mm256_storeu_ps(C + j + 32, _mm256_mul_ps(c4, valpha));
            _mm256_storeu_ps(C + j + 40, _mm256_mul_ps(c5, valpha));
            _mm256_storeu_ps(C + j + 48, _mm256_mul_ps(c6, valpha));
            _mm256_storeu_ps(C + j + 56, _mm256_mul_ps(c7, valpha));
        } else {
            _mm256_storeu_ps(C + j + 0, _mm256_fmadd_ps(vbeta, _mm256_loadu_ps(C + j + 0), _mm256_mul_ps(c0, valpha)));
            _mm256_storeu_ps(C + j + 8, _mm256_fmadd_ps(vbeta, _mm256_loadu_ps(C + j + 8), _mm256_mul_ps(c1, valpha)));
            _mm256_storeu_ps(C + j + 16, _mm256_fmadd_ps(vbeta, _mm256_loadu_ps(C + j + 16), _mm256_mul_ps(c2, valpha)));
            _mm256_storeu_ps(C + j + 24, _mm256_fmadd_ps(vbeta, _mm256_loadu_ps(C + j + 24), _mm256_mul_ps(c3, valpha)));
            _mm256_storeu_ps(C + j + 32, _mm256_fmadd_ps(vbeta, _mm256_loadu_ps(C + j + 32), _mm256_mul_ps(c4, valpha)));
            _mm256_storeu_ps(C + j + 40, _mm256_fmadd_ps(vbeta, _mm256_loadu_ps(C + j + 40), _mm256_mul_ps(c5, valpha)));
            _mm256_storeu_ps(C + j + 48, _mm256_fmadd_ps(vbeta, _mm256_loadu_ps(C + j + 48), _mm256_mul_ps(c6, valpha)));
            _mm256_storeu_ps(C + j + 56, _mm256_fmadd_ps(vbeta, _mm256_loadu_ps(C + j + 56), _mm256_mul_ps(c7, valpha)));
        }
    }
    for (; j + 7 < j_end; j += 8) {
        __m256 c0 = _mm256_setzero_ps();
        const float* bp = B + j;
        for (size_t k = 0; k < K; ++k) {
            c0 = _mm256_fmadd_ps(_mm256_broadcast_ss(A + k), _mm256_loadu_ps(bp), c0);
            bp += N;
        }
        c0 = _mm256_mul_ps(c0, valpha);
        if (beta != 0.0f) {
            c0 = _mm256_fmadd_ps(vbeta, _mm256_loadu_ps(C + j), c0);
        }
        _mm256_storeu_ps(C + j, c0);
    }
    for (; j < j_end; ++j) {
        float acc = 0.0f;
        for (size_t k = 0; k < K; ++k) acc += A[k] * B[k * N + j];
        acc *= alpha;
        C[j] = (beta == 0.0f) ? acc : acc + beta * C[j];
    }
}

// ============================================================================
// Zero-Pack Thin-M Streaming AVX2+FMA Kernel (M in 1..4)
// Eliminates 33%-83% wasted FMAs and 100% of packing overhead for GEMV / low-batch.
// ============================================================================
static XK_TARGET_AVX2_FMA void thin_m_strip_f32(
    const float* XK_RESTRICT A, const float* XK_RESTRICT B, float* XK_RESTRICT C,
    size_t M, size_t K, size_t N, size_t j_begin, size_t j_end) {
    // M is 1..4; M=1 uses the register-resident Avx2GemvRow1 kernel,
    // M=2 processes 32 columns per step, M=3..4 24 columns per step.
    if (M == 1) {
        gemv_row1_strip_f32(A, B, C, K, N, 1.0f, 0.0f, j_begin, j_end);
        return;
    }

    if (M == 2) {
        const float* A0 = A;
        const float* A1 = A + K;
        float* C0 = C;
        float* C1 = C + N;
        size_t j = j_begin;
        for (; j + 31 < j_end; j += 32) {
            __m256 c00 = _mm256_setzero_ps(), c01 = _mm256_setzero_ps(),
                   c02 = _mm256_setzero_ps(), c03 = _mm256_setzero_ps();
            __m256 c10 = _mm256_setzero_ps(), c11 = _mm256_setzero_ps(),
                   c12 = _mm256_setzero_ps(), c13 = _mm256_setzero_ps();
            for (size_t k = 0; k < K; ++k) {
                const float* bp = &B[k * N + j];
                const __m256 b0 = _mm256_loadu_ps(bp + 0);
                const __m256 b1 = _mm256_loadu_ps(bp + 8);
                const __m256 b2 = _mm256_loadu_ps(bp + 16);
                const __m256 b3 = _mm256_loadu_ps(bp + 24);
                const __m256 a0 = _mm256_broadcast_ss(&A0[k]);
                const __m256 a1 = _mm256_broadcast_ss(&A1[k]);
                c00 = _mm256_fmadd_ps(a0, b0, c00); c01 = _mm256_fmadd_ps(a0, b1, c01);
                c02 = _mm256_fmadd_ps(a0, b2, c02); c03 = _mm256_fmadd_ps(a0, b3, c03);
                c10 = _mm256_fmadd_ps(a1, b0, c10); c11 = _mm256_fmadd_ps(a1, b1, c11);
                c12 = _mm256_fmadd_ps(a1, b2, c12); c13 = _mm256_fmadd_ps(a1, b3, c13);
            }
            _mm256_storeu_ps(&C0[j + 0], c00); _mm256_storeu_ps(&C0[j + 8], c01);
            _mm256_storeu_ps(&C0[j + 16], c02); _mm256_storeu_ps(&C0[j + 24], c03);
            _mm256_storeu_ps(&C1[j + 0], c10); _mm256_storeu_ps(&C1[j + 8], c11);
            _mm256_storeu_ps(&C1[j + 16], c12); _mm256_storeu_ps(&C1[j + 24], c13);
        }
        for (; j + 7 < j_end; j += 8) {
            __m256 c00 = _mm256_setzero_ps(), c10 = _mm256_setzero_ps();
            for (size_t k = 0; k < K; ++k) {
                const __m256 b0 = _mm256_loadu_ps(&B[k * N + j]);
                c00 = _mm256_fmadd_ps(_mm256_broadcast_ss(&A0[k]), b0, c00);
                c10 = _mm256_fmadd_ps(_mm256_broadcast_ss(&A1[k]), b0, c10);
            }
            _mm256_storeu_ps(&C0[j], c00);
            _mm256_storeu_ps(&C1[j], c10);
        }
        for (; j < j_end; ++j) {
            float s0 = 0.0f, s1 = 0.0f;
            for (size_t k = 0; k < K; ++k) {
                const float bv = B[k * N + j];
                s0 += A0[k] * bv;
                s1 += A1[k] * bv;
            }
            C0[j] = s0;
            C1[j] = s1;
        }
        return;
    }

    if (M == 3) {
        const float* A0 = A;
        const float* A1 = A + K;
        const float* A2 = A + 2 * K;
        float* C0 = C;
        float* C1 = C + N;
        float* C2 = C + 2 * N;
        size_t j = j_begin;
        for (; j + 23 < j_end; j += 24) {
            __m256 c00 = _mm256_setzero_ps(), c01 = _mm256_setzero_ps(), c02 = _mm256_setzero_ps();
            __m256 c10 = _mm256_setzero_ps(), c11 = _mm256_setzero_ps(), c12 = _mm256_setzero_ps();
            __m256 c20 = _mm256_setzero_ps(), c21 = _mm256_setzero_ps(), c22 = _mm256_setzero_ps();
            for (size_t k = 0; k < K; ++k) {
                const float* bp = &B[k * N + j];
                const __m256 b0 = _mm256_loadu_ps(bp + 0);
                const __m256 b1 = _mm256_loadu_ps(bp + 8);
                const __m256 b2 = _mm256_loadu_ps(bp + 16);
                const __m256 a0 = _mm256_broadcast_ss(&A0[k]);
                const __m256 a1 = _mm256_broadcast_ss(&A1[k]);
                const __m256 a2 = _mm256_broadcast_ss(&A2[k]);
                c00 = _mm256_fmadd_ps(a0, b0, c00); c01 = _mm256_fmadd_ps(a0, b1, c01); c02 = _mm256_fmadd_ps(a0, b2, c02);
                c10 = _mm256_fmadd_ps(a1, b0, c10); c11 = _mm256_fmadd_ps(a1, b1, c11); c12 = _mm256_fmadd_ps(a1, b2, c12);
                c20 = _mm256_fmadd_ps(a2, b0, c20); c21 = _mm256_fmadd_ps(a2, b1, c21); c22 = _mm256_fmadd_ps(a2, b2, c22);
            }
            _mm256_storeu_ps(&C0[j + 0], c00); _mm256_storeu_ps(&C0[j + 8], c01); _mm256_storeu_ps(&C0[j + 16], c02);
            _mm256_storeu_ps(&C1[j + 0], c10); _mm256_storeu_ps(&C1[j + 8], c11); _mm256_storeu_ps(&C1[j + 16], c12);
            _mm256_storeu_ps(&C2[j + 0], c20); _mm256_storeu_ps(&C2[j + 8], c21); _mm256_storeu_ps(&C2[j + 16], c22);
        }
        for (; j + 7 < j_end; j += 8) {
            __m256 c00 = _mm256_setzero_ps(), c10 = _mm256_setzero_ps(), c20 = _mm256_setzero_ps();
            for (size_t k = 0; k < K; ++k) {
                const __m256 b0 = _mm256_loadu_ps(&B[k * N + j]);
                c00 = _mm256_fmadd_ps(_mm256_broadcast_ss(&A0[k]), b0, c00);
                c10 = _mm256_fmadd_ps(_mm256_broadcast_ss(&A1[k]), b0, c10);
                c20 = _mm256_fmadd_ps(_mm256_broadcast_ss(&A2[k]), b0, c20);
            }
            _mm256_storeu_ps(&C0[j], c00);
            _mm256_storeu_ps(&C1[j], c10);
            _mm256_storeu_ps(&C2[j], c20);
        }
        for (; j < j_end; ++j) {
            float s0 = 0.0f, s1 = 0.0f, s2 = 0.0f;
            for (size_t k = 0; k < K; ++k) {
                const float bv = B[k * N + j];
                s0 += A0[k] * bv; s1 += A1[k] * bv; s2 += A2[k] * bv;
            }
            C0[j] = s0; C1[j] = s1; C2[j] = s2;
        }
        return;
    }

    // M == 4: 4x24 (higher B-reuse dominates bandwidth on Xeon/modern OoO cores)
    const float* A0 = A;
    const float* A1 = A + K;
    const float* A2 = A + 2 * K;
    const float* A3 = A + 3 * K;
    float* C0 = C;
    float* C1 = C + N;
    float* C2 = C + 2 * N;
    float* C3 = C + 3 * N;
    size_t j = j_begin;
    for (; j + 23 < j_end; j += 24) {
        __m256 c00 = _mm256_setzero_ps(), c01 = _mm256_setzero_ps(), c02 = _mm256_setzero_ps();
        __m256 c10 = _mm256_setzero_ps(), c11 = _mm256_setzero_ps(), c12 = _mm256_setzero_ps();
        __m256 c20 = _mm256_setzero_ps(), c21 = _mm256_setzero_ps(), c22 = _mm256_setzero_ps();
        __m256 c30 = _mm256_setzero_ps(), c31 = _mm256_setzero_ps(), c32 = _mm256_setzero_ps();
        for (size_t k = 0; k < K; ++k) {
            const float* bp = &B[k * N + j];
            const __m256 b0 = _mm256_loadu_ps(bp + 0);
            const __m256 b1 = _mm256_loadu_ps(bp + 8);
            const __m256 b2 = _mm256_loadu_ps(bp + 16);
            __m256 av = _mm256_broadcast_ss(&A0[k]);
            c00 = _mm256_fmadd_ps(av, b0, c00); c01 = _mm256_fmadd_ps(av, b1, c01); c02 = _mm256_fmadd_ps(av, b2, c02);
            av = _mm256_broadcast_ss(&A1[k]);
            c10 = _mm256_fmadd_ps(av, b0, c10); c11 = _mm256_fmadd_ps(av, b1, c11); c12 = _mm256_fmadd_ps(av, b2, c12);
            av = _mm256_broadcast_ss(&A2[k]);
            c20 = _mm256_fmadd_ps(av, b0, c20); c21 = _mm256_fmadd_ps(av, b1, c21); c22 = _mm256_fmadd_ps(av, b2, c22);
            av = _mm256_broadcast_ss(&A3[k]);
            c30 = _mm256_fmadd_ps(av, b0, c30); c31 = _mm256_fmadd_ps(av, b1, c31); c32 = _mm256_fmadd_ps(av, b2, c32);
        }
        _mm256_storeu_ps(&C0[j + 0], c00); _mm256_storeu_ps(&C0[j + 8], c01); _mm256_storeu_ps(&C0[j + 16], c02);
        _mm256_storeu_ps(&C1[j + 0], c10); _mm256_storeu_ps(&C1[j + 8], c11); _mm256_storeu_ps(&C1[j + 16], c12);
        _mm256_storeu_ps(&C2[j + 0], c20); _mm256_storeu_ps(&C2[j + 8], c21); _mm256_storeu_ps(&C2[j + 16], c22);
        _mm256_storeu_ps(&C3[j + 0], c30); _mm256_storeu_ps(&C3[j + 8], c31); _mm256_storeu_ps(&C3[j + 16], c32);
    }
    for (; j + 7 < j_end; j += 8) {
        __m256 c00 = _mm256_setzero_ps(), c10 = _mm256_setzero_ps(),
               c20 = _mm256_setzero_ps(), c30 = _mm256_setzero_ps();
        for (size_t k = 0; k < K; ++k) {
            const __m256 b0 = _mm256_loadu_ps(&B[k * N + j]);
            c00 = _mm256_fmadd_ps(_mm256_broadcast_ss(&A0[k]), b0, c00);
            c10 = _mm256_fmadd_ps(_mm256_broadcast_ss(&A1[k]), b0, c10);
            c20 = _mm256_fmadd_ps(_mm256_broadcast_ss(&A2[k]), b0, c20);
            c30 = _mm256_fmadd_ps(_mm256_broadcast_ss(&A3[k]), b0, c30);
        }
        _mm256_storeu_ps(&C0[j], c00); _mm256_storeu_ps(&C1[j], c10);
        _mm256_storeu_ps(&C2[j], c20); _mm256_storeu_ps(&C3[j], c30);
    }
    for (; j < j_end; ++j) {
        float s0 = 0.0f, s1 = 0.0f, s2 = 0.0f, s3 = 0.0f;
        for (size_t k = 0; k < K; ++k) {
            const float bv = B[k * N + j];
            s0 += A0[k] * bv; s1 += A1[k] * bv; s2 += A2[k] * bv; s3 += A3[k] * bv;
        }
        C0[j] = s0; C1[j] = s1; C2[j] = s2; C3[j] = s3;
    }
}

// ============================================================================
// BLIS f32 Single-Thread & OpenMP Drivers
// ============================================================================
static XK_TARGET_AVX2_FMA void dispatch_micro_6x16_f32(
    size_t kc, bool init_c,
    const float* XK_RESTRICT A_packed,
    const float* XK_RESTRICT B_packed,
    float* XK_RESTRICT C, size_t ldc,
    size_t mr, size_t nr, bool use_asm_kernel) {
    if (mr == 6 && nr == 16) {
#if XK_ENABLE_X86_64_ASM_KERNEL
        if (use_asm_kernel) {
            micro_6x16_full_asm_f32(kc, init_c, A_packed, B_packed, C, ldc);
            return;
        }
#else
        (void)use_asm_kernel;
#endif
        micro_6x16_full_f32(kc, init_c, A_packed, B_packed, C, ldc);
    } else {
        micro_6x16_edge_f32(kc, init_c, A_packed, B_packed, C, ldc, mr, nr);
    }
}

// FUSED is a compile-time switch so the unfused path keeps the exact original
// code (no branch added anywhere, including after the microkernel).
template <bool FUSED>
static XK_TARGET_AVX2_FMA inline void dispatch_micro_6x16_f32_epi(
    size_t kc, bool init_c,
    const float* XK_RESTRICT A_packed,
    const float* XK_RESTRICT B_packed,
    float* XK_RESTRICT C, size_t ldc,
    size_t mr, size_t nr, bool use_asm_kernel,
    const XK_EpilogueDesc<float>* epi, size_t row0, size_t col0, bool last_k) {
    dispatch_micro_6x16_f32(kc, init_c, A_packed, B_packed, C, ldc, mr, nr,
                            use_asm_kernel);
    if constexpr (FUSED) {
        if (last_k) {
            apply_epilogue_tile_avx2_f32(C, ldc, mr, nr, *epi, row0, col0);
        }
    } else {
        (void)epi; (void)row0; (void)col0; (void)last_k;
    }
}

static XK_TARGET_AVX2_FMA void gemm_avx2_blis_f32_impl(
    const float* A, const float* B, float* C,
    size_t M, size_t K, size_t N,
    size_t MC, size_t KC, size_t NC,
    XK_Workspace& ws, bool use_asm_kernel) {
    const size_t mc_cap = xk_detail::checked_round_up(std::min(M, MC), 6);
    const size_t kc_cap = std::min(K, KC);
    const size_t nc_cap = xk_detail::checked_round_up(std::min(N, NC), 16);
    const size_t a_need = xk_detail::checked_element_count(mc_cap, kc_cap);
    const size_t b_need = xk_detail::checked_element_count(kc_cap, nc_cap);

    ws.prepare_f32(b_need, a_need, 1);
    float* a_packed_ptr = ws.a_packed_for_thread(0);
    float* b_packed_ptr = ws.b_packed();

    for (size_t jc = 0; jc < N; jc += NC) {
        const size_t nc = std::min(NC, N - jc);
        for (size_t pc = 0; pc < K; pc += KC) {
            const size_t kc = std::min(KC, K - pc);
            const bool init_c = (pc == 0);

            for (size_t jr = 0; jr < nc; jr += 16) {
                const size_t nr = std::min(static_cast<size_t>(16), nc - jr);
                pack_b_slab_16_f32(kc, nr, &B[pc * N + (jc + jr)], N,
                                   b_packed_ptr + jr * kc);
            }

            for (size_t ic = 0; ic < M; ic += MC) {
                const size_t mc = std::min(MC, M - ic);
                for (size_t ir = 0; ir < mc; ir += 6) {
                    const size_t mr = std::min(static_cast<size_t>(6), mc - ir);
                    pack_a_panel_6_f32(mr, kc, &A[(ic + ir) * K + pc], K,
                                       a_packed_ptr + ir * kc);
                }

                for (size_t jr = 0; jr < nc; jr += 16) {
                    const size_t nr = std::min(static_cast<size_t>(16), nc - jr);
                    const float* b_slab = b_packed_ptr + jr * kc;
                    for (size_t ir = 0; ir < mc; ir += 6) {
                        const size_t mr = std::min(static_cast<size_t>(6), mc - ir);
                        dispatch_micro_6x16_f32(
                            kc, init_c,
                            a_packed_ptr + ir * kc,
                            b_slab,
                            &C[(ic + ir) * N + (jc + jr)], N,
                            mr, nr, use_asm_kernel);
                    }
                }
            }
        }
    }
}

#if defined(_OPENMP)
static XK_TARGET_AVX2_FMA void gemm_avx2_blis_f32_omp_impl(
    const float* A, const float* B, float* C,
    size_t M, size_t K, size_t N,
    size_t MC, size_t KC, size_t NC,
    int thread_count, XK_ParallelAxis axis,
    XK_Workspace& ws, int* actual_thread_count,
    bool use_asm_kernel) {
    if (thread_count < 1) thread_count = 1;

    const size_t num_m_panels = (M / 6) + ((M % 6) != 0 ? 1 : 0);
    const size_t num_n_slabs = (N / 16) + ((N % 16) != 0 ? 1 : 0);

    if (axis == XK_ParallelAxis::Auto || axis == XK_ParallelAxis::None) {
        axis = (num_m_panels < static_cast<size_t>(thread_count) &&
                num_n_slabs > num_m_panels)
                   ? XK_ParallelAxis::AxisN
                   : XK_ParallelAxis::AxisM;
    }

    const size_t max_work_units =
        (axis == XK_ParallelAxis::AxisN) ? num_n_slabs : num_m_panels;
    if (max_work_units <= 1 || thread_count == 1) {
        if (actual_thread_count != 0) *actual_thread_count = 1;
        gemm_avx2_blis_f32_impl(A, B, C, M, K, N, MC, KC, NC, ws, use_asm_kernel);
        return;
    }
    if (static_cast<size_t>(thread_count) > max_work_units) {
        thread_count = static_cast<int>(max_work_units);
    }

    const size_t mc_cap = xk_detail::checked_round_up(std::min(M, MC), 6);
    const size_t kc_cap = std::min(K, KC);
    const size_t nc_cap = xk_detail::checked_round_up(std::min(N, NC), 16);
    const size_t a_need_per_thread = xk_detail::checked_element_count(mc_cap, kc_cap);
    const size_t b_need = xk_detail::checked_element_count(kc_cap, nc_cap);
    const size_t b_slot_elems = xk_detail::checked_round_up(b_need, 16);
    const bool use_double_buf =
        (axis == XK_ParallelAxis::AxisM) && (K > KC || N > NC) &&
        can_double_buffer_b_panel(sizeof(float), b_slot_elems, a_need_per_thread,
                                  thread_count, ws.memory_budget_bytes());

    ws.prepare_f32(use_double_buf ? (b_slot_elems * 2) : b_need, a_need_per_thread, thread_count);
    float* b_packed_ptr = ws.b_packed();

    if (axis == XK_ParallelAxis::AxisN) {
        #pragma omp parallel num_threads(thread_count)
        {
            const int tid = omp_get_thread_num();
            const int nth = omp_get_num_threads();
            #pragma omp single nowait
            {
                if (actual_thread_count != 0) *actual_thread_count = nth;
            }
            float* a_packed_ptr = ws.a_packed_for_thread(tid);

            for (size_t jc = 0; jc < N; jc += NC) {
                const size_t nc = std::min(NC, N - jc);
                const size_t num_jr = (nc / 16) + ((nc % 16) != 0 ? 1 : 0);
                const size_t j_start =
                    (num_jr * static_cast<size_t>(tid)) / static_cast<size_t>(nth);
                const size_t j_end =
                    (num_jr * static_cast<size_t>(tid + 1)) / static_cast<size_t>(nth);

                if (j_start < j_end) {
                    for (size_t pc = 0; pc < K; pc += KC) {
                        const size_t kc = std::min(KC, K - pc);
                        const bool init_c = (pc == 0);

                        for (size_t jr_idx = j_start; jr_idx < j_end; ++jr_idx) {
                            const size_t jr = jr_idx * 16;
                            const size_t nr = std::min(static_cast<size_t>(16), nc - jr);
                            pack_b_slab_16_f32(kc, nr, &B[pc * N + (jc + jr)], N,
                                               b_packed_ptr + jr * kc_cap);
                        }

                        for (size_t ic = 0; ic < M; ic += MC) {
                            const size_t mc = std::min(MC, M - ic);
                            for (size_t ir = 0; ir < mc; ir += 6) {
                                const size_t mr = std::min(static_cast<size_t>(6), mc - ir);
                                pack_a_panel_6_f32(mr, kc, &A[(ic + ir) * K + pc], K,
                                                   a_packed_ptr + ir * kc);
                            }

                            for (size_t jr_idx = j_start; jr_idx < j_end; ++jr_idx) {
                                const size_t jr = jr_idx * 16;
                                const size_t nr = std::min(static_cast<size_t>(16), nc - jr);
                                const float* b_slab = b_packed_ptr + jr * kc_cap;
                                for (size_t ir = 0; ir < mc; ir += 6) {
                                    const size_t mr = std::min(static_cast<size_t>(6), mc - ir);
                                    dispatch_micro_6x16_f32(
                                        kc, init_c,
                                        a_packed_ptr + ir * kc,
                                        b_slab,
                                        &C[(ic + ir) * N + (jc + jr)], N,
                                        mr, nr, use_asm_kernel);
                                }
                            }
                        }
                    }
                }
                if (jc + NC < N) {
                    #pragma omp barrier
                }
            }
        }
        return;
    }

    // M-axis parallelism: collaborative B packing + disjoint M-panel compute
    #pragma omp parallel num_threads(thread_count)
    {
        const int tid = omp_get_thread_num();
        const int nth = omp_get_num_threads();
        #pragma omp single nowait
        {
            if (actual_thread_count != 0) *actual_thread_count = nth;
        }

        const size_t p_start =
            (num_m_panels * static_cast<size_t>(tid)) / static_cast<size_t>(nth);
        const size_t p_end =
            (num_m_panels * static_cast<size_t>(tid + 1)) / static_cast<size_t>(nth);
        const size_t m_start = p_start * 6;
        const size_t m_end = std::min(M, p_end * 6);
        float* a_packed_ptr = ws.a_packed_for_thread(tid);

        size_t tile_idx = 0;
        for (size_t jc = 0; jc < N; jc += NC) {
            const size_t nc = std::min(NC, N - jc);
            const size_t num_jr = (nc / 16) + ((nc % 16) != 0 ? 1 : 0);

            for (size_t pc = 0; pc < K; pc += KC, ++tile_idx) {
                const size_t kc = std::min(KC, K - pc);
                const bool init_c = (pc == 0);
                float* const b_cur = use_double_buf
                    ? (b_packed_ptr + (tile_idx & 1U) * b_slot_elems)
                    : b_packed_ptr;

                const std::ptrdiff_t num_jr_s = static_cast<std::ptrdiff_t>(num_jr);
                #pragma omp for schedule(static)
                for (std::ptrdiff_t jr_idx_s = 0; jr_idx_s < num_jr_s; ++jr_idx_s) {
                    const size_t jr_idx = static_cast<size_t>(jr_idx_s);
                    const size_t jr = jr_idx * 16;
                    const size_t nr = std::min(static_cast<size_t>(16), nc - jr);
                    pack_b_slab_16_f32(kc, nr, &B[pc * N + (jc + jr)], N,
                                       b_cur + jr * kc);
                }

                for (size_t ic = m_start; ic < m_end; ic += MC) {
                    const size_t mc = std::min(MC, m_end - ic);
                    for (size_t ir = 0; ir < mc; ir += 6) {
                        const size_t mr = std::min(static_cast<size_t>(6), mc - ir);
                        pack_a_panel_6_f32(mr, kc, &A[(ic + ir) * K + pc], K,
                                           a_packed_ptr + ir * kc);
                    }

                    for (size_t jr = 0; jr < nc; jr += 16) {
                        const size_t nr = std::min(static_cast<size_t>(16), nc - jr);
                        const float* b_slab = b_cur + jr * kc;
                        for (size_t ir = 0; ir < mc; ir += 6) {
                            const size_t mr = std::min(static_cast<size_t>(6), mc - ir);
                            dispatch_micro_6x16_f32(
                                kc, init_c,
                                a_packed_ptr + ir * kc,
                                b_slab,
                                &C[(ic + ir) * N + (jc + jr)], N,
                                mr, nr, use_asm_kernel);
                        }
                    }
                }

                // Double-buffered B_packed cuts barriers in half (only implicit omp-for barrier needed).
                if (!use_double_buf && (pc + KC < K || jc + NC < N)) {
                    #pragma omp barrier
                }
            }
        }
    }
}
#endif

// ============================================================================
// Upgraded f64 BLIS 6x8 Kernels (4x K-unrolled, dual-broadcast, workspace + OMP)
// ============================================================================
static XK_TARGET_AVX2_FMA void pack_a_panel_6_f64(
    size_t mr, size_t kc, const double* XK_RESTRICT A, size_t lda,
    double* XK_RESTRICT A_packed) {
    if (mr == 6) {
        const double* a0 = A;
        const double* a1 = A + lda;
        const double* a2 = A + 2 * lda;
        const double* a3 = A + 3 * lda;
        const double* a4 = A + 4 * lda;
        const double* a5 = A + 5 * lda;
        size_t k = 0;
        for (; k + 1 < kc; k += 2) {
            const __m128d r0 = _mm_loadu_pd(a0 + k);
            const __m128d r1 = _mm_loadu_pd(a1 + k);
            const __m128d r2 = _mm_loadu_pd(a2 + k);
            const __m128d r3 = _mm_loadu_pd(a3 + k);
            const __m128d r4 = _mm_loadu_pd(a4 + k);
            const __m128d r5 = _mm_loadu_pd(a5 + k);
            _mm_storeu_pd(A_packed + 0, _mm_unpacklo_pd(r0, r1));
            _mm_storeu_pd(A_packed + 2, _mm_unpacklo_pd(r2, r3));
            _mm_storeu_pd(A_packed + 4, _mm_unpacklo_pd(r4, r5));
            _mm_storeu_pd(A_packed + 6, _mm_unpackhi_pd(r0, r1));
            _mm_storeu_pd(A_packed + 8, _mm_unpackhi_pd(r2, r3));
            _mm_storeu_pd(A_packed + 10, _mm_unpackhi_pd(r4, r5));
            A_packed += 12;
        }
        for (; k < kc; ++k) {
            A_packed[0] = a0[k]; A_packed[1] = a1[k];
            A_packed[2] = a2[k]; A_packed[3] = a3[k];
            A_packed[4] = a4[k]; A_packed[5] = a5[k];
            A_packed += 6;
        }
    } else {
        for (size_t k = 0; k < kc; ++k) {
            for (size_t r = 0; r < mr; ++r) A_packed[r] = A[r * lda + k];
            for (size_t r = mr; r < 6; ++r) A_packed[r] = 0.0;
            A_packed += 6;
        }
    }
}

static XK_TARGET_AVX2_FMA void pack_b_slab_8_f64(
    size_t kc, size_t nr, const double* XK_RESTRICT B, size_t ldb,
    double* XK_RESTRICT B_packed) {
    if (nr == 8) {
        for (size_t k = 0; k < kc; ++k) {
            const double* bp = &B[k * ldb];
            _mm256_store_pd(B_packed + 0, _mm256_loadu_pd(bp));
            _mm256_store_pd(B_packed + 4, _mm256_loadu_pd(bp + 4));
            B_packed += 8;
        }
    } else {
        for (size_t k = 0; k < kc; ++k) {
            for (size_t c = 0; c < nr; ++c) B_packed[c] = B[k * ldb + c];
            for (size_t c = nr; c < 8; ++c) B_packed[c] = 0.0;
            B_packed += 8;
        }
    }
}

#define XK_FMA_STEP_6x8_F64(ap, bp)                       \
    do {                                                  \
        const __m256d b0 = _mm256_load_pd((bp) + 0);      \
        const __m256d b1 = _mm256_load_pd((bp) + 4);      \
        __m256d a0 = _mm256_broadcast_sd((ap) + 0);       \
        c00 = _mm256_fmadd_pd(a0, b0, c00);               \
        c01 = _mm256_fmadd_pd(a0, b1, c01);               \
        a0 = _mm256_broadcast_sd((ap) + 1);               \
        c10 = _mm256_fmadd_pd(a0, b0, c10);               \
        c11 = _mm256_fmadd_pd(a0, b1, c11);               \
        a0 = _mm256_broadcast_sd((ap) + 2);               \
        c20 = _mm256_fmadd_pd(a0, b0, c20);               \
        c21 = _mm256_fmadd_pd(a0, b1, c21);               \
        a0 = _mm256_broadcast_sd((ap) + 3);               \
        c30 = _mm256_fmadd_pd(a0, b0, c30);               \
        c31 = _mm256_fmadd_pd(a0, b1, c31);               \
        a0 = _mm256_broadcast_sd((ap) + 4);               \
        c40 = _mm256_fmadd_pd(a0, b0, c40);               \
        c41 = _mm256_fmadd_pd(a0, b1, c41);               \
        a0 = _mm256_broadcast_sd((ap) + 5);               \
        c50 = _mm256_fmadd_pd(a0, b0, c50);               \
        c51 = _mm256_fmadd_pd(a0, b1, c51);               \
    } while (0)

static XK_TARGET_AVX2_FMA void micro_6x8_full_f64(
    size_t kc, bool init_c,
    const double* XK_RESTRICT A_packed,
    const double* XK_RESTRICT B_packed,
    double* XK_RESTRICT C, size_t ldc) {
    __m256d c00, c01, c10, c11, c20, c21, c30, c31, c40, c41, c50, c51;

    if (init_c) {
        c00 = _mm256_setzero_pd(); c01 = _mm256_setzero_pd();
        c10 = _mm256_setzero_pd(); c11 = _mm256_setzero_pd();
        c20 = _mm256_setzero_pd(); c21 = _mm256_setzero_pd();
        c30 = _mm256_setzero_pd(); c31 = _mm256_setzero_pd();
        c40 = _mm256_setzero_pd(); c41 = _mm256_setzero_pd();
        c50 = _mm256_setzero_pd(); c51 = _mm256_setzero_pd();
    } else {
        c00 = _mm256_loadu_pd(&C[0 * ldc]); c01 = _mm256_loadu_pd(&C[0 * ldc + 4]);
        c10 = _mm256_loadu_pd(&C[1 * ldc]); c11 = _mm256_loadu_pd(&C[1 * ldc + 4]);
        c20 = _mm256_loadu_pd(&C[2 * ldc]); c21 = _mm256_loadu_pd(&C[2 * ldc + 4]);
        c30 = _mm256_loadu_pd(&C[3 * ldc]); c31 = _mm256_loadu_pd(&C[3 * ldc + 4]);
        c40 = _mm256_loadu_pd(&C[4 * ldc]); c41 = _mm256_loadu_pd(&C[4 * ldc + 4]);
        c50 = _mm256_loadu_pd(&C[5 * ldc]); c51 = _mm256_loadu_pd(&C[5 * ldc + 4]);
    }

    size_t k = 0;
    for (; k + 3 < kc; k += 4) {
        XK_FMA_STEP_6x8_F64(A_packed + 0,  B_packed + 0);
        XK_FMA_STEP_6x8_F64(A_packed + 6,  B_packed + 8);
        XK_FMA_STEP_6x8_F64(A_packed + 12, B_packed + 16);
        XK_FMA_STEP_6x8_F64(A_packed + 18, B_packed + 24);
        A_packed += 24;
        B_packed += 32;
    }
    for (; k < kc; ++k) {
        XK_FMA_STEP_6x8_F64(A_packed, B_packed);
        A_packed += 6;
        B_packed += 8;
    }

    _mm256_storeu_pd(&C[0 * ldc], c00); _mm256_storeu_pd(&C[0 * ldc + 4], c01);
    _mm256_storeu_pd(&C[1 * ldc], c10); _mm256_storeu_pd(&C[1 * ldc + 4], c11);
    _mm256_storeu_pd(&C[2 * ldc], c20); _mm256_storeu_pd(&C[2 * ldc + 4], c21);
    _mm256_storeu_pd(&C[3 * ldc], c30); _mm256_storeu_pd(&C[3 * ldc + 4], c31);
    _mm256_storeu_pd(&C[4 * ldc], c40); _mm256_storeu_pd(&C[4 * ldc + 4], c41);
    _mm256_storeu_pd(&C[5 * ldc], c50); _mm256_storeu_pd(&C[5 * ldc + 4], c51);
}

static XK_TARGET_AVX2_FMA void micro_6x8_edge_f64(
    size_t kc, bool init_c,
    const double* XK_RESTRICT A_packed,
    const double* XK_RESTRICT B_packed,
    double* XK_RESTRICT C, size_t ldc,
    size_t mr, size_t nr) {
    __m256d c00, c01, c10, c11, c20, c21, c30, c31, c40, c41, c50, c51;

    alignas(32) const int64_t mask_arr[8] = {
        (nr > 0) ? -1LL : 0LL, (nr > 1) ? -1LL : 0LL,
        (nr > 2) ? -1LL : 0LL, (nr > 3) ? -1LL : 0LL,
        (nr > 4) ? -1LL : 0LL, (nr > 5) ? -1LL : 0LL,
        (nr > 6) ? -1LL : 0LL, (nr > 7) ? -1LL : 0LL
    };
    const __m256i m0 = _mm256_load_si256(reinterpret_cast<const __m256i*>(mask_arr));
    const __m256i m1 = _mm256_load_si256(reinterpret_cast<const __m256i*>(mask_arr + 4));

    if (init_c) {
        c00 = _mm256_setzero_pd(); c01 = _mm256_setzero_pd();
        c10 = _mm256_setzero_pd(); c11 = _mm256_setzero_pd();
        c20 = _mm256_setzero_pd(); c21 = _mm256_setzero_pd();
        c30 = _mm256_setzero_pd(); c31 = _mm256_setzero_pd();
        c40 = _mm256_setzero_pd(); c41 = _mm256_setzero_pd();
        c50 = _mm256_setzero_pd(); c51 = _mm256_setzero_pd();
    } else {
        const __m256d z = _mm256_setzero_pd();
        c00 = (mr > 0) ? _mm256_maskload_pd(&C[0 * ldc], m0) : z;
        c01 = (mr > 0 && nr > 4) ? _mm256_maskload_pd(&C[0 * ldc + 4], m1) : z;
        c10 = (mr > 1) ? _mm256_maskload_pd(&C[1 * ldc], m0) : z;
        c11 = (mr > 1 && nr > 4) ? _mm256_maskload_pd(&C[1 * ldc + 4], m1) : z;
        c20 = (mr > 2) ? _mm256_maskload_pd(&C[2 * ldc], m0) : z;
        c21 = (mr > 2 && nr > 4) ? _mm256_maskload_pd(&C[2 * ldc + 4], m1) : z;
        c30 = (mr > 3) ? _mm256_maskload_pd(&C[3 * ldc], m0) : z;
        c31 = (mr > 3 && nr > 4) ? _mm256_maskload_pd(&C[3 * ldc + 4], m1) : z;
        c40 = (mr > 4) ? _mm256_maskload_pd(&C[4 * ldc], m0) : z;
        c41 = (mr > 4 && nr > 4) ? _mm256_maskload_pd(&C[4 * ldc + 4], m1) : z;
        c50 = (mr > 5) ? _mm256_maskload_pd(&C[5 * ldc], m0) : z;
        c51 = (mr > 5 && nr > 4) ? _mm256_maskload_pd(&C[5 * ldc + 4], m1) : z;
    }

    size_t k = 0;
    for (; k + 3 < kc; k += 4) {
        XK_FMA_STEP_6x8_F64(A_packed + 0,  B_packed + 0);
        XK_FMA_STEP_6x8_F64(A_packed + 6,  B_packed + 8);
        XK_FMA_STEP_6x8_F64(A_packed + 12, B_packed + 16);
        XK_FMA_STEP_6x8_F64(A_packed + 18, B_packed + 24);
        A_packed += 24;
        B_packed += 32;
    }
    for (; k < kc; ++k) {
        XK_FMA_STEP_6x8_F64(A_packed, B_packed);
        A_packed += 6;
        B_packed += 8;
    }

    if (mr > 0) { _mm256_maskstore_pd(&C[0 * ldc], m0, c00); if (nr > 4) _mm256_maskstore_pd(&C[0 * ldc + 4], m1, c01); }
    if (mr > 1) { _mm256_maskstore_pd(&C[1 * ldc], m0, c10); if (nr > 4) _mm256_maskstore_pd(&C[1 * ldc + 4], m1, c11); }
    if (mr > 2) { _mm256_maskstore_pd(&C[2 * ldc], m0, c20); if (nr > 4) _mm256_maskstore_pd(&C[2 * ldc + 4], m1, c21); }
    if (mr > 3) { _mm256_maskstore_pd(&C[3 * ldc], m0, c30); if (nr > 4) _mm256_maskstore_pd(&C[3 * ldc + 4], m1, c31); }
    if (mr > 4) { _mm256_maskstore_pd(&C[4 * ldc], m0, c40); if (nr > 4) _mm256_maskstore_pd(&C[4 * ldc + 4], m1, c41); }
    if (mr > 5) { _mm256_maskstore_pd(&C[5 * ldc], m0, c50); if (nr > 4) _mm256_maskstore_pd(&C[5 * ldc + 4], m1, c51); }
}

#undef XK_FMA_STEP_6x8_F64

#if XK_ENABLE_X86_64_ASM_KERNEL
static XK_TARGET_AVX2_FMA void micro_6x8_full_asm_f64(
    size_t kc, bool init_c,
    const double* XK_RESTRICT A_packed,
    const double* XK_RESTRICT B_packed,
    double* XK_RESTRICT C, size_t ldc) {
    const size_t ldc_bytes = ldc * sizeof(double);
    const size_t k_quads = kc >> 2;
    const size_t k_rem = kc & 3;
    const uint64_t init_flag = init_c ? 1ULL : 0ULL;

    if (!init_c) {
        _mm_prefetch(reinterpret_cast<const char*>(C + 0 * ldc), _MM_HINT_T0);
        _mm_prefetch(reinterpret_cast<const char*>(C + 1 * ldc), _MM_HINT_T0);
        _mm_prefetch(reinterpret_cast<const char*>(C + 2 * ldc), _MM_HINT_T0);
        _mm_prefetch(reinterpret_cast<const char*>(C + 3 * ldc), _MM_HINT_T0);
        _mm_prefetch(reinterpret_cast<const char*>(C + 4 * ldc), _MM_HINT_T0);
        _mm_prefetch(reinterpret_cast<const char*>(C + 5 * ldc), _MM_HINT_T0);
    }
    const double* a_ptr = A_packed;
    const double* b_ptr = B_packed;
    double* c_ptr = C;
    size_t cnt = k_quads;
    size_t rem = k_rem;

    __asm__ __volatile__(
        "testq %[init_f], %[init_f]\n\t"
        "jz 1f\n\t"
        "vxorpd %%ymm4,  %%ymm4,  %%ymm4\n\t"
        "vxorpd %%ymm5,  %%ymm5,  %%ymm5\n\t"
        "vxorpd %%ymm6,  %%ymm6,  %%ymm6\n\t"
        "vxorpd %%ymm7,  %%ymm7,  %%ymm7\n\t"
        "vxorpd %%ymm8,  %%ymm8,  %%ymm8\n\t"
        "vxorpd %%ymm9,  %%ymm9,  %%ymm9\n\t"
        "vxorpd %%ymm10, %%ymm10, %%ymm10\n\t"
        "vxorpd %%ymm11, %%ymm11, %%ymm11\n\t"
        "vxorpd %%ymm12, %%ymm12, %%ymm12\n\t"
        "vxorpd %%ymm13, %%ymm13, %%ymm13\n\t"
        "vxorpd %%ymm14, %%ymm14, %%ymm14\n\t"
        "vxorpd %%ymm15, %%ymm15, %%ymm15\n\t"
        "jmp 2f\n\t"
        "1:\n\t"
        "movq %[c], %%rax\n\t"
        "vmovupd   (%%rax), %%ymm4\n\t"
        "vmovupd 32(%%rax), %%ymm5\n\t"
        "addq %[ldcb], %%rax\n\t"
        "vmovupd   (%%rax), %%ymm6\n\t"
        "vmovupd 32(%%rax), %%ymm7\n\t"
        "addq %[ldcb], %%rax\n\t"
        "vmovupd   (%%rax), %%ymm8\n\t"
        "vmovupd 32(%%rax), %%ymm9\n\t"
        "addq %[ldcb], %%rax\n\t"
        "vmovupd   (%%rax), %%ymm10\n\t"
        "vmovupd 32(%%rax), %%ymm11\n\t"
        "addq %[ldcb], %%rax\n\t"
        "vmovupd   (%%rax), %%ymm12\n\t"
        "vmovupd 32(%%rax), %%ymm13\n\t"
        "addq %[ldcb], %%rax\n\t"
        "vmovupd   (%%rax), %%ymm14\n\t"
        "vmovupd 32(%%rax), %%ymm15\n\t"

        "2:\n\t"
        "testq %[cnt], %[cnt]\n\t"
        "jz 4f\n\t"
        ".p2align 4\n\t"
        "3:\n\t"
        "prefetcht0 384(%[a])\n\t"
        "prefetcht0 512(%[b])\n\t"
        "prefetcht0 576(%[b])\n\t"

        // k + 0
        "vmovapd    0(%[b]), %%ymm0\n\t"
        "vmovapd   32(%[b]), %%ymm1\n\t"
        "vbroadcastsd  0(%[a]), %%ymm2\n\t"
        "vbroadcastsd  8(%[a]), %%ymm3\n\t"
        "vfmadd231pd %%ymm0, %%ymm2, %%ymm4\n\t"
        "vfmadd231pd %%ymm1, %%ymm2, %%ymm5\n\t"
        "vbroadcastsd 16(%[a]), %%ymm2\n\t"
        "vfmadd231pd %%ymm0, %%ymm3, %%ymm6\n\t"
        "vfmadd231pd %%ymm1, %%ymm3, %%ymm7\n\t"
        "vbroadcastsd 24(%[a]), %%ymm3\n\t"
        "vfmadd231pd %%ymm0, %%ymm2, %%ymm8\n\t"
        "vfmadd231pd %%ymm1, %%ymm2, %%ymm9\n\t"
        "vbroadcastsd 32(%[a]), %%ymm2\n\t"
        "vfmadd231pd %%ymm0, %%ymm3, %%ymm10\n\t"
        "vfmadd231pd %%ymm1, %%ymm3, %%ymm11\n\t"
        "vbroadcastsd 40(%[a]), %%ymm3\n\t"
        "vfmadd231pd %%ymm0, %%ymm2, %%ymm12\n\t"
        "vfmadd231pd %%ymm1, %%ymm2, %%ymm13\n\t"
        "vfmadd231pd %%ymm0, %%ymm3, %%ymm14\n\t"
        "vfmadd231pd %%ymm1, %%ymm3, %%ymm15\n\t"

        // k + 1
        "vmovapd   64(%[b]), %%ymm0\n\t"
        "vmovapd   96(%[b]), %%ymm1\n\t"
        "vbroadcastsd 48(%[a]), %%ymm2\n\t"
        "vbroadcastsd 56(%[a]), %%ymm3\n\t"
        "vfmadd231pd %%ymm0, %%ymm2, %%ymm4\n\t"
        "vfmadd231pd %%ymm1, %%ymm2, %%ymm5\n\t"
        "vbroadcastsd 64(%[a]), %%ymm2\n\t"
        "vfmadd231pd %%ymm0, %%ymm3, %%ymm6\n\t"
        "vfmadd231pd %%ymm1, %%ymm3, %%ymm7\n\t"
        "vbroadcastsd 72(%[a]), %%ymm3\n\t"
        "vfmadd231pd %%ymm0, %%ymm2, %%ymm8\n\t"
        "vfmadd231pd %%ymm1, %%ymm2, %%ymm9\n\t"
        "vbroadcastsd 80(%[a]), %%ymm2\n\t"
        "vfmadd231pd %%ymm0, %%ymm3, %%ymm10\n\t"
        "vfmadd231pd %%ymm1, %%ymm3, %%ymm11\n\t"
        "vbroadcastsd 88(%[a]), %%ymm3\n\t"
        "vfmadd231pd %%ymm0, %%ymm2, %%ymm12\n\t"
        "vfmadd231pd %%ymm1, %%ymm2, %%ymm13\n\t"
        "vfmadd231pd %%ymm0, %%ymm3, %%ymm14\n\t"
        "vfmadd231pd %%ymm1, %%ymm3, %%ymm15\n\t"

        // k + 2
        "vmovapd  128(%[b]), %%ymm0\n\t"
        "vmovapd  160(%[b]), %%ymm1\n\t"
        "vbroadcastsd 96(%[a]), %%ymm2\n\t"
        "vbroadcastsd 104(%[a]), %%ymm3\n\t"
        "vfmadd231pd %%ymm0, %%ymm2, %%ymm4\n\t"
        "vfmadd231pd %%ymm1, %%ymm2, %%ymm5\n\t"
        "vbroadcastsd 112(%[a]), %%ymm2\n\t"
        "vfmadd231pd %%ymm0, %%ymm3, %%ymm6\n\t"
        "vfmadd231pd %%ymm1, %%ymm3, %%ymm7\n\t"
        "vbroadcastsd 120(%[a]), %%ymm3\n\t"
        "vfmadd231pd %%ymm0, %%ymm2, %%ymm8\n\t"
        "vfmadd231pd %%ymm1, %%ymm2, %%ymm9\n\t"
        "vbroadcastsd 128(%[a]), %%ymm2\n\t"
        "vfmadd231pd %%ymm0, %%ymm3, %%ymm10\n\t"
        "vfmadd231pd %%ymm1, %%ymm3, %%ymm11\n\t"
        "vbroadcastsd 136(%[a]), %%ymm3\n\t"
        "vfmadd231pd %%ymm0, %%ymm2, %%ymm12\n\t"
        "vfmadd231pd %%ymm1, %%ymm2, %%ymm13\n\t"
        "vfmadd231pd %%ymm0, %%ymm3, %%ymm14\n\t"
        "vfmadd231pd %%ymm1, %%ymm3, %%ymm15\n\t"

        // k + 3
        "vmovapd  192(%[b]), %%ymm0\n\t"
        "vmovapd  224(%[b]), %%ymm1\n\t"
        "vbroadcastsd 144(%[a]), %%ymm2\n\t"
        "vbroadcastsd 152(%[a]), %%ymm3\n\t"
        "vfmadd231pd %%ymm0, %%ymm2, %%ymm4\n\t"
        "vfmadd231pd %%ymm1, %%ymm2, %%ymm5\n\t"
        "vbroadcastsd 160(%[a]), %%ymm2\n\t"
        "vfmadd231pd %%ymm0, %%ymm3, %%ymm6\n\t"
        "vfmadd231pd %%ymm1, %%ymm3, %%ymm7\n\t"
        "vbroadcastsd 168(%[a]), %%ymm3\n\t"
        "vfmadd231pd %%ymm0, %%ymm2, %%ymm8\n\t"
        "vfmadd231pd %%ymm1, %%ymm2, %%ymm9\n\t"
        "vbroadcastsd 176(%[a]), %%ymm2\n\t"
        "vfmadd231pd %%ymm0, %%ymm3, %%ymm10\n\t"
        "vfmadd231pd %%ymm1, %%ymm3, %%ymm11\n\t"
        "vbroadcastsd 184(%[a]), %%ymm3\n\t"
        "vfmadd231pd %%ymm0, %%ymm2, %%ymm12\n\t"
        "vfmadd231pd %%ymm1, %%ymm2, %%ymm13\n\t"
        "vfmadd231pd %%ymm0, %%ymm3, %%ymm14\n\t"
        "vfmadd231pd %%ymm1, %%ymm3, %%ymm15\n\t"

        "addq $192, %[a]\n\t"
        "addq $256, %[b]\n\t"
        "decq %[cnt]\n\t"
        "jnz 3b\n\t"

        "4:\n\t"
        "testq %[rem], %[rem]\n\t"
        "jz 6f\n\t"
        "5:\n\t"
        "vmovapd   0(%[b]), %%ymm0\n\t"
        "vmovapd  32(%[b]), %%ymm1\n\t"
        "vbroadcastsd  0(%[a]), %%ymm2\n\t"
        "vbroadcastsd  8(%[a]), %%ymm3\n\t"
        "vfmadd231pd %%ymm0, %%ymm2, %%ymm4\n\t"
        "vfmadd231pd %%ymm1, %%ymm2, %%ymm5\n\t"
        "vbroadcastsd 16(%[a]), %%ymm2\n\t"
        "vfmadd231pd %%ymm0, %%ymm3, %%ymm6\n\t"
        "vfmadd231pd %%ymm1, %%ymm3, %%ymm7\n\t"
        "vbroadcastsd 24(%[a]), %%ymm3\n\t"
        "vfmadd231pd %%ymm0, %%ymm2, %%ymm8\n\t"
        "vfmadd231pd %%ymm1, %%ymm2, %%ymm9\n\t"
        "vbroadcastsd 32(%[a]), %%ymm2\n\t"
        "vfmadd231pd %%ymm0, %%ymm3, %%ymm10\n\t"
        "vfmadd231pd %%ymm1, %%ymm3, %%ymm11\n\t"
        "vbroadcastsd 40(%[a]), %%ymm3\n\t"
        "vfmadd231pd %%ymm0, %%ymm2, %%ymm12\n\t"
        "vfmadd231pd %%ymm1, %%ymm2, %%ymm13\n\t"
        "vfmadd231pd %%ymm0, %%ymm3, %%ymm14\n\t"
        "vfmadd231pd %%ymm1, %%ymm3, %%ymm15\n\t"
        "addq $48, %[a]\n\t"
        "addq $64, %[b]\n\t"
        "decq %[rem]\n\t"
        "jnz 5b\n\t"

        "6:\n\t"
        "movq %[c], %%rax\n\t"
        "vmovupd %%ymm4,    (%%rax)\n\t"
        "vmovupd %%ymm5,  32(%%rax)\n\t"
        "addq %[ldcb], %%rax\n\t"
        "vmovupd %%ymm6,    (%%rax)\n\t"
        "vmovupd %%ymm7,  32(%%rax)\n\t"
        "addq %[ldcb], %%rax\n\t"
        "vmovupd %%ymm8,    (%%rax)\n\t"
        "vmovupd %%ymm9,  32(%%rax)\n\t"
        "addq %[ldcb], %%rax\n\t"
        "vmovupd %%ymm10,   (%%rax)\n\t"
        "vmovupd %%ymm11, 32(%%rax)\n\t"
        "addq %[ldcb], %%rax\n\t"
        "vmovupd %%ymm12,   (%%rax)\n\t"
        "vmovupd %%ymm13, 32(%%rax)\n\t"
        "addq %[ldcb], %%rax\n\t"
        "vmovupd %%ymm14,   (%%rax)\n\t"
        "vmovupd %%ymm15, 32(%%rax)\n\t"
        : [a] "+r"(a_ptr), [b] "+r"(b_ptr), [cnt] "+r"(cnt), [rem] "+r"(rem)
        : [c] "r"(c_ptr), [ldcb] "r"(ldc_bytes), [init_f] "r"(init_flag)
        : "rax", "cc", "memory",
          "ymm0", "ymm1", "ymm2", "ymm3",
          "ymm4", "ymm5", "ymm6", "ymm7",
          "ymm8", "ymm9", "ymm10", "ymm11",
          "ymm12", "ymm13", "ymm14", "ymm15");
}
#endif

static inline XK_TARGET_AVX2_FMA void dispatch_micro_6x8_f64(
    size_t kc, bool init_c,
    const double* XK_RESTRICT A_packed,
    const double* XK_RESTRICT B_packed,
    double* XK_RESTRICT C, size_t ldc,
    size_t mr, size_t nr,
    bool use_asm_kernel) {
    if (mr == 6 && nr == 8) {
#if XK_ENABLE_X86_64_ASM_KERNEL
        if (use_asm_kernel) {
            micro_6x8_full_asm_f64(kc, init_c, A_packed, B_packed, C, ldc);
        } else {
            micro_6x8_full_f64(kc, init_c, A_packed, B_packed, C, ldc);
        }
#else
        (void)use_asm_kernel;
        micro_6x8_full_f64(kc, init_c, A_packed, B_packed, C, ldc);
#endif
    } else {
        (void)use_asm_kernel;
        micro_6x8_edge_f64(kc, init_c, A_packed, B_packed, C, ldc, mr, nr);
    }
}

// FUSED is a compile-time switch so the unfused path keeps the exact original
// code (no branch added anywhere, including after the microkernel).
template <bool FUSED>
static XK_TARGET_AVX2_FMA inline void dispatch_micro_6x8_f64_epi(
    size_t kc, bool init_c,
    const double* XK_RESTRICT A_packed,
    const double* XK_RESTRICT B_packed,
    double* XK_RESTRICT C, size_t ldc,
    size_t mr, size_t nr, bool use_asm_kernel,
    const XK_EpilogueDesc<double>* epi, size_t row0, size_t col0, bool last_k) {
    dispatch_micro_6x8_f64(kc, init_c, A_packed, B_packed, C, ldc, mr, nr,
                           use_asm_kernel);
    if constexpr (FUSED) {
        if (last_k) {
            apply_epilogue_tile_avx2_f64(C, ldc, mr, nr, *epi, row0, col0);
        }
    } else {
        (void)epi; (void)row0; (void)col0; (void)last_k;
    }
}


static XK_TARGET_AVX2_FMA void gemm_avx2_blis_f64_impl(
    const double* A, const double* B, double* C,
    size_t M, size_t K, size_t N,
    size_t MC, size_t KC, size_t NC,
    XK_Workspace& ws,
    bool use_asm_kernel) {
    const size_t mc_cap = xk_detail::checked_round_up(std::min(M, MC), 6);
    const size_t kc_cap = std::min(K, KC);
    const size_t nc_cap = xk_detail::checked_round_up(std::min(N, NC), 8);
    const size_t a_need = xk_detail::checked_element_count(mc_cap, kc_cap);
    const size_t b_need = xk_detail::checked_element_count(kc_cap, nc_cap);

    ws.prepare_f64(b_need, a_need, 1);
    double* a_packed_ptr = ws.a_packed_f64_for_thread(0);
    double* b_packed_ptr = ws.b_packed_f64();

    for (size_t jc = 0; jc < N; jc += NC) {
        const size_t nc = std::min(NC, N - jc);
        for (size_t pc = 0; pc < K; pc += KC) {
            const size_t kc = std::min(KC, K - pc);
            const bool init_c = (pc == 0);

            for (size_t jr = 0; jr < nc; jr += 8) {
                const size_t nr = std::min(static_cast<size_t>(8), nc - jr);
                pack_b_slab_8_f64(kc, nr, &B[pc * N + (jc + jr)], N,
                                  b_packed_ptr + jr * kc);
            }

            for (size_t ic = 0; ic < M; ic += MC) {
                const size_t mc = std::min(MC, M - ic);
                for (size_t ir = 0; ir < mc; ir += 6) {
                    const size_t mr = std::min(static_cast<size_t>(6), mc - ir);
                    pack_a_panel_6_f64(mr, kc, &A[(ic + ir) * K + pc], K,
                                       a_packed_ptr + ir * kc);
                }

                for (size_t jr = 0; jr < nc; jr += 8) {
                    const size_t nr = std::min(static_cast<size_t>(8), nc - jr);
                    const double* b_slab = b_packed_ptr + jr * kc;
                    for (size_t ir = 0; ir < mc; ir += 6) {
                        const size_t mr = std::min(static_cast<size_t>(6), mc - ir);
                        dispatch_micro_6x8_f64(kc, init_c, a_packed_ptr + ir * kc,
                                               b_slab, &C[(ic + ir) * N + (jc + jr)], N,
                                               mr, nr, use_asm_kernel);
                    }
                }
            }
        }
    }
}

#if defined(_OPENMP)
static XK_TARGET_AVX2_FMA void gemm_avx2_blis_f64_omp_impl(
    const double* A, const double* B, double* C,
    size_t M, size_t K, size_t N,
    size_t MC, size_t KC, size_t NC,
    int thread_count, XK_ParallelAxis axis,
    XK_Workspace& ws, int* actual_thread_count,
    bool use_asm_kernel) {
    if (thread_count < 1) thread_count = 1;
    const size_t num_m_panels = (M / 6) + ((M % 6) != 0 ? 1 : 0);
    const size_t num_n_slabs = (N / 8) + ((N % 8) != 0 ? 1 : 0);

    if (axis == XK_ParallelAxis::Auto || axis == XK_ParallelAxis::None) {
        axis = (num_m_panels < static_cast<size_t>(thread_count) &&
                num_n_slabs > num_m_panels)
                   ? XK_ParallelAxis::AxisN
                   : XK_ParallelAxis::AxisM;
    }

    const size_t max_work_units =
        (axis == XK_ParallelAxis::AxisN) ? num_n_slabs : num_m_panels;
    if (max_work_units <= 1 || thread_count == 1) {
        if (actual_thread_count != 0) *actual_thread_count = 1;
        gemm_avx2_blis_f64_impl(A, B, C, M, K, N, MC, KC, NC, ws, use_asm_kernel);
        return;
    }
    if (static_cast<size_t>(thread_count) > max_work_units) {
        thread_count = static_cast<int>(max_work_units);
    }

    const size_t mc_cap = xk_detail::checked_round_up(std::min(M, MC), 6);
    const size_t kc_cap = std::min(K, KC);
    const size_t nc_cap = xk_detail::checked_round_up(std::min(N, NC), 8);
    const size_t a_need_per_thread = xk_detail::checked_element_count(mc_cap, kc_cap);
    const size_t b_need = xk_detail::checked_element_count(kc_cap, nc_cap);
    const size_t b_slot_elems = xk_detail::checked_round_up(b_need, 8);
    const bool use_double_buf =
        (axis == XK_ParallelAxis::AxisM) && (K > KC || N > NC) &&
        can_double_buffer_b_panel(sizeof(double), b_slot_elems, a_need_per_thread,
                                  thread_count, ws.memory_budget_bytes());

    ws.prepare_f64(use_double_buf ? (b_slot_elems * 2) : b_need, a_need_per_thread, thread_count);
    double* b_packed_ptr = ws.b_packed_f64();

    if (axis == XK_ParallelAxis::AxisN) {
        #pragma omp parallel num_threads(thread_count)
        {
            const int tid = omp_get_thread_num();
            const int nth = omp_get_num_threads();
            #pragma omp single nowait
            {
                if (actual_thread_count != 0) *actual_thread_count = nth;
            }
            double* a_packed_ptr = ws.a_packed_f64_for_thread(tid);

            for (size_t jc = 0; jc < N; jc += NC) {
                const size_t nc = std::min(NC, N - jc);
                const size_t num_jr = (nc / 8) + ((nc % 8) != 0 ? 1 : 0);
                const size_t j_start =
                    (num_jr * static_cast<size_t>(tid)) / static_cast<size_t>(nth);
                const size_t j_end =
                    (num_jr * static_cast<size_t>(tid + 1)) / static_cast<size_t>(nth);

                if (j_start < j_end) {
                    for (size_t pc = 0; pc < K; pc += KC) {
                        const size_t kc = std::min(KC, K - pc);
                        const bool init_c = (pc == 0);
                        for (size_t jr_idx = j_start; jr_idx < j_end; ++jr_idx) {
                            const size_t jr = jr_idx * 8;
                            const size_t nr = std::min(static_cast<size_t>(8), nc - jr);
                            pack_b_slab_8_f64(kc, nr, &B[pc * N + (jc + jr)], N,
                                              b_packed_ptr + jr * kc_cap);
                        }
                        for (size_t ic = 0; ic < M; ic += MC) {
                            const size_t mc = std::min(MC, M - ic);
                            for (size_t ir = 0; ir < mc; ir += 6) {
                                const size_t mr = std::min(static_cast<size_t>(6), mc - ir);
                                pack_a_panel_6_f64(mr, kc, &A[(ic + ir) * K + pc], K,
                                                   a_packed_ptr + ir * kc);
                            }
                            for (size_t jr_idx = j_start; jr_idx < j_end; ++jr_idx) {
                                const size_t jr = jr_idx * 8;
                                const size_t nr = std::min(static_cast<size_t>(8), nc - jr);
                                const double* b_slab = b_packed_ptr + jr * kc_cap;
                                for (size_t ir = 0; ir < mc; ir += 6) {
                                    const size_t mr = std::min(static_cast<size_t>(6), mc - ir);
                                    dispatch_micro_6x8_f64(kc, init_c, a_packed_ptr + ir * kc,
                                                           b_slab, &C[(ic + ir) * N + (jc + jr)], N,
                                                           mr, nr, use_asm_kernel);
                                }
                            }
                        }
                    }
                }
                if (jc + NC < N) {
                    #pragma omp barrier
                }
            }
        }
        return;
    }

    #pragma omp parallel num_threads(thread_count)
    {
        const int tid = omp_get_thread_num();
        const int nth = omp_get_num_threads();
        #pragma omp single nowait
        {
            if (actual_thread_count != 0) *actual_thread_count = nth;
        }
        const size_t p_start =
            (num_m_panels * static_cast<size_t>(tid)) / static_cast<size_t>(nth);
        const size_t p_end =
            (num_m_panels * static_cast<size_t>(tid + 1)) / static_cast<size_t>(nth);
        const size_t m_start = p_start * 6;
        const size_t m_end = std::min(M, p_end * 6);
        double* a_packed_ptr = ws.a_packed_f64_for_thread(tid);

        size_t tile_idx = 0;
        for (size_t jc = 0; jc < N; jc += NC) {
            const size_t nc = std::min(NC, N - jc);
            const size_t num_jr = (nc / 8) + ((nc % 8) != 0 ? 1 : 0);

            for (size_t pc = 0; pc < K; pc += KC, ++tile_idx) {
                const size_t kc = std::min(KC, K - pc);
                const bool init_c = (pc == 0);
                double* const b_cur = use_double_buf
                    ? (b_packed_ptr + (tile_idx & 1U) * b_slot_elems)
                    : b_packed_ptr;

                const std::ptrdiff_t num_jr_s = static_cast<std::ptrdiff_t>(num_jr);
                #pragma omp for schedule(static)
                for (std::ptrdiff_t jr_idx_s = 0; jr_idx_s < num_jr_s; ++jr_idx_s) {
                    const size_t jr_idx = static_cast<size_t>(jr_idx_s);
                    const size_t jr = jr_idx * 8;
                    const size_t nr = std::min(static_cast<size_t>(8), nc - jr);
                    pack_b_slab_8_f64(kc, nr, &B[pc * N + (jc + jr)], N,
                                      b_cur + jr * kc);
                }

                for (size_t ic = m_start; ic < m_end; ic += MC) {
                    const size_t mc = std::min(MC, m_end - ic);
                    for (size_t ir = 0; ir < mc; ir += 6) {
                        const size_t mr = std::min(static_cast<size_t>(6), mc - ir);
                        pack_a_panel_6_f64(mr, kc, &A[(ic + ir) * K + pc], K,
                                           a_packed_ptr + ir * kc);
                    }
                    for (size_t jr = 0; jr < nc; jr += 8) {
                        const size_t nr = std::min(static_cast<size_t>(8), nc - jr);
                        const double* b_slab = b_cur + jr * kc;
                        for (size_t ir = 0; ir < mc; ir += 6) {
                            const size_t mr = std::min(static_cast<size_t>(6), mc - ir);
                            dispatch_micro_6x8_f64(kc, init_c, a_packed_ptr + ir * kc,
                                                   b_slab, &C[(ic + ir) * N + (jc + jr)], N,
                                                   mr, nr, use_asm_kernel);
                        }
                    }
                }

                if (!use_double_buf && (pc + KC < K || jc + NC < N)) {
                    #pragma omp barrier
                }
            }
        }
    }
}
#endif


// ============================================================================
// Zero-Pack Thin-N Streaming AVX2+FMA Kernel (N in 1..4)
// L1d-resident K-tiled Bt[4][1024] on stack (0 KiB workspace), parallel on M.
// ============================================================================
static inline XK_TARGET_AVX2_FMA float hsum256_ps(__m256 v) {
    const __m128 lo = _mm256_castps256_ps128(v);
    const __m128 hi = _mm256_extractf128_ps(v, 1);
    __m128 s = _mm_add_ps(lo, hi);
    s = _mm_add_ps(s, _mm_movehl_ps(s, s));
    s = _mm_add_ss(s, _mm_shuffle_ps(s, s, 1));
    return _mm_cvtss_f32(s);
}

static XK_TARGET_AVX2_FMA void thin_n_block_f32(
    const float* XK_RESTRICT A, const float* XK_RESTRICT B, float* XK_RESTRICT C,
    size_t M, size_t K, size_t N, size_t i_begin, size_t i_end) {
    constexpr size_t KC_TN = 1024;
    alignas(32) float Bt[4][KC_TN];

    for (size_t pc = 0; pc < K; pc += KC_TN) {
        const size_t kc = std::min(KC_TN, K - pc);
        const bool first_k = (pc == 0);
        // Transpose tiny K_block x N (<= 16 KiB) into L1-resident contiguous columns
        for (size_t k = 0; k < kc; ++k) {
            const float* bp = B + (pc + k) * N;
            for (size_t n = 0; n < N; ++n) Bt[n][k] = bp[n];
        }

        if (N == 4) {
            size_t i = i_begin;
            for (; i + 1 < i_end; i += 2) {
                const float* a0 = A + i * K + pc;
                const float* a1 = A + (i + 1) * K + pc;
                __m256 c00 = _mm256_setzero_ps(), c01 = _mm256_setzero_ps(),
                       c02 = _mm256_setzero_ps(), c03 = _mm256_setzero_ps();
                __m256 c10 = _mm256_setzero_ps(), c11 = _mm256_setzero_ps(),
                       c12 = _mm256_setzero_ps(), c13 = _mm256_setzero_ps();
                size_t k = 0;
                for (; k + 7 < kc; k += 8) {
                    const __m256 b0 = _mm256_load_ps(&Bt[0][k]);
                    const __m256 b1 = _mm256_load_ps(&Bt[1][k]);
                    const __m256 b2 = _mm256_load_ps(&Bt[2][k]);
                    const __m256 b3 = _mm256_load_ps(&Bt[3][k]);
                    const __m256 va0 = _mm256_loadu_ps(a0 + k);
                    const __m256 va1 = _mm256_loadu_ps(a1 + k);
                    c00 = _mm256_fmadd_ps(va0, b0, c00);
                    c01 = _mm256_fmadd_ps(va0, b1, c01);
                    c02 = _mm256_fmadd_ps(va0, b2, c02);
                    c03 = _mm256_fmadd_ps(va0, b3, c03);
                    c10 = _mm256_fmadd_ps(va1, b0, c10);
                    c11 = _mm256_fmadd_ps(va1, b1, c11);
                    c12 = _mm256_fmadd_ps(va1, b2, c12);
                    c13 = _mm256_fmadd_ps(va1, b3, c13);
                }
                float s00 = hsum256_ps(c00), s01 = hsum256_ps(c01),
                      s02 = hsum256_ps(c02), s03 = hsum256_ps(c03);
                float s10 = hsum256_ps(c10), s11 = hsum256_ps(c11),
                      s12 = hsum256_ps(c12), s13 = hsum256_ps(c13);
                for (; k < kc; ++k) {
                    const float av0 = a0[k], av1 = a1[k];
                    s00 += av0 * Bt[0][k]; s01 += av0 * Bt[1][k];
                    s02 += av0 * Bt[2][k]; s03 += av0 * Bt[3][k];
                    s10 += av1 * Bt[0][k]; s11 += av1 * Bt[1][k];
                    s12 += av1 * Bt[2][k]; s13 += av1 * Bt[3][k];
                }
                float* cp0 = C + i * 4;
                float* cp1 = C + (i + 1) * 4;
                if (first_k) {
                    cp0[0] = s00; cp0[1] = s01; cp0[2] = s02; cp0[3] = s03;
                    cp1[0] = s10; cp1[1] = s11; cp1[2] = s12; cp1[3] = s13;
                } else {
                    cp0[0] += s00; cp0[1] += s01; cp0[2] += s02; cp0[3] += s03;
                    cp1[0] += s10; cp1[1] += s11; cp1[2] += s12; cp1[3] += s13;
                }
            }
            for (; i < i_end; ++i) {
                const float* a0 = A + i * K + pc;
                __m256 c0 = _mm256_setzero_ps(), c1 = _mm256_setzero_ps(),
                       c2 = _mm256_setzero_ps(), c3 = _mm256_setzero_ps();
                size_t k = 0;
                for (; k + 7 < kc; k += 8) {
                    const __m256 va = _mm256_loadu_ps(a0 + k);
                    c0 = _mm256_fmadd_ps(va, _mm256_load_ps(&Bt[0][k]), c0);
                    c1 = _mm256_fmadd_ps(va, _mm256_load_ps(&Bt[1][k]), c1);
                    c2 = _mm256_fmadd_ps(va, _mm256_load_ps(&Bt[2][k]), c2);
                    c3 = _mm256_fmadd_ps(va, _mm256_load_ps(&Bt[3][k]), c3);
                }
                float s0 = hsum256_ps(c0), s1 = hsum256_ps(c1),
                      s2 = hsum256_ps(c2), s3 = hsum256_ps(c3);
                for (; k < kc; ++k) {
                    const float av = a0[k];
                    s0 += av * Bt[0][k]; s1 += av * Bt[1][k];
                    s2 += av * Bt[2][k]; s3 += av * Bt[3][k];
                }
                float* cp = C + i * 4;
                if (first_k) { cp[0] = s0; cp[1] = s1; cp[2] = s2; cp[3] = s3; }
                else { cp[0] += s0; cp[1] += s1; cp[2] += s2; cp[3] += s3; }
            }
        } else {
            for (size_t i = i_begin; i < i_end; ++i) {
                const float* a0 = A + i * K + pc;
                for (size_t n = 0; n < N; ++n) {
                    __m256 acc0 = _mm256_setzero_ps();
                    __m256 acc1 = _mm256_setzero_ps();
                    size_t k = 0;
                    for (; k + 15 < kc; k += 16) {
                        acc0 = _mm256_fmadd_ps(_mm256_loadu_ps(a0 + k), _mm256_load_ps(&Bt[n][k]), acc0);
                        acc1 = _mm256_fmadd_ps(_mm256_loadu_ps(a0 + k + 8), _mm256_load_ps(&Bt[n][k + 8]), acc1);
                    }
                    acc0 = _mm256_add_ps(acc0, acc1);
                    for (; k + 7 < kc; k += 8) {
                        acc0 = _mm256_fmadd_ps(_mm256_loadu_ps(a0 + k), _mm256_load_ps(&Bt[n][k]), acc0);
                    }
                    float sum = hsum256_ps(acc0);
                    for (; k < kc; ++k) sum += a0[k] * Bt[n][k];
                    if (first_k) C[i * N + n] = sum;
                    else C[i * N + n] += sum;
                }
            }
        }
    }
    (void)M;
}

// ============================================================================
// Zero-Staging Stride-Aware BLAS Packing & Drivers (f32 and f64)
// Eliminates full-matrix staging copies for TransA/TransB/strided/alpha/beta.
// ============================================================================
static XK_TARGET_AVX2_FMA void pack_a_panel_6_strided_f32(
    size_t mr, size_t kc, const float* XK_RESTRICT A,
    size_t rsa, size_t csa, float alpha, float* XK_RESTRICT A_packed) {
    if (csa == 1 && alpha == 1.0f) {
        pack_a_panel_6_f32(mr, kc, A, rsa, A_packed);
        return;
    }
    const bool scale = (alpha != 1.0f);
    if (rsa == 1) {
        // TransA case: rows along mr are contiguous! Sequential loads along mr.
        for (size_t k = 0; k < kc; ++k) {
            const float* col = A + k * csa;
            for (size_t r = 0; r < mr; ++r) A_packed[r] = scale ? (alpha * col[r]) : col[r];
            for (size_t r = mr; r < 6; ++r) A_packed[r] = 0.0f;
            A_packed += 6;
        }
    } else if (csa == 1 && mr == 6) {
        // NoTrans with alpha != 1: pack then scale in registers
        pack_a_panel_6_f32(6, kc, A, rsa, A_packed);
        const __m256 va = _mm256_set1_ps(alpha);
        const size_t total = 6 * kc;
        size_t i = 0;
        for (; i + 7 < total; i += 8) {
            _mm256_storeu_ps(A_packed + i, _mm256_mul_ps(_mm256_loadu_ps(A_packed + i), va));
        }
        for (; i < total; ++i) A_packed[i] *= alpha;
    } else {
        for (size_t k = 0; k < kc; ++k) {
            for (size_t r = 0; r < mr; ++r) {
                const float v = A[r * rsa + k * csa];
                A_packed[r] = scale ? (alpha * v) : v;
            }
            for (size_t r = mr; r < 6; ++r) A_packed[r] = 0.0f;
            A_packed += 6;
        }
    }
}

static XK_TARGET_AVX2_FMA void pack_b_slab_16_strided_f32(
    size_t kc, size_t nr, const float* XK_RESTRICT B,
    size_t rsb, size_t csb, float* XK_RESTRICT B_packed) {
    if (csb == 1) {
        pack_b_slab_16_f32(kc, nr, B, rsb, B_packed);
        return;
    }
    if (rsb == 1 && nr == 16) {
        // TransB case: B[k][c] = B_orig[c * csb + k]; transpose 4x4 blocks via SSE
        size_t k = 0;
        for (; k + 3 < kc; k += 4) {
            for (size_t c0 = 0; c0 < 16; c0 += 4) {
                __m128 r0 = _mm_loadu_ps(&B[(c0 + 0) * csb + k]);
                __m128 r1 = _mm_loadu_ps(&B[(c0 + 1) * csb + k]);
                __m128 r2 = _mm_loadu_ps(&B[(c0 + 2) * csb + k]);
                __m128 r3 = _mm_loadu_ps(&B[(c0 + 3) * csb + k]);
                _MM_TRANSPOSE4_PS(r0, r1, r2, r3);
                _mm_storeu_ps(B_packed + 0 * 16 + c0, r0);
                _mm_storeu_ps(B_packed + 1 * 16 + c0, r1);
                _mm_storeu_ps(B_packed + 2 * 16 + c0, r2);
                _mm_storeu_ps(B_packed + 3 * 16 + c0, r3);
            }
            B_packed += 64;
        }
        for (; k < kc; ++k) {
            for (size_t c = 0; c < 16; ++c) B_packed[c] = B[c * csb + k];
            B_packed += 16;
        }
        return;
    }
    for (size_t k = 0; k < kc; ++k) {
        for (size_t c = 0; c < nr; ++c) B_packed[c] = B[k * rsb + c * csb];
        for (size_t c = nr; c < 16; ++c) B_packed[c] = 0.0f;
        B_packed += 16;
    }
}

template <bool FUSED>
static XK_TARGET_AVX2_FMA void gemm_avx2_blis_blas_f32_impl(
    XK_Transpose trans_a, XK_Transpose trans_b,
    size_t M, size_t N, size_t K,
    float alpha, const float* A, size_t lda,
    const float* B, size_t ldb,
    float beta, float* C, size_t ldc,
    size_t MC, size_t KC, size_t NC,
    int thread_count, XK_ParallelAxis axis,
    XK_Workspace& ws, int* actual_thread_count,
    bool use_asm_kernel,
    const XK_EpilogueDesc<float>* epi) {
    const size_t rsa = (trans_a == XK_Transpose::NoTrans) ? lda : 1;
    const size_t csa = (trans_a == XK_Transpose::NoTrans) ? 1 : lda;
    const size_t rsb = (trans_b == XK_Transpose::NoTrans) ? ldb : 1;
    const size_t csb = (trans_b == XK_Transpose::NoTrans) ? 1 : ldb;

    if (thread_count < 1) thread_count = 1;
    const size_t num_m_panels = (M / 6) + ((M % 6) != 0 ? 1 : 0);
    const size_t num_n_slabs = (N / 16) + ((N % 16) != 0 ? 1 : 0);
    if (axis == XK_ParallelAxis::Auto || axis == XK_ParallelAxis::None) {
        axis = (num_m_panels < static_cast<size_t>(thread_count) && num_n_slabs > num_m_panels)
                   ? XK_ParallelAxis::AxisN : XK_ParallelAxis::AxisM;
    }
    const size_t max_units = (axis == XK_ParallelAxis::AxisN) ? num_n_slabs : num_m_panels;
    if (max_units <= 1) thread_count = 1;
    else if (static_cast<size_t>(thread_count) > max_units) thread_count = static_cast<int>(max_units);

    // Pre-scale C by beta once when beta != 0 and beta != 1 (NaN-safe when beta == 0)
    if (beta != 0.0f && beta != 1.0f) {
        const __m256 vb = _mm256_set1_ps(beta);
#if defined(_OPENMP)
        #pragma omp parallel for schedule(static) num_threads(thread_count) if(thread_count > 1 && M >= 32)
        for (std::ptrdiff_t i_s = 0; i_s < static_cast<std::ptrdiff_t>(M); ++i_s) {
            float* row = C + static_cast<size_t>(i_s) * ldc;
            size_t j = 0;
            for (; j + 7 < N; j += 8) _mm256_storeu_ps(row + j, _mm256_mul_ps(_mm256_loadu_ps(row + j), vb));
            for (; j < N; ++j) row[j] *= beta;
        }
#else
        for (size_t i = 0; i < M; ++i) {
            float* row = C + i * ldc;
            size_t j = 0;
            for (; j + 7 < N; j += 8) _mm256_storeu_ps(row + j, _mm256_mul_ps(_mm256_loadu_ps(row + j), vb));
            for (; j < N; ++j) row[j] *= beta;
        }
#endif
    }

    const size_t mc_cap = xk_detail::checked_round_up(std::min(M, MC), 6);
    const size_t kc_cap = std::min(K, KC);
    const size_t nc_cap = xk_detail::checked_round_up(std::min(N, NC), 16);
    const size_t a_need = xk_detail::checked_element_count(mc_cap, kc_cap);
    const size_t b_need = xk_detail::checked_element_count(kc_cap, nc_cap);
    const size_t b_slot_elems = xk_detail::checked_round_up(b_need, 16);
    const bool use_double_buf =
        (thread_count > 1) && (axis == XK_ParallelAxis::AxisM) && (K > KC || N > NC) &&
        can_double_buffer_b_panel(sizeof(float), b_slot_elems, a_need,
                                  thread_count, ws.memory_budget_bytes());
    ws.prepare_f32(use_double_buf ? (b_slot_elems * 2) : b_need, a_need, thread_count);
    float* b_packed_ptr = ws.b_packed();

#if defined(_OPENMP)
    if (thread_count > 1) {
        if (axis == XK_ParallelAxis::AxisN) {
            #pragma omp parallel num_threads(thread_count)
            {
                const int tid = omp_get_thread_num();
                const int nth = omp_get_num_threads();
                #pragma omp single nowait
                {
                    if (actual_thread_count != nullptr) *actual_thread_count = nth;
                }
                float* a_packed_ptr = ws.a_packed_for_thread(tid);

                for (size_t jc = 0; jc < N; jc += NC) {
                    const size_t nc = std::min(NC, N - jc);
                    const size_t num_jr = (nc / 16) + ((nc % 16) != 0 ? 1 : 0);
                    const size_t j_start = (num_jr * static_cast<size_t>(tid)) / static_cast<size_t>(nth);
                    const size_t j_end = (num_jr * static_cast<size_t>(tid + 1)) / static_cast<size_t>(nth);

                    if (j_start < j_end) {
                        for (size_t pc = 0; pc < K; pc += KC) {
                            const size_t kc = std::min(KC, K - pc);
                            const bool init_c = (pc == 0 && beta == 0.0f);
                            const bool last_k = (pc + kc >= K);

                            for (size_t jr_idx = j_start; jr_idx < j_end; ++jr_idx) {
                                const size_t jr = jr_idx * 16;
                                const size_t nr = std::min(static_cast<size_t>(16), nc - jr);
                                pack_b_slab_16_strided_f32(kc, nr, B + pc * rsb + (jc + jr) * csb,
                                                           rsb, csb, b_packed_ptr + jr * kc_cap);
                            }

                            for (size_t ic = 0; ic < M; ic += MC) {
                                const size_t mc = std::min(MC, M - ic);
                                for (size_t ir = 0; ir < mc; ir += 6) {
                                    const size_t mr = std::min(static_cast<size_t>(6), mc - ir);
                                    pack_a_panel_6_strided_f32(mr, kc, A + (ic + ir) * rsa + pc * csa,
                                                               rsa, csa, alpha, a_packed_ptr + ir * kc);
                                }
                                for (size_t jr_idx = j_start; jr_idx < j_end; ++jr_idx) {
                                    const size_t jr = jr_idx * 16;
                                    const size_t nr = std::min(static_cast<size_t>(16), nc - jr);
                                    const float* b_slab = b_packed_ptr + jr * kc_cap;
                                    for (size_t ir = 0; ir < mc; ir += 6) {
                                        const size_t mr = std::min(static_cast<size_t>(6), mc - ir);
                                        dispatch_micro_6x16_f32_epi<FUSED>(
                                            kc, init_c, a_packed_ptr + ir * kc, b_slab,
                                            &C[(ic + ir) * ldc + (jc + jr)], ldc,
                                            mr, nr, use_asm_kernel, epi,
                                            ic + ir, jc + jr, last_k);
                                    }
                                }
                            }
                        }
                    }
                    if (jc + NC < N) {
                        #pragma omp barrier
                    }
                }
            }
            return;
        }

        #pragma omp parallel num_threads(thread_count)
        {
            const int tid = omp_get_thread_num();
            const int nth = omp_get_num_threads();
            #pragma omp single nowait
            {
                if (actual_thread_count != nullptr) *actual_thread_count = nth;
            }
            const size_t p_start = (num_m_panels * static_cast<size_t>(tid)) / static_cast<size_t>(nth);
            const size_t p_end = (num_m_panels * static_cast<size_t>(tid + 1)) / static_cast<size_t>(nth);
            const size_t m_start = p_start * 6;
            const size_t m_end = std::min(M, p_end * 6);
            float* a_packed_ptr = ws.a_packed_for_thread(tid);

            size_t tile_idx = 0;
            for (size_t jc = 0; jc < N; jc += NC) {
                const size_t nc = std::min(NC, N - jc);
                const size_t num_jr = (nc / 16) + ((nc % 16) != 0 ? 1 : 0);
                for (size_t pc = 0; pc < K; pc += KC, ++tile_idx) {
                    const size_t kc = std::min(KC, K - pc);
                    const bool init_c = (pc == 0 && beta == 0.0f);
                    const bool last_k = (pc + kc >= K);
                    float* const b_cur = use_double_buf
                        ? (b_packed_ptr + (tile_idx & 1U) * b_slot_elems)
                        : b_packed_ptr;

                    #pragma omp for schedule(static)
                    for (std::ptrdiff_t jr_idx_s = 0; jr_idx_s < static_cast<std::ptrdiff_t>(num_jr); ++jr_idx_s) {
                        const size_t jr = static_cast<size_t>(jr_idx_s) * 16;
                        const size_t nr = std::min(static_cast<size_t>(16), nc - jr);
                        pack_b_slab_16_strided_f32(kc, nr, B + pc * rsb + (jc + jr) * csb,
                                                   rsb, csb, b_cur + jr * kc);
                    }

                    for (size_t ic = m_start; ic < m_end; ic += MC) {
                        const size_t mc = std::min(MC, m_end - ic);
                        for (size_t ir = 0; ir < mc; ir += 6) {
                            const size_t mr = std::min(static_cast<size_t>(6), mc - ir);
                            pack_a_panel_6_strided_f32(mr, kc, A + (ic + ir) * rsa + pc * csa,
                                                       rsa, csa, alpha, a_packed_ptr + ir * kc);
                        }
                        for (size_t jr = 0; jr < nc; jr += 16) {
                            const size_t nr = std::min(static_cast<size_t>(16), nc - jr);
                            const float* b_slab = b_cur + jr * kc;
                            for (size_t ir = 0; ir < mc; ir += 6) {
                                const size_t mr = std::min(static_cast<size_t>(6), mc - ir);
                                dispatch_micro_6x16_f32_epi<FUSED>(
                                    kc, init_c, a_packed_ptr + ir * kc, b_slab,
                                    &C[(ic + ir) * ldc + (jc + jr)], ldc,
                                    mr, nr, use_asm_kernel, epi,
                                    ic + ir, jc + jr, last_k);
                            }
                        }
                    }
                    if (!use_double_buf && (pc + KC < K || jc + NC < N)) {
                        #pragma omp barrier
                    }
                }
            }
        }
        return;
    }
#endif
    if (actual_thread_count != nullptr) *actual_thread_count = 1;
    float* a_packed_ptr = ws.a_packed_for_thread(0);
    for (size_t jc = 0; jc < N; jc += NC) {
        const size_t nc = std::min(NC, N - jc);
        for (size_t pc = 0; pc < K; pc += KC) {
            const size_t kc = std::min(KC, K - pc);
            const bool init_c = (pc == 0 && beta == 0.0f);
            const bool last_k = (pc + kc >= K);
            for (size_t jr = 0; jr < nc; jr += 16) {
                const size_t nr = std::min(static_cast<size_t>(16), nc - jr);
                pack_b_slab_16_strided_f32(kc, nr, B + pc * rsb + (jc + jr) * csb,
                                           rsb, csb, b_packed_ptr + jr * kc);
            }
            for (size_t ic = 0; ic < M; ic += MC) {
                const size_t mc = std::min(MC, M - ic);
                for (size_t ir = 0; ir < mc; ir += 6) {
                    const size_t mr = std::min(static_cast<size_t>(6), mc - ir);
                    pack_a_panel_6_strided_f32(mr, kc, A + (ic + ir) * rsa + pc * csa,
                                               rsa, csa, alpha, a_packed_ptr + ir * kc);
                }
                for (size_t jr = 0; jr < nc; jr += 16) {
                    const size_t nr = std::min(static_cast<size_t>(16), nc - jr);
                    const float* b_slab = b_packed_ptr + jr * kc;
                    for (size_t ir = 0; ir < mc; ir += 6) {
                        const size_t mr = std::min(static_cast<size_t>(6), mc - ir);
                        dispatch_micro_6x16_f32_epi<FUSED>(
                            kc, init_c, a_packed_ptr + ir * kc, b_slab,
                            &C[(ic + ir) * ldc + (jc + jr)], ldc,
                            mr, nr, use_asm_kernel, epi,
                            ic + ir, jc + jr, last_k);
                    }
                }
            }
        }
    }
}

// ============================================================================
// BLIS f32 driver with a caller-owned, pre-packed B operand
// ============================================================================
// B_packed layout (see XK_pack_matrix_b_f32):
//   [k_block][n_slab][kc_packed][16]
// Each slab is kc_packed rows of 16 floats; the final K-block only uses
// (K - k_block * kc_packed) rows but keeps the same slab stride. B is
// read-only here, so the driver needs no B scratchpad and no barriers, and
// the fused epilogue still runs exactly once, after the final K-block.
template <bool FUSED>
static XK_TARGET_AVX2_FMA void gemm_avx2_blis_blas_f32_packed_b_impl(
    XK_Transpose trans_a,
    size_t M, size_t N, size_t K,
    float alpha, const float* A, size_t lda,
    float beta, float* C, size_t ldc,
    const float* B_packed, size_t kc_packed,
    size_t MC, size_t NC,
    int thread_count, XK_ParallelAxis axis,
    XK_Workspace& ws, int* actual_thread_count,
    bool use_asm_kernel,
    const XK_EpilogueDesc<float>* epi) {
    const size_t rsa = (trans_a == XK_Transpose::NoTrans) ? lda : 1;
    const size_t csa = (trans_a == XK_Transpose::NoTrans) ? 1 : lda;

    if (thread_count < 1) thread_count = 1;
    if (kc_packed == 0) return;  // defensive; the API validates this

    // Global 16-column slab indexing requires NC to be a multiple of 16.
    if (NC < 16) NC = 16;
    NC = (NC / 16) * 16;

    const size_t num_m_panels = (M / 6) + ((M % 6) != 0 ? 1 : 0);
    const size_t num_n_slabs = (N / 16) + ((N % 16) != 0 ? 1 : 0);
    if (axis == XK_ParallelAxis::Auto || axis == XK_ParallelAxis::None) {
        axis = (num_m_panels < static_cast<size_t>(thread_count) &&
                num_n_slabs > num_m_panels)
                   ? XK_ParallelAxis::AxisN
                   : XK_ParallelAxis::AxisM;
    }
    const size_t max_units =
        (axis == XK_ParallelAxis::AxisN) ? num_n_slabs : num_m_panels;
    if (max_units <= 1) thread_count = 1;
    else if (static_cast<size_t>(thread_count) > max_units) {
        thread_count = static_cast<int>(max_units);
    }

    // Pre-scale C by beta once when beta != 0 and beta != 1 (NaN-safe when beta == 0)
    if (beta != 0.0f && beta != 1.0f) {
        const __m256 vb = _mm256_set1_ps(beta);
#if defined(_OPENMP)
        #pragma omp parallel for schedule(static) num_threads(thread_count) if(thread_count > 1 && M >= 32)
        for (std::ptrdiff_t i_s = 0; i_s < static_cast<std::ptrdiff_t>(M); ++i_s) {
            float* row = C + static_cast<size_t>(i_s) * ldc;
            size_t j = 0;
            for (; j + 7 < N; j += 8) _mm256_storeu_ps(row + j, _mm256_mul_ps(_mm256_loadu_ps(row + j), vb));
            for (; j < N; ++j) row[j] *= beta;
        }
#else
        for (size_t i = 0; i < M; ++i) {
            float* row = C + i * ldc;
            size_t j = 0;
            for (; j + 7 < N; j += 8) _mm256_storeu_ps(row + j, _mm256_mul_ps(_mm256_loadu_ps(row + j), vb));
            for (; j < N; ++j) row[j] *= beta;
        }
#endif
    }

    const size_t mc_cap = xk_detail::checked_round_up(std::min(M, MC), 6);
    const size_t kc_cap = std::min(K, kc_packed);
    const size_t a_need = xk_detail::checked_element_count(mc_cap, kc_cap);
    ws.prepare_f32(0, a_need, thread_count);

    const size_t slab_elems = xk_detail::checked_element_count(kc_packed, 16);
    const size_t k_block_elems =
        xk_detail::checked_element_count(num_n_slabs, slab_elems);

#if defined(_OPENMP)
    if (thread_count > 1) {
        if (axis == XK_ParallelAxis::AxisN) {
            #pragma omp parallel num_threads(thread_count)
            {
                const int tid = omp_get_thread_num();
                const int nth = omp_get_num_threads();
                #pragma omp single nowait
                {
                    if (actual_thread_count != nullptr) *actual_thread_count = nth;
                }
                float* a_packed_ptr = ws.a_packed_for_thread(tid);

                for (size_t jc = 0; jc < N; jc += NC) {
                    const size_t nc = std::min(NC, N - jc);
                    const size_t num_jr = (nc / 16) + ((nc % 16) != 0 ? 1 : 0);
                    const size_t j_start =
                        (num_jr * static_cast<size_t>(tid)) / static_cast<size_t>(nth);
                    const size_t j_end =
                        (num_jr * static_cast<size_t>(tid + 1)) / static_cast<size_t>(nth);

                    if (j_start < j_end) {
                        for (size_t pc = 0; pc < K; pc += kc_packed) {
                            const size_t kc = std::min(kc_packed, K - pc);
                            const size_t pb = pc / kc_packed;
                            const bool init_c = (pc == 0 && beta == 0.0f);
                            const bool last_k = (pc + kc >= K);
                            const float* b_block = B_packed + pb * k_block_elems;

                            for (size_t ic = 0; ic < M; ic += MC) {
                                const size_t mc = std::min(MC, M - ic);
                                for (size_t ir = 0; ir < mc; ir += 6) {
                                    const size_t mr = std::min(static_cast<size_t>(6), mc - ir);
                                    pack_a_panel_6_strided_f32(
                                        mr, kc, A + (ic + ir) * rsa + pc * csa,
                                        rsa, csa, alpha, a_packed_ptr + ir * kc);
                                }
                                for (size_t jr_idx = j_start; jr_idx < j_end; ++jr_idx) {
                                    const size_t jr = jr_idx * 16;
                                    const size_t nr = std::min(static_cast<size_t>(16), nc - jr);
                                    const float* b_slab =
                                        b_block + ((jc + jr) / 16) * slab_elems;
                                    for (size_t ir = 0; ir < mc; ir += 6) {
                                        const size_t mr = std::min(static_cast<size_t>(6), mc - ir);
                                        dispatch_micro_6x16_f32_epi<FUSED>(
                                            kc, init_c, a_packed_ptr + ir * kc, b_slab,
                                            &C[(ic + ir) * ldc + (jc + jr)], ldc,
                                            mr, nr, use_asm_kernel, epi,
                                            ic + ir, jc + jr, last_k);
                                    }
                                }
                            }
                        }
                    }
                    // No barrier: B_packed is read-only and A scratch is per-thread.
                }
            }
            return;
        }

        #pragma omp parallel num_threads(thread_count)
        {
            const int tid = omp_get_thread_num();
            const int nth = omp_get_num_threads();
            #pragma omp single nowait
            {
                if (actual_thread_count != nullptr) *actual_thread_count = nth;
            }
            const size_t p_start =
                (num_m_panels * static_cast<size_t>(tid)) / static_cast<size_t>(nth);
            const size_t p_end =
                (num_m_panels * static_cast<size_t>(tid + 1)) / static_cast<size_t>(nth);
            const size_t m_start = p_start * 6;
            const size_t m_end = std::min(M, p_end * 6);
            float* a_packed_ptr = ws.a_packed_for_thread(tid);

            for (size_t jc = 0; jc < N; jc += NC) {
                const size_t nc = std::min(NC, N - jc);
                for (size_t pc = 0; pc < K; pc += kc_packed) {
                    const size_t kc = std::min(kc_packed, K - pc);
                    const size_t pb = pc / kc_packed;
                    const bool init_c = (pc == 0 && beta == 0.0f);
                    const bool last_k = (pc + kc >= K);
                    const float* b_block = B_packed + pb * k_block_elems;

                    for (size_t ic = m_start; ic < m_end; ic += MC) {
                        const size_t mc = std::min(MC, m_end - ic);
                        for (size_t ir = 0; ir < mc; ir += 6) {
                            const size_t mr = std::min(static_cast<size_t>(6), mc - ir);
                            pack_a_panel_6_strided_f32(
                                mr, kc, A + (ic + ir) * rsa + pc * csa,
                                rsa, csa, alpha, a_packed_ptr + ir * kc);
                        }
                        for (size_t jr = 0; jr < nc; jr += 16) {
                            const size_t nr = std::min(static_cast<size_t>(16), nc - jr);
                            const float* b_slab =
                                b_block + ((jc + jr) / 16) * slab_elems;
                            for (size_t ir = 0; ir < mc; ir += 6) {
                                const size_t mr = std::min(static_cast<size_t>(6), mc - ir);
                                dispatch_micro_6x16_f32_epi<FUSED>(
                                    kc, init_c, a_packed_ptr + ir * kc, b_slab,
                                    &C[(ic + ir) * ldc + (jc + jr)], ldc,
                                    mr, nr, use_asm_kernel, epi,
                                    ic + ir, jc + jr, last_k);
                            }
                        }
                    }
                }
            }
        }
        return;
    }
#endif
    if (actual_thread_count != nullptr) *actual_thread_count = 1;
    float* a_packed_ptr = ws.a_packed_for_thread(0);
    for (size_t jc = 0; jc < N; jc += NC) {
        const size_t nc = std::min(NC, N - jc);
        for (size_t pc = 0; pc < K; pc += kc_packed) {
            const size_t kc = std::min(kc_packed, K - pc);
            const size_t pb = pc / kc_packed;
            const bool init_c = (pc == 0 && beta == 0.0f);
            const bool last_k = (pc + kc >= K);
            const float* b_block = B_packed + pb * k_block_elems;
            for (size_t ic = 0; ic < M; ic += MC) {
                const size_t mc = std::min(MC, M - ic);
                for (size_t ir = 0; ir < mc; ir += 6) {
                    const size_t mr = std::min(static_cast<size_t>(6), mc - ir);
                    pack_a_panel_6_strided_f32(
                        mr, kc, A + (ic + ir) * rsa + pc * csa,
                        rsa, csa, alpha, a_packed_ptr + ir * kc);
                }
                for (size_t jr = 0; jr < nc; jr += 16) {
                    const size_t nr = std::min(static_cast<size_t>(16), nc - jr);
                    const float* b_slab = b_block + ((jc + jr) / 16) * slab_elems;
                    for (size_t ir = 0; ir < mc; ir += 6) {
                        const size_t mr = std::min(static_cast<size_t>(6), mc - ir);
                        dispatch_micro_6x16_f32_epi<FUSED>(
                            kc, init_c, a_packed_ptr + ir * kc, b_slab,
                            &C[(ic + ir) * ldc + (jc + jr)], ldc,
                            mr, nr, use_asm_kernel, epi,
                            ic + ir, jc + jr, last_k);
                    }
                }
            }
        }
    }
}

static XK_TARGET_AVX2_FMA void pack_a_panel_6_strided_f64(
    size_t mr, size_t kc, const double* XK_RESTRICT A,
    size_t rsa, size_t csa, double alpha, double* XK_RESTRICT A_packed) {
    if (csa == 1 && alpha == 1.0) {
        pack_a_panel_6_f64(mr, kc, A, rsa, A_packed);
        return;
    }
    const bool scale = (alpha != 1.0);
    if (rsa == 1) {
        for (size_t k = 0; k < kc; ++k) {
            const double* col = A + k * csa;
            for (size_t r = 0; r < mr; ++r) A_packed[r] = scale ? (alpha * col[r]) : col[r];
            for (size_t r = mr; r < 6; ++r) A_packed[r] = 0.0;
            A_packed += 6;
        }
    } else if (csa == 1 && mr == 6) {
        pack_a_panel_6_f64(6, kc, A, rsa, A_packed);
        const __m256d va = _mm256_set1_pd(alpha);
        const size_t total = 6 * kc;
        size_t i = 0;
        for (; i + 3 < total; i += 4) {
            _mm256_storeu_pd(A_packed + i, _mm256_mul_pd(_mm256_loadu_pd(A_packed + i), va));
        }
        for (; i < total; ++i) A_packed[i] *= alpha;
    } else {
        for (size_t k = 0; k < kc; ++k) {
            for (size_t r = 0; r < mr; ++r) {
                const double v = A[r * rsa + k * csa];
                A_packed[r] = scale ? (alpha * v) : v;
            }
            for (size_t r = mr; r < 6; ++r) A_packed[r] = 0.0;
            A_packed += 6;
        }
    }
}

static XK_TARGET_AVX2_FMA void pack_b_slab_8_strided_f64(
    size_t kc, size_t nr, const double* XK_RESTRICT B,
    size_t rsb, size_t csb, double* XK_RESTRICT B_packed) {
    if (csb == 1) {
        pack_b_slab_8_f64(kc, nr, B, rsb, B_packed);
        return;
    }
    if (rsb == 1 && nr == 8) {
        size_t k = 0;
        for (; k + 1 < kc; k += 2) {
            for (size_t c = 0; c < 8; c += 2) {
                const __m128d r0 = _mm_loadu_pd(&B[(c + 0) * csb + k]);
                const __m128d r1 = _mm_loadu_pd(&B[(c + 1) * csb + k]);
                _mm_storeu_pd(B_packed + 0 * 8 + c, _mm_unpacklo_pd(r0, r1));
                _mm_storeu_pd(B_packed + 1 * 8 + c, _mm_unpackhi_pd(r0, r1));
            }
            B_packed += 16;
        }
        for (; k < kc; ++k) {
            for (size_t c = 0; c < 8; ++c) B_packed[c] = B[c * csb + k];
            B_packed += 8;
        }
        return;
    }
    for (size_t k = 0; k < kc; ++k) {
        for (size_t c = 0; c < nr; ++c) B_packed[c] = B[k * rsb + c * csb];
        for (size_t c = nr; c < 8; ++c) B_packed[c] = 0.0;
        B_packed += 8;
    }
}

template <bool FUSED>
static XK_TARGET_AVX2_FMA void gemm_avx2_blis_blas_f64_impl(
    XK_Transpose trans_a, XK_Transpose trans_b,
    size_t M, size_t N, size_t K,
    double alpha, const double* A, size_t lda,
    const double* B, size_t ldb,
    double beta, double* C, size_t ldc,
    size_t MC, size_t KC, size_t NC,
    int thread_count, XK_ParallelAxis axis,
    XK_Workspace& ws, int* actual_thread_count,
    bool use_asm_kernel,
    const XK_EpilogueDesc<double>* epi) {
    const size_t rsa = (trans_a == XK_Transpose::NoTrans) ? lda : 1;
    const size_t csa = (trans_a == XK_Transpose::NoTrans) ? 1 : lda;
    const size_t rsb = (trans_b == XK_Transpose::NoTrans) ? ldb : 1;
    const size_t csb = (trans_b == XK_Transpose::NoTrans) ? 1 : ldb;

    if (thread_count < 1) thread_count = 1;
    const size_t num_m_panels = (M / 6) + ((M % 6) != 0 ? 1 : 0);
    const size_t num_n_slabs = (N / 8) + ((N % 8) != 0 ? 1 : 0);
    if (axis == XK_ParallelAxis::Auto || axis == XK_ParallelAxis::None) {
        axis = (num_m_panels < static_cast<size_t>(thread_count) && num_n_slabs > num_m_panels)
                   ? XK_ParallelAxis::AxisN : XK_ParallelAxis::AxisM;
    }
    const size_t max_units = (axis == XK_ParallelAxis::AxisN) ? num_n_slabs : num_m_panels;
    if (max_units <= 1) thread_count = 1;
    else if (static_cast<size_t>(thread_count) > max_units) thread_count = static_cast<int>(max_units);

    if (beta != 0.0 && beta != 1.0) {
        const __m256d vb = _mm256_set1_pd(beta);
#if defined(_OPENMP)
        #pragma omp parallel for schedule(static) num_threads(thread_count) if(thread_count > 1 && M >= 32)
        for (std::ptrdiff_t i_s = 0; i_s < static_cast<std::ptrdiff_t>(M); ++i_s) {
            double* row = C + static_cast<size_t>(i_s) * ldc;
            size_t j = 0;
            for (; j + 3 < N; j += 4) _mm256_storeu_pd(row + j, _mm256_mul_pd(_mm256_loadu_pd(row + j), vb));
            for (; j < N; ++j) row[j] *= beta;
        }
#else
        for (size_t i = 0; i < M; ++i) {
            double* row = C + i * ldc;
            size_t j = 0;
            for (; j + 3 < N; j += 4) _mm256_storeu_pd(row + j, _mm256_mul_pd(_mm256_loadu_pd(row + j), vb));
            for (; j < N; ++j) row[j] *= beta;
        }
#endif
    }

    const size_t mc_cap = xk_detail::checked_round_up(std::min(M, MC), 6);
    const size_t kc_cap = std::min(K, KC);
    const size_t nc_cap = xk_detail::checked_round_up(std::min(N, NC), 8);
    const size_t a_need = xk_detail::checked_element_count(mc_cap, kc_cap);
    const size_t b_need = xk_detail::checked_element_count(kc_cap, nc_cap);
    const size_t b_slot_elems = xk_detail::checked_round_up(b_need, 8);
    const bool use_double_buf =
        (thread_count > 1) && (axis == XK_ParallelAxis::AxisM) && (K > KC || N > NC) &&
        can_double_buffer_b_panel(sizeof(double), b_slot_elems, a_need,
                                  thread_count, ws.memory_budget_bytes());
    ws.prepare_f64(use_double_buf ? (b_slot_elems * 2) : b_need, a_need, thread_count);
    double* b_packed_ptr = ws.b_packed_f64();

#if defined(_OPENMP)
    if (thread_count > 1) {
        if (axis == XK_ParallelAxis::AxisN) {
            #pragma omp parallel num_threads(thread_count)
            {
                const int tid = omp_get_thread_num();
                const int nth = omp_get_num_threads();
                #pragma omp single nowait
                {
                    if (actual_thread_count != nullptr) *actual_thread_count = nth;
                }
                double* a_packed_ptr = ws.a_packed_f64_for_thread(tid);

                for (size_t jc = 0; jc < N; jc += NC) {
                    const size_t nc = std::min(NC, N - jc);
                    const size_t num_jr = (nc / 8) + ((nc % 8) != 0 ? 1 : 0);
                    const size_t j_start = (num_jr * static_cast<size_t>(tid)) / static_cast<size_t>(nth);
                    const size_t j_end = (num_jr * static_cast<size_t>(tid + 1)) / static_cast<size_t>(nth);

                    if (j_start < j_end) {
                        for (size_t pc = 0; pc < K; pc += KC) {
                            const size_t kc = std::min(KC, K - pc);
                            const bool init_c = (pc == 0 && beta == 0.0);
                            const bool last_k = (pc + kc >= K);

                            for (size_t jr_idx = j_start; jr_idx < j_end; ++jr_idx) {
                                const size_t jr = jr_idx * 8;
                                const size_t nr = std::min(static_cast<size_t>(8), nc - jr);
                                pack_b_slab_8_strided_f64(kc, nr, B + pc * rsb + (jc + jr) * csb,
                                                          rsb, csb, b_packed_ptr + jr * kc_cap);
                            }

                            for (size_t ic = 0; ic < M; ic += MC) {
                                const size_t mc = std::min(MC, M - ic);
                                for (size_t ir = 0; ir < mc; ir += 6) {
                                    const size_t mr = std::min(static_cast<size_t>(6), mc - ir);
                                    pack_a_panel_6_strided_f64(mr, kc, A + (ic + ir) * rsa + pc * csa,
                                                               rsa, csa, alpha, a_packed_ptr + ir * kc);
                                }
                                for (size_t jr_idx = j_start; jr_idx < j_end; ++jr_idx) {
                                    const size_t jr = jr_idx * 8;
                                    const size_t nr = std::min(static_cast<size_t>(8), nc - jr);
                                    const double* b_slab = b_packed_ptr + jr * kc_cap;
                                    for (size_t ir = 0; ir < mc; ir += 6) {
                                        const size_t mr = std::min(static_cast<size_t>(6), mc - ir);
                                        dispatch_micro_6x8_f64_epi<FUSED>(
                                            kc, init_c, a_packed_ptr + ir * kc, b_slab,
                                            &C[(ic + ir) * ldc + (jc + jr)], ldc,
                                            mr, nr, use_asm_kernel, epi,
                                            ic + ir, jc + jr, last_k);
                                    }
                                }
                            }
                        }
                    }
                    if (jc + NC < N) {
                        #pragma omp barrier
                    }
                }
            }
            return;
        }

        #pragma omp parallel num_threads(thread_count)
        {
            const int tid = omp_get_thread_num();
            const int nth = omp_get_num_threads();
            #pragma omp single nowait
            {
                if (actual_thread_count != nullptr) *actual_thread_count = nth;
            }
            const size_t p_start = (num_m_panels * static_cast<size_t>(tid)) / static_cast<size_t>(nth);
            const size_t p_end = (num_m_panels * static_cast<size_t>(tid + 1)) / static_cast<size_t>(nth);
            const size_t m_start = p_start * 6;
            const size_t m_end = std::min(M, p_end * 6);
            double* a_packed_ptr = ws.a_packed_f64_for_thread(tid);

            size_t tile_idx = 0;
            for (size_t jc = 0; jc < N; jc += NC) {
                const size_t nc = std::min(NC, N - jc);
                const size_t num_jr = (nc / 8) + ((nc % 8) != 0 ? 1 : 0);
                for (size_t pc = 0; pc < K; pc += KC, ++tile_idx) {
                    const size_t kc = std::min(KC, K - pc);
                    const bool init_c = (pc == 0 && beta == 0.0);
                    const bool last_k = (pc + kc >= K);
                    double* const b_cur = use_double_buf
                        ? (b_packed_ptr + (tile_idx & 1U) * b_slot_elems)
                        : b_packed_ptr;

                    #pragma omp for schedule(static)
                    for (std::ptrdiff_t jr_idx_s = 0; jr_idx_s < static_cast<std::ptrdiff_t>(num_jr); ++jr_idx_s) {
                        const size_t jr = static_cast<size_t>(jr_idx_s) * 8;
                        const size_t nr = std::min(static_cast<size_t>(8), nc - jr);
                        pack_b_slab_8_strided_f64(kc, nr, B + pc * rsb + (jc + jr) * csb,
                                                  rsb, csb, b_cur + jr * kc);
                    }

                    for (size_t ic = m_start; ic < m_end; ic += MC) {
                        const size_t mc = std::min(MC, m_end - ic);
                        for (size_t ir = 0; ir < mc; ir += 6) {
                            const size_t mr = std::min(static_cast<size_t>(6), mc - ir);
                            pack_a_panel_6_strided_f64(mr, kc, A + (ic + ir) * rsa + pc * csa,
                                                       rsa, csa, alpha, a_packed_ptr + ir * kc);
                        }
                        for (size_t jr = 0; jr < nc; jr += 8) {
                            const size_t nr = std::min(static_cast<size_t>(8), nc - jr);
                            const double* b_slab = b_cur + jr * kc;
                            for (size_t ir = 0; ir < mc; ir += 6) {
                                const size_t mr = std::min(static_cast<size_t>(6), mc - ir);
                                dispatch_micro_6x8_f64_epi<FUSED>(
                                    kc, init_c, a_packed_ptr + ir * kc, b_slab,
                                    &C[(ic + ir) * ldc + (jc + jr)], ldc,
                                    mr, nr, use_asm_kernel, epi,
                                    ic + ir, jc + jr, last_k);
                            }
                        }
                    }
                    if (!use_double_buf && (pc + KC < K || jc + NC < N)) {
                        #pragma omp barrier
                    }
                }
            }
        }
        return;
    }
#endif
    if (actual_thread_count != nullptr) *actual_thread_count = 1;
    double* a_packed_ptr = ws.a_packed_f64_for_thread(0);
    for (size_t jc = 0; jc < N; jc += NC) {
        const size_t nc = std::min(NC, N - jc);
        for (size_t pc = 0; pc < K; pc += KC) {
            const size_t kc = std::min(KC, K - pc);
            const bool init_c = (pc == 0 && beta == 0.0);
            const bool last_k = (pc + kc >= K);
            for (size_t jr = 0; jr < nc; jr += 8) {
                const size_t nr = std::min(static_cast<size_t>(8), nc - jr);
                pack_b_slab_8_strided_f64(kc, nr, B + pc * rsb + (jc + jr) * csb,
                                          rsb, csb, b_packed_ptr + jr * kc);
            }
            for (size_t ic = 0; ic < M; ic += MC) {
                const size_t mc = std::min(MC, M - ic);
                for (size_t ir = 0; ir < mc; ir += 6) {
                    const size_t mr = std::min(static_cast<size_t>(6), mc - ir);
                    pack_a_panel_6_strided_f64(mr, kc, A + (ic + ir) * rsa + pc * csa,
                                               rsa, csa, alpha, a_packed_ptr + ir * kc);
                }
                for (size_t jr = 0; jr < nc; jr += 8) {
                    const size_t nr = std::min(static_cast<size_t>(8), nc - jr);
                    const double* b_slab = b_packed_ptr + jr * kc;
                    for (size_t ir = 0; ir < mc; ir += 6) {
                        const size_t mr = std::min(static_cast<size_t>(6), mc - ir);
                        dispatch_micro_6x8_f64_epi<FUSED>(
                            kc, init_c, a_packed_ptr + ir * kc, b_slab,
                            &C[(ic + ir) * ldc + (jc + jr)], ldc,
                            mr, nr, use_asm_kernel, epi,
                            ic + ir, jc + jr, last_k);
                    }
                }
            }
        }
    }
}

#endif  // XK_ENABLE_X86_AVX2_DISPATCH

// Expand a packed B into a plain RowMajor K x N buffer (portable fallback).
static void unpack_packed_b_f32(const float* B_packed, size_t K, size_t N,
                                size_t kc_packed, float* B_out) {
    const size_t n_slabs = (N / 16) + ((N % 16) != 0 ? 1 : 0);
    for (size_t k = 0; k < K; ++k) {
        const size_t pb = k / kc_packed;
        const size_t kr = k % kc_packed;
        float* dst = B_out + k * N;
        for (size_t j = 0; j < N; ++j) {
            dst[j] = B_packed[((pb * n_slabs + j / 16) * kc_packed + kr) * 16 + (j % 16)];
        }
    }
}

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
    const XK_EpilogueDesc<float>* epilogue) {
#if XK_ENABLE_X86_AVX2_DISPATCH
    if (XK_has_avx2_fma()) {
        if (epilogue != nullptr) {
            gemm_avx2_blis_blas_f32_packed_b_impl<true>(
                trans_a, M, N, K, alpha, A, lda, beta, C, ldc,
                B_packed, kc_packed, MC, NC, thread_count, axis, ws,
                actual_thread_count, use_asm_kernel, epilogue);
        } else {
            gemm_avx2_blis_blas_f32_packed_b_impl<false>(
                trans_a, M, N, K, alpha, A, lda, beta, C, ldc,
                B_packed, kc_packed, MC, NC, thread_count, axis, ws,
                actual_thread_count, use_asm_kernel, nullptr);
        }
        return;
    }
#endif
    (void)MC; (void)NC; (void)axis; (void)ws; (void)use_asm_kernel;
    // Portable fallback: expand B once and reuse the scalar BLAS kernel.
    std::vector<float> B_unpacked(xk_detail::checked_element_count(K, N));
    unpack_packed_b_f32(B_packed, K, N, kc_packed, B_unpacked.data());
    scalar_gemm_blas_f32(trans_a, XK_Transpose::NoTrans, M, N, K, alpha, A, lda,
                         B_unpacked.data(), N, beta, C, ldc, thread_count,
                         actual_thread_count, epilogue);
}

// ============================================================================
// Internal Dispatch Wrappers
// ============================================================================
void vector_add_avx2_f32_dispatch(const float* a, const float* b, float* c, size_t n) {
#if XK_ENABLE_X86_AVX2_DISPATCH
    if (has_avx2_only()) {
        vector_add_avx2_f32_impl(a, b, c, n);
        return;
    }
#endif
    for (size_t i = 0; i < n; ++i) c[i] = a[i] + b[i];
}

void vector_add_avx2_f64_dispatch(const double* a, const double* b, double* c, size_t n) {
#if XK_ENABLE_X86_AVX2_DISPATCH
    if (has_avx2_only()) {
        vector_add_avx2_f64_impl(a, b, c, n);
        return;
    }
#endif
    for (size_t i = 0; i < n; ++i) c[i] = a[i] + b[i];
}

void gemm_avx2_blis_f32(const float* A, const float* B, float* C,
                        size_t M, size_t K, size_t N,
                        size_t MC, size_t KC, size_t NC,
                        XK_Workspace& ws, bool use_asm_kernel) {
#if XK_ENABLE_X86_AVX2_DISPATCH
    if (XK_has_avx2_fma()) {
        gemm_avx2_blis_f32_impl(A, B, C, M, K, N, MC, KC, NC, ws, use_asm_kernel);
        return;
    }
#else
    (void)MC; (void)KC; (void)NC; (void)ws; (void)use_asm_kernel;
#endif
    scalar_gemm_f32(A, B, C, M, K, N, 1, nullptr);
}

void gemm_avx2_blis_f32_omp(const float* A, const float* B, float* C,
                            size_t M, size_t K, size_t N,
                            size_t MC, size_t KC, size_t NC,
                            int thread_count, XK_ParallelAxis axis,
                            XK_Workspace& ws, int* actual_thread_count,
                            bool use_asm_kernel) {
#if XK_ENABLE_X86_AVX2_DISPATCH && defined(_OPENMP)
    if (XK_has_avx2_fma()) {
        gemm_avx2_blis_f32_omp_impl(A, B, C, M, K, N, MC, KC, NC,
                                    thread_count, axis, ws, actual_thread_count,
                                    use_asm_kernel);
        return;
    }
#elif XK_ENABLE_X86_AVX2_DISPATCH
    (void)axis;
    if (XK_has_avx2_fma()) {
        if (actual_thread_count != nullptr) *actual_thread_count = 1;
        gemm_avx2_blis_f32_impl(A, B, C, M, K, N, MC, KC, NC, ws, use_asm_kernel);
        return;
    }
#else
    (void)MC; (void)KC; (void)NC; (void)axis; (void)ws; (void)use_asm_kernel;
#endif
    scalar_gemm_f32(A, B, C, M, K, N, thread_count, actual_thread_count);
}

#if XK_ENABLE_X86_AVX2_DISPATCH
static XK_TARGET_AVX2_FMA void thin_m_strip_f64(
    const double* XK_RESTRICT A, const double* XK_RESTRICT B, double* XK_RESTRICT C,
    size_t M, size_t K, size_t N, size_t j_begin, size_t j_end) {
    // L1d-tiled k-outer (4x unrolled for M=1, 2x for M=2..4) / j-inner sequential row streaming
    constexpr size_t kJTile = 128;
    for (size_t jb = j_begin; jb < j_end; jb += kJTile) {
        const size_t je = std::min(j_end, jb + kJTile);
        for (size_t i = 0; i < M; ++i) {
            double* ci = C + i * N;
            for (size_t j = jb; j < je; ++j) ci[j] = 0.0;
        }
        if (M == 1) {
            size_t k = 0;
            for (; k + 3 < K; k += 4) {
                const __m256d a0 = _mm256_broadcast_sd(&A[k + 0]);
                const __m256d a1 = _mm256_broadcast_sd(&A[k + 1]);
                const __m256d a2 = _mm256_broadcast_sd(&A[k + 2]);
                const __m256d a3 = _mm256_broadcast_sd(&A[k + 3]);
                const double* b0 = &B[(k + 0) * N];
                const double* b1 = &B[(k + 1) * N];
                const double* b2 = &B[(k + 2) * N];
                const double* b3 = &B[(k + 3) * N];
                size_t j = jb;
                for (; j + 7 < je; j += 8) {
                    __m256d c0 = _mm256_loadu_pd(&C[j + 0]);
                    __m256d c1 = _mm256_loadu_pd(&C[j + 4]);
                    c0 = _mm256_fmadd_pd(a0, _mm256_loadu_pd(b0 + j + 0), c0);
                    c1 = _mm256_fmadd_pd(a0, _mm256_loadu_pd(b0 + j + 4), c1);
                    c0 = _mm256_fmadd_pd(a1, _mm256_loadu_pd(b1 + j + 0), c0);
                    c1 = _mm256_fmadd_pd(a1, _mm256_loadu_pd(b1 + j + 4), c1);
                    c0 = _mm256_fmadd_pd(a2, _mm256_loadu_pd(b2 + j + 0), c0);
                    c1 = _mm256_fmadd_pd(a2, _mm256_loadu_pd(b2 + j + 4), c1);
                    c0 = _mm256_fmadd_pd(a3, _mm256_loadu_pd(b3 + j + 0), c0);
                    c1 = _mm256_fmadd_pd(a3, _mm256_loadu_pd(b3 + j + 4), c1);
                    _mm256_storeu_pd(&C[j + 0], c0);
                    _mm256_storeu_pd(&C[j + 4], c1);
                }
                for (; j + 3 < je; j += 4) {
                    __m256d c0 = _mm256_loadu_pd(&C[j]);
                    c0 = _mm256_fmadd_pd(a0, _mm256_loadu_pd(b0 + j), c0);
                    c0 = _mm256_fmadd_pd(a1, _mm256_loadu_pd(b1 + j), c0);
                    c0 = _mm256_fmadd_pd(a2, _mm256_loadu_pd(b2 + j), c0);
                    c0 = _mm256_fmadd_pd(a3, _mm256_loadu_pd(b3 + j), c0);
                    _mm256_storeu_pd(&C[j], c0);
                }
                for (; j < je; ++j) {
                    C[j] += A[k + 0] * b0[j] + A[k + 1] * b1[j] + A[k + 2] * b2[j] + A[k + 3] * b3[j];
                }
            }
            for (; k < K; ++k) {
                const __m256d a0 = _mm256_broadcast_sd(&A[k]);
                const double* b0 = &B[k * N];
                size_t j = jb;
                for (; j + 3 < je; j += 4) {
                    __m256d c0 = _mm256_loadu_pd(&C[j]);
                    c0 = _mm256_fmadd_pd(a0, _mm256_loadu_pd(b0 + j), c0);
                    _mm256_storeu_pd(&C[j], c0);
                }
                for (; j < je; ++j) C[j] += A[k] * b0[j];
            }
        } else {
            for (size_t k = 0; k < K; ++k) {
                const double* b0 = &B[k * N];
                __m256d av[4];
                for (size_t i = 0; i < M; ++i) av[i] = _mm256_broadcast_sd(&A[i * K + k]);
                size_t j = jb;
                for (; j + 7 < je; j += 8) {
                    const __m256d bv0 = _mm256_loadu_pd(b0 + j + 0);
                    const __m256d bv1 = _mm256_loadu_pd(b0 + j + 4);
                    for (size_t i = 0; i < M; ++i) {
                        double* ci = C + i * N + j;
                        _mm256_storeu_pd(ci + 0, _mm256_fmadd_pd(av[i], bv0, _mm256_loadu_pd(ci + 0)));
                        _mm256_storeu_pd(ci + 4, _mm256_fmadd_pd(av[i], bv1, _mm256_loadu_pd(ci + 4)));
                    }
                }
                for (; j + 3 < je; j += 4) {
                    const __m256d bv0 = _mm256_loadu_pd(b0 + j);
                    for (size_t i = 0; i < M; ++i) {
                        double* ci = C + i * N + j;
                        _mm256_storeu_pd(ci, _mm256_fmadd_pd(av[i], bv0, _mm256_loadu_pd(ci)));
                    }
                }
                for (; j < je; ++j) {
                    const double bv = b0[j];
                    for (size_t i = 0; i < M; ++i) C[i * N + j] += A[i * K + k] * bv;
                }
            }
        }
    }
}
#endif

void gemm_avx2_thin_m_f64(const double* A, const double* B, double* C,
                          size_t M, size_t K, size_t N,
                          int thread_count, int* actual_thread_count) {
    if (actual_thread_count != nullptr) *actual_thread_count = 1;
#if XK_ENABLE_X86_AVX2_DISPATCH
    if (XK_has_avx2_fma() && M >= 1 && M <= 4) {
#if defined(_OPENMP)
        constexpr size_t strip_unit = 16;
        const size_t num_strips = (N / strip_unit) + ((N % strip_unit) != 0 ? 1 : 0);
        if (thread_count > 1 && num_strips > 1) {
            const int tc = static_cast<int>(
                std::min(static_cast<size_t>(thread_count), num_strips));
            #pragma omp parallel num_threads(tc)
            {
                const int tid = omp_get_thread_num();
                const int nth = omp_get_num_threads();
                #pragma omp single nowait
                {
                    if (actual_thread_count != nullptr) *actual_thread_count = nth;
                }
                const size_t s_begin = (num_strips * static_cast<size_t>(tid)) / static_cast<size_t>(nth);
                const size_t s_end   = (num_strips * static_cast<size_t>(tid + 1)) / static_cast<size_t>(nth);
                const size_t j_begin = s_begin * strip_unit;
                const size_t j_end   = std::min(N, s_end * strip_unit);
                if (j_begin < j_end) {
                    thin_m_strip_f64(A, B, C, M, K, N, j_begin, j_end);
                }
            }
            return;
        }
#else
        (void)thread_count;
#endif
        thin_m_strip_f64(A, B, C, M, K, N, 0, N);
        return;
    }
#else
    (void)thread_count;
#endif
    scalar_gemm_f64(A, B, C, M, K, N, thread_count, actual_thread_count);
}

void gemm_avx2_gemv_row1_f32(const float* A, const float* B, float* C,
                            size_t K, size_t N, float alpha, float beta,
                            int thread_count, int* actual_thread_count) {
    if (actual_thread_count != nullptr) *actual_thread_count = 1;
#if XK_ENABLE_X86_AVX2_DISPATCH
    if (XK_has_avx2_fma() && K > 0 && N > 0) {
#if defined(_OPENMP)
        // Pure N-axis split: strips are independent (no barrier inside the region).
        constexpr size_t strip_unit = 64;
        const size_t num_strips = (N / strip_unit) + ((N % strip_unit) != 0 ? 1 : 0);
        if (thread_count > 1 && num_strips > 1) {
            const int tc = static_cast<int>(
                std::min(static_cast<size_t>(thread_count), num_strips));
            #pragma omp parallel num_threads(tc)
            {
                const int tid = omp_get_thread_num();
                const int nth = omp_get_num_threads();
                #pragma omp single nowait
                {
                    if (actual_thread_count != nullptr) *actual_thread_count = nth;
                }
                const size_t s_begin =
                    (num_strips * static_cast<size_t>(tid)) / static_cast<size_t>(nth);
                const size_t s_end =
                    (num_strips * static_cast<size_t>(tid + 1)) / static_cast<size_t>(nth);
                const size_t j_begin = s_begin * strip_unit;
                const size_t j_end = std::min(N, s_end * strip_unit);
                if (j_begin < j_end) {
                    gemv_row1_strip_f32(A, B, C, K, N, alpha, beta, j_begin, j_end);
                }
            }
            return;
        }
#else
        (void)thread_count;
#endif
        gemv_row1_strip_f32(A, B, C, K, N, alpha, beta, 0, N);
        return;
    }
#else
    (void)thread_count;
#endif
    scalar_gemm_blas_f32(XK_Transpose::NoTrans, XK_Transpose::NoTrans,
                         1, N, K, alpha, A, K, B, N, beta, C, N,
                         thread_count, actual_thread_count);
}

void gemm_avx2_thin_m_f32(const float* A, const float* B, float* C,
                          size_t M, size_t K, size_t N,
                          int thread_count, int* actual_thread_count) {
    if (actual_thread_count != nullptr) *actual_thread_count = 1;
#if XK_ENABLE_X86_AVX2_DISPATCH
    if (XK_has_avx2_fma() && M >= 1 && M <= 4) {
#if defined(_OPENMP)
        const size_t strip_unit = (M == 1) ? 64 : ((M == 2) ? 32 : 24);
        const size_t num_strips = (N / strip_unit) + ((N % strip_unit) != 0 ? 1 : 0);
        if (thread_count > 1 && num_strips > 1) {
            const int tc = static_cast<int>(
                std::min(static_cast<size_t>(thread_count), num_strips));
            #pragma omp parallel num_threads(tc)
            {
                const int tid = omp_get_thread_num();
                const int nth = omp_get_num_threads();
                #pragma omp single nowait
                {
                    if (actual_thread_count != nullptr) *actual_thread_count = nth;
                }
                const size_t s_begin =
                    (num_strips * static_cast<size_t>(tid)) / static_cast<size_t>(nth);
                const size_t s_end =
                    (num_strips * static_cast<size_t>(tid + 1)) / static_cast<size_t>(nth);
                const size_t j_begin = s_begin * strip_unit;
                const size_t j_end = std::min(N, s_end * strip_unit);
                if (j_begin < j_end) {
                    thin_m_strip_f32(A, B, C, M, K, N, j_begin, j_end);
                }
            }
            return;
        }
#else
        (void)thread_count;
#endif
        thin_m_strip_f32(A, B, C, M, K, N, 0, N);
        return;
    }
#else
    (void)thread_count;
#endif
    scalar_gemm_f32(A, B, C, M, K, N, thread_count, actual_thread_count);
}


void gemm_avx2_thin_n_f32(const float* A, const float* B, float* C,
                          size_t M, size_t K, size_t N,
                          int thread_count, int* actual_thread_count) {
    if (actual_thread_count != nullptr) *actual_thread_count = 1;
#if XK_ENABLE_X86_AVX2_DISPATCH
    if (XK_has_avx2_fma() && N >= 1 && N <= 4) {
#if defined(_OPENMP)
        const size_t strip_unit = 16;
        const size_t num_strips = (M / strip_unit) + ((M % strip_unit) != 0 ? 1 : 0);
        if (thread_count > 1 && num_strips > 1) {
            const int tc = static_cast<int>(std::min(static_cast<size_t>(thread_count), num_strips));
            #pragma omp parallel num_threads(tc)
            {
                const int tid = omp_get_thread_num();
                const int nth = omp_get_num_threads();
                #pragma omp single nowait
                {
                    if (actual_thread_count != nullptr) *actual_thread_count = nth;
                }
                const size_t s_begin = (num_strips * static_cast<size_t>(tid)) / static_cast<size_t>(nth);
                const size_t s_end = (num_strips * static_cast<size_t>(tid + 1)) / static_cast<size_t>(nth);
                const size_t i_begin = s_begin * strip_unit;
                const size_t i_end = std::min(M, s_end * strip_unit);
                if (i_begin < i_end) {
                    thin_n_block_f32(A, B, C, M, K, N, i_begin, i_end);
                }
            }
            return;
        }
#else
        (void)thread_count;
#endif
        thin_n_block_f32(A, B, C, M, K, N, 0, M);
        return;
    }
#else
    (void)thread_count;
#endif
    scalar_gemm_f32(A, B, C, M, K, N, thread_count, actual_thread_count);
}

void gemm_avx2_blis_blas_f32(XK_Transpose trans_a, XK_Transpose trans_b,
                             size_t M, size_t N, size_t K,
                             float alpha, const float* A, size_t lda,
                             const float* B, size_t ldb,
                             float beta, float* C, size_t ldc,
                             size_t MC, size_t KC, size_t NC,
                             int thread_count, XK_ParallelAxis axis,
                             XK_Workspace& ws, int* actual_thread_count,
                             bool use_asm_kernel,
                             const XK_EpilogueDesc<float>* epilogue) {
#if XK_ENABLE_X86_AVX2_DISPATCH
    if (XK_has_avx2_fma()) {
        if (epilogue != nullptr) {
            gemm_avx2_blis_blas_f32_impl<true>(trans_a, trans_b, M, N, K,
                                              alpha, A, lda, B, ldb, beta, C, ldc,
                                              MC, KC, NC, thread_count, axis, ws,
                                              actual_thread_count, use_asm_kernel,
                                              epilogue);
        } else {
            gemm_avx2_blis_blas_f32_impl<false>(trans_a, trans_b, M, N, K,
                                               alpha, A, lda, B, ldb, beta, C, ldc,
                                               MC, KC, NC, thread_count, axis, ws,
                                               actual_thread_count, use_asm_kernel,
                                               nullptr);
        }
        return;
    }
#else
    (void)MC; (void)KC; (void)NC; (void)axis; (void)ws; (void)use_asm_kernel;
#endif
    scalar_gemm_blas_f32(trans_a, trans_b, M, N, K, alpha, A, lda, B, ldb, beta, C, ldc,
                         thread_count, actual_thread_count, epilogue);
}

void gemm_avx2_blis_blas_f64(XK_Transpose trans_a, XK_Transpose trans_b,
                             size_t M, size_t N, size_t K,
                             double alpha, const double* A, size_t lda,
                             const double* B, size_t ldb,
                             double beta, double* C, size_t ldc,
                             size_t MC, size_t KC, size_t NC,
                             int thread_count, XK_ParallelAxis axis,
                             XK_Workspace& ws, int* actual_thread_count,
                             bool use_asm_kernel,
                             const XK_EpilogueDesc<double>* epilogue) {
#if XK_ENABLE_X86_AVX2_DISPATCH
    if (XK_has_avx2_fma()) {
        if (epilogue != nullptr) {
            gemm_avx2_blis_blas_f64_impl<true>(trans_a, trans_b, M, N, K,
                                              alpha, A, lda, B, ldb, beta, C, ldc,
                                              MC, KC, NC, thread_count, axis, ws,
                                              actual_thread_count, use_asm_kernel,
                                              epilogue);
        } else {
            gemm_avx2_blis_blas_f64_impl<false>(trans_a, trans_b, M, N, K,
                                               alpha, A, lda, B, ldb, beta, C, ldc,
                                               MC, KC, NC, thread_count, axis, ws,
                                               actual_thread_count, use_asm_kernel,
                                               nullptr);
        }
        return;
    }
#else
    (void)MC; (void)KC; (void)NC; (void)axis; (void)ws; (void)use_asm_kernel;
#endif
    scalar_gemm_blas_f64(trans_a, trans_b, M, N, K, alpha, A, lda, B, ldb, beta, C, ldc,
                         thread_count, actual_thread_count, epilogue);
}

void gemm_avx2_blis_f64(const double* A, const double* B, double* C,
                        size_t M, size_t K, size_t N,
                        size_t MC, size_t KC, size_t NC,
                        XK_Workspace& ws,
                        bool use_asm_kernel) {
#if XK_ENABLE_X86_AVX2_DISPATCH
    if (XK_has_avx2_fma()) {
        gemm_avx2_blis_f64_impl(A, B, C, M, K, N, MC, KC, NC, ws, use_asm_kernel);
        return;
    }
#else
    (void)MC; (void)KC; (void)NC; (void)ws; (void)use_asm_kernel;
#endif
    scalar_gemm_f64(A, B, C, M, K, N, 1, nullptr);
}

void gemm_avx2_blis_f64_omp(const double* A, const double* B, double* C,
                            size_t M, size_t K, size_t N,
                            size_t MC, size_t KC, size_t NC,
                            int thread_count, XK_ParallelAxis axis,
                            XK_Workspace& ws, int* actual_thread_count,
                            bool use_asm_kernel) {
#if XK_ENABLE_X86_AVX2_DISPATCH && defined(_OPENMP)
    if (XK_has_avx2_fma()) {
        gemm_avx2_blis_f64_omp_impl(A, B, C, M, K, N, MC, KC, NC,
                                    thread_count, axis, ws, actual_thread_count, use_asm_kernel);
        return;
    }
#elif XK_ENABLE_X86_AVX2_DISPATCH
    (void)axis;
    if (XK_has_avx2_fma()) {
        if (actual_thread_count != nullptr) *actual_thread_count = 1;
        gemm_avx2_blis_f64_impl(A, B, C, M, K, N, MC, KC, NC, ws, use_asm_kernel);
        return;
    }
#else
    (void)MC; (void)KC; (void)NC; (void)axis; (void)ws; (void)use_asm_kernel;
#endif
    scalar_gemm_f64(A, B, C, M, K, N, thread_count, actual_thread_count);
}

// ============================================================================
// Epilogue tile dispatch: AVX2 when available, portable scalar otherwise
// ============================================================================
template <typename T>
static void apply_epilogue_tile_scalar(T* C, size_t ldc, size_t rows,
                                       size_t cols,
                                       const XK_EpilogueDesc<T>& epi,
                                       size_t row0, size_t col0) {
    for (size_t r = 0; r < rows; ++r) {
        T* row = C + r * ldc;
        for (size_t j = 0; j < cols; ++j) {
            T v = row[j] * epi.scale;
            if (epi.bias_mode == XK_BiasMode::Col) v += epi.bias[col0 + j];
            else if (epi.bias_mode == XK_BiasMode::Row) v += epi.bias[row0 + r];
            row[j] = epilogue_activate<T>(v, epi.op);
        }
    }
}

void apply_epilogue_tile_f32(float* C, size_t ldc, size_t rows, size_t cols,
                             const XK_EpilogueDesc<float>& epilogue,
                             size_t row0, size_t col0) {
#if XK_ENABLE_X86_AVX2_DISPATCH
    if (XK_has_avx2_fma()) {
        apply_epilogue_tile_avx2_f32(C, ldc, rows, cols, epilogue, row0, col0);
        return;
    }
#endif
    apply_epilogue_tile_scalar<float>(C, ldc, rows, cols, epilogue, row0, col0);
}

void apply_epilogue_tile_f64(double* C, size_t ldc, size_t rows, size_t cols,
                             const XK_EpilogueDesc<double>& epilogue,
                             size_t row0, size_t col0) {
#if XK_ENABLE_X86_AVX2_DISPATCH
    if (XK_has_avx2_fma()) {
        apply_epilogue_tile_avx2_f64(C, ldc, rows, cols, epilogue, row0, col0);
        return;
    }
#endif
    apply_epilogue_tile_scalar<double>(C, ldc, rows, cols, epilogue, row0, col0);
}

}  // namespace xk_internal