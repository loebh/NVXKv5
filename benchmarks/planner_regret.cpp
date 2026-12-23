// ============================================================================
// NVXK v5 - Planner Regret evaluation harness
//
// For every shape the three planner candidates (1T, MT-AxisM, MT-AxisN) are
// measured INTERLEAVED round by round, so thermal drift and clock changes hit
// every candidate equally. The planner's own choice is taken from
// XK_plan_gemm(Auto, max_threads=4) and its regret is:
//
//   regret_pct = (T_planner_chosen - T_best_measured) / T_best_measured * 100
//
// Every candidate is verified against a double-precision reference before it
// is timed, so a fast-but-wrong configuration can never win.
// ============================================================================
#include <nvxk.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <random>
#include <string>
#include <vector>

#if defined(_OPENMP)
#include <omp.h>
#endif

namespace {

using Clock = std::chrono::steady_clock;

struct Shape {
    size_t M, K, N;
    const char* label;
};

struct Candidate {
    std::string name;
    XK_WorkloadDesc desc;
    bool measurable = true;
    std::string note;
    std::vector<double> samples_ms;
    double median_ms = 0.0;
    size_t iters = 1;
};

double now_ms() {
    return std::chrono::duration<double, std::milli>(Clock::now().time_since_epoch()).count();
}

double median_of(std::vector<double> v) {
    if (v.empty()) return 0.0;
    std::sort(v.begin(), v.end());
    const size_t n = v.size();
    return (n % 2 == 1) ? v[n / 2] : 0.5 * (v[n / 2 - 1] + v[n / 2]);
}

// f64 reference for C = A(MxK) * B(KxN), row-major.
std::vector<double> reference_gemm(const std::vector<float>& A,
                                  const std::vector<float>& B,
                                  size_t M, size_t K, size_t N) {
    std::vector<double> ref(M * N, 0.0);
    for (size_t i = 0; i < M; ++i) {
        for (size_t k = 0; k < K; ++k) {
            const double a = static_cast<double>(A[i * K + k]);
            for (size_t j = 0; j < N; ++j) {
                ref[i * N + j] += a * static_cast<double>(B[k * N + j]);
            }
        }
    }
    return ref;
}

bool verify(const std::vector<double>& ref, const std::vector<float>& C,
            size_t K, const std::string& name, const Shape& s) {
    const double abs_tol = 1e-5 * std::max(1.0, std::sqrt(static_cast<double>(K)));
    for (size_t i = 0; i < C.size(); ++i) {
        const double diff = std::fabs(ref[i] - static_cast<double>(C[i]));
        if (!std::isfinite(C[i]) || diff > abs_tol + 1e-4 * std::max(1.0, std::fabs(ref[i]))) {
            std::fprintf(stderr, "[FAIL] %s %zux%zux%zu: ref=%.6e got=%.6e\n",
                         name.c_str(), s.M, s.K, s.N, ref[i], static_cast<double>(C[i]));
            return false;
        }
    }
    return true;
}

}  // namespace

int main() {
#if defined(_OPENMP)
    omp_set_dynamic(0);
#endif
    const XK_HardwareProfile profile = XK_get_active_profile();
    const int t_mt = std::max(1, std::min(4, profile.hw.physical_cores));
    const int kRounds = 9;

    const Shape shapes[] = {
        {1, 512, 2048, "GEMV"},
        {1, 1024, 1024, "GEMV"},
        {1, 768, 3072, "GEMV"},
        {1, 3072, 768, "GEMV"},
        {4, 1024, 1024, "Thin-M/wide-N"},
        {64, 1024, 1024, "small-M/wide-N"},
        {128, 768, 3072, "small-M/wide-N"},
        {128, 3072, 768, "small-M/wide-N"},
        {128, 128, 128, "square"},
        {256, 256, 256, "square"},
        {512, 512, 512, "square"},
        {1024, 1024, 1024, "square"},
    };

    std::printf("===============================================================================\n");
    std::printf(" NVXK Planner Regret  (interleaved 1T -> MT-AxisM -> MT-AxisN, %d rounds)\n", kRounds);
    std::printf(" CPU: %s | max_threads=4 | MT candidates use t=%d\n",
                profile.hw.brand.c_str(), t_mt);
    std::printf(" T_plan is the planner's Auto choice (XK_plan_gemm, max_threads=4).\n");
    std::printf("===============================================================================\n");
    std::printf("%-16s %-13s %-7s %10s %10s %10s %10s %10s\n",
                "Shape", "Group", "Planner", "T_1T(ms)", "T_M(ms)", "T_N(ms)",
                "T_best(ms)", "regret%");
    std::printf("%s\n", std::string(101, '-').c_str());

    std::mt19937 rng(4242);
    std::uniform_real_distribution<float> dist(-1.0f, 1.0f);

    std::vector<double> regrets;
    int exact_or_close = 0;
    int measured_shapes = 0;
    double worst_regret = 0.0;
    std::string worst_shape;

    for (const Shape& s : shapes) {
        const size_t M = s.M, K = s.K, N = s.N;

        std::vector<float> A(M * K), B(K * N), C(M * N, 0.0f);
        for (float& x : A) x = dist(rng);
        for (float& x : B) x = dist(rng);
        const std::vector<double> ref = reference_gemm(A, B, M, K, N);

        // Planner decision.
        XK_WorkloadDesc auto_wd(M, K, N, sizeof(float));
        auto_wd.mode = XK_ExecMode::Auto;
        auto_wd.max_threads = 4;
        const XK_ExecutionPlan plan = XK_plan_gemm(auto_wd, profile);
        std::string planner_name;
        if (plan.threads <= 1) planner_name = "1T";
        else planner_name = std::to_string(plan.threads) + "T-" +
                            (plan.axis == XK_ParallelAxis::AxisN ? "N" : "M");

        // Candidates: 1T, MT-AxisM, MT-AxisN at t_mt, plus the planner's exact
        // plan when it is not one of those three.
        std::vector<Candidate> cands;
        auto make_cand = [&](const std::string& name, int threads, XK_ParallelAxis axis) {
            Candidate c;
            c.name = name;
            c.desc = XK_WorkloadDesc(M, K, N, sizeof(float));
            c.desc.mode = XK_ExecMode::Manual;
            c.desc.manual_threads = threads;
            c.desc.manual_axis = axis;
            const XK_ExecutionPlan cp = XK_plan_gemm(c.desc, profile);
            c.desc.manual_axis = cp.axis;  // record the effective axis
            return c;
        };
        cands.push_back(make_cand("1T", 1, XK_ParallelAxis::None));
        const Candidate m_cand = make_cand("MT-M", t_mt, XK_ParallelAxis::AxisM);
        const Candidate n_cand = make_cand("MT-N", t_mt, XK_ParallelAxis::AxisN);
        // Thin-M shapes force the N axis whatever was requested.
        if (m_cand.desc.manual_axis == n_cand.desc.manual_axis && t_mt > 1) {
            cands.push_back(n_cand);
            cands.back().name = "MT-N";
            cands.push_back(m_cand);
            cands.back().name = "MT-M";
            cands.back().measurable = false;
            cands.back().note = "n/a (Thin-M forces AxisN)";
        } else {
            cands.push_back(m_cand);
            cands.push_back(n_cand);
        }
        // Planner's exact plan if it differs from every candidate above.
        {
            bool covered = false;
            for (const Candidate& c : cands) {
                if (c.measurable && c.desc.manual_threads == plan.threads &&
                    c.desc.manual_axis == plan.axis) {
                    covered = true;
                    break;
                }
            }
            if (!covered) {
                cands.push_back(make_cand("PLAN", plan.threads, plan.axis));
                cands.back().name = "PLAN";
            }
        }

        // Warm-up + iteration count targeting ~5 ms per timed batch.
        for (Candidate& c : cands) {
            if (!c.measurable) continue;
            XK_gemm_ex(A.data(), B.data(), C.data(), c.desc, nullptr, &profile, nullptr);
            const double t0 = now_ms();
            XK_gemm_ex(A.data(), B.data(), C.data(), c.desc, nullptr, &profile, nullptr);
            const double t1 = now_ms();
            const double one_ms = std::max(1e-4, t1 - t0);
            c.iters = static_cast<size_t>(std::max(1.0, std::min(20000.0, std::ceil(5.0 / one_ms))));
        }

        // Interleaved rounds: same order every round, median per candidate.
        for (int r = 0; r < kRounds; ++r) {
            for (Candidate& c : cands) {
                if (!c.measurable) continue;
                const double t0 = now_ms();
                for (size_t it = 0; it < c.iters; ++it) {
                    XK_gemm_ex(A.data(), B.data(), C.data(), c.desc, nullptr, &profile, nullptr);
                }
                const double t1 = now_ms();
                c.samples_ms.push_back((t1 - t0) / static_cast<double>(c.iters));
            }
        }

        // Verify every candidate once, then reduce to medians.
        double best = std::numeric_limits<double>::infinity();
        std::string best_name;
        for (Candidate& c : cands) {
            if (!c.measurable) continue;
            std::fill(C.begin(), C.end(), 0.0f);
            XK_gemm_ex(A.data(), B.data(), C.data(), c.desc, nullptr, &profile, nullptr);
            if (!verify(ref, C, K, c.name, s)) return EXIT_FAILURE;
            c.median_ms = median_of(c.samples_ms);
            if (c.median_ms < best) {
                best = c.median_ms;
                best_name = c.name;
            }
        }

        // Planner's measured time: matching candidate, if any.
        double t_plan = std::numeric_limits<double>::quiet_NaN();
        for (const Candidate& c : cands) {
            if (!c.measurable) continue;
            if ((planner_name == "1T" && c.name == "1T") ||
                (planner_name != "1T" && c.name == "MT-" + planner_name.substr(planner_name.size() - 1))) {
                t_plan = c.median_ms;
            }
        }
        if (std::isnan(t_plan)) {
            for (const Candidate& c : cands) {
                if (c.name == "PLAN") t_plan = c.median_ms;
            }
        }
        const double regret = (best > 0.0 && std::isfinite(t_plan))
                                  ? (t_plan - best) / best * 100.0
                                  : 0.0;
        regrets.push_back(regret);
        ++measured_shapes;
        if (regret <= 5.0) ++exact_or_close;
        if (regret > worst_regret) {
            worst_regret = regret;
            worst_shape = std::string(s.label) + " " + std::to_string(M) + "x" +
                          std::to_string(K) + "x" + std::to_string(N);
        }

        auto cell = [&](const char* name) -> std::string {
            for (const Candidate& c : cands) {
                if (c.name != name) continue;
                if (!c.measurable) return c.note;
                char buf[32];
                std::snprintf(buf, sizeof(buf), "%.4f", c.median_ms);
                return std::string(buf);
            }
            return "-";
        };
        std::string shape_str = std::to_string(M) + "x" + std::to_string(K) + "x" + std::to_string(N);
        std::printf("%-16s %-13s %-7s %10s %10s %10s %10.4f %9.1f%%\n",
                    shape_str.c_str(), s.label, planner_name.c_str(),
                    cell("1T").c_str(), cell("MT-M").c_str(), cell("MT-N").c_str(),
                    best, regret);
    }

    std::sort(regrets.begin(), regrets.end());
    double sum = 0.0;
    for (double r : regrets) sum += r;
    const double mean = regrets.empty() ? 0.0 : sum / regrets.size();
    const double med = median_of(regrets);
    std::printf("%s\n", std::string(101, '-').c_str());
    std::printf("Summary: shapes=%d  mean regret=%.1f%%  median regret=%.1f%%  "
                "worst=%.1f%% (%s)\n",
                measured_shapes, mean, med, worst_regret, worst_shape.c_str());
    std::printf("         planner picked the measured best (or within 5%%): %d/%d\n",
                exact_or_close, measured_shapes);
    return EXIT_SUCCESS;
}
