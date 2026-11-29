# NVXK — Master Audit & Remediation Report (v5.0.0)

**Cơ sở kiểm toán:** Đối chiếu trực tiếp mã nguồn Repomix (338 tệp) và 3 báo cáo kiểm toán gốc lưu tại `docs/audit/archive/NVXK_AUDIT_PASS_{1,2,3}.md`.  
**Môi trường kiểm chứng:** Linux x86_64, `g++ 12.2.0` (`-std=c++17 -O3 -fopenmp -Wall -Wextra`), Intel(R) Xeon(R) Platinum 8481C (2 vCPUs, AVX2+FMA+AVX-512F/`AVX3_SPR`), AddressSanitizer + UndefinedBehaviorSanitizer.

## 1. Bảng Trạng thái Khắc phục Toàn bộ 26 Phát hiện PASS 1

| ID | Mức độ | Tệp đích (`file:line`) | Biện pháp đã triển khai | Trạng thái kiểm chứng |
| :--- | :---: | :--- | :--- | :--- |
| **CRIT-01** | Critical | `ui/server/http_server.cpp:43-210, 764-804` | Thay `json_get_*` tìm chuỗi thô bằng bộ phân tích JSON đệ quy chuẩn RFC 8259 (`JsonParser`/`JsonValue`); đồng bộ trả cả `"ok"` và `"success"` ở `/api/matrix_lab/blas`. | **VERIFIED** (Unit + Live HTTP `N=32`) |
| **CRIT-02** | Critical | `benchmark/runner/workbench_engine.cpp:548-558` | Tách scope mở khóa `state_mutex_` trước khi gọi `add_log()` trong khối `catch` của `worker_loop`, đồng thời giải phóng `busy_`. | **VERIFIED** (Static + ASan/UBSan) |
| **CRIT-03** | Critical | `ui/server/http_server.hpp`, `http_server.cpp`, `main.cpp` | Loại bỏ hoàn toàn `.detach()`; dùng thread pool giới hạn 8 worker + `queue_cv_` join sạch trong `stop()`; tín hiệu dùng `request_stop()` (atomic lock-free) + `poll()`/`select()` 150 ms. | **VERIFIED** (Live `SIGTERM` thoát `rc=0` trong **0.001s**) |
| **HIGH-01** | High | `workbench_engine.cpp`, `nvxk_adapter.cpp` | Nối `nvxk::get_runtime_config()` vào `worker_loop`, `inspect_gemm_plan`, `run_generalized_blas_lab` (`gemm_backend`, `max_threads`, `memory_budget_bytes`, `enable_hwloc_affinity`). | **VERIFIED** (`workbench-test` regression) |
| **HIGH-02** | High | `workbench_engine.cpp`, `nvxk_highway_kernels-inl.h` | `GemvF32`/`GemvF64` tôn trọng `RuntimeConfig::max_threads`; SIMD benchmark chạy `gemv_256x256_1T` công bằng 1T Highway vs 1T Scalar. | **VERIFIED** (Live HTTP SIMD bench: `8.34×`) |
| **HIGH-03** | High | `benchmark/runner/workbench_engine.cpp` | Loại bỏ `std::copy` khỏi vòng bấm giờ `vec_axpy`, tách đối chiếu số học ra ngoài timer. | **VERIFIED** (Live HTTP: `108.69 GB/s`) |
| **HIGH-04** | High | `ui/server/main.cpp`, `http_server.cpp` | Bật `SIGPIPE -> SIG_IGN` (POSIX), `MSG_NOSIGNAL` (Linux `send`), đặt `SO_RCVTIMEO`/`SO_SNDTIMEO = 5s`, giới hạn hàng đợi 64 kết nối. | **VERIFIED** (Static + Live HTTP) |
| **HIGH-05** | High | `ui/web/index.html`, `ui/server/http_server.cpp` | Đổi `<option value="nvxk-native">` khớp backend; bổ sung nút **Reset Defaults** gọi `POST /api/config/reset`. | **VERIFIED** (`workbench-test` + HTML audit) |
| **HIGH-06** | High | `workbench_engine.hpp/.cpp`, `http_server.cpp` | Thêm cờ nguyên tử `busy_` + `BusyGuard` dùng chung cho Calibration, Benchmark, Matrix Lab, Generalized BLAS, Reliability Suite, SIMD Bench (trả `409 Conflict` khi đụng độ). | **VERIFIED** (Static + `workbench-test`) |
| **HIGH-07** | High | `adapters/core_adapter/nvxk_adapter.cpp` | Thực thi đối chiếu `int64_t` độc lập thật cho `i32_i64` kèm `max_abs_error`, `rmse` và `error_heatmap`. | **VERIFIED** (`workbench-test` regression) |
| **HIGH-08** | High | `benchmarks/main.cpp`, `workbench_engine.cpp` | Báo cáo đúng `default_thread_workspace().allocated_bytes()` cho `avx2`, `avx2_asm`, `blocked`, `omp`. | **VERIFIED** (Runtime CLI & Workbench) |
| **MED-01** | Medium | `diagnostics/cpu/cpu_diagnostics.cpp` | Chống tràn số nguyên không dấu (`cur >= prev`, `d_total >= d_idle`) + kẹp `[0.0, 100.0]` trên cả Linux và Windows. | **VERIFIED** (Static + Live `/api/telemetry`) |
| **MED-02** | Medium | `diagnostics/cpu/cpu_diagnostics.cpp` | Tách rõ `AVX-512F (Highway Vector/AI)` trong bảng 5-Stage ISA Matrix, đọc động từ `nvxk::simd::query_info()`. | **VERIFIED** (Live `/api/state`: `binary=True, rt=True`) |
| **MED-03** | Medium | `src/backends/blis/nvxk_blis_backend.cpp` | Dùng `bli_rntm_init_from_global` + `bli_sgemm_ex`/`bli_dgemm_ex` theo thread cục bộ (an toàn đa luồng không cần mutex toàn cục). | **VERIFIED** (Static — xem Mục 2 giới hạn BLIS) |
| **MED-04** | Medium | `src/topology/nvxk_topology.cpp` | Cache 1 handle `hwloc_topology_t` duy nhất (Meyer singleton RAII); kiểm tra `os_id < CPU_SETSIZE` trên Linux. | **VERIFIED** (Static + Linux affinity) |
| **MED-05** | Medium | `ui/web/index.html` | Thêm nhánh `else` reset toàn bộ KPI (`Peak GFLOPS`, `Max Speedup`, `Workspace`, `Bandwidth`, `Footprint`) về `--` khi `Clear History`. | **VERIFIED** (Static DOM audit) |
| **MED-06** | Medium | `ui/web/index.html` | Theo dõi `state.connected` → hiển thị `OFFLINE`/`DISCONNECTED` khi mất máy chủ; bọc `try/catch/finally` cho toàn bộ hàm `apiPost`. | **VERIFIED** (Static JS audit) |
| **MED-07** | Medium | `ui/web/index.html` | Bổ sung responsive `@media (max-width: 768px)` và `<=480px`: thanh nav ngang cuộn được (không dùng hamburger menu), `.topbar` wrap, `.mem-pipe` 2→1 cột. | **VERIFIED** (Static CSS audit) |
| **MED-08** | Medium | `ui/web/index.html` | `drawScalingChart` lọc theo phiên gần nhất + khớp `(M, K, N, precision)` và tự động xuống dòng chú giải. | **VERIFIED** (Static JS audit) |
| **MED-09** | Medium | `scripts/bench_vs_openblas.py` | Khóa `OPENBLAS_NUM_THREADS`/`OMP_NUM_THREADS`/`MKL_NUM_THREADS` trước khi import NumPy và gọi `nvxk_sgemm_ex`/`nvxk_dgemm_ex` cùng số luồng `--threads`. | **VERIFIED** (Static Python audit) |
| **MED-10** | Medium | `benchmark/runner/workbench_engine.cpp` | `import_csv_results` kiểm tra `max_rel_error <= tol` thay vì gán cứng `passed=true`, không bịa `sample_count=7`. | **VERIFIED** (Static + `workbench-test`) |
| **MED-11** | Medium | `ui/web/index.html`, `report_exporter.cpp` | `escHtml()` thoát đủ `& < > " '`; `export_report_csv()` bọc dấu ngoặc kép chuẩn RFC 4180. | **VERIFIED** (Static audit) |
| **MED-12** | Medium | `src/backends/highway/nvxk_highway_kernels-inl.h` | `LayerNormF32` chuyển sang 2-pass dịch tâm tích lũy `double` và chống chia 0 khi `var + eps <= 0`. | **VERIFIED** (`nvxk-unified-test` + ASan) |
| **LOW-01** | Low | `ui/web/index.html`, `nvxk_adapter.cpp` | Đồng bộ nhãn `btnMonPause`, OS telemetry source động, `sideVersion` động, bỏ footprint giả 768 KiB, thêm chọn precision/backend ở BLAS & Reliability, tôn trọng `backend` ở `vector_add`. | **VERIFIED** (Static + Live API) |
| **LOW-02** | Low | `benchmark/insights/insights_engine.cpp` | Đồng bộ tên tab thật (`Matrix & Reliability`, `Memory Intelligence`, `Benchmark Lab`), hỗ trợ `Avx2ThinN`, khớp `scalar_row` theo `(M,K,N,precision)`. | **VERIFIED** (Static + `workbench-test`) |
| **LOW-03** | Low | `CMakeLists.txt`, `makefile`, `.gitignore` | Xóa `InstallationLog.txt`, đồng bộ `makefile` lên `v5.0.0`, nối `NVXK_PORTABLE_BINARY` và `NVXK_USE_OPENBLAS` cho `nvxk_shared` trong `CMakeLists.txt`. | **VERIFIED** (Build & repo tree) |

## 2. Giới hạn Chưa thể Kiểm chứng Trực tiếp trong Môi trường VM
- **Trình duyệt trực quan (Live DOM Render):** Môi trường VM không có hiển thị đồ họa/Chromium sandbox; toàn bộ HTML/CSS/JS được kiểm toán tĩnh kết hợp gọi kiểm thử sống 100% REST API.
- **Nhánh Windows (`_WIN32`, Winsock2, MSYS2/MinGW64, MSVC):** VM chạy Linux GCC 12.2.0; các nhánh `#ifdef _WIN32` (`select()`, `SO_RCVTIMEO`, `GetSystemTimes`) được rà soát tĩnh chuẩn Win32 API.
- **Thư viện tùy chọn `libblis` & `libhwloc`:** Không cài đặt sẵn trong VM offline; nhánh `NVXK_ENABLE_BLIS` và `NVXK_ENABLE_HWLOC` được kiểm toán tĩnh.
- **Phần cứng đích Intel Core i7-7700 / Core i3:** Số liệu đo trong báo cáo này là số liệu thực đo trên Intel Xeon Platinum 8481C (2 vCPUs); cần chạy lại `./nvxk` và `scripts/bench_vs_openblas.py` trên máy vật lý i7-7700 trước buổi bảo vệ.

## Post-v5.1.0 Remediation Ledger (Waves 1–4)

- **Wave 1 (`v5.1.1`) — Critical/High Stability & Audit Truthfulness:**
  - Fixed `AxisN` OpenMP partitioning in `gemm_avx2_blis_blas_f32_impl` & `f64_impl` (`src/nvxk_kernels_avx2.cpp`).
  - Unified `BusyGuard(busy_)` across `start_benchmark`, `run_calibration`, `run_matrix_lab`, and `run_simd_benchmark` (`benchmark/runner/workbench_engine.cpp`).
  - Enforced workspace budget clamping on general BLAS Thin-M/Thin-N paths (`src/nvxk_api.cpp`).
  - Switched BLIS threading to per-call `rntm_t` (`bli_rntm_init_from_global` + `bli_*gemm_ex`) and added BLAS `alpha == 0` / non-finite diagonal guards to `syrk` & `trsm` (`src/backends/blis/nvxk_blis_backend.cpp`).
  - Implemented Windows native `SetThreadAffinityMask` fallback (`src/topology/nvxk_topology.cpp`) and `Thin-N` dispatcher fast-path (`src/core/nvxk_dispatcher.cpp`).
  - Fixed `import_csv_results()` validation truthfulness, CLI `ws_bytes` reporting (`benchmarks/main.cpp`), `Avx2ThinN` telemetry/insights, AVX-512F `execution_verified`, and restored `cvErrHeatmap`/`hmMeta` in `ui/web/index.html`.
- **Wave 2 (`v5.1.2`) — Numerical Stability & Calibration Accuracy:**
  - Upgraded `LayerNormF32` to 2-pass chunked double reduction with overflow fallback, guarded `SoftmaxF32` against all-`-Inf` inputs, and capped Auto `GemvF32/F64` at `physical_cores` (`src/backends/highway/nvxk_highway_kernels-inl.h`).
  - Separated pure barrier latency from fork/join overhead, switched SMT calibration to median-of-3, and persisted `has_avx512f` in `hw_profile.cfg` (`src/nvxk_hw.cpp`).
  - Synced `Avx2ThinM`/`Avx2ThinN` strip units in Planner (`src/nvxk_planner.cpp`), removed double-planning in `gemm_blas_impl`, and routed `XK_gemm_avx2(double)` through `XK_plan_gemm` (`src/nvxk_api.cpp`).
- **Wave 3 (`v5.2.0`) — Multithreaded & Packing Performance:**
  - Added AVX2 8-wide `pack_a_panel_6_f32`, `C`-row `prefetcht0` when `!init_c` (beta-accumulate path) in `micro_6x16_full_asm_f32`/`micro_6x8_full_asm_f64`, and budget-aware 64B-aligned double-buffered `B_packed` across all 4 `AxisM` loops (cutting OpenMP barriers by 50%) in `src/nvxk_kernels_avx2.cpp`.
- **Wave 4 (`v5.3.0`) — Build & Infrastructure Hygiene:**
  - Single-pass JSON parsing + `Host`/`Origin` localhost guard (`ui/server/http_server.cpp`), unified `hwloc_topology_t` singleton (`src/topology/nvxk_topology.cpp`), `-fvisibility=hidden` + expanded 24-symbol v5 C ABI (`include/nvxk_c.h`), `nvxk-test-san` restored in `make test-san`, and incremental `.build_obj/*.o` caching in `makefile`.
