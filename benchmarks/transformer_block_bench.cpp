// ============================================================================
// NVXK v5.0 - Transformer Encoder Block (Pre-LN) verification & benchmark
//
// Runs a full Pre-LN Transformer encoder block on NVXK public APIs and
// compares it against an independent scalar (double precision) reference,
// then prints a per-stage latency breakdown for two weight modes:
//   * Unpacked  : XK_gemm_fused, B re-packed on every call
//   * Pre-packed: XK_gemm_fused with XK_PackedMatrixB weights that are packed
//                 once before the measurement loop (pack_ms is reported
//                 separately from the steady-state infer_ms)
// The four projections (QKV, OutProj+Res1, FFN1+GELU, FFN2+Res2) use the
// fused epilogue; attention GEMMs use nvxk::dispatch::gemm_f32, layer norm and
// softmax use nvxk::simd.
// ============================================================================
#include <nvxk/unified.hpp>
#include <nvxk.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <limits>
#include <numeric>
#include <random>
#include <string>
#include <vector>

#if defined(_OPENMP)
#include <omp.h>
#endif

namespace {

using Clock = std::chrono::steady_clock;
using VecF = std::vector<float>;
using VecD = std::vector<double>;

constexpr float kLayerNormEps = 1e-5f;

// ---------------------------------------------------------------------------
// Stage accounting
// ---------------------------------------------------------------------------
enum StageId {
    ST_LN1 = 0,
    ST_QKV,
    ST_QKT,
    ST_SOFTMAX,
    ST_PV,
    ST_OUTPROJ,
    ST_LN2,
    ST_FFN1,
    ST_FFN2,
    ST_COUNT
};

const char* const kStageNames[ST_COUNT] = {
    "LN1", "QKV+Split", "QK^T", "Softmax", "PV+Concat",
    "OutProj+Res1", "LN2", "FFN1+GELU", "FFN2+Res2"};

struct BlockTiming {
    double ms[ST_COUNT];
    BlockTiming() { std::fill(ms, ms + ST_COUNT, 0.0); }
};

// ---------------------------------------------------------------------------
// Problem shape & parameters
// ---------------------------------------------------------------------------
struct Shape {
    size_t S;
    size_t D;
    size_t H;
    size_t D_ff;
    int threads;
    const char* name;
};

struct Params {
    Shape shape;
    size_t d_h;

    VecF x;          // [S, D]
    VecF ln1_gamma;  // [D]
    VecF ln1_beta;   // [D]
    VecF w_qkv;      // [D, 3D]    row-major (K x N)
    VecF b_qkv;      // [3D]
    VecF w_o;        // [D, D]
    VecF b_o;        // [D]
    VecF ln2_gamma;  // [D]
    VecF ln2_beta;   // [D]
    VecF w1;         // [D, D_ff]
    VecF b1;         // [D_ff]
    VecF w2;         // [D_ff, D]
    VecF b2;         // [D]
};

void fill_uniform(VecF& v, std::mt19937& rng,
                  std::uniform_real_distribution<float>& dist) {
    for (float& e : v) e = dist(rng);
}

Params make_params(const Shape& shape, uint32_t seed) {
    Params p;
    p.shape = shape;
    p.d_h = shape.D / shape.H;

    std::mt19937 rng(seed);
    // Small uniform range keeps activations well conditioned (no saturation).
    std::uniform_real_distribution<float> dist(-0.2f, 0.2f);

    const size_t S = shape.S, D = shape.D, F = shape.D_ff;
    p.x.resize(S * D);
    p.ln1_gamma.resize(D);
    p.ln1_beta.resize(D);
    p.w_qkv.resize(D * 3 * D);
    p.b_qkv.resize(3 * D);
    p.w_o.resize(D * D);
    p.b_o.resize(D);
    p.ln2_gamma.resize(D);
    p.ln2_beta.resize(D);
    p.w1.resize(D * F);
    p.b1.resize(F);
    p.w2.resize(F * D);
    p.b2.resize(D);

    fill_uniform(p.x, rng, dist);
    fill_uniform(p.ln1_gamma, rng, dist);
    fill_uniform(p.ln1_beta, rng, dist);
    fill_uniform(p.w_qkv, rng, dist);
    fill_uniform(p.b_qkv, rng, dist);
    fill_uniform(p.w_o, rng, dist);
    fill_uniform(p.b_o, rng, dist);
    fill_uniform(p.ln2_gamma, rng, dist);
    fill_uniform(p.ln2_beta, rng, dist);
    fill_uniform(p.w1, rng, dist);
    fill_uniform(p.b1, rng, dist);
    fill_uniform(p.w2, rng, dist);
    fill_uniform(p.b2, rng, dist);
    return p;
}

// Pre-allocated working set: everything the NVXK block needs, allocated once.
struct Buffers {
    VecF x_norm;  // [S, D]
    VecF qkv;     // [S, 3D]
    VecF q;       // [H, S, d_h] head-major
    VecF k;       // [H, S, d_h]
    VecF v;       // [H, S, d_h]
    VecF scores;  // [H, S, S]
    VecF probs;   // [H, S, S]
    VecF ctx;     // [S, D]
    VecF h1;      // [S, D]
    VecF ffn;     // [S, D_ff]
    VecF out;     // [S, D]

    explicit Buffers(const Params& p) {
        const size_t S = p.shape.S, D = p.shape.D, H = p.shape.H,
                     F = p.shape.D_ff, dh = p.d_h;
        x_norm.resize(S * D);
        qkv.resize(S * 3 * D);
        q.resize(H * S * dh);
        k.resize(H * S * dh);
        v.resize(H * S * dh);
        scores.resize(H * S * S);
        probs.resize(H * S * S);
        ctx.resize(S * D);
        h1.resize(S * D);
        ffn.resize(S * F);
        out.resize(S * D);
    }
};

// ---------------------------------------------------------------------------
// Small helpers
// ---------------------------------------------------------------------------
template <typename Fn>
void parallel_rows(size_t rows, int threads, Fn&& fn) {
#if defined(_OPENMP)
#pragma omp parallel for schedule(static) num_threads(threads)
    for (std::ptrdiff_t r = 0; r < static_cast<std::ptrdiff_t>(rows); ++r) {
        fn(static_cast<size_t>(r));
    }
#else
    (void)threads;
    for (size_t r = 0; r < rows; ++r) fn(r);
#endif
}

// ---------------------------------------------------------------------------
// Weight modes: unpacked (B re-packed per call) vs pre-packed once
// ---------------------------------------------------------------------------
enum class WeightsMode { Unpacked = 0, PrePacked = 1 };

const char* weights_mode_name(WeightsMode m) {
    return (m == WeightsMode::PrePacked)
               ? "Pre-packed (XK_PackedMatrixB, packed once)"
               : "Unpacked (XK_gemm_fused, B packed per call)";
}

struct PackedWeights {
    XK_PackedMatrixB w_qkv;
    XK_PackedMatrixB w_o;
    XK_PackedMatrixB w1;
    XK_PackedMatrixB w2;
};

// ---------------------------------------------------------------------------
// NVXK implementation of the Pre-LN encoder block (9 stages)
// ---------------------------------------------------------------------------
const VecF& run_transformer_block_nvxk(const Params& p, Buffers& b,
                                       XK_Workspace& ws, int threads,
                                       WeightsMode weights_mode,
                                       const PackedWeights& packed,
                                       BlockTiming* timing) {
    const size_t S = p.shape.S, D = p.shape.D, H = p.shape.H,
                 F = p.shape.D_ff, dh = p.d_h;

    nvxk::RuntimeConfig rt;
    rt.max_threads = threads;

    // Direct fused-GEMM options (M/K/N are filled in by the callee).
    XK_WorkloadDesc proj_opts;
    proj_opts.mode = XK_ExecMode::Auto;
    proj_opts.max_threads = threads;

    if (timing) *timing = BlockTiming();

    auto stage = [&](StageId id, auto&& fn) {
        const Clock::time_point t0 = Clock::now();
        fn();
        const Clock::time_point t1 = Clock::now();
        if (timing) {
            timing->ms[id] +=
                std::chrono::duration<double, std::milli>(t1 - t0).count();
        }
    };

    // Attention GEMMs (B changes every call: never pre-packable).
    auto gemm = [&](XK_Transpose trans_b, size_t M, size_t N, size_t K,
                    float alpha, const float* A, size_t lda, const float* B,
                    size_t ldb, float beta, float* C, size_t ldc) {
        nvxk::dispatch::gemm_f32(XK_Layout::RowMajor, XK_Transpose::NoTrans,
                                trans_b, M, N, K, alpha, A, lda, B, ldb, beta,
                                C, ldc, &rt, &ws);
    };

    // Projection GEMMs: fused epilogue, optionally with a pre-packed B.
    auto proj = [&](const XK_PackedMatrixB& bp, size_t M, size_t N, size_t K,
                    float alpha, const float* A, size_t lda, const float* B,
                    size_t ldb, float beta, float* C, size_t ldc,
                    const XK_EpilogueDesc<float>& epi) {
        if (weights_mode == WeightsMode::PrePacked) {
            XK_gemm_fused(XK_Layout::RowMajor, XK_Transpose::NoTrans,
                          M, N, K, alpha, A, lda, beta, C, ldc, epi, bp,
                          &proj_opts, &ws);
        } else {
            XK_gemm_fused(XK_Layout::RowMajor, XK_Transpose::NoTrans,
                          XK_Transpose::NoTrans, M, N, K, alpha, A, lda, B, ldb,
                          beta, C, ldc, epi, &proj_opts, &ws);
        }
    };

    const XK_EpilogueDesc<float> epi_qkv(XK_EpilogueOp::None, p.b_qkv.data(),
                                         XK_BiasMode::Col, 1.0f);
    const XK_EpilogueDesc<float> epi_o(XK_EpilogueOp::None, p.b_o.data(),
                                       XK_BiasMode::Col, 1.0f);
    const XK_EpilogueDesc<float> epi_ffn1(XK_EpilogueOp::Gelu, p.b1.data(),
                                          XK_BiasMode::Col, 1.0f);
    const XK_EpilogueDesc<float> epi_ffn2(XK_EpilogueOp::None, p.b2.data(),
                                          XK_BiasMode::Col, 1.0f);

    // 1) LN1 over rows.
    stage(ST_LN1, [&] {
        parallel_rows(S, threads, [&](size_t r) {
            nvxk::simd::layernorm(p.x.data() + r * D, b.x_norm.data() + r * D, D,
                                  kLayerNormEps, p.ln1_gamma.data(),
                                  p.ln1_beta.data(), nvxk::BackendKind::Auto);
        });
    });

    // 2) QKV projection (+ fused bias) + split into head-major Q, K, V.
    stage(ST_QKV, [&] {
        proj(packed.w_qkv, S, 3 * D, D, 1.0f, b.x_norm.data(), D,
             p.w_qkv.data(), 3 * D, 0.0f, b.qkv.data(), 3 * D, epi_qkv);
        for (size_t h = 0; h < H; ++h) {
            for (size_t s = 0; s < S; ++s) {
                const size_t src = s * 3 * D + h * dh;
                const size_t dst = (h * S + s) * dh;
                for (size_t j = 0; j < dh; ++j) {
                    b.q[dst + j] = b.qkv[src + j];
                    b.k[dst + j] = b.qkv[src + D + j];
                    b.v[dst + j] = b.qkv[src + 2 * D + j];
                }
            }
        }
    });

    // 3) Scores = (1/sqrt(d_h)) * Q * K^T, one strided GEMM per head.
    stage(ST_QKT, [&] {
        const float scale = 1.0f / std::sqrt(static_cast<float>(dh));
        for (size_t h = 0; h < H; ++h) {
            gemm(XK_Transpose::Trans, S, S, dh, scale, b.q.data() + h * S * dh,
                 dh, b.k.data() + h * S * dh, dh, 0.0f,
                 b.scores.data() + h * S * S, S);
        }
    });

    // 4) Row-wise softmax over every (head, query) row.
    stage(ST_SOFTMAX, [&] {
        parallel_rows(H * S, threads, [&](size_t r) {
            nvxk::simd::softmax(b.scores.data() + r * S, b.probs.data() + r * S,
                                S, nvxk::BackendKind::Auto);
        });
    });

    // 5) Context = P * V per head, written directly interleaved ([S, D]).
    stage(ST_PV, [&] {
        for (size_t h = 0; h < H; ++h) {
            gemm(XK_Transpose::NoTrans, S, dh, S, 1.0f,
                 b.probs.data() + h * S * S, S, b.v.data() + h * S * dh, dh,
                 0.0f, b.ctx.data() + h * dh, D);
        }
    });

    // 6) Out projection + residual 1 (+ fused bias).
    stage(ST_OUTPROJ, [&] {
        std::copy(p.x.begin(), p.x.end(), b.h1.begin());
        proj(packed.w_o, S, D, D, 1.0f, b.ctx.data(), D, p.w_o.data(), D, 1.0f,
             b.h1.data(), D, epi_o);
    });

    // 7) LN2.
    stage(ST_LN2, [&] {
        parallel_rows(S, threads, [&](size_t r) {
            nvxk::simd::layernorm(b.h1.data() + r * D, b.x_norm.data() + r * D,
                                  D, kLayerNormEps, p.ln2_gamma.data(),
                                  p.ln2_beta.data(), nvxk::BackendKind::Auto);
        });
    });

    // 8) FFN up + fused bias + GELU.
    stage(ST_FFN1, [&] {
        proj(packed.w1, S, F, D, 1.0f, b.x_norm.data(), D, p.w1.data(), F, 0.0f,
             b.ffn.data(), F, epi_ffn1);
    });

    // 9) FFN down + residual 2 (+ fused bias).
    stage(ST_FFN2, [&] {
        std::copy(b.h1.begin(), b.h1.end(), b.out.begin());
        proj(packed.w2, S, D, F, 1.0f, b.ffn.data(), F, p.w2.data(), D, 1.0f,
             b.out.data(), D, epi_ffn2);
    });

    return b.out;
}

// ---------------------------------------------------------------------------
// Scalar reference implementation (double precision, readable)
// ---------------------------------------------------------------------------
VecD to_double(const VecF& v) { return VecD(v.begin(), v.end()); }

void gemm_ref(size_t M, size_t N, size_t K, double alpha, const double* A,
              size_t lda, const double* B, size_t ldb, bool trans_b,
              double beta, double* C, size_t ldc) {
    for (size_t i = 0; i < M; ++i) {
        for (size_t j = 0; j < N; ++j) {
            double acc = 0.0;
            for (size_t k = 0; k < K; ++k) {
                const double bv = trans_b ? B[j * ldb + k] : B[k * ldb + j];
                acc += A[i * lda + k] * bv;
            }
            double& c = C[i * ldc + j];
            c = (beta == 0.0) ? alpha * acc : alpha * acc + beta * c;
        }
    }
}

void layernorm_ref(const double* x, double* y, size_t n, double eps,
                   const double* gamma, const double* beta) {
    double mean = 0.0;
    for (size_t i = 0; i < n; ++i) mean += x[i];
    mean /= static_cast<double>(n);
    double var = 0.0;
    for (size_t i = 0; i < n; ++i) {
        const double d = x[i] - mean;
        var += d * d;
    }
    var /= static_cast<double>(n);
    const double inv_std = 1.0 / std::sqrt(var + eps);
    for (size_t i = 0; i < n; ++i) {
        double v = (x[i] - mean) * inv_std;
        if (gamma) v *= gamma[i];
        if (beta) v += beta[i];
        y[i] = v;
    }
}

void softmax_ref(const double* x, double* y, size_t n) {
    double m = x[0];
    for (size_t i = 1; i < n; ++i) m = std::max(m, x[i]);
    double sum = 0.0;
    for (size_t i = 0; i < n; ++i) {
        y[i] = std::exp(x[i] - m);
        sum += y[i];
    }
    const double inv = (sum > 0.0) ? 1.0 / sum : 0.0;
    for (size_t i = 0; i < n; ++i) y[i] *= inv;
}

double gelu_ref(double v) {
    const double kSqrt2OverPi = 0.7978845608028654;
    const double inner = kSqrt2OverPi * (v + 0.044715 * v * v * v);
    return 0.5 * v * (1.0 + std::tanh(inner));
}

VecD run_transformer_block_scalar_ref(const Params& p) {
    const size_t S = p.shape.S, D = p.shape.D, H = p.shape.H,
                 F = p.shape.D_ff, dh = p.d_h;
    const size_t HS = H * S;

    const VecD x = to_double(p.x);
    const VecD g1 = to_double(p.ln1_gamma), be1 = to_double(p.ln1_beta);
    const VecD wqkv = to_double(p.w_qkv), bqkv = to_double(p.b_qkv);
    const VecD wo = to_double(p.w_o), bo = to_double(p.b_o);
    const VecD g2 = to_double(p.ln2_gamma), be2 = to_double(p.ln2_beta);
    const VecD w1 = to_double(p.w1), b1 = to_double(p.b1);
    const VecD w2 = to_double(p.w2), b2 = to_double(p.b2);

    VecD x_norm(S * D), qkv(S * 3 * D);
    VecD q(HS * dh), k(HS * dh), v(HS * dh);
    VecD scores(HS * S), probs(HS * S), ctx(S * D, 0.0);
    VecD h1(S * D), ffn(S * F), out(S * D);

    // 1) LN1
    for (size_t s = 0; s < S; ++s) {
        layernorm_ref(x.data() + s * D, x_norm.data() + s * D, D,
                      kLayerNormEps, g1.data(), be1.data());
    }

    // 2) QKV projection + split
    gemm_ref(S, 3 * D, D, 1.0, x_norm.data(), D, wqkv.data(), 3 * D, false,
             0.0, qkv.data(), 3 * D);
    for (size_t s = 0; s < S; ++s) {
        for (size_t j = 0; j < 3 * D; ++j) qkv[s * 3 * D + j] += bqkv[j];
    }
    for (size_t h = 0; h < H; ++h) {
        for (size_t s = 0; s < S; ++s) {
            for (size_t j = 0; j < dh; ++j) {
                const size_t src = s * 3 * D + h * dh + j;
                const size_t dst = (h * S + s) * dh + j;
                q[dst] = qkv[src];
                k[dst] = qkv[src + D];
                v[dst] = qkv[src + 2 * D];
            }
        }
    }

    // 3) Scores = scale * Q * K^T
    const double scale = 1.0 / std::sqrt(static_cast<double>(dh));
    for (size_t h = 0; h < H; ++h) {
        gemm_ref(S, S, dh, scale, q.data() + h * S * dh, dh,
                 k.data() + h * S * dh, dh, true, 0.0,
                 scores.data() + h * S * S, S);
    }

    // 4) Softmax
    for (size_t r = 0; r < HS; ++r) {
        softmax_ref(scores.data() + r * S, probs.data() + r * S, S);
    }

    // 5) Context = P * V (interleaved concat)
    for (size_t h = 0; h < H; ++h) {
        gemm_ref(S, dh, S, 1.0, probs.data() + h * S * S, S,
                 v.data() + h * S * dh, dh, false, 0.0,
                 ctx.data() + h * dh, D);
    }

    // 6) OutProj + residual 1
    h1 = x;
    gemm_ref(S, D, D, 1.0, ctx.data(), D, wo.data(), D, false, 1.0,
             h1.data(), D);
    for (size_t s = 0; s < S; ++s) {
        for (size_t j = 0; j < D; ++j) h1[s * D + j] += bo[j];
    }

    // 7) LN2
    for (size_t s = 0; s < S; ++s) {
        layernorm_ref(h1.data() + s * D, x_norm.data() + s * D, D,
                      kLayerNormEps, g2.data(), be2.data());
    }

    // 8) FFN up + GELU
    gemm_ref(S, F, D, 1.0, x_norm.data(), D, w1.data(), F, false, 0.0,
             ffn.data(), F);
    for (size_t i = 0; i < S * F; ++i) {
        ffn[i] = gelu_ref(ffn[i] + b1[i % F]);
    }

    // 9) FFN down + residual 2
    out = h1;
    gemm_ref(S, D, F, 1.0, ffn.data(), F, w2.data(), D, false, 1.0,
             out.data(), D);
    for (size_t s = 0; s < S; ++s) {
        for (size_t j = 0; j < D; ++j) out[s * D + j] += b2[j];
    }

    return out;
}

// ---------------------------------------------------------------------------
// Error metrics
// ---------------------------------------------------------------------------
struct ErrStats {
    double max_abs = 0.0;
    double max_rel = 0.0;
    bool finite = true;
};

ErrStats compare_output(const VecF& got, const VecD& ref) {
    ErrStats e;
    for (size_t i = 0; i < got.size(); ++i) {
        if (!std::isfinite(got[i])) e.finite = false;
        const double diff = std::fabs(static_cast<double>(got[i]) - ref[i]);
        e.max_abs = std::max(e.max_abs, diff);
        e.max_rel = std::max(e.max_rel, diff / std::max(std::fabs(ref[i]), 1e-6));
    }
    return e;
}

// ---------------------------------------------------------------------------
// Timing helpers
// ---------------------------------------------------------------------------
template <typename Fn>
double time_ms(Fn&& fn) {
    const Clock::time_point t0 = Clock::now();
    fn();
    const Clock::time_point t1 = Clock::now();
    return std::chrono::duration<double, std::milli>(t1 - t0).count();
}

double median_of(std::vector<double> v) {
    if (v.empty()) return 0.0;
    std::sort(v.begin(), v.end());
    const size_t n = v.size();
    return (n % 2 == 1) ? v[n / 2] : 0.5 * (v[n / 2 - 1] + v[n / 2]);
}

double min_of(const std::vector<double>& v) {
    return v.empty() ? 0.0 : *std::min_element(v.begin(), v.end());
}

// ---------------------------------------------------------------------------
// One benchmark configuration
// ---------------------------------------------------------------------------
size_t plan_kc_for(size_t M, size_t K, size_t N, int threads) {
    XK_WorkloadDesc wd(M, K, N, sizeof(float));
    wd.mode = XK_ExecMode::Manual;
    wd.manual_threads = threads;
    return XK_plan_gemm(wd, XK_get_active_profile()).kc;
}

bool run_config(const Shape& shape, uint32_t seed) {
    const size_t S = shape.S, D = shape.D, D_ff = shape.D_ff;
    const int threads = shape.threads;

    std::cout << "\n=====================================================================================\n";
    std::cout << "Config: " << shape.name << "\n";
    std::cout << "  S=" << S << " D=" << D << " H=" << shape.H << " d_h=" << (D / shape.H)
              << " D_ff=" << D_ff << " threads=" << threads << " seed=" << seed << "\n";
    std::cout << "=====================================================================================\n";

    const Params params = make_params(shape, seed);
    Buffers buffers(params);
    XK_Workspace workspace(64 * 1024 * 1024);

    // Pre-pack the four projection weights ONCE, outside every timed region.
    // Each pack uses the planner's KC for that projection (the packed operand
    // fixes the K-block size used by XK_gemm_fused).
    PackedWeights packed;
    const Clock::time_point pack_t0 = Clock::now();
    packed.w_qkv = XK_pack_matrix_b_f32(XK_Transpose::NoTrans, D, 3 * D,
                                       params.w_qkv.data(), 3 * D,
                                       plan_kc_for(S, D, 3 * D, threads));
    packed.w_o = XK_pack_matrix_b_f32(XK_Transpose::NoTrans, D, D,
                                     params.w_o.data(), D,
                                     plan_kc_for(S, D, D, threads));
    packed.w1 = XK_pack_matrix_b_f32(XK_Transpose::NoTrans, D, D_ff,
                                    params.w1.data(), D_ff,
                                    plan_kc_for(S, D, D_ff, threads));
    packed.w2 = XK_pack_matrix_b_f32(XK_Transpose::NoTrans, D_ff, D,
                                    params.w2.data(), D,
                                    plan_kc_for(S, D_ff, D, threads));
    const Clock::time_point pack_t1 = Clock::now();
    const double pack_ms =
        std::chrono::duration<double, std::milli>(pack_t1 - pack_t0).count();

    const VecD ref = run_transformer_block_scalar_ref(params);

    // FLOPs as specified: GEMM + attention work only.
    const double flops = 2.0 * static_cast<double>(S) *
                         (4.0 * static_cast<double>(D) * D +
                          2.0 * static_cast<double>(D) * D_ff +
                          2.0 * static_cast<double>(S) * D);
    constexpr double kAbsTol = 2e-4;
    constexpr int kWarmups = 3;
    constexpr int kRuns = 10;

    const WeightsMode modes[2] = {WeightsMode::Unpacked, WeightsMode::PrePacked};
    double totals[2] = {0.0, 0.0};
    bool all_pass = true;

    for (int mi = 0; mi < 2; ++mi) {
        const WeightsMode mode = modes[mi];

        // ---- Numerical verification against the scalar reference ---------
        run_transformer_block_nvxk(params, buffers, workspace, threads, mode,
                                   packed, nullptr);
        const ErrStats err = compare_output(buffers.out, ref);
        const bool pass = err.finite && err.max_abs <= kAbsTol;
        all_pass = all_pass && pass;

        // ---- Benchmark: 3 warmups + 10 timed runs -------------------------
        for (int i = 0; i < kWarmups; ++i) {
            run_transformer_block_nvxk(params, buffers, workspace, threads,
                                       mode, packed, nullptr);
        }
        std::vector<BlockTiming> samples(kRuns);
        std::vector<double> total_ms(kRuns, 0.0);
        for (int r = 0; r < kRuns; ++r) {
            run_transformer_block_nvxk(params, buffers, workspace, threads,
                                       mode, packed, &samples[r]);
            for (int st = 0; st < ST_COUNT; ++st) total_ms[r] += samples[r].ms[st];
        }

        std::vector<double> stage_median(ST_COUNT), stage_min(ST_COUNT);
        for (int st = 0; st < ST_COUNT; ++st) {
            std::vector<double> vals(kRuns);
            for (int r = 0; r < kRuns; ++r) vals[r] = samples[r].ms[st];
            stage_median[st] = median_of(vals);
            stage_min[st] = min_of(vals);
        }
        const double total_median = median_of(total_ms);
        const double total_min = min_of(total_ms);
        totals[mi] = total_median;
        const double gflops =
            (total_median > 0.0) ? flops / total_median * 1e-6 : 0.0;

        std::cout << "\n[" << (mi + 1) << "/2] " << weights_mode_name(mode) << "\n";
        std::cout << std::left << std::setw(16) << "Stage" << std::right
                  << std::setw(12) << "Median(ms)" << std::setw(12) << "Min(ms)"
                  << std::setw(10) << "% total" << "\n";
        std::cout << std::string(50, '-') << "\n";
        for (int st = 0; st < ST_COUNT; ++st) {
            const double pct = (total_median > 0.0)
                                   ? 100.0 * stage_median[st] / total_median
                                   : 0.0;
            std::cout << std::left << std::setw(16) << kStageNames[st] << std::right
                      << std::fixed << std::setprecision(3) << std::setw(12)
                      << stage_median[st] << std::setw(12) << stage_min[st]
                      << std::setprecision(1) << std::setw(9) << pct << "%\n";
        }
        std::cout << std::string(50, '-') << "\n";
        std::cout << std::left << std::setw(16) << "TOTAL (infer_ms)" << std::right
                  << std::fixed << std::setprecision(3) << std::setw(12)
                  << total_median << std::setw(12) << total_min << std::setw(9)
                  << 100.0 << "%\n";

        std::cout << std::left << std::setw(24) << "Effective GFLOPS"
                  << std::fixed << std::setprecision(2) << gflops
                  << "  (FLOPs=" << std::setprecision(3) << flops * 1e-9
                  << " GFLOP, median total=" << std::setprecision(3)
                  << total_median << " ms)\n";
        std::cout << std::left << std::setw(24) << "Accuracy"
                  << "max_abs_err=" << std::scientific << std::setprecision(3)
                  << err.max_abs << "  max_rel_err=" << err.max_rel
                  << "  tol=" << kAbsTol
                  << "  -> " << (pass ? "[PASS]" : "[FAIL]")
                  << std::defaultfloat << "\n";
    }

    std::cout << "\nOne-time packing outside the timed loop: pack_ms="
              << std::fixed << std::setprecision(3) << pack_ms << " ms (4 weights)\n";
    const double gain =
        (totals[0] > 0.0) ? (totals[0] - totals[1]) / totals[0] * 100.0 : 0.0;
    std::cout << "Pre-packed vs Unpacked infer_ms: " << std::setprecision(3)
              << totals[0] << " ms -> " << totals[1] << " ms  ("
              << (gain >= 0 ? "+" : "") << std::setprecision(1) << gain
              << "%, pack excluded)\n";

    return all_pass;
}

}  // namespace

int main() {
#if defined(_OPENMP)
    omp_set_dynamic(0);
#endif

    const auto simd_info = nvxk::simd::query_info();
    std::cout << "=============================================================================\n";
    std::cout << " NVXK v" << NVXK_UNIFIED_VERSION_STRING
              << " Transformer Encoder Block (Pre-LN) Benchmark\n";
    std::cout << " SIMD backend : " << simd_info.backend_name << " (target "
              << simd_info.active_target << ", f32 lanes " << simd_info.lanes_f32
              << ")\n";
    std::cout << " AVX2+FMA     : " << (XK_has_avx2_fma() ? "available" : "not available")
              << "\n";
    std::cout << "=============================================================================\n";

    const std::vector<Shape> shapes = {
        {128, 768, 12, 3072, 4, "BERT-base / ViT-base 1 layer"},
        {256, 512, 8, 2048, 4, "Medium Transformer 1 layer"},
    };

    bool all_pass = true;
    for (size_t i = 0; i < shapes.size(); ++i) {
        all_pass = run_config(shapes[i], 1234u + static_cast<uint32_t>(i)) && all_pass;
    }

    std::cout << "\n" << (all_pass ? "[SUCCESS] All transformer block benchmarks passed numerical verification."
                                    : "[FAILURE] Numerical verification failed.")
              << "\n";
    return all_pass ? 0 : 1;
}
