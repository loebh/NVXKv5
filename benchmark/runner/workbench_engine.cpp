#include "workbench_engine.hpp"
#include "nvxk_internal.h"
#include <nvxk/topology.hpp>
#include <nvxk/simd.hpp>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <limits>
#include <numeric>
#include <random>
#include <sstream>

#if defined(_OPENMP)
#include <omp.h>
#endif

namespace nvxk_wb {

namespace {

struct BusyGuard {
    std::atomic<bool>& flag;
    bool acquired = false;
    explicit BusyGuard(std::atomic<bool>& f) : flag(f) {
        bool expected = false;
        acquired = flag.compare_exchange_strong(expected, true);
    }
    ~BusyGuard() {
        if (acquired) flag.store(false);
    }
};


inline void compiler_barrier() {
#if defined(__GNUC__) || defined(__clang__)
    asm volatile("" : : : "memory");
#endif
}

std::string now_iso_utc() {
    const auto now = std::chrono::system_clock::now();
    const std::time_t tt = std::chrono::system_clock::to_time_t(now);
    std::tm tm_buf{};
#if defined(_WIN32)
    gmtime_s(&tm_buf, &tt);
#else
    gmtime_r(&tt, &tm_buf);
#endif
    std::ostringstream oss;
    oss << std::put_time(&tm_buf, "%Y-%m-%dT%H:%M:%SZ");
    return oss.str();
}

int64_t now_epoch_ms() {
    return std::chrono::duration_cast<std::chrono::milliseconds>(
               std::chrono::system_clock::now().time_since_epoch())
        .count();
}

double percentile_sorted(const std::vector<double>& sorted, double p) {
    if (sorted.empty()) return 0.0;
    if (sorted.size() == 1) return sorted[0];
    const double idx = p * static_cast<double>(sorted.size() - 1);
    const size_t lo = static_cast<size_t>(std::floor(idx));
    const size_t hi = std::min(sorted.size() - 1, lo + 1);
    const double frac = idx - static_cast<double>(lo);
    return sorted[lo] * (1.0 - frac) + sorted[hi] * frac;
}

void record_executed_isa(const std::string& backend, XK_KernelKind k, int used_t) {
    if (backend == "ikj" || backend == "naive" || k == XK_KernelKind::ScalarIkj) {
        mark_feature_executed("Scalar");
    }
    if (k == XK_KernelKind::Avx2Blis6x16 || k == XK_KernelKind::Avx2ThinM ||
        k == XK_KernelKind::Avx2ThinN || k == XK_KernelKind::Avx2Blis6x16Asm ||
        backend == "avx2" || backend == "avx2_asm") {
        if (XK_has_avx2_fma()) {
            mark_feature_executed("AVX2");
            mark_feature_executed("FMA");
        }
    }
    if ((k == XK_KernelKind::Avx2Blis6x16Asm || backend == "avx2_asm") && XK_has_avx2_asm_kernel()) {
        mark_feature_executed("ASM_6x16");
    }
    if (used_t > 1) {
        mark_feature_executed("OpenMP");
    }
}

bool is_single_thread_only_backend(const std::string& backend) {
    return backend == "naive" || backend == "ikj" || backend == "blocked" ||
           backend == "avx2" || backend == "avx2_asm";
}

}  // namespace

WorkbenchEngine::WorkbenchEngine() {
#if defined(_OPENMP)
    omp_set_dynamic(0);
#endif
    add_log("INFO", "NVXK Web Performance Workbench engine initialized (v5.0.0 Web-Only).");
}

WorkbenchEngine::~WorkbenchEngine() {
    cancel_benchmark();
    wait_for_idle();
}

void WorkbenchEngine::wait_for_idle() {
    if (worker_.joinable()) {
        worker_.join();
    }
}

void WorkbenchEngine::set_live_metrics(const std::string& state, int active_threads,
                                       double gflops, double bw_gbs,
                                       size_t ws_bytes, size_t working_set_bytes) {
    std::lock_guard<std::mutex> lock(state_mutex_);
    engine_state_ = state;
    live_active_threads_ = std::max(1, active_threads);
    live_gflops_ = gflops;
    live_bandwidth_gbs_ = bw_gbs;
    live_workspace_bytes_ = ws_bytes;
    live_working_set_bytes_ = working_set_bytes;
}

EnginePulseSample WorkbenchEngine::record_pulse_sample(const SystemTelemetrySnapshot& telemetry) {
    EnginePulseSample s;
    s.timestamp_ms = now_epoch_ms();
    s.cpu_util_available = telemetry.cpu_util_available;
    s.cpu_util_percent = telemetry.cpu_util_percent;
    s.per_core_util_percent = telemetry.per_core_util_percent;
    s.process_rss_bytes = telemetry.process_rss_bytes;
    s.process_peak_rss_bytes = telemetry.process_peak_rss_bytes;
    s.system_avail_ram_bytes = telemetry.system_avail_ram_bytes;

    std::lock_guard<std::mutex> lock(state_mutex_);
    s.engine_state = engine_state_;
    s.active_threads = live_active_threads_;
    s.live_gflops = live_gflops_;
    s.live_bandwidth_gbs = live_bandwidth_gbs_;
    s.active_workspace_bytes = live_workspace_bytes_;
    s.active_working_set_bytes = live_working_set_bytes_;

    pulse_ring_.push_back(s);
    if (pulse_ring_.size() > 120) {
        pulse_ring_.erase(pulse_ring_.begin(),
                          pulse_ring_.begin() + static_cast<std::ptrdiff_t>(pulse_ring_.size() - 120));
    }
    return s;
}

std::vector<EnginePulseSample> WorkbenchEngine::get_pulse_history() const {
    std::lock_guard<std::mutex> lock(state_mutex_);
    return pulse_ring_;
}

bool WorkbenchEngine::run_calibration(double budget_ms, XK_HardwareProfile& out_profile, std::string& out_error) {
    BusyGuard guard(busy_);
    if (!guard.acquired || running_.load()) {
        out_error = "Cannot calibrate while another benchmark or compute job is running.";
        return false;
    }
    set_live_metrics("calibrating", 1, 0.0, 0.0, 0, 0);
    try {
        const double clamped = std::max(50.0, std::min(2000.0, budget_ms));
        out_profile = XK_calibrate_hardware(clamped);
        XK_set_active_profile(out_profile);
        if (XK_has_avx2_fma()) {
            mark_feature_executed("AVX2");
            mark_feature_executed("FMA");
        }
        if (XK_has_avx2_asm_kernel()) {
            mark_feature_executed("ASM_6x16");
        }
        std::ostringstream msg;
        msg << std::fixed << std::setprecision(2)
            << "Hardware calibration complete: Peak 1T=" << out_profile.peak_gflops_1t
            << " GFLOPS, Mem BW=" << out_profile.mem_bandwidth_gbs
            << " GB/s, OMP fork=" << out_profile.omp_fork_overhead_us << " us.";
        add_log("INFO", msg.str());
        set_live_metrics("idle", 1, out_profile.peak_gflops_1t, out_profile.mem_bandwidth_gbs, 0, 0);
        return true;
    } catch (const std::exception& e) {
        out_error = e.what();
        add_log("ERROR", std::string("Calibration failed: ") + e.what());
        set_live_metrics("idle", 1, 0.0, 0.0, 0, 0);
        return false;
    }
}

bool WorkbenchEngine::start_benchmark(const BenchmarkConfig& cfg, std::string& out_error) {
    if (cfg.M == 0 || cfg.K == 0 || cfg.N == 0) {
        out_error = "Matrix dimensions M, K, N must be positive.";
        return false;
    }
    if (cfg.M > 4096 || cfg.K > 4096 || cfg.N > 4096) {
        out_error = "Dimension exceeds safe workbench limit (4096).";
        return false;
    }
    if (cfg.backends.empty()) {
        out_error = "At least one backend must be selected.";
        return false;
    }
    if (cfg.runs < 1 || cfg.runs > 100) {
        out_error = "Runs must be between 1 and 100.";
        return false;
    }
    bool expected_busy = false;
    if (!busy_.compare_exchange_strong(expected_busy, true)) {
        out_error = "Engine is busy running another operation (calibration, matrix lab, or benchmark).";
        return false;
    }
    if (running_.exchange(true)) {
        busy_.store(false);
        out_error = "A benchmark session is already running. Cancel or wait for it to finish.";
        return false;
    }
    if (worker_.joinable()) {
        worker_.join();
    }

    cancel_requested_.store(false);
    progress_.store(0.0);
    std::string sess = "session_" + now_iso_utc();
    {
        std::lock_guard<std::mutex> lock(state_mutex_);
        current_step_ = "Initializing benchmark buffers...";
        last_error_.clear();
        active_session_ = sess;
        active_measurement_mode_ = cfg.measurement_mode;
        engine_state_ = "benchmarking";
        live_active_threads_ = std::max(1, cfg.threads);
    }

    std::ostringstream msg;
    msg << "Started benchmark " << sess << " (" << cfg.precision << " "
        << cfg.M << "x" << cfg.K << "x" << cfg.N << ", " << cfg.backends.size()
        << " backends, runs=" << cfg.runs
        << (cfg.thread_counts.empty() ? "" : ", scaling sweep") << ").";
    add_log("INFO", msg.str());

    worker_ = std::thread(&WorkbenchEngine::worker_loop, this, cfg, sess);
    return true;
}

void WorkbenchEngine::cancel_benchmark() {
    cancel_requested_.store(true);
}

JobStatus WorkbenchEngine::get_status() const {
    JobStatus st;
    st.running = running_.load();
    st.cancelled = cancel_requested_.load();
    st.progress = progress_.load();
    std::lock_guard<std::mutex> lock(state_mutex_);
    st.current_step = current_step_;
    st.last_error = last_error_;
    st.session_name = active_session_;
    st.measurement_mode = active_measurement_mode_;
    st.engine_state = engine_state_;
    return st;
}

void WorkbenchEngine::worker_loop(BenchmarkConfig cfg, std::string session_name) {
    try {
        const size_t M = cfg.M, K = cfg.K, N = cfg.N;
        const bool is_f64 = (cfg.precision == "f64");
        const size_t elem_bytes = is_f64 ? sizeof(double) : sizeof(float);
        const double ops = 2.0 * static_cast<double>(M) * static_cast<double>(K) * static_cast<double>(N);
        const size_t working_set = (M * K + K * N + M * N) * elem_bytes;

        const XK_HardwareProfile profile = XK_get_active_profile();
        const int max_logical = std::max(1, profile.hw.logical_threads);
        std::mt19937 rng(cfg.seed);
        std::uniform_real_distribution<double> dist(-1.0, 1.0);

        // Cold-cache flush buffer strictly outside timer
        std::vector<uint8_t> flush_buf;
        if (cfg.cold_cache) {
            flush_buf.assign(std::max(profile.hw.l3_bytes * 2, static_cast<size_t>(16 * 1024 * 1024)), 1);
        }
        auto maybe_flush = [&]() {
            if (!flush_buf.empty()) {
                volatile uint8_t acc = 0;
                for (size_t i = 0; i < flush_buf.size(); i += 64) {
                    flush_buf[i] ^= 1;
                    acc ^= flush_buf[i];
                }
                (void)acc;
            }
        };

        AlignedBuffer<float> Af, Bf, Cf;
        AlignedBuffer<double> Ad, Bd, Cd;
        if (is_f64) {
            Ad.resize(M * K); Bd.resize(K * N); Cd.resize(M * N);
            for (size_t i = 0; i < M * K; ++i) Ad.data()[i] = dist(rng);
            for (size_t i = 0; i < K * N; ++i) Bd.data()[i] = dist(rng);
        } else {
            Af.resize(M * K); Bf.resize(K * N); Cf.resize(M * N);
            for (size_t i = 0; i < M * K; ++i) Af.data()[i] = static_cast<float>(dist(rng));
            for (size_t i = 0; i < K * N; ++i) Bf.data()[i] = static_cast<float>(dist(rng));
        }

        // Build execution plan list: (backend, requested_threads, force_manual_threads)
        struct ExecTask {
            std::string backend;
            int req_threads;
            bool manual_threads;
        };
        std::vector<ExecTask> tasks;
        const bool is_sweep = !cfg.thread_counts.empty();
        std::vector<int> sweep_threads;
        if (is_sweep) {
            for (int t : cfg.thread_counts) {
                int clamped = std::max(1, std::min(max_logical, t));
                if (std::find(sweep_threads.begin(), sweep_threads.end(), clamped) == sweep_threads.end()) {
                    sweep_threads.push_back(clamped);
                }
            }
            if (sweep_threads.empty()) sweep_threads.push_back(1);
        }

        for (const std::string& backend : cfg.backends) {
            if (is_f64 && (backend == "avx2_asm" || backend == "blocked")) continue;
            if (backend == "avx2_asm" && !XK_has_avx2_asm_kernel()) continue;
            if (backend == "avx2" && !XK_has_avx2_fma()) continue;

            if (is_sweep && !is_single_thread_only_backend(backend)) {
                for (int t : sweep_threads) {
                    tasks.push_back({backend, t, true});
                }
            } else {
                const int req_t = is_single_thread_only_backend(backend)
                                      ? 1
                                      : std::max(1, std::min(max_logical, cfg.threads));
                const bool manual_t = (backend == "omp");
                tasks.push_back({backend, req_t, manual_t});
            }
        }

        const size_t ws_budget = cfg.memory_budget_bytes > 0 ? cfg.memory_budget_bytes : 64 * 1024 * 1024;
        XK_Workspace ws(ws_budget);
        std::vector<BenchmarkResultRow> session_rows;
        double baseline_median_ms = 0.0;

        for (size_t ti = 0; ti < tasks.size(); ++ti) {
            if (cancel_requested_.load()) break;
            const auto& task = tasks[ti];
            const std::string& backend = task.backend;

            {
                std::lock_guard<std::mutex> lock(state_mutex_);
                current_step_ = "Benchmarking " + backend + " [" + std::to_string(task.req_threads) + "T] (" +
                                cfg.precision + ", " + std::to_string(M) + "x" +
                                std::to_string(K) + "x" + std::to_string(N) + ")";
                live_active_threads_ = task.req_threads;
                live_working_set_bytes_ = working_set;
            }

            BenchmarkResultRow row;
            row.timestamp_iso = now_iso_utc();
            row.session_name = session_name;
            row.backend = backend;
            row.precision = cfg.precision;
            row.M = M; row.K = K; row.N = N;
            row.threads_requested = task.req_threads;
            row.threads_used = 1;
            row.working_set_bytes = working_set;
            row.cold_cache = cfg.cold_cache;
            row.measurement_mode = cfg.measurement_mode;

            int used_t = 1;
            XK_ExecutionPlan plan;
            bool has_plan = false;

            const auto rcfg = nvxk::get_runtime_config();
            if (rcfg.max_threads > 0 && row.threads_requested > rcfg.max_threads) {
                row.threads_requested = rcfg.max_threads;
            }
            const size_t eff_budget = (cfg.memory_budget_bytes > 0) ? cfg.memory_budget_bytes : rcfg.memory_budget_bytes;
            XK_HardwareProfile eff_profile = profile;
            if (rcfg.gemm_backend == nvxk::BackendKind::Scalar) {
                eff_profile.hw.has_avx2 = false;
                eff_profile.hw.has_fma = false;
            }
            if (rcfg.enable_hwloc_affinity && row.threads_requested > 1) {
                nvxk::topology::pin_openmp_team(row.threads_requested);
            }
            auto run_once = [&]() {
                if (is_f64) {
                    if (backend == "naive") {
                        XK_gemm_naive(Ad.data(), Bd.data(), Cd.data(), M, K, N);
                    } else if (backend == "ikj") {
                        XK_gemm_ikj(Ad.data(), Bd.data(), Cd.data(), M, K, N);
                    } else if (backend == "avx2") {
                        XK_gemm_avx2(Ad.data(), Bd.data(), Cd.data(), M, K, N);
                    } else {
                        XK_WorkloadDesc wd(M, K, N, sizeof(double));
                        wd.memory_budget_bytes = eff_budget;
                        if (backend == "omp" || task.manual_threads) {
                            wd.mode = XK_ExecMode::Manual;
                            wd.manual_threads = row.threads_requested;
                        } else {
                            wd.mode = XK_ExecMode::Auto;
                        }
                        if (rcfg.max_threads > 0 && wd.mode == XK_ExecMode::Auto) { wd.mode = XK_ExecMode::Manual; wd.manual_threads = rcfg.max_threads; }
                        plan = XK_gemm_f64_ex(Ad.data(), Bd.data(), Cd.data(), wd, &ws, &eff_profile, &used_t);
                        has_plan = true;
                    }
                } else {
                    if (backend == "naive") {
                        XK_gemm_naive(Af.data(), Bf.data(), Cf.data(), M, K, N);
                    } else if (backend == "ikj") {
                        XK_gemm_ikj(Af.data(), Bf.data(), Cf.data(), M, K, N);
                    } else if (backend == "blocked") {
                        XK_gemm_blocked(Af.data(), Bf.data(), Cf.data(), M, K, N, 64);
                    } else if (backend == "avx2") {
                        XK_gemm_avx2(Af.data(), Bf.data(), Cf.data(), M, K, N);
                    } else if (backend == "avx2_asm") {
                        XK_gemm_avx2_asm(Af.data(), Bf.data(), Cf.data(), M, K, N);
                    } else if (backend == "omp") {
                        XK_gemm_omp(Af.data(), Bf.data(), Cf.data(), M, K, N, row.threads_requested, &used_t);
                    } else {
                        XK_WorkloadDesc wd(M, K, N, sizeof(float));
                        wd.mode = task.manual_threads ? XK_ExecMode::Manual : XK_ExecMode::Auto;
                        if (task.manual_threads) wd.manual_threads = row.threads_requested;
                        wd.memory_budget_bytes = eff_budget;
                        wd.prefer_asm_kernel = (backend == "auto_asm");
                        if (rcfg.max_threads > 0 && wd.mode == XK_ExecMode::Auto) { wd.mode = XK_ExecMode::Manual; wd.manual_threads = rcfg.max_threads; }
                        plan = XK_gemm_ex(Af.data(), Bf.data(), Cf.data(), wd, &ws, &eff_profile, &used_t);
                        has_plan = true;
                    }
                }
            };

            // Warm-up run
            if (cfg.cold_cache) maybe_flush();
            run_once();
            compiler_barrier();

            // Adaptive iteration count for short kernels in warm-cache mode
            size_t iters = 1;
            if (!cfg.cold_cache) {
                const double min_win = cfg.measurement_mode ? 0.03 : 0.015;
                double elapsed = 0.0;
                while (!cancel_requested_.load()) {
                    const auto s = std::chrono::steady_clock::now();
                    for (size_t j = 0; j < iters; ++j) {
                        run_once();
                        compiler_barrier();
                    }
                    const auto e = std::chrono::steady_clock::now();
                    elapsed = std::chrono::duration<double>(e - s).count();
                    if (elapsed >= min_win || iters >= 1024) break;
                    iters *= 2;
                }
            }

            std::vector<double> samples_ms;
            samples_ms.reserve(static_cast<size_t>(cfg.runs));
            for (int r = 0; r < cfg.runs; ++r) {
                if (cancel_requested_.load()) break;
                if (cfg.cold_cache) {
                    maybe_flush();
                    compiler_barrier();
                }
                const auto s = std::chrono::steady_clock::now();
                for (size_t j = 0; j < iters; ++j) {
                    run_once();
                    compiler_barrier();
                }
                const auto e = std::chrono::steady_clock::now();
                const double dt_ms = (std::chrono::duration<double>(e - s).count() /
                                      static_cast<double>(iters)) * 1e3;
                samples_ms.push_back(dt_ms);
                progress_.store((static_cast<double>(ti) + static_cast<double>(r + 1) / static_cast<double>(cfg.runs)) /
                                static_cast<double>(std::max<size_t>(1, tasks.size())));
            }

            if (cancel_requested_.load() || samples_ms.empty()) break;

            row.raw_samples_ms = samples_ms;
            row.sample_count = static_cast<int>(samples_ms.size());
            row.total_calls = static_cast<size_t>(samples_ms.size()) * iters;
            row.p99_reliable = (row.sample_count >= 20);
            row.threads_used = used_t;

            std::vector<double> sorted = samples_ms;
            std::sort(sorted.begin(), sorted.end());
            row.min_ms = sorted.front();
            row.median_ms = percentile_sorted(sorted, 0.50);
            row.p95_ms = percentile_sorted(sorted, 0.95);
            row.p99_ms = percentile_sorted(sorted, 0.99);
            row.total_ms = std::accumulate(samples_ms.begin(), samples_ms.end(), 0.0);
            row.mean_ms = row.total_ms / static_cast<double>(samples_ms.size());
            double var = 0.0;
            for (double x : samples_ms) {
                const double d = x - row.mean_ms;
                var += d * d;
            }
            row.stddev_ms = (samples_ms.size() > 1)
                                ? std::sqrt(var / static_cast<double>(samples_ms.size() - 1))
                                : 0.0;

            const double med_sec = row.median_ms * 1e-3;
            row.gflops = (med_sec > 0.0) ? ((ops / med_sec) * 1e-9) : 0.0;
            row.ops_per_sec = (med_sec > 0.0) ? (ops / med_sec) : 0.0;
            row.measured_bandwidth_gbs = (med_sec > 0.0)
                                             ? (static_cast<double>(working_set) / med_sec) * 1e-9
                                             : 0.0;

            if (has_plan) {
                row.kernel_selected = kernel_kind_to_string(plan.kernel);
                row.workspace_bytes = plan.required_workspace_bytes;
                row.budget_clamped = plan.explanation.budget_clamped;
                row.smt_l2_shared = plan.explanation.smt_l2_shared;
                row.plan_reason = plan.explanation.reason;
                row.mc = plan.mc; row.kc = plan.kc; row.nc = plan.nc;
                row.axis = parallel_axis_to_string(plan.axis);
                record_executed_isa(backend, plan.kernel, used_t);
            } else {
                row.kernel_selected = backend;
                if (backend == "avx2" || backend == "avx2_asm" || backend == "blocked" || backend == "omp") {
                    XK_WorkloadDesc est_wd(cfg.M, cfg.K, cfg.N, is_f64 ? sizeof(double) : sizeof(float));
                    est_wd.memory_budget_bytes = eff_budget;
                    est_wd.mode = XK_ExecMode::Manual;
                    est_wd.manual_threads = std::max(1, used_t);
                    if (backend == "blocked") { est_wd.manual_mc = 64; est_wd.manual_kc = 64; est_wd.manual_nc = 64; }
                    if (backend == "avx2_asm") est_wd.prefer_asm_kernel = true;
                    const XK_ExecutionPlan est_plan = XK_plan_gemm(est_wd, eff_profile);
                    if (est_plan.required_workspace_bytes > 0) {
                        row.workspace_bytes = est_plan.required_workspace_bytes;
                    } else {
                        const size_t eb = is_f64 ? sizeof(double) : sizeof(float);
                        const size_t mc = std::min<size_t>(cfg.M, is_f64 ? 96 : 240);
                        const size_t kc = std::min<size_t>(cfg.K, 256);
                        const size_t nc = std::min<size_t>(cfg.N, 1024);
                        row.workspace_bytes = (mc * kc * static_cast<size_t>(std::max(1, used_t)) + kc * nc) * eb;
                    }
                } else {
                    row.workspace_bytes = 0;
                }
                row.axis = (used_t > 1) ? "Auto" : "None";
                record_executed_isa(backend, XK_KernelKind::ScalarIkj, used_t);
            }

            row.function_name = (is_f64 ? "XK_gemm_f64_" : "XK_gemm_") + backend;

            if (cfg.run_validation && !cancel_requested_.load()) {
                if (is_f64) {
                    row.validation = validate_gemm_f64_against_ikj(Ad.data(), Bd.data(), Cd.data(), M, K, N, cfg.seed);
                } else {
                    row.validation = validate_gemm_f32_against_f64(Af.data(), Bf.data(), Cf.data(), M, K, N, cfg.seed);
                }
            }

            if (backend == "ikj" || (backend == "naive" && baseline_median_ms == 0.0)) {
                baseline_median_ms = row.median_ms;
            }

            set_live_metrics("benchmarking", row.threads_used, row.gflops,
                             row.measured_bandwidth_gbs, row.workspace_bytes, row.working_set_bytes);

            session_rows.push_back(std::move(row));
        }

        // Compute truthful relative speedup vs measured scalar baseline in same session
        if (baseline_median_ms > 0.0) {
            for (auto& r : session_rows) {
                if (r.median_ms > 0.0) {
                    r.speedup_vs_baseline = baseline_median_ms / r.median_ms;
                    r.has_baseline = true;
                }
            }
        }

        {
            std::lock_guard<std::mutex> lock(state_mutex_);
            for (auto& r : session_rows) {
                r.id = next_result_id_++;
                history_.push_back(std::move(r));
            }
            current_step_ = cancel_requested_.load() ? "Cancelled by user" : "Completed";
            progress_.store(cancel_requested_.load() ? progress_.load() : 1.0);
            engine_state_ = "idle";
            live_active_threads_ = 1;
        }
        add_log("INFO", "Benchmark " + session_name + (cancel_requested_.load() ? " cancelled." : " completed (" + std::to_string(session_rows.size()) + " rows)."));
    } catch (const std::exception& e) {
        {
            std::lock_guard<std::mutex> lock(state_mutex_);
            last_error_ = e.what();
            current_step_ = "Failed";
            engine_state_ = "idle";
            live_active_threads_ = 1;
        }
        add_log("ERROR", std::string("Benchmark failed: ") + e.what());
    }
    running_.store(false);
    busy_.store(false);
}

MatrixRunSummary WorkbenchEngine::run_matrix_lab(
    const std::string& operation,
    const std::string& precision,
    const std::string& backend,
    size_t M, size_t K, size_t N,
    int threads,
    size_t memory_budget_bytes,
    uint32_t seed,
    bool run_validation,
    const std::vector<double>* custom_A,
    const std::vector<double>* custom_B) {
    BusyGuard guard(busy_);
    if (!guard.acquired || running_.load()) {
        MatrixRunSummary err;
        err.success = false;
        err.error_message = "Cannot run Matrix Lab while another compute job is active.";
        return err;
    }
    set_live_metrics("matrix_lab", std::max(1, threads), 0.0, 0.0, 0, 0);
    MatrixRunSummary res = run_matrix_lab_operation(
        operation, precision, backend, M, K, N, threads,
        memory_budget_bytes, seed, run_validation, custom_A, custom_B);
    if (res.success) {
        record_executed_isa(backend, res.has_plan ? res.plan.kernel : XK_KernelKind::ScalarIkj,
                            res.threads_used);
        set_live_metrics("idle", 1, res.gflops, res.effective_bandwidth_gbs,
                         res.workspace_bytes, res.working_set_bytes);
        add_log("INFO", "Matrix Lab [" + operation + " / " + precision + " / " + backend + " " +
                        std::to_string(M) + "x" + std::to_string(K) + "x" + std::to_string(N) +
                        "] OK.");
    } else {
        set_live_metrics("idle", 1, 0.0, 0.0, 0, 0);
        add_log("WARN", "Matrix Lab failed: " + res.error_message);
    }
    return res;
}


MatrixRunSummary WorkbenchEngine::run_generalized_blas_lab(
    const std::string& precision,
    const std::string& layout,
    const std::string& trans_a,
    const std::string& trans_b,
    size_t M, size_t N, size_t K,
    double alpha, double beta,
    int threads,
    size_t memory_budget_bytes,
    uint32_t seed,
    bool run_validation,
    bool& out_busy_conflict) {
    out_busy_conflict = false;
    BusyGuard guard(busy_);
    if (!guard.acquired || running_.load()) {
        out_busy_conflict = true;
        MatrixRunSummary err;
        err.success = false;
        err.error_message = "Cannot run Generalized BLAS while another compute job is active.";
        return err;
    }
    const auto rcfg = nvxk::get_runtime_config();
    int eff_threads = threads;
    if (rcfg.max_threads > 0) {
        eff_threads = (eff_threads > 0) ? std::min(eff_threads, rcfg.max_threads) : rcfg.max_threads;
    }
    const size_t eff_budget = (memory_budget_bytes > 0) ? memory_budget_bytes : rcfg.memory_budget_bytes;
    set_live_metrics("matrix_lab", std::max(1, eff_threads), 0.0, 0.0, 0, 0);
    MatrixRunSummary res = run_generalized_gemm_lab(
        precision, layout, trans_a, trans_b, M, N, K, alpha, beta,
        eff_threads, eff_budget, seed, run_validation);
    set_live_metrics("idle", 1, res.success ? res.gflops : 0.0,
                     res.success ? res.effective_bandwidth_gbs : 0.0,
                     res.workspace_bytes, res.working_set_bytes);
    add_log(res.success ? "INFO" : "ERROR",
            "Generalized BLAS GEMM (" + precision + ", " + layout + ", " + trans_a + trans_b +
            ", " + std::to_string(M) + "x" + std::to_string(N) + "x" + std::to_string(K) +
            "): " + (res.success ? "OK" : res.error_message));
    return res;
}

std::vector<ValidationMetrics> WorkbenchEngine::run_reliability_suite(
    const std::string& precision,
    const std::string& backend,
    uint32_t seed,
    std::string& out_error) {
    std::vector<ValidationMetrics> out;
    BusyGuard guard(busy_);
    if (!guard.acquired || running_.load()) {
        out_error = "Cannot run Reliability Suite while another compute job is active.";
        return out;
    }
    set_live_metrics("reliability", 2, 0.0, 0.0, 0, 0);
    struct Case { size_t M, K, N; };
    const Case cases[] = {
        {1, 1, 1},       // minimal scalar edge
        {1, 64, 64},     // Thin-M GEMV
        {4, 128, 128},   // Thin-M 4x24 streaming
        {6, 16, 16},     // exact 1 microkernel tile
        {7, 13, 19},     // odd prime edge
        {63, 65, 67},    // non-multiple of 6 and 16
        {128, 128, 128}  // standard square
    };
    size_t passed_count = 0;
    for (const auto& c : cases) {
        auto r = run_matrix_lab_operation(
            "gemm", precision, backend, c.M, c.K, c.N, 2,
            64 * 1024 * 1024, seed, true);
        if (r.success && r.validation.executed) {
            if (r.validation.passed) ++passed_count;
            out.push_back(r.validation);
            record_executed_isa(backend, r.has_plan ? r.plan.kernel : XK_KernelKind::ScalarIkj,
                                r.threads_used);
        }
    }
    set_live_metrics("idle", 1, 0.0, 0.0, 0, 0);
    add_log("INFO", "Reliability 7-Shape Suite (" + precision + ", " + backend + "): " +
                    std::to_string(passed_count) + "/" + std::to_string(out.size()) + " PASSED.");
    return out;
}

std::vector<SimdKernelBenchRow> WorkbenchEngine::run_simd_benchmark(
    size_t n, int runs, std::string& out_error) {
    std::vector<SimdKernelBenchRow> rows;
    BusyGuard guard(busy_);
    if (!guard.acquired || running_.load()) {
        out_error = "Cannot run SIMD benchmark while another compute job is active.";
        return rows;
    }
    n = std::max<size_t>(256, std::min<size_t>(2000000, n));
    runs = std::max(1, std::min(50, runs));

    set_live_metrics("simd_bench", 1, 0.0, 0.0, 0, n * sizeof(float) * 3);
    const auto sinfo = nvxk::simd::query_info();

    std::mt19937 rng(1337);
    std::uniform_real_distribution<float> dist(-2.0f, 2.0f);
    std::vector<float> a(n), b(n), out_simd(n, 0.0f), out_ref(n, 0.0f);
    for (size_t i = 0; i < n; ++i) {
        a[i] = dist(rng);
        b[i] = dist(rng);
    }

    auto measure_ms = [&](auto&& fn) -> double {
        fn();
        compiler_barrier();
        size_t iters = 1;
        while (iters < 256) {
            const auto t0 = std::chrono::steady_clock::now();
            for (size_t i = 0; i < iters; ++i) { fn(); compiler_barrier(); }
            const auto t1 = std::chrono::steady_clock::now();
            if (std::chrono::duration<double>(t1 - t0).count() >= 0.008) break;
            iters *= 2;
        }
        std::vector<double> samples;
        samples.reserve(static_cast<size_t>(runs));
        for (int r = 0; r < runs; ++r) {
            const auto t0 = std::chrono::steady_clock::now();
            for (size_t i = 0; i < iters; ++i) { fn(); compiler_barrier(); }
            const auto t1 = std::chrono::steady_clock::now();
            samples.push_back((std::chrono::duration<double>(t1 - t0).count() / static_cast<double>(iters)) * 1e3);
        }
        std::sort(samples.begin(), samples.end());
        return percentile_sorted(samples, 0.50);
    };

    auto max_diff_vec = [](const std::vector<float>& x, const std::vector<float>& y) -> double {
        double m = 0.0;
        for (size_t i = 0; i < x.size(); ++i) {
            const double d = std::fabs(static_cast<double>(x[i]) - static_cast<double>(y[i]));
            if (d > m) m = d;
        }
        return m;
    };

    auto push_row = [&](const std::string& name, const std::string& cat,
                        size_t elems, double bytes_moved, double flop_count,
                        double simd_ms, double scalar_ms, double max_err, double tol) {
        SimdKernelBenchRow r;
        r.kernel_name = name;
        r.category = cat;
        r.elems = elems;
        r.active_target = sinfo.active_target;
        r.lanes_f32 = sinfo.lanes_f32;
        r.simd_ms = simd_ms;
        r.scalar_ms = scalar_ms;
        r.speedup = (simd_ms > 0.0) ? (scalar_ms / simd_ms) : 0.0;
        const double sec = simd_ms * 1e-3;
        r.gb_s = (sec > 0.0) ? ((bytes_moved / sec) * 1e-9) : 0.0;
        r.gflops = (sec > 0.0) ? ((flop_count / sec) * 1e-9) : 0.0;
        r.max_abs_error = max_err;
        r.passed = std::isfinite(max_err) && (max_err <= tol);
        rows.push_back(std::move(r));
    };

    const double fsz = static_cast<double>(sizeof(float));
    const double dn = static_cast<double>(n);

    // 1. vec_add
    {
        double t_simd = measure_ms([&]() { nvxk::simd::vec_add(a.data(), b.data(), out_simd.data(), n, nvxk::BackendKind::Auto); });
        double t_ref  = measure_ms([&]() { nvxk::simd::vec_add(a.data(), b.data(), out_ref.data(), n, nvxk::BackendKind::Scalar); });
        push_row("vec_add", "Vector BLAS", n, 3.0 * dn * fsz, dn, t_simd, t_ref, max_diff_vec(out_simd, out_ref), 1e-5);
    }
    // 2. vec_mul
    {
        double t_simd = measure_ms([&]() { nvxk::simd::vec_mul(a.data(), b.data(), out_simd.data(), n, nvxk::BackendKind::Auto); });
        double t_ref  = measure_ms([&]() { nvxk::simd::vec_mul(a.data(), b.data(), out_ref.data(), n, nvxk::BackendKind::Scalar); });
        push_row("vec_mul", "Vector BLAS", n, 3.0 * dn * fsz, dn, t_simd, t_ref, max_diff_vec(out_simd, out_ref), 1e-5);
    }
    // 3. vec_axpy (pure kernel timing without std::copy in timed loop; separate clean validation)
    {
        std::vector<float> ys = b, yr = b;
        double t_simd = measure_ms([&]() { nvxk::simd::vec_axpy(1e-4f, a.data(), ys.data(), n, nvxk::BackendKind::Auto); });
        double t_ref  = measure_ms([&]() { nvxk::simd::vec_axpy(1e-4f, a.data(), yr.data(), n, nvxk::BackendKind::Scalar); });
        std::copy(b.begin(), b.end(), ys.begin());
        std::copy(b.begin(), b.end(), yr.begin());
        nvxk::simd::vec_axpy(1.75f, a.data(), ys.data(), n, nvxk::BackendKind::Auto);
        nvxk::simd::vec_axpy(1.75f, a.data(), yr.data(), n, nvxk::BackendKind::Scalar);
        push_row("vec_axpy", "Vector BLAS", n, 3.0 * dn * fsz, 2.0 * dn, t_simd, t_ref, max_diff_vec(ys, yr), 1e-4);
    }
    // 4. dot
    {
        volatile float ds = 0.0f, dr = 0.0f;
        double t_simd = measure_ms([&]() { ds = nvxk::simd::dot(a.data(), b.data(), n, nvxk::BackendKind::Auto); });
        double t_ref  = measure_ms([&]() { dr = nvxk::simd::dot(a.data(), b.data(), n, nvxk::BackendKind::Scalar); });
        double err = std::fabs(static_cast<double>(ds) - static_cast<double>(dr)) / std::max(1.0, std::fabs(static_cast<double>(dr)));
        push_row("dot", "Reduction", n, 2.0 * dn * fsz, 2.0 * dn, t_simd, t_ref, err, 1e-3);
    }
    // 5. l2_norm
    {
        volatile float ns = 0.0f, nr = 0.0f;
        double t_simd = measure_ms([&]() { ns = nvxk::simd::l2_norm(a.data(), n, nvxk::BackendKind::Auto); });
        double t_ref  = measure_ms([&]() { nr = nvxk::simd::l2_norm(a.data(), n, nvxk::BackendKind::Scalar); });
        double err = std::fabs(static_cast<double>(ns) - static_cast<double>(nr)) / std::max(1.0, std::fabs(static_cast<double>(nr)));
        push_row("l2_norm", "Reduction", n, dn * fsz, 2.0 * dn, t_simd, t_ref, err, 1e-3);
    }
    // 6. relu
    {
        double t_simd = measure_ms([&]() { nvxk::simd::relu(a.data(), out_simd.data(), n, nvxk::BackendKind::Auto); });
        double t_ref  = measure_ms([&]() { nvxk::simd::relu(a.data(), out_ref.data(), n, nvxk::BackendKind::Scalar); });
        push_row("relu", "AI Activation", n, 2.0 * dn * fsz, dn, t_simd, t_ref, max_diff_vec(out_simd, out_ref), 1e-6);
    }
    // 7. vec_exp
    {
        double t_simd = measure_ms([&]() { nvxk::simd::vec_exp(a.data(), out_simd.data(), n, nvxk::BackendKind::Auto); });
        double t_ref  = measure_ms([&]() { nvxk::simd::vec_exp(a.data(), out_ref.data(), n, nvxk::BackendKind::Scalar); });
        push_row("vec_exp", "AI Activation", n, 2.0 * dn * fsz, 10.0 * dn, t_simd, t_ref, max_diff_vec(out_simd, out_ref), 5e-3);
    }
    // 8. vec_sigmoid
    {
        double t_simd = measure_ms([&]() { nvxk::simd::vec_sigmoid(a.data(), out_simd.data(), n, nvxk::BackendKind::Auto); });
        double t_ref  = measure_ms([&]() { nvxk::simd::vec_sigmoid(a.data(), out_ref.data(), n, nvxk::BackendKind::Scalar); });
        push_row("vec_sigmoid", "AI Activation", n, 2.0 * dn * fsz, 12.0 * dn, t_simd, t_ref, max_diff_vec(out_simd, out_ref), 5e-3);
    }
    // 9. gelu_approx
    {
        double t_simd = measure_ms([&]() { nvxk::simd::gelu_approx(a.data(), out_simd.data(), n, nvxk::BackendKind::Auto); });
        double t_ref  = measure_ms([&]() { nvxk::simd::gelu_approx(a.data(), out_ref.data(), n, nvxk::BackendKind::Scalar); });
        push_row("gelu_approx", "AI Activation", n, 2.0 * dn * fsz, 14.0 * dn, t_simd, t_ref, max_diff_vec(out_simd, out_ref), 5e-3);
    }
    // 10. softmax
    {
        double t_simd = measure_ms([&]() { nvxk::simd::softmax(a.data(), out_simd.data(), n, nvxk::BackendKind::Auto); });
        double t_ref  = measure_ms([&]() { nvxk::simd::softmax(a.data(), out_ref.data(), n, nvxk::BackendKind::Scalar); });
        push_row("softmax", "Normalization", n, 3.0 * dn * fsz, 12.0 * dn, t_simd, t_ref, max_diff_vec(out_simd, out_ref), 1e-4);
    }
    // 11. layernorm
    {
        double t_simd = measure_ms([&]() { nvxk::simd::layernorm(a.data(), out_simd.data(), n, 1e-5f, nullptr, nullptr, nvxk::BackendKind::Auto); });
        double t_ref  = measure_ms([&]() { nvxk::simd::layernorm(a.data(), out_ref.data(), n, 1e-5f, nullptr, nullptr, nvxk::BackendKind::Scalar); });
        push_row("layernorm", "Normalization", n, 3.0 * dn * fsz, 8.0 * dn, t_simd, t_ref, max_diff_vec(out_simd, out_ref), 5e-3);
    }
    // 12. gemv (fair 1T Highway vs 1T Scalar comparison; no OpenMP thread inflation)
    {
        const size_t dim = std::max<size_t>(64, std::min<size_t>(512, static_cast<size_t>(std::sqrt(static_cast<double>(n)))));
        std::vector<float> mat(dim * dim), vx(dim), ys(dim, 0.0f), yr(dim, 0.0f);
        for (size_t i = 0; i < mat.size(); ++i) mat[i] = a[i % n];
        for (size_t i = 0; i < dim; ++i) vx[i] = b[i % n];
        // Pass thread limit per-call without mutating process-global RuntimeConfig (avoids race with /api/config).
        const double t_simd = measure_ms([&]() { nvxk::simd::gemv(dim, dim, 1.0f, mat.data(), dim, vx.data(), 0.0f, ys.data(), nvxk::BackendKind::Auto, 1); });
        const double t_ref  = measure_ms([&]() { nvxk::simd::gemv(dim, dim, 1.0f, mat.data(), dim, vx.data(), 0.0f, yr.data(), nvxk::BackendKind::Scalar, 1); });
        const double bytes = static_cast<double>(dim * dim + 2 * dim) * fsz;
        const double flops = 2.0 * static_cast<double>(dim) * static_cast<double>(dim);
        push_row("gemv_" + std::to_string(dim) + "x" + std::to_string(dim) + "_1T", "Matrix-Vector",
                 dim * dim, bytes, flops, t_simd, t_ref, max_diff_vec(ys, yr), 1e-2);
    }

    double peak_bw = 0.0, peak_gf = 0.0;
    for (const auto& r : rows) {
        if (r.gb_s > peak_bw) peak_bw = r.gb_s;
        if (r.gflops > peak_gf) peak_gf = r.gflops;
    }

    {
        std::lock_guard<std::mutex> lock(state_mutex_);
        last_simd_results_ = rows;
    }
    set_live_metrics("idle", 1, peak_gf, peak_bw, 0, n * sizeof(float) * 3);
    add_log("INFO", "Highway SIMD benchmark (" + sinfo.active_target + ", N=" + std::to_string(n) +
                    ") completed: 12 kernels verified.");
    return rows;
}

std::vector<SimdKernelBenchRow> WorkbenchEngine::get_last_simd_results() const {
    std::lock_guard<std::mutex> lock(state_mutex_);
    return last_simd_results_;
}

std::vector<BenchmarkResultRow> WorkbenchEngine::get_history() const {
    std::lock_guard<std::mutex> lock(state_mutex_);
    return history_;
}

void WorkbenchEngine::clear_history() {
    std::lock_guard<std::mutex> lock(state_mutex_);
    history_.clear();
}

size_t WorkbenchEngine::import_csv_results(const std::string& csv_path, const std::string& session_tag) {
    std::ifstream in(csv_path);
    if (!in) return 0;
    std::string line;
    bool header_seen = false;
    size_t imported = 0;
    while (std::getline(in, line)) {
        if (line.empty() || line[0] == '#') continue;
        if (!header_seen) {
            header_seen = true;
            continue;
        }
        std::stringstream ss(line);
        std::vector<std::string> cols;
        std::string tok;
        while (std::getline(ss, tok, ',')) cols.push_back(tok);
        if (cols.size() < 15) continue;

        try {
            BenchmarkResultRow r;
            r.timestamp_iso = "CSV_IMPORT";
            r.session_name = session_tag;
            r.M = static_cast<size_t>(std::stoull(cols[0]));
            r.K = static_cast<size_t>(std::stoull(cols[1]));
            r.N = static_cast<size_t>(std::stoull(cols[2]));
            r.backend = cols[3];
            r.function_name = "XK_gemm_" + r.backend + " [CSV]";
            r.kernel_selected = r.backend;
            r.precision = "f32";
            r.threads_requested = std::stoi(cols[4]);
            r.threads_used = std::stoi(cols[5]);
            r.min_ms = std::stod(cols[6]) * 1e3;
            r.median_ms = std::stod(cols[7]) * 1e3;
            r.mean_ms = std::stod(cols[8]) * 1e3;
            r.stddev_ms = std::stod(cols[9]) * 1e3;
            r.p95_ms = std::stod(cols[10]) * 1e3;
            r.p99_ms = std::stod(cols[11]) * 1e3;
            r.gflops = std::stod(cols[12]);
            r.workspace_bytes = static_cast<size_t>(std::max(0.0, std::stod(cols[13])) * 1024.0);
            r.working_set_bytes = (r.M * r.K + r.K * r.N + r.M * r.N) * sizeof(float);
            r.measured_bandwidth_gbs = (r.median_ms > 0.0)
                                           ? (static_cast<double>(r.working_set_bytes) / (r.median_ms * 1e-3)) * 1e-9
                                           : 0.0;
            r.validation.executed = true;
            r.validation.max_rel_error = std::stod(cols[14]);
            r.validation.passed = std::isfinite(r.validation.max_rel_error) &&
                                  (r.validation.max_rel_error <= 1e-4);
            if (!r.validation.passed) {
                r.validation.failure_detail = "Imported CSV max_rel_error exceeds 1e-4 tolerance.";
            }
            r.validation.precision = "f32";
            r.sample_count = 0;
            r.total_calls = 0;
            r.total_ms = 0.0;

            std::lock_guard<std::mutex> lock(state_mutex_);
            r.id = next_result_id_++;
            history_.push_back(std::move(r));
            ++imported;
        } catch (const std::exception&) {
            continue;
        }
    }
    if (imported > 0) {
        add_log("INFO", "Imported " + std::to_string(imported) + " historical rows from " + session_tag + ".");
    }
    return imported;
}

void WorkbenchEngine::add_log(const std::string& level, const std::string& message) {
    std::lock_guard<std::mutex> lock(state_mutex_);
    LogEntry e;
    e.timestamp = now_iso_utc();
    e.level = level;
    e.message = message;
    logs_.push_back(std::move(e));
    if (logs_.size() > 200) {
        logs_.erase(logs_.begin(), logs_.begin() + static_cast<std::ptrdiff_t>(logs_.size() - 200));
    }
}

std::vector<LogEntry> WorkbenchEngine::get_logs() const {
    std::lock_guard<std::mutex> lock(state_mutex_);
    return logs_;
}

void WorkbenchEngine::clear_logs() {
    std::lock_guard<std::mutex> lock(state_mutex_);
    logs_.clear();
}

}  // namespace nvxk_wb