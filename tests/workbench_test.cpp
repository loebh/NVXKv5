#include <cstdio>
#include <fstream>
#include <cassert>
#include "../adapters/core_adapter/nvxk_adapter.hpp"
#include "../benchmark/insights/insights_engine.hpp"
#include "../benchmark/reports/report_exporter.hpp"
#include "../benchmark/runner/workbench_engine.hpp"
#include "../diagnostics/cpu/cpu_diagnostics.hpp"
#include "../ui/server/http_server.hpp"
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>

#define WB_CHECK(cond)                                                     \
    do {                                                                   \
        if (!(cond)) {                                                     \
            std::cerr << "[FAIL] " << __FILE__ << ":" << __LINE__          \
                      << " — Check failed: " << #cond << "\n";             \
            std::exit(EXIT_FAILURE);                                       \
        }                                                                  \
    } while (0)

int main() {
    using namespace nvxk_wb;

    // 1. Test Backend Registry (only real NVXK backends)
    auto backends = list_implemented_backends();
    WB_CHECK(backends.size() >= 6);
    bool saw_auto_asm = false, saw_ikj = false;
    for (const auto& b : backends) {
        if (b.id == "auto_asm") saw_auto_asm = true;
        if (b.id == "ikj") saw_ikj = true;
    }
    WB_CHECK(saw_auto_asm && saw_ikj);

    // 2. Test 5-Stage ISA Matrix & Diagnostics
    auto diag = collect_diagnostics_report();
    WB_CHECK(diag.profile.hw.physical_cores >= 1);
    WB_CHECK(diag.profile.hw.logical_threads >= diag.profile.hw.physical_cores);
    WB_CHECK(diag.isa_matrix.size() >= 5);
    WB_CHECK(!diag.telemetry.hw_counters_available); // Must truthfully report unavailable

    // 3. Test Plan Inspection & Input Validation
    XK_ExecutionPlan plan;
    std::string err;
    WB_CHECK(!inspect_gemm_plan(0, 64, 64, "f32", "auto_asm", 2, 0, plan, err));
    WB_CHECK(inspect_gemm_plan(4, 256, 256, "f32", "auto_asm", 2, 0, plan, err));
    if (XK_has_avx2_fma()) {
        WB_CHECK(plan.kernel == XK_KernelKind::Avx2ThinM);
        WB_CHECK(plan.required_workspace_bytes == 0);
    }

    // 4. Test Matrix Lab (exact small 2x2 custom matrices + validation)
    WorkbenchEngine engine;
    std::vector<double> A = {1, 2, 3, 4};
    std::vector<double> B = {5, 6, 7, 8};
    auto mres = engine.run_matrix_lab("gemm", "f32", "auto_asm", 2, 2, 2, 1, 64 * 1024 * 1024, 42, true, &A, &B);
    WB_CHECK(mres.success);
    WB_CHECK(mres.c_preview.size() == 4);
    WB_CHECK(std::fabs(mres.c_preview[0] - 19.0) < 1e-4);
    WB_CHECK(std::fabs(mres.c_preview[1] - 22.0) < 1e-4);
    WB_CHECK(std::fabs(mres.c_preview[2] - 43.0) < 1e-4);
    WB_CHECK(std::fabs(mres.c_preview[3] - 50.0) < 1e-4);
    WB_CHECK(mres.validation.executed && mres.validation.passed);

    // 5. Test Vector Add & i32->i64 in Matrix Lab
    auto vres = engine.run_matrix_lab("vector_add", "f32", "avx2", 32, 1, 32, 1, 0, 42, true);
    WB_CHECK(vres.success && vres.validation.passed);
    auto ires = engine.run_matrix_lab("gemm", "i32_i64", "ikj", 8, 8, 8, 1, 0, 42, true);
    WB_CHECK(ires.success && ires.validation.passed);

    // 6. Test Async Benchmark Runner + Thread Scaling Sweep + Concurrency Guard + Insights + Reports
    BenchmarkConfig cfg;
    cfg.M = 128; cfg.K = 128; cfg.N = 128;
    cfg.precision = "f32";
    cfg.backends = {"ikj", "avx2", "auto_asm"};
    cfg.thread_counts = {1, 2};
    cfg.runs = 3;
    cfg.measurement_mode = true;
    cfg.run_validation = true;
    WB_CHECK(engine.start_benchmark(cfg, err));
    // Second concurrent launch must be rejected cleanly
    std::string dup_err;
    WB_CHECK(!engine.start_benchmark(cfg, dup_err));
    engine.wait_for_idle();

    auto hist = engine.get_history();
    WB_CHECK(hist.size() >= 3);
    for (const auto& r : hist) {
        WB_CHECK(r.gflops > 0.0);
        WB_CHECK(r.median_ms > 0.0);
        WB_CHECK(r.validation.executed && r.validation.passed);
    }

    auto diag2 = collect_diagnostics_report();
    auto insights = generate_engineering_insights(diag2, hist);
    WB_CHECK(!insights.empty());

    auto md = export_report_markdown(diag2, hist, insights);
    auto csv = export_report_csv(hist);
    WB_CHECK(md.find("NVXK Engineering Intelligence Report") != std::string::npos);
    WB_CHECK(csv.find("gflops") != std::string::npos);

    // 7. Test Reliability 7-Shape Suite
    auto suite = engine.run_reliability_suite("f32", "auto_asm", 42, err);
    WB_CHECK(suite.size() == 7);
    for (const auto& v : suite) {
        WB_CHECK(v.executed && v.passed && v.nan_inf_count == 0);
    }

    // 8. Test REST API Handlers (Core + v5 Web-Only Telemetry, Pulse, SIMD, Config, Logs, CSV List)
    WorkbenchHttpServer srv(engine, "ui/web", "results");

    // 8a. Strict loopback Host/Origin allow-list (exact host + port, no prefix bypass)
    {
        const uint16_t port = 8765;
        WB_CHECK(is_allowed_local_origin("", port));
        WB_CHECK(is_allowed_local_origin("http://127.0.0.1:8765", port));
        WB_CHECK(is_allowed_local_origin("http://localhost:8765", port));
        WB_CHECK(is_allowed_local_origin("http://[::1]:8765", port));
        WB_CHECK(!is_allowed_local_origin("http://localhost.evil.com", port));
        WB_CHECK(!is_allowed_local_origin("http://127.0.0.1.evil.com", port));
        WB_CHECK(!is_allowed_local_origin("http://localhost:8765.evil.com", port));
        WB_CHECK(!is_allowed_local_origin("http://localhost:9999", port));
        WB_CHECK(!is_allowed_local_origin("https://localhost:8765", port));
        WB_CHECK(!is_allowed_local_origin("http://localhost@evil.com", port));
        WB_CHECK(!is_allowed_local_origin("http://localhost/evil", port));
        WB_CHECK(!is_allowed_local_origin("http://evil.com/http://localhost", port));
        WB_CHECK(is_allowed_local_host("localhost:8765"));
        WB_CHECK(is_allowed_local_host("127.0.0.1"));
        WB_CHECK(is_allowed_local_host("[::1]:8765"));
        WB_CHECK(!is_allowed_local_host("localhost.evil.com"));
        WB_CHECK(!is_allowed_local_host("evil.com"));
        WB_CHECK(!is_allowed_local_host("localhost:notaport"));
    }

    int code = 0;
    std::string ct;
    std::string state_json = srv.handle_api_request("GET", "/api/state", "", code, ct);
    WB_CHECK(code == 200);
    WB_CHECK(state_json.find("\"isa_matrix\"") != std::string::npos);
    WB_CHECK(state_json.find("\"insights\"") != std::string::npos);
    WB_CHECK(state_json.find("\"version\":\"5.0.0\"") != std::string::npos);
    WB_CHECK(state_json.find("\"unified_version\":\"5.0.0\"") != std::string::npos);

    // Index HTML served cleanly
    std::string html = srv.handle_api_request("GET", "/", "", code, ct);
    WB_CHECK(code == 200);
    WB_CHECK(html.find("NVXK") != std::string::npos);
    WB_CHECK(html.find("Knowledge Center") != std::string::npos);

    // Telemetry + Engine Pulse ring buffer
    std::string tel_json = srv.handle_api_request("GET", "/api/telemetry", "", code, ct);
    WB_CHECK(code == 200);
    WB_CHECK(tel_json.find("\"pulse\"") != std::string::npos);
    std::string pulse_json = srv.handle_api_request("GET", "/api/pulse/history", "", code, ct);
    WB_CHECK(code == 200);
    WB_CHECK(pulse_json.find("\"engine_state\"") != std::string::npos);

    // Google Highway 12-kernel SIMD benchmark
    std::string simd_json = srv.handle_api_request("POST", "/api/simd/benchmark", "{\"n\":4096,\"runs\":2}", code, ct);
    WB_CHECK(code == 200);
    WB_CHECK(simd_json.find("\"vec_add\"") != std::string::npos);
    WB_CHECK(simd_json.find("\"gelu_approx\"") != std::string::npos);
    WB_CHECK(simd_json.find("\"passed\":true") != std::string::npos);

    // Live RuntimeConfig GET/POST
    std::string cfg_post = srv.handle_api_request("POST", "/api/config",
        "{\"gemm_backend\":\"auto\",\"vector_backend\":\"auto\",\"memory_budget_mb\":32,\"enable_trace\":false}", code, ct);
    WB_CHECK(code == 200);
    WB_CHECK(cfg_post.find("\"memory_budget_mb\":32") != std::string::npos);

    // CSV results listing & path traversal guard
    std::string files_json = srv.handle_api_request("GET", "/api/results/files", "", code, ct);
    WB_CHECK(code == 200);
    WB_CHECK(files_json.find("\"files\"") != std::string::npos);
    std::string bad_import = srv.handle_api_request("POST", "/api/benchmark/import_csv",
                                                    "{\"file\":\"../secret.csv\"}", code, ct);
    WB_CHECK(code == 400);

    // CSV import confinement: canonical target must stay inside results/
    {
        const char* rejected[] = {
            "{\"file\":\"..\\\\secret.csv\"}",
            "{\"file\":\"sub/../../secret.csv\"}",
            "{\"file\":\"C:/Windows/win.ini\"}",
            "{\"file\":\"not_a_csv.txt\"}",
            "{\"file\":\"\"}"
        };
        for (const char* payload : rejected) {
            srv.handle_api_request("POST", "/api/benchmark/import_csv", payload, code, ct);
            WB_CHECK(code == 400);
        }

        const std::string csv_name = "nvxk_endpoint_import_test.csv";
        const std::string csv_path = "results/" + csv_name;
        {
            std::ofstream out(csv_path);
            out << "M,K,N,alg,req_t,used_t,min_s,med_s,mean_s,std_s,p95_s,p99_s,gflops,ws_kb,max_rel_err\n";
            out << "64,64,64,auto,1,1,0.001,0.001,0.001,0.0001,0.0011,0.0012,5.0,64.0,0.00001\n";
            WB_CHECK(static_cast<bool>(out));
        }
        const std::string imported = srv.handle_api_request(
            "POST", "/api/benchmark/import_csv",
            "{\"file\":\"" + csv_name + "\"}", code, ct);
        std::remove(csv_path.c_str());
        WB_CHECK(code == 200);
        WB_CHECK(imported.find("\"imported\":1") != std::string::npos);
    }

    // Filesystem errors must never crash or throw out of the request handler
    {
        WorkbenchHttpServer broken(engine, "definitely_missing_ui_dir_12345",
                                   "definitely_missing_results_dir_12345");
        int c = 0;
        std::string t;
        std::string r = broken.handle_api_request("GET", "/", "", c, t);
        WB_CHECK(c == 404 && !r.empty());
        r = broken.handle_api_request("GET", "/api/results/files", "", c, t);
        WB_CHECK(c == 200 && r.find("\"files\":[]") != std::string::npos);
        r = broken.handle_api_request("POST", "/api/benchmark/import_csv",
                                      "{\"file\":\"missing.csv\"}", c, t);
        WB_CHECK(c == 200 && r.find("\"imported\":0") != std::string::npos);

        const std::string not_a_dir = "nvxk_not_a_dir_results.tmp";
        {
            std::ofstream out(not_a_dir);
            out << "x";
        }
        WorkbenchHttpServer file_root(engine, "ui/web", not_a_dir);
        r = file_root.handle_api_request("GET", "/api/results/files", "", c, t);
        WB_CHECK(c == 200 && r.find("\"files\":[]") != std::string::npos);
        std::remove(not_a_dir.c_str());
    }

    // Malformed, truncated, empty and wrongly typed JSON must yield 400 + JSON error
    {
        const char* bad_plan_payloads[] = {
            "",
            "{",
            "{\"M\":256,\"K\":256}",
            "{\"M\":\"256\",\"K\":256,\"N\":256}",
            "[]"
        };
        for (const char* payload : bad_plan_payloads) {
            const std::string r = srv.handle_api_request("POST", "/api/plan", payload, code, ct);
            WB_CHECK(code == 400);
            WB_CHECK(r.find("\"ok\":false") != std::string::npos);
            WB_CHECK(r.find("\"error\"") != std::string::npos);
        }
        const std::string ok_plan = srv.handle_api_request(
            "POST", "/api/plan", "{\"M\":64,\"K\":64,\"N\":64}", code, ct);
        WB_CHECK(code == 200);
        WB_CHECK(ok_plan.find("\"ok\":true") != std::string::npos);

        srv.handle_api_request("POST", "/api/config", "{\"max_threads\":\"many\"}", code, ct);
        WB_CHECK(code == 400);
        srv.handle_api_request("POST", "/api/benchmark/start",
                               "{\"M\":64,\"K\":64,\"N\":64,\"backends\":\"avx2\"}", code, ct);
        WB_CHECK(code == 400);
        srv.handle_api_request("POST", "/api/matrix_lab/blas",
                               "{\"M\":16,\"N\":16,\"K\":16,\"alpha\":\"one\"}", code, ct);
        WB_CHECK(code == 400);
    }

    // 9. Generalized BLAS GEMM + /api/logs + /api/logs/clear
    const std::string blas_req =
        "{\"precision\":\"f32\",\"layout\":\"col\",\"trans_a\":\"N\",\"trans_b\":\"T\","
        "\"M\":16,\"N\":12,\"K\":10,\"alpha\":1.5,\"beta\":-0.5,\"threads\":1,\"validate\":true}";
    const std::string blas_res = srv.handle_api_request("POST", "/api/matrix_lab/blas", blas_req, code, ct);
    WB_CHECK(code == 200);
    WB_CHECK(blas_res.find("\"success\":true") != std::string::npos);
    WB_CHECK(blas_res.find("\"passed\":true") != std::string::npos);

    const std::string logs_res = srv.handle_api_request("GET", "/api/logs", "", code, ct);
    WB_CHECK(code == 200);
    WB_CHECK(logs_res.find("Generalized BLAS GEMM") != std::string::npos);

    const std::string clr_res = srv.handle_api_request("POST", "/api/logs/clear", "", code, ct);
    WB_CHECK(code == 200);
    WB_CHECK(clr_res.find("\"ok\":true") != std::string::npos);

    
    nvxk_wb::WorkbenchEngine reg_engine;
    nvxk_wb::WorkbenchHttpServer reg_server(reg_engine, "ui/web", "results");
    // Regression 1 (CRIT-01): JSON parser must not confuse "trans_a":"N" with key "N"
    {
        int code = 0; std::string ct;
        std::string resp = reg_server.handle_api_request(
            "POST", "/api/matrix_lab/blas",
            R"({"precision":"f32","layout":"row","trans_a":"N","trans_b":"N","M":32,"K":32,"N":32,"alpha":1.5,"beta":-0.5,"validate":true})",
            code, ct);
        assert(code == 200);
        assert(resp.find("\"ok\":true") != std::string::npos);
        assert(resp.find("\"N\":32") != std::string::npos);
    }

    // Regression 2 (HIGH-01 + HIGH-05): POST /api/config affects /api/plan and reset restores defaults
    {
        int code = 0; std::string ct;
        std::string r1 = reg_server.handle_api_request(
            "POST", "/api/config",
            R"({"gemm_backend":"scalar","vector_backend":"auto","max_threads":1,"memory_budget_mb":64,"enable_hwloc_affinity":false,"enable_trace":false})",
            code, ct);
        assert(code == 200);
        std::string p1 = reg_server.handle_api_request(
            "POST", "/api/plan",
            R"({"M":256,"K":256,"N":256,"precision":"f32","backend":"auto_asm","threads":0,"budget_kb":65536})",
            code, ct);
        assert(code == 200);
        assert(p1.find("ScalarIkj") != std::string::npos);
        assert(p1.find("\"threads\":1") != std::string::npos);
        std::string rr = reg_server.handle_api_request("POST", "/api/config/reset", "{}", code, ct);
        assert(code == 200 && rr.find("\"ok\":true") != std::string::npos);
    }

    // Regression 3 (HIGH-07): i32_i64 real independent int64 verification
    {
        auto m = reg_engine.run_matrix_lab("gemm", "i32_i64", "auto", 16, 16, 16, 1, 64 * 1024 * 1024, 42, true);
        assert(m.success && m.validation.executed && m.validation.passed);
        assert(m.validation.reference_backend == "independent_exact_int64");
        assert(m.validation.max_abs_error == 0.0);
    }

    // Regression 4 (MED-07): import_csv_results must mark high error as FAIL and not fabricate sample_count=7
    {
        const std::string bad_csv = "nvxk_bad_import_test.csv";
        {
            std::ofstream out(bad_csv);
            out << "M,K,N,alg,req_t,used_t,min_s,med_s,mean_s,std_s,p95_s,p99_s,gflops,ws_kb,max_rel_err\n";
            out << "64,64,64,auto,1,1,0.001,0.001,0.001,0.0001,0.0011,0.0012,5.0,64.0,0.25\n";
        }
        const size_t n_imp = reg_engine.import_csv_results(bad_csv, "CSV:bad");
        std::remove(bad_csv.c_str());
        assert(n_imp == 1);
        (void)n_imp;
        auto hist = reg_engine.get_history();
        assert(!hist.empty());
        const auto& last = hist.back();
        assert(last.validation.executed && !last.validation.passed);
        assert(last.sample_count == 0);
        (void)hist;
        (void)last;
    }

    std::cout << "[PASS] All NVXK Web Performance Engineering Workbench C++17 integration tests succeeded.\n";
    return 0;
}