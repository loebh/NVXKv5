# NVXK — KIỂM TOÁN TOÀN DIỆN GIAI ĐOẠN 1 (PASS 1)

**Phạm vi:** Structural, C++ Static/Runtime, UI/UX, UI ↔ Backend Integration & Scientific Benchmark Audit

**Trạng thái:** Chỉ kiểm toán (KHÔNG sửa mã nguồn) · Chờ lệnh `START PASS 2`

## 1. Executive Summary (Tóm tắt Điều hành)

### Đánh giá Sức khỏe Tổng thể Dự án

| Hạng mục | Đánh giá | Tóm tắt thực tế từ mã nguồn & kiểm chứng runtime | 
| ----- | ----- | ----- | 
| **C++ Core & Kernels** | **Khá tốt (B+)** | Biên dịch sạch (`-Wall -Wextra`, 0 warning) bằng `g++ 12.2.0`; 3 bộ test (`nvxk-test`, `nvxk-unified-test`, `workbench-test`) và ASan/UBSan đều **PASS**. Tuy nhiên tồn tại lỗi thiết kế nghiêm trọng ở tầng server/engine (deadlock mutex, use-after-free khi tắt server, `SIGPIPE`, data race trên BLIS/Workbench). | 
| **Benchmark & Tính khoa học** | **Trung bình – Khá (C+)** | Có nền tảng thống kê tốt (warm-up, adaptive repeat, median/P95/P99, cold-cache flush ngoài timer). Tuy nhiên có 5 lỗ hổng phương pháp luận dễ bị hội đồng chuyên môn phản biện (so sánh GEMV đa luồng vs đơn luồng, `std::copy` trong timer `vec_axpy`, `workspace_bytes = 0` giả cho `avx2`/`omp`, `i32_i64` tự báo PASS không kiểm tra, `bench_vs_openblas.py` không khóa số luồng OpenBLAS). | 
| **UI/UX Engineering** | **Trung bình (C)** | Giao diện 1 file offline (`ui/web/index.html`, 2.380 dòng), không CDN, Canvas 2D hướng sự kiện, màu cyan/dark-purple nhất quán. Nhưng thiếu trạng thái offline/mất kết nối, lỗi đồng bộ KPI khi xóa lịch sử, tràn bố cục trên màn hình nhỏ (`<=640px`), thiếu tìm kiếm log, thiếu `focus-visible`/ARIA, và các promise `fetch` không có `try/catch`. | 
| **UI ↔ Backend Integration** | **Yếu (D+)** | Tồn tại 3 lỗi tích hợp nghiêm trọng: (1) Trình phân tích JSON tự viết làm `/api/matrix_lab/blas` **luôn bỏ qua `N` người dùng nhập và âm thầm chạy `N=64`** (đã tái hiện trực tiếp lúc chạy); (2) Toàn bộ cấu hình `RuntimeConfig` trong tab **Configuration** **không hề tác động** tới Benchmark/Planner/Matrix Lab; (3) `<select id="cfgGemmBackend">` không khớp chuỗi `"nvxk-native"` từ backend nên bị trắng dropdown. | 

### Top 5 Rủi ro Nghiêm trọng Nhất

1. **`[CRIT-01]` Lỗi phân tích JSON khiến `/api/matrix_lab/blas` luôn âm thầm dùng `N = 64` (Verified Runtime):** `json_get_number(body, "N", 64)` khớp nhầm vào giá trị `"N"` của `"trans_a": "N"` đứng trước đó, khiến mọi yêu cầu Generalized BLAS mặc định tính sai kích thước ma trận.

2. **`[CRIT-02]` Self-Deadlock trên `state_mutex_` khi `worker_loop` ném ngoại lệ (Static Code):** Khối `catch` tại `benchmark/runner/workbench_engine.cpp:538-543` đang giữ khóa `state_mutex_` lại gọi `add_log()` vốn tiếp tục khóa chính `state_mutex_` (non-recursive), làm treo vĩnh viễn toàn bộ máy chủ Workbench.

3. **`[CRIT-03]` Use-After-Free & Treo `SIGTERM` trong `WorkbenchHttpServer` (Verified Runtime + Static):** Các luồng khách bị `.detach()` giữ con trỏ `this` sau khi `stop()`/destructor hủy đối tượng; `signal_handler` gọi hàm không async-signal-safe và không phá vỡ `accept()` đang chặn trên Linux (đã xác nhận tiến trình không thoát khi nhận `SIGTERM`).

4. **`[HIGH-01]` Tab Configuration không đồng bộ vào Workbench Engine (Static Code):** `POST /api/config` cập nhật `nvxk::RuntimeConfig`, nhưng `WorkbenchEngine` và `nvxk_adapter.cpp` gọi trực tiếp `XK_gemm_ex`/`XK_gemm_blas` thay vì `nvxk::dispatch::*`, khiến các thiết lập `GEMM Backend Policy`, `Max Threads`, `Memory Budget`, `hwloc Affinity`, `Trace` không có tác dụng trong Benchmark Lab, Planner hay Matrix Lab.

5. **`[HIGH-02]` So sánh sai lệch khoa học trong SIMD Benchmark (`gemv` đa luồng vs đơn luồng & `std::copy` trong timer `vec_axpy`):** Dễ bị hội đồng KHKT bác bỏ số liệu tăng tốc SIMD nếu không khắc phục.

### Phạm vi Kiểm tra & Kiểm chứng Thực tế

* **Tổng số tệp giải nén từ `nvxk.txt`:** 338 tệp (125 tệp mã nguồn/tài liệu/kết quả dự án + 213 tệp `third_party/`).

* **Các tệp đã đọc & kiểm toán trực tiếp theo số dòng:** `CMakeLists.txt`, `makefile`, `README.md`, `InstallationLog.txt`, `sbom.spdx.json`, `include/nvxk.h`, `include/nvxk_c.h`, `src/nvxk_api.cpp`, `src/nvxk_hw.cpp`, `src/nvxk_planner.cpp`, `src/nvxk_workspace.cpp`, `src/nvxk_kernels_avx2.cpp`, `src/nvxk_kernels_scalar.cpp`, `src/core/nvxk_config.cpp`, `src/core/nvxk_dispatcher.cpp`, `src/topology/nvxk_topology.cpp`, `src/backends/highway/nvxk_highway_backend.cpp`, `src/backends/highway/nvxk_highway_kernels-inl.h`, `src/backends/blis/nvxk_blis_backend.cpp`, `src/cli/nvxk_cli.cpp`, `adapters/core_adapter/nvxk_adapter.cpp`, `diagnostics/cpu/cpu_diagnostics.cpp`, `benchmark/runner/workbench_engine.hpp`, `benchmark/runner/workbench_engine.cpp`, `benchmark/insights/insights_engine.cpp`, `benchmark/reports/report_exporter.cpp`, `benchmarks/main.cpp`, `scripts/bench_vs_openblas.py`, `ui/server/main.cpp`, `ui/server/http_server.hpp`, `ui/server/http_server.cpp`, `ui/web/index.html`.

* **Kiểm chứng Runtime đã thực hiện trên Linux VM (`g++ 12.2.0`, Intel Xeon Platinum 8481C, 2 vCPUs, AVX2/FMA/AVX-512):**

  * Biên dịch đầy đủ tất cả targets bằng `make` (0 lỗi, 0 cảnh báo).

  * Chạy `nvxk-test`, `nvxk-unified-test`, `workbench-test`: **Tất cả PASS**.

  * Biên dịch và chạy ASan + UBSan (`nvxk-test-san`, `nvxk-unified-test-san`): **Tất cả PASS**.

  * Chạy `nvxk_cli --info --verify` và `nvxk --size 128 --runs 3 --algorithm all`: xác nhận kết quả số học PASS và tái hiện thực tế cột `WS(KiB) = 0.0` cho `avx2`/`avx2_asm`/`omp`/`blocked`.

  * Khởi chạy máy chủ `nvxk_workbench` thật trên loopback `127.0.0.1`, gọi kiểm thử toàn bộ REST API bằng Python `urllib` và `curl`: tái hiện thành công lỗi `N=64` trên `/api/matrix_lab/blas` và lỗi không thoát tiến trình khi gửi `SIGTERM`.

* **Giới hạn môi trường (chi tiết ở Mục 7):** Headless Chromium trong container bị hạn chế sandbox nên không dựng được DOM kể cả với `file://`; do đó kiểm toán giao diện `ui/web/index.html` được thực hiện bằng phân tích tĩnh toàn bộ 2.380 dòng kết hợp đối chiếu payload JSON thật từ máy chủ `nvxk_workbench`. Các nhánh Win32/MSVC/BLIS/hwloc được kiểm toán tĩnh.

## 2. Repository Map & Kiến trúc Thực tế (Xác nhận từ Mã nguồn)

### Sơ đồ Kiến trúc Thực tế (Khác biệt so với README)

Trong `README.md`, dự án mô tả luồng thống nhất một chiều từ Layer 5 (Web UI) → Layer 4 (Workbench Engine) → Layer 1 (`RuntimeConfig` + `Dispatcher` + `Core`). **Thực tế trong mã nguồn tồn tại 2 đường thực thi tách rời (Split Architecture):**

1. **Đường thực thi Unified v5 (`nvxk_cli`):**

   * `src/cli/nvxk_cli.cpp` → `nvxk::get_runtime_config()` → `nvxk::dispatch::gemm()` (`src/core/nvxk_dispatcher.cpp`) → `nvxk::topology::pin_openmp_team()` + `nvxk::blas::blis_gemm_*` (nếu bật) hoặc `XK_gemm_blas()` (`src/nvxk_api.cpp`).

   * Vector/AI: `nvxk::simd::*` (`src/backends/highway/nvxk_highway_backend.cpp`) → đọc `nvxk::get_runtime_config().vector_backend` → `HWY_DYNAMIC_DISPATCH(...)`.

2. **Đường thực thi Workbench (`nvxk_workbench` — Web UI):**

   * `ui/web/index.html` ↔ `ui/server/http_server.cpp` (socket POSIX/Winsock2 thô, 1 luồng `.detach()` mỗi kết nối, JSON parser tự viết bằng `std::string::find`).

   * `POST /api/config` ghi vào `nvxk::RuntimeConfig`, **nhưng** `WorkbenchEngine` (`benchmark/runner/workbench_engine.cpp`) và `nvxk_adapter.cpp` **bỏ qua hoàn toàn `nvxk::dispatch`** và gọi thẳng các hàm Core v3 (`XK_gemm_ex`, `XK_gemm_f64_ex`, `XK_gemm_blas`, `XK_gemm_avx2`, `XK_gemm_omp`, `vector_add_avx2`).

   * Chỉ duy nhất `POST /api/simd/benchmark` gọi `nvxk::simd::*` (với tham số `BackendKind::Auto` và `BackendKind::Scalar`).

### Bản đồ Thư mục Chính & Rác/Trùng lặp Tồn đọng

* **Core v3 (`include/nvxk.h`, `include/nvxk_c.h`, `src/nvxk_*.cpp`):** 6 tệp nguồn C++ (3.800+ dòng) — GEMM AVX2+FMA 6×16/6×8, inline ASM x86-64, Thin-M streaming, Scalar IKJ/Naive/i32→i64, Planner, Workspace 64B, CPUID/XGETBV.

* **Unified v5 (`include/nvxk/*.hpp`, `src/{core,topology,backends,cli}/`):** Config, Dispatcher, Topology (hwloc/fallback), Google Highway 1.4.0 (12 kernel), BLIS adapter (optional), `nvxk_cli`.

* **Workbench Layer (`adapters/`, `diagnostics/`, `benchmark/`, `ui/`):** Adapter, 5-Stage ISA & OS telemetry, Async Benchmark Runner, Insights Engine, Report Exporter, HTTP Server, Single-file Web UI (`ui/web/index.html`).

* **Tệp thừa / Trùng lặp phát hiện:**

  * `InstallationLog.txt` (thư mục gốc): Nhật ký lỗi cài đặt MSYS2 trên Windows bị commit nhầm, làm lộ đường dẫn người dùng cục bộ (`C:\Users\PHONG\...`).

  * `docs/` bị phân mảnh và trùng lặp nặng giữa thư mục gốc `docs/` (20 tệp) và các thư mục con `docs/{api,audit,cli,installation,testing,troubleshooting,user-manual,web}/` (22 tệp, gồm cả 13 báo cáo audit cũ trong `docs/audit/` và 2 tệp `CHANGELOG.md` ở gốc và `docs/CHANGELOG.md`).

## 3. Master Issue Register (Bảng Tổng hợp Toàn bộ Phát hiện)

| ID | Severity | Category | File:Line | Short Title | Status | 
| ----- | ----- | ----- | ----- | ----- | ----- | 
| **CRIT-01** | Critical | UI ↔ Backend / Security | `ui/server/http_server.cpp:43-130, 767-771` | Trình phân tích JSON tự viết khớp nhầm `"trans_a":"N"`, khiến `/api/matrix_lab/blas` luôn chạy `N=64` | Verified Runtime | 
| **CRIT-02** | Critical | Concurrency / Reliability | `benchmark/runner/workbench_engine.cpp:537-544, 880-881` | Self-deadlock trên `state_mutex_` không đệ quy trong khối `catch` của `worker_loop` | Static Code | 
| **CRIT-03** | Critical | Memory Safety / Lifecycle | `ui/server/http_server.cpp:369-371, 907, 912-922` & `ui/server/main.cpp:17-19` | Use-After-Free từ luồng `.detach()`, `signal_handler` không async-signal-safe và treo `SIGTERM` ở `accept()` | Verified Runtime | 
| **HIGH-01** | High | UI ↔ Backend Integration | `ui/web/index.html:1038-1063`, `http_server.cpp:507-532`, `workbench_engine.cpp:358-401` | Thay đổi `RuntimeConfig` ở tab Configuration không tác động tới Benchmark, Planner hay Matrix Lab | Static Code | 
| **HIGH-02** | High | Scientific / Benchmark | `benchmark/runner/workbench_engine.cpp:771-781` & `nvxk_highway_kernels-inl.h:316-324` | SIMD Benchmark so sánh `gemv` đa luồng OpenMP (Highway) với `gemv` đơn luồng FP64 (Scalar) | Static Code | 
| **HIGH-03** | High | Scientific / Benchmark | `benchmark/runner/workbench_engine.cpp:712-717` | `vec_axpy` đặt `std::copy` vào bên trong vùng đo thời gian, làm sai lệch latency, bandwidth và speedup | Static Code | 
| **HIGH-04** | High | Reliability / Network | `ui/server/http_server.cpp:924-953, 989` & `ui/server/main.cpp:64-65` | Thiếu `MSG_NOSIGNAL`/`SIG_IGN` cho `SIGPIPE` trên Linux và không có `SO_RCVTIMEO` (nguy cơ sập tiến trình / Slowloris) | Static Code | 
| **HIGH-05** | High | UI ↔ Backend Integration | `ui/web/index.html:1040-1043, 1486` & `src/core/nvxk_config.cpp:35` | Dropdown `cfgGemmBackend` dùng `"native"` nhưng backend trả `"nvxk-native"`, làm trắng ô chọn | Static Code | 
| **HIGH-06** | High | Concurrency / Integrity | `benchmark/runner/workbench_engine.cpp:145, 548, 584, 623` & `http_server.cpp:779` | Thiếu khóa loại trừ lẫn nhau giữa Calibration, Matrix Lab, BLAS Lab, Reliability Suite và SIMD Bench | Static Code | 
| **HIGH-07** | High | Scientific / Validation | `adapters/core_adapter/nvxk_adapter.cpp:467-473` | Kiểm định `i32_i64` tự gắn `passed = true` mà không hề tính tham chiếu hay kiểm tra phần tử `C` | Static Code | 
| **HIGH-08** | High | Scientific / Benchmark | `benchmarks/main.cpp:408, 452` & `workbench_engine.cpp:490` | Báo cáo `workspace_bytes = 0` sai sự thật cho `avx2`, `avx2_asm`, `blocked`, `omp` dù đều cấp phát `XK_Workspace` | Verified Runtime | 
| **MED-01** | Medium | C++ / Telemetry | `diagnostics/cpu/cpu_diagnostics.cpp:140-152, 193-198` | Nguy cơ tràn số nguyên không dấu (`d_total - d_idle`) khi `/proc/stat` giảm nhẹ `iowait` | Static Code | 
| **MED-02** | Medium | Diagnostics / Accuracy | `diagnostics/cpu/cpu_diagnostics.cpp:303-309` | Bảng 5-Stage ISA Matrix báo cứng AVX-512F = `NO` và ghi "NVXK v2" dù Highway v5 đang chạy thật trên `AVX3_SPR` | Verified Runtime | 
| **MED-03** | Medium | Concurrency / BLIS | `src/backends/blis/nvxk_blis_backend.cpp:46-48, 81-83` | `bli_thread_set_num_threads()` sửa trạng thái toàn cục BLIS không có mutex (data race khi gọi đồng thời) | Static Code | 
| **MED-04** | Medium | Performance / Topology | `src/topology/nvxk_topology.cpp:210-226, 288-350` | Khởi tạo và nạp lại toàn bộ `hwloc_topology_t` trên mỗi lần pin thread hoặc cấp phát/giải phóng NUMA | Static Code | 
| **MED-05** | Medium | UI/UX / State Sync | `ui/web/index.html:1406-1423` | Xóa lịch sử Benchmark (`Clear History`) không reset các KPI `Peak GFLOPS`, `Max Speedup`, `Workspace`, `Bandwidth` | Static Code | 
| **MED-06** | Medium | UI/UX / Error Handling | `ui/web/index.html:1269-1271, 1938-2160` | Im lặng nuốt lỗi mất kết nối backend (hiển thị `IDLE/LIVE` giả) và thiếu `try/catch` khiến nút `btnRunSimd` bị khóa vĩnh viễn khi lỗi mạng | Static Code | 
| **MED-07** | Medium | UI/UX / Responsive | `ui/web/index.html:70, 161-164, 265, 295` | Vỡ và tràn ngang bố cục trên màn hình hẹp (`<=640px`): sidebar cố định `184px`, topbar không wrap, `.mem-pipe` cố định 5 cột | Static Code | 
| **MED-08** | Medium | UI/UX / Data Viz | `ui/web/index.html:1772-1813` | Biểu đồ `drawScalingChart` trộn lẫn các kích thước ma trận & độ chính xác khác nhau, ghi đè điểm dữ liệu và tràn chú giải | Static Code | 
| **MED-09** | Medium | Scientific / Benchmark | `scripts/bench_vs_openblas.py:4, 80-121` | Script so sánh OpenBLAS tuyên bố cùng số luồng nhưng không thiết lập `OPENBLAS_NUM_THREADS` và để NVXK chạy `Auto` | Static Code | 
| **MED-10** | Medium | Scientific / Import | `benchmark/runner/workbench_engine.cpp:843, 858-864` | `import_csv_results` gán cứng `precision="f32"`, `sample_count=7`, `validation.passed=true` bất kể giá trị sai số thực tế trong CSV | Static Code | 
| **MED-11** | Medium | UI ↔ Backend / Security | `ui/web/index.html:1155-1157, 1300, 1429` & `report_exporter.cpp:101-115` | `escHtml()` không thoát dấu ngoặc kép/đơn (`"`, `'`) dùng trong thuộc tính HTML; CSV export không bọc dấu ngoặc kép cho chuỗi có dấu phẩy | Static Code | 
| **MED-12** | Medium | Numerical / Edge Case | `src/backends/highway/nvxk_highway_kernels-inl.h:265-283` | `LayerNormF32` chia cho `0` sinh `NaN` khi `eps == 0` và đầu vào hằng số; dùng tổng `float` đơn chính xác dễ mất chữ số | Static Code | 
| **LOW-01** | Low | UI/UX / Consistency | `ui/web/index.html:433, 545, 570, 1204-1209, 1522, 2014, 2041, 2061` | Nhiều bất nhất nhỏ: nút `btnMonPause` không đổi nhãn, hardcode `"OS /proc/stat"`, hardcode `precision:'f32'` ở BLAS/Reliability, footprint mặc định 768 KiB giả khi rỗng | Static Code | 
| **LOW-02** | Low | UI/UX / Insights Drift | `benchmark/insights/insights_engine.cpp:50, 72, 101, 161, 202` | Insights nhắc tên tab cũ (`Numerical Reliability`, `Memory Analysis`, `Top Functions`) và "error heatmap" không tồn tại trên Web UI | Static Code | 
| **LOW-03** | Low | Build & Repo Hygiene | `CMakeLists.txt:22, 143-162`, `makefile:1`, `InstallationLog.txt` | Tùy chọn chết `NVXK_PORTABLE_BINARY`, phiên bản `makefile` lệch (`v4.0.0` vs `v5.0.0`), `nvxk_shared` thiếu OpenBLAS, commit nhầm `InstallationLog.txt` lộ đường dẫn cá nhân | Static Code | 

## 4. Detailed Findings (Chi tiết từng Phát hiện)

### CRITICAL

#### `[CRIT-01]` Trình phân tích JSON tự viết khớp nhầm `"trans_a":"N"`, khiến `/api/matrix_lab/blas` luôn chạy `N = 64`

* **Severity & Category:** Critical · UI ↔ Backend Integration / Parsing Bug

* **Exact Location:** `ui/server/http_server.cpp:43-130` (`json_get_number`, `json_get_string`, `json_get_string_array`), `ui/server/http_server.cpp:767-771`, `ui/web/index.html:2040-2051`

* **Evidence:**

  ```
  // ui/server/http_server.cpp:64-76
  double json_get_number(const std::string& body, const std::string& key, double def = 0.0) {
      const std::string pat = "\"" + key + "\"";
      size_t pos = body.find(pat);
      if (pos == std::string::npos) return def;
      pos = body.find(':', pos + pat.size());
      ...
  
  ```

  Kiểm chứng runtime trực tiếp trên `nvxk_workbench` khi gửi payload JSON đúng như Web UI gửi (`{"precision":"f32","layout":"row","trans_a":"N","trans_b":"N","M":32,"K":32,"N":32,"alpha":1.5,"beta":-0.5,"validate":true}`):

  ```
  [200] POST /api/matrix_lab/blas -> {"success":true,"error":"","precision":"f32","backend":"blas_row_NN","M":32,"K":32,"N":64,"threads_used":1,...}
  
  ```

  Tương tự với `json_get_string`: khi gửi `{"precision": null, "backend": "avx2", ...}`, `body.find('"', pos + 1)` nhảy qua `null` và bắt luôn tên khóa kế tiếp `"backend"` làm giá trị của `precision`.

* **Root Cause:** Bộ trích xuất JSON dùng tìm chuỗi thô `body.find("\"N\"")` mà không phân biệt đâu là key (đứng trước `:`) và đâu là string value (đứng sau `:`). Trong `runBlasLab()` (`ui/web/index.html:2043-2047`), `"trans_a": "N"` xuất hiện trước `"N": 32`, nên `body.find("\"N\"")` luôn dừng ở giá trị `"N"` của `trans_a`, sau đó tìm dấu `:` của `trans_b`, đọc chuỗi `"N"` thất bại ở `std::strtod`, rồi trả về giá trị mặc định `64`.

* **Real-World Impact:** Mọi phép thử Generalized BLAS trong Web UI với thiết lập mặc định `TransA = NoTrans ("N")` đều âm thầm tính sai kích thước cột `N = 64` bất kể người dùng nhập `N = 32`, `128`, hay `512`, làm sai lệch hoàn toàn thời gian đo, GFLOPS và kết quả kiểm định. Ngoài ra `POST /api/matrix_lab/blas` trả trường `"success"` thay vì `"ok"` như toàn bộ các endpoint khác (`http_server.cpp:788`).

* **Reproduction Steps:**

  1. Khởi chạy `./nvxk_workbench --port 8765 --no-browser`.

  2. Gửi `POST /api/matrix_lab/blas` với `{"precision":"f32","layout":"row","trans_a":"N","trans_b":"N","M":32,"K":32,"N":32,"alpha":1.5,"beta":-0.5,"validate":true}` (hoặc nhập `M=32, K=32, N=32` trên tab Matrix & Reliability rồi bấm **Run Generalized BLAS**).

  3. Quan sát phản hồi JSON trả `"N":64` thay vì `32`.

#### `[CRIT-02]` Self-Deadlock trên `state_mutex_` trong khối `catch` của `WorkbenchEngine::worker_loop`

* **Severity & Category:** Critical · Concurrency / Reliability

* **Exact Location:** `benchmark/runner/workbench_engine.hpp:189`, `benchmark/runner/workbench_engine.cpp:537-544`, `benchmark/runner/workbench_engine.cpp:880-881`

* **Evidence:**

  ```
  // benchmark/runner/workbench_engine.cpp:537-544
  } catch (const std::exception& e) {
      std::lock_guard<std::mutex> lock(state_mutex_);
      last_error_ = e.what();
      current_step_ = "Failed";
      engine_state_ = "idle";
      live_active_threads_ = 1;
      add_log("ERROR", std::string("Benchmark failed: ") + e.what()); // <-- Gọi lại lock(state_mutex_)!
  }
  
  ```

  Trong khi `add_log()` tại dòng 880-881:

  ```
  void WorkbenchEngine::add_log(const std::string& level, const std::string& message) {
      std::lock_guard<std::mutex> lock(state_mutex_);
  
  ```

* **Root Cause:** `state_mutex_` là `std::mutex` không đệ quy (non-recursive). Khối `catch` giữ `lock(state_mutex_)` trong suốt phạm vi khối rồi gọi trực tiếp `add_log()`, gây hành vi không xác định (Undefined Behavior) / tự khóa chết (self-deadlock) ngay trên luồng worker.

* **Real-World Impact:** Bất kỳ ngoại lệ nào trong quá trình benchmark (ví dụ `std::bad_alloc` khi cấp phát ma trận 4096×4096 trên máy ít RAM như Core i3, hoặc `std::length_error` từ workspace) sẽ làm kẹt vĩnh viễn `state_mutex_`, khiến `running_` không bao giờ về `false` và mọi request HTTP sau đó (`/api/state`, `/api/telemetry`, `/api/logs`) đều treo cứng vĩnh viễn.

* **Reproduction Steps:** Kích hoạt benchmark với kích thước lớn vượt RAM khả dụng (gây `std::bad_alloc` trong `AlignedBuffer::resize`) hoặc giảm mạnh `ulimit -v` trên Linux rồi gọi `POST /api/benchmark/start`.

#### `[CRIT-03]` Use-After-Free từ luồng khách `.detach()`, `signal_handler` không an toàn và treo `SIGTERM` ở `accept()`

* **Severity & Category:** Critical · Memory Safety / Lifecycle & Signal Safety

* **Exact Location:** `ui/server/http_server.cpp:369-371, 898-922`, `ui/server/main.cpp:15-19, 64-65`

* **Evidence:**

  ```
  // ui/server/http_server.cpp:907
  std::thread(&WorkbenchHttpServer::serve_client, this, cs).detach();
  
  ```

  ```
  // ui/server/main.cpp:17-19
  void signal_handler(int) {
      if (g_server) g_server->stop();
  }
  
  ```

  Kiểm chứng runtime trên Linux: khi gửi `SIGTERM` tới tiến trình `nvxk_workbench`, `srv.wait(timeout=2)` hết thời gian chờ mà máy chủ vẫn không thoát (bắt buộc `SIGKILL`).

* **Root Cause:**

  1. `serve_client` chạy trên luồng bị `.detach()` và truy cập `this->engine_`, `this->ui_root_dir_`, `this->results_dir_`. Destructor `~WorkbenchHttpServer()` chỉ đóng socket lắng nghe mà không đợi các luồng khách hoàn tất → Use-After-Free khi `main()` hủy `server` và `engine`.

  2. `signal_handler` gọi `stop()`, trong đó thực hiện `CLOSE_SOCK(listen_sock_); listen_sock_ = -1;` (data race không nguyên tử với `accept(listen_sock_, ...)` ở dòng 902, và trên Windows `WSACleanup()` không async-signal-safe). Trên Linux, `close()` trên socket đang chặn trong `accept()` không đảm bảo đánh thức `accept()` ngay lập tức (cần `shutdown()` hoặc `poll()` + self-pipe).

* **Real-World Impact:** Sập chương trình (segfault / heap corruption) khi người dùng nhấn `Ctrl+C` trong lúc trình duyệt đang gọi `/api/simd/benchmark` hoặc `/api/matrix_lab/run`; treo tiến trình không tắt được gọn gàng khi nhận `SIGTERM` trên Linux.

* **Reproduction Steps:** Khởi chạy `./nvxk_workbench --port 18767 --no-browser`, sau đó gửi `kill -TERM <pid>` trên Linux: tiến trình vẫn kẹt trong `accept()` cho đến khi có kết nối TCP mới hoặc bị `SIGKILL`.

### HIGH

#### `[HIGH-01]` Cấu hình `RuntimeConfig` trong tab Configuration bị bỏ qua hoàn toàn bởi Workbench Engine

* **Severity & Category:** High · UI ↔ Backend Integration

* **Exact Location:** `ui/web/index.html:1038-1063`, `ui/server/http_server.cpp:507-532`, `benchmark/runner/workbench_engine.cpp:358-401`, `adapters/core_adapter/nvxk_adapter.cpp:107-147, 488-558, 638-701`

* **Evidence:**

  * `POST /api/config` gọi `nvxk::set_runtime_config(cfg)` (`http_server.cpp:526`) để lưu `gemm_backend`, `vector_backend`, `max_threads`, `memory_budget_bytes`, `enable_hwloc_affinity`, `enable_trace`.

  * Tuy nhiên, tìm kiếm toàn bộ `benchmark/runner/workbench_engine.cpp` và `adapters/core_adapter/nvxk_adapter.cpp` cho thấy **không có bất kỳ lời gọi nào tới `nvxk::get_runtime_config()` hoặc `nvxk::dispatch::gemm*`**. Toàn bộ Benchmark Lab, Performance Planner, Matrix Lab, Generalized BLAS và Reliability Suite đều gọi trực tiếp các hàm Core v3 (`XK_gemm_ex`, `XK_gemm_blas`, `XK_plan_gemm`).

* **Root Cause:** Tầng Workbench (Layer 4) được viết bám vào API v3 (`nvxk.h`) trước khi `nvxk::dispatch` (v5) ra đời, sau đó thêm endpoint `/api/config` nhưng chưa nối `WorkbenchEngine` vào `nvxk::dispatch` hoặc đồng bộ `RuntimeConfig`.

* **Real-World Impact:** Người dùng thay đổi `GEMM Backend Policy = scalar`, `Max Threads = 1`, `Memory Budget = 4 MB`, hoặc bật `Enable Dispatcher Trace` ở tab Configuration, giao diện hiện thông báo thành công `"Đã áp dụng RuntimeConfig thực tế"`, nhưng khi quay lại Benchmark Lab hay Planner thì mọi thiết lập đó **hoàn toàn vô hiệu**.

* **Reproduction Steps:** Vào tab **Configuration**, đặt `GEMM Backend Policy = scalar`, `Max Threads = 1`, bấm **Apply Runtime Configuration**. Chuyển sang **Performance Planner** hoặc **Benchmark Lab**, chọn `auto_asm` và chạy: hệ thống vẫn chọn `Avx2Blis6x16Asm` đa luồng thay vì `Scalar` 1 luồng.

#### `[HIGH-02]` SIMD Benchmark so sánh không công bằng: `gemv` đa luồng OpenMP vs `gemv` đơn luồng FP64

* **Severity & Category:** High · Scientific & Benchmark Integrity

* **Exact Location:** `benchmark/runner/workbench_engine.cpp:770-782`, `src/backends/highway/nvxk_highway_kernels-inl.h:313-331`, `src/backends/highway/nvxk_highway_backend.cpp:411-418`

* **Evidence:**

  * `workbench_engine.cpp:772`: với mặc định `n = 65536`, `dim = sqrt(65536) = 256` (`M = K = 256`, `M * K = 65536`).

  * `nvxk_highway_kernels-inl.h:316-319`:

    ```
    const bool use_omp = (M >= 64 && ... && K > 0 && M >= 65536 / K);
    #pragma omp parallel for schedule(static) if(use_omp)
    
    ```

    → Nhánh `Auto` (Highway) chạy **đa luồng OpenMP** (ví dụ 4–8 luồng trên i7-7700) với tích lũy `float`.

  * `nvxk_highway_backend.cpp:411-417`: Nhánh `Scalar` chạy **đơn luồng** với tích lũy `double`.

* **Root Cause:** `GemvF32` bật OpenMP nội bộ khi `M * K >= 65536`, trong khi nhánh Scalar fallback trong `nvxk_highway_backend.cpp` không dùng OpenMP; đồng thời `WorkbenchEngine::run_simd_benchmark` gán kết quả vào bảng `"Highway SIMD Speedup vs Scalar"` với `active_threads = 1` (`workbench_engine.cpp:633`).

* **Real-World Impact:** Tỉ lệ tăng tốc của `gemv_256x256` bị thổi phồng thêm hệ số đa luồng (`num_threads`×) nhưng lại được trình bày là tăng tốc thuần SIMD (1 luồng). Nếu bị hội đồng chuyên môn hỏi tại sao 8-lane AVX2 lại tăng tốc >10× trên một bài toán memory-bound như GEMV, tác giả sẽ khó bảo vệ số liệu.

* **Reproduction Steps:** Mở **Kernel Library** với `N = 65536`, bấm **Run 12-Kernel SIMD Benchmark** trên CPU đa nhân: `gemv_256x256` thực thi đa luồng cho nhánh SIMD nhưng đơn luồng cho nhánh Scalar.

#### `[HIGH-03]` Benchmark `vec_axpy` đưa `std::copy` vào bên trong vùng bấm giờ

* **Severity & Category:** High · Scientific & Benchmark Integrity

* **Exact Location:** `benchmark/runner/workbench_engine.cpp:712-717`

* **Evidence:**

  ```
  // benchmark/runner/workbench_engine.cpp:713-716
  std::vector<float> ys = b, yr = b;
  double t_simd = measure_ms([&]() { std::copy(b.begin(), b.end(), ys.begin()); nvxk::simd::vec_axpy(1.75f, a.data(), ys.data(), n, nvxk::BackendKind::Auto); });
  double t_ref  = measure_ms([&]() { std::copy(b.begin(), b.end(), yr.begin()); nvxk::simd::vec_axpy(1.75f, a.data(), yr.data(), n, nvxk::BackendKind::Scalar); });
  push_row("vec_axpy", "Vector BLAS", n, 3.0 * dn * fsz, 2.0 * dn, t_simd, t_ref, max_diff_vec(ys, yr), 1e-4);
  
  ```

* **Root Cause:** Để tránh `ys` cộng dồn qua nhiều vòng lặp, tác giả gọi `std::copy(b, ys)` ngay bên trong lambda truyền cho `measure_ms()`.

* **Real-World Impact:** `std::copy` cộng thêm 2× lưu lượng bộ nhớ (đọc `b`, ghi `ys`) vào thời gian đo, nhưng công thức `gb_s` chỉ tính `3.0 * dn * fsz` (cho riêng `axpy`), làm tụt giả băng thông đo được của `vec_axpy` khoảng 35–40% và làm loãng tỉ số speedup giữa Highway và Scalar.

* **Reproduction Steps:** Chạy `POST /api/simd/benchmark` và so sánh `gb_s` của `vec_axpy` với `vec_add`/`vec_mul` (cùng 3× lưu lượng nhưng `vec_axpy` chậm hơn đáng kể do phải gánh thêm `std::copy`).

#### `[HIGH-04]` Thiếu xử lý `SIGPIPE` trên Linux và không đặt timeout cho socket HTTP

* **Severity & Category:** High · Reliability & Network Hardening

* **Exact Location:** `ui/server/http_server.cpp:924-953, 988-993`, `ui/server/main.cpp:64-65`

* **Evidence:**

  * `ui/server/main.cpp:64-65` chỉ đăng ký `SIGINT` và `SIGTERM`, không gọi `std::signal(SIGPIPE, SIG_IGN)`.

  * `ui/server/http_server.cpp:989`: `send(NATIVE_SOCK(client_sock), ..., 0)` không truyền cờ `MSG_NOSIGNAL` trên Linux/BSD.

  * `ui/server/http_server.cpp:932`: `recv()` chặn vô hạn vì không thiết lập `SO_RCVTIMEO` / `SO_SNDTIMEO`, kết hợp với `std::thread(...).detach()` không giới hạn số lượng luồng.

* **Root Cause:** Máy chủ HTTP viết bằng raw socket nhưng bỏ qua cơ chế bảo vệ `SIGPIPE` của POSIX và giới hạn tài nguyên kết nối.

* **Real-World Impact:** Trên Linux/macOS, nếu trình duyệt hủy yêu cầu giữa chừng khi máy chủ đang gửi tệp `index.html` 125 KB hoặc báo cáo lớn, kernel gửi `SIGPIPE` làm **tắt đột ngột toàn bộ tiến trình `nvxk_workbench`**. Ngoài ra, một kết nối TCP bị treo sẽ giữ 1 luồng hệ điều hành vô thời hạn.

* **Reproduction Steps:** Trên Linux, mở nhiều kết nối tải `/index.html` hoặc `/api/state` và đóng socket đột ngột giữa quá trình nhận dữ liệu lớn (`SO_RCVBUF` nhỏ).

#### `[HIGH-05]` Không khớp giá trị chuỗi `"native"` vs `"nvxk-native"` ở dropdown cấu hình GEMM

* **Severity & Category:** High · UI ↔ Backend Contract Mismatch

* **Exact Location:** `ui/web/index.html:1040-1043, 1486`, `src/core/nvxk_config.cpp:35`, `ui/server/http_server.cpp:228`

* **Evidence:**

  ```
  <!-- ui/web/index.html:1040-1043 -->
  <select id="cfgGemmBackend">
    <option value="auto">auto</option><option value="native">native</option>
    <option value="blis">blis</option><option value="scalar">scalar</option>
  </select>
  
  ```

  ```
  // src/core/nvxk_config.cpp:35
  case BackendKind::NvxkNative: return "nvxk-native";
  
  ```

* **Root Cause:** `parse_backend_kind("native")` chấp nhận `"native"` khi nhận `POST`, nhưng `backend_kind_name(BackendKind::NvxkNative)` lại trả về `"nvxk-native"` trong `GET /api/state` và `POST /api/config`. Khi `renderAllStaticAndTables()` gán `$('cfgGemmBackend').value = "nvxk-native"`, thẻ `<select>` không có `<option value="nvxk-native">`.

* **Real-World Impact:** Sau khi người dùng chọn `native` và bấm Apply rồi tải lại trạng thái, ô chọn **GEMM Backend Policy** hiển thị rỗng trắng (`selectedIndex = -1`), gây nhầm lẫn là cấu hình bị mất hoặc lỗi.

* **Reproduction Steps:** Chọn `native` ở **Configuration → GEMM Backend Policy**, bấm **Apply Runtime Configuration**, sau đó làm mới trang (`F5`).

#### `[HIGH-06]` Thiếu cơ chế khóa thực thi đồng thời giữa các tác vụ nặng trên `WorkbenchEngine`

* **Severity & Category:** High · Concurrency & Measurement Integrity

* **Exact Location:** `benchmark/runner/workbench_engine.cpp:145-150, 548-566, 584-594, 623-633`, `ui/server/http_server.cpp:779`

* **Evidence:**

  * `run_calibration`, `run_matrix_lab`, `run_reliability_suite`, `run_simd_benchmark` chỉ kiểm tra `if (running_.load())` (cờ chỉ do `start_benchmark` bật), chứ **không hề đặt cờ bận hoặc khóa mutex thực thi**.

  * Riêng `POST /api/matrix_lab/blas` (`http_server.cpp:779`) gọi thẳng hàm tự do `run_generalized_gemm_lab(...)`, bỏ qua cả kiểm tra `running_.load()`.

* **Root Cause:** Thiếu một `job_mutex_` (hoặc cờ nguyên tử dùng chung cho mọi tác vụ tính toán) trong `WorkbenchEngine`.

* **Real-World Impact:** Hai yêu cầu đồng thời (ví dụ bấm **Calibrate HW** trong lúc **Run 12-Kernel SIMD Benchmark** đang chạy, hoặc chạy **Generalized BLAS** trong lúc Benchmark Lab bật **Measurement Mode**) sẽ chạy chồng lên nhau trên cùng CPU/OpenMP thread pool, làm nhiễu hoàn toàn kết quả đo và gây tranh chấp `XK_set_active_profile()`.

* **Reproduction Steps:** Khởi chạy một phiên Benchmark dài (512³) ở chế độ Measurement Mode, sau đó lập tức gọi `POST /api/matrix_lab/blas`: máy chủ trả `200 OK` và chạy song song với benchmark thay vì trả `409 Conflict`.

#### `[HIGH-07]` `run_matrix_lab_operation` tự báo `validation.passed = true` cho `i32_i64` mà không hề kiểm chứng

* **Severity & Category:** High · Scientific & Validation Integrity

* **Exact Location:** `adapters/core_adapter/nvxk_adapter.cpp:467-473`

* **Evidence:**

  ```
  // adapters/core_adapter/nvxk_adapter.cpp:467-473
  if (run_validation) {
      res.validation.executed = true;
      res.validation.passed = true;
      res.validation.precision = "i32_i64";
      res.validation.reference_backend = "exact_int64";
      res.validation.M = M; res.validation.K = K; res.validation.N = N;
  }
  
  ```

* **Root Cause:** Tác giả giả định `XK_gemm_i32_i64` là chính xác tuyệt đối nên gán cứng `executed = true; passed = true` mà không chạy đối chiếu độc lập.

* **Real-World Impact:** Tạo báo cáo kiểm định dương tính giả (false-positive validation): nếu kernel `i32_i64` có lỗi hồi quy (regression), UI vẫn hiển thị `Valid: PASS`.

* **Reproduction Steps:** Mở **Matrix & Reliability**, chọn `Precision = i32→i64`, bấm **Execute Matrix Lab**: UI báo `Valid: PASS` mà không có bất kỳ vòng lặp kiểm chứng nào chạy ở backend.

#### `[HIGH-08]` Báo cáo `workspace_bytes = 0` sai sự thật cho `avx2`, `avx2_asm`, `blocked`, `omp`

* **Severity & Category:** High · Scientific & Benchmark Reporting

* **Exact Location:** `benchmarks/main.cpp:408, 420-434, 452`, `benchmark/runner/workbench_engine.cpp:488-493`

* **Evidence:**
  Kết quả chạy thực tế `./nvxk --size 128 --runs 3 --algorithm all`:

  ```
  128x128x128    blocked    1/1   ...  73.98   0.0    2.96e-06
  128x128x128    avx2       1/1   ...  82.55   0.0    2.96e-06
  128x128x128    avx2_asm   1/1   ...  85.39   0.0    2.96e-06
  128x128x128    omp        2/2   ...  107.60  0.0    2.96e-06
  128x128x128    auto       a/1   ...  76.47   130.0  2.96e-06
  128x128x128    auto_asm   a/1   ...  84.39   130.0  2.96e-06
  
  ```

* **Root Cause:** `XK_gemm_avx2`, `XK_gemm_avx2_asm`, `XK_gemm_blocked`, `XK_gemm_omp` đều dùng `xk_internal::default_thread_workspace()` (`src/nvxk_api.cpp:540, 559, 627, 676`) để cấp phát bộ đệm nén A và B. Nhưng ở `benchmarks/main.cpp` và `workbench_engine.cpp`, biến `ws_bytes` / `row.workspace_bytes` chỉ được cập nhật trong nhánh `auto`/`auto_asm` (`has_plan == true`), còn lại gán mặc định `0`.

* **Real-World Impact:** Bảng so sánh trong CLI, CSV xuất ra và Web UI khiến người đọc hiểu nhầm rằng `avx2_asm` và `omp` không tốn bộ nhớ workspace (0 KiB) trong khi `auto_asm` tốn 130+ KiB, trực tiếp mâu thuẫn với kiến trúc BLIS packing thực tế.

* **Reproduction Steps:** Chạy `./nvxk --size 128 --runs 3 --algorithm all` hoặc chạy Benchmark Lab với `avx2_asm` và `auto_asm`, đối chiếu cột `WS(KiB)` / `WS KiB`.

### MEDIUM

#### `[MED-01]` Nguy cơ tràn số nguyên không dấu khi tính % CPU từ `/proc/stat` và `GetSystemTimes`

* **Severity & Category:** Medium · C++ / OS Telemetry Safety

* **Exact Location:** `diagnostics/cpu/cpu_diagnostics.cpp:140-152` (Linux), `diagnostics/cpu/cpu_diagnostics.cpp:193-198` (Windows)

* **Evidence:**

  ```
  const uint64_t d_total = cur_agg.total - prev_agg.total;
  const uint64_t d_idle = cur_agg.idle - prev_agg.idle;
  if (d_total > 0) {
      snap.cpu_util_percent = 100.0 * static_cast<double>(d_total - d_idle) / static_cast<double>(d_total);
  }
  
  ```

* **Root Cause:** Không kiểm tra `cur >= prev` và `d_idle <= d_total` trước khi trừ kiểu không dấu `uint64_t` / `ULONGLONG`. Trên nhân Linux hiện đại (đặc biệt trong VM/tickless kernel), bộ đếm `iowait` có thể giảm nhẹ giữa 2 lần đọc liên tiếp, khiến `d_idle > d_total` và `d_total - d_idle` bị wrap-around thành `~1.84e19`.

* **Real-World Impact:** Biểu đồ Engine Pulse và KPI CPU % có thể bật vọt bất thường hoặc hiển thị giá trị vô nghĩa (dù canvas có `Math.min(100, ...)`, KPI text ở `ui/web/index.html:1339` không kẹp trần 100%).

* **Reproduction Steps:** Xảy ra không định kỳ trên Linux kernel tickless / VM dưới tải I/O hoặc khi đồng hồ hệ thống nhảy.

#### `[MED-02]` Bảng 5-Stage ISA Matrix phủ nhận AVX-512F dù Google Highway v5 đang chạy thật trên `AVX3_SPR`

* **Severity & Category:** Medium · Diagnostics / Scientific Consistency

* **Exact Location:** `diagnostics/cpu/cpu_diagnostics.cpp:302-310`

* **Evidence:**

  ```
  rep.isa_matrix.push_back({
      "AVX-512F (512-bit SIMD)",
      rep.profile.hw.has_avx512f, compiler_x86_gnu,
      false, false, false,
      "Not implemented in NVXK v2 (intentionally scoped to AVX2+FMA for i7-7700 parity)"
  });
  
  ```

  Trong khi kết quả chạy thực tế `nvxk-unified-test` và `GET /api/v5/ecosystem` trên chính máy kiểm thử cho thấy:
  `SIMD Subsystem: Google Highway 1.4.0 | ActiveTarget=AVX3_SPR (f32_lanes=16, f64_lanes=8)`.

* **Root Cause:** Bảng ISA Matrix được viết cho NVXK v2 (chỉ tính riêng GEMM Core) và chưa cập nhật cho kiến trúc Unified v5 có Google Highway biên dịch sẵn mục tiêu AVX-512 (`AVX3_SPR`).

* **Real-World Impact:** Gây mâu thuẫn trực tiếp giữa hai màn hình trên cùng một ứng dụng: **Command Center** báo `Active SIMD Target: AVX3_SPR (16 lanes f32)` còn **CPU Architecture** lại báo `AVX-512F: In Binary = NO, Runtime Dispatch = NO`.

* **Reproduction Steps:** Chạy `nvxk_workbench` trên CPU hỗ trợ AVX-512 và đối chiếu KPI `Active SIMD Target` trên Command Center với dòng `AVX-512F` trên tab CPU Architecture.

#### `[MED-03]` Data Race trên trạng thái luồng toàn cục của BLIS (`bli_thread_set_num_threads`)

* **Severity & Category:** Medium · Concurrency / Thread Safety

* **Exact Location:** `src/backends/blis/nvxk_blis_backend.cpp:46-48, 81-83, 139, 156, 196, 213`

* **Evidence:** Mỗi lời gọi `blis_gemm_f32/f64`, `syrk_f32/f64`, `trsm_lower_left_f32/f64` đều gọi `bli_thread_set_num_threads(...)` trực tiếp mà không có mutex hoặc `rntm_t` cục bộ theo luồng.

* **Root Cause:** `bli_thread_set_num_threads` thay đổi cấu hình runtime toàn cục của thư viện BLIS.

* **Real-World Impact:** Khi ứng dụng đa luồng gọi đồng thời NVXK với `NVXK_ENABLE_BLIS=ON`, các luồng sẽ ghi đè số luồng của nhau (data race).

* **Reproduction Steps:** Biên dịch với `-DNVXK_ENABLE_BLIS=ON` và gọi `nvxk::dispatch::gemm` song song từ 2 luồng với `max_threads` khác nhau.

#### `[MED-04]` Tải lại toàn bộ `hwloc_topology_t` trên mỗi lần pin thread và cấp phát/giải phóng NUMA

* **Severity & Category:** Medium · Performance / Resource Management

* **Exact Location:** `src/topology/nvxk_topology.cpp:210-226, 288-315, 343-350`

* **Evidence:** `pin_current_thread_to_core()`, `alloc_numa_aligned()`, và `free_numa_aligned()` đều gọi `hwloc_topology_init(&topo)` → `hwloc_topology_load(topo)` → `hwloc_topology_destroy(topo)` trong từng lần gọi. Ngoài ra `pin_current_thread_to_core()` ở nhánh Linux (`dòng 232`) gọi `CPU_SET(os_id, &cpuset)` không kiểm tra `os_id < CPU_SETSIZE`, và `alloc_numa_aligned()` bỏ qua `alignment` tùy chỉnh khi cấp phát qua `hwloc_alloc_membind`.

* **Root Cause:** Không lưu (cache) handle `hwloc_topology_t` đọc-chỉ ở cấp tiến trình.

* **Real-World Impact:** Mỗi lần pin 1 luồng OpenMP hoặc cấp phát/giải phóng 1 buffer NUMA khi bật `hwloc` sẽ tốn hàng chục mili-giây quét lại toàn bộ cây phần cứng hệ điều hành.

* **Reproduction Steps:** Biên dịch với `ENABLE_HWLOC=1` và đo thời gian gọi `pin_openmp_team()` hoặc `alloc_numa_aligned()`/`free_numa_aligned()` lặp lại.

#### `[MED-05]` Nút `Clear History` không đặt lại các thẻ KPI hiệu năng và bộ nhớ

* **Severity & Category:** Medium · UI/UX State Synchronization

* **Exact Location:** `ui/web/index.html:1406-1423` (`renderAllStaticAndTables`)

* **Evidence:**

  ```
  // ui/web/index.html:1406
  if (state.history.length > 0) {
    ...
    $('kpiPeakGflops').textContent = `${fmt(bestGf.gflops, 2)}`;
    $('kpiMaxSpeedup').textContent = ...
    $('memWsVal').textContent = fmtBytes(lastWs);
    $('memBwVal').textContent = `${fmt(bestBw, 2)} GB/s`;
  }
  // Không có nhánh else để reset về "--" khi state.history rỗng!
  
  ```

* **Root Cause:** Thiếu nhánh `else` khi `state.history.length === 0`.

* **Real-World Impact:** Sau khi người dùng bấm **Clear History**, bảng lịch sử trống nhưng các thẻ KPI trên **Command Center** và **Memory Intelligence** vẫn hiển thị số liệu cũ (stale data) như thể vẫn còn phiên đo đang tồn tại.

* **Reproduction Steps:** Import 1 tệp CSV ở Benchmark Lab → kiểm tra `Peak Measured GFLOPS` trên Command Center → bấm **Clear History** → quay lại Command Center: số GFLOPS cũ vẫn còn nguyên.

#### `[MED-06]` Nuốt lỗi mất kết nối backend và thiếu `try/catch` ở toàn bộ hành động `apiPost`

* **Severity & Category:** Medium · UI/UX Error States & Frontend Reliability

* **Exact Location:** `ui/web/index.html:1190-1201, 1269-1271, 1938-2160`

* **Evidence:**

  * `pollTelemetryNow()` (`dòng 1269-1271`): `catch (e) { state.pollIntervalMs = 2000; }` — không đổi trạng thái `topEngineState` hay `topPollText` sang `DISCONNECTED`/`OFFLINE`.

  * `runSimdBenchmark()` (`dòng 2075-2081`): đặt `$('btnRunSimd').disabled = true;` rồi gọi `await apiPost(...)` không có `try/finally`. Nếu server tắt hoặc trả lỗi không phải JSON, `r.json()` ném ngoại lệ chưa bắt (unhandled rejection) và nút `btnRunSimd` bị vô hiệu hóa vĩnh viễn cho tới khi tải lại trang. Toàn bộ `runCalibration`, `startBenchmark`, `runMatrixLab`, `runBlasLab`, `runReliabilitySuite`, `inspectPlan`, `saveRuntimeConfig` đều thiếu `try/catch`.

* **Root Cause:** Không có trạng thái `connected` trong `state` và không bọc các lời gọi bất đồng bộ bằng `try/catch/finally`.

* **Real-World Impact:** Khi `nvxk_workbench` bị dừng hoặc gặp sự cố, giao diện vẫn báo chấm xanh `IDLE` + `LIVE 2000ms` đánh lừa người dùng; các nút bấm bị im lặng hoặc kẹt disabled.

* **Reproduction Steps:** Mở Web UI, tắt tiến trình `nvxk_workbench`, quan sát thanh topbar (vẫn hiện `IDLE` + `LIVE`) và bấm **Run 12-Kernel SIMD Benchmark** (nút bị khóa vĩnh viễn, console báo Unhandled Promise Rejection).

#### `[MED-07]` Bố cục Responsive bị vỡ và tràn ngang trên màn hình hẹp (`<= 640px`)

* **Severity & Category:** Medium · UI/UX Responsive Design

* **Exact Location:** `ui/web/index.html:70, 73-89, 161-164, 265, 295`

* **Evidence:**

  * `.shell` (`dòng 70, 162`): chỉ thu gọn sidebar từ `224px` xuống `184px` tại `max-width: 860px`, không chuyển sang thanh điều hướng ngang hoặc chế độ thu gọn trên màn hình nhỏ (`<=640px` / `390px`), khiến vùng nội dung chính chỉ còn \~206px.

  * `.topbar` (`dòng 73-89`): `.top-right` có `flex-shrink: 0` với 5 phần tử (`IDLE`, `LIVE 1000ms`, `Pause Monitor`, `Calibrate HW`, `Light`) và `.brand-title` có `white-space: nowrap` — chắc chắn tràn ra ngoài khung nhìn ở độ rộng `< 780px`.

  * `.mem-pipe` (`dòng 265`): cố định `grid-template-columns: repeat(5, minmax(0, 1fr))` không có `@media` breakpoint.

* **Root Cause:** Thiếu các breakpoint responsive cho màn hình tablet dọc và mobile, cũng như cho pipeline 5 cột và dòng log 3 cột.

* **Real-World Impact:** Không thể sử dụng thanh công cụ trên cùng và các thẻ Memory Hierarchy bị bóp méo chữ trên màn hình nhỏ hoặc cửa sổ chia đôi nửa màn hình (split-screen 680px).

* **Reproduction Steps:** Thu hẹp cửa sổ trình duyệt xuống 700px hoặc 390px và kiểm tra `.topbar` cùng trang **Memory Intelligence**.

#### `[MED-08]` Biểu đồ `drawScalingChart` trộn lẫn các kích thước/độ chính xác khác nhau và tràn chú giải

* **Severity & Category:** Medium · UI/UX Data Visualization

* **Exact Location:** `ui/web/index.html:1772-1813`

* **Evidence:**

  ```
  // ui/web/index.html:1775-1779
  for (const r of rows) {
    threadsSet.add(r.threads_used);
    if (!byBackend[r.backend]) byBackend[r.backend] = {};
    byBackend[r.backend][r.threads_used] = r.gflops; // ghi đè mọi shape/precision cùng backend+threads!
  }
  ...
  ctx.fillText('● ' + bk, pad.l + bi * 86, 12); // tràn ngang nếu > 5 backend
  
  ```

* **Root Cause:** Gom nhóm chỉ theo `(backend, threads_used)` trên toàn bộ `state.history` mà không lọc theo `session_name` hoặc `(M, K, N, precision)`.

* **Real-World Impact:** Nếu lịch sử có cả phiên 256³ và 512³ (hoặc f32 và f64), đường cong Thread Scaling nối các điểm của hai bài toán hoàn toàn khác nhau lại thành một đường, gây diễn giải sai hoàn toàn khả năng mở rộng đa luồng. Ngoài ra khi chọn đủ 8 backend, chú giải `pad.l + bi * 86` đạt `~736px` và bị cắt mất bên phải canvas.

* **Reproduction Steps:** Chạy Benchmark Lab với 256³ (1T), sau đó chạy 512³ (4T), rồi quan sát biểu đồ **Thread Scaling**.

#### `[MED-09]` Script `bench_vs_openblas.py` không đồng bộ số luồng giữa NVXK và OpenBLAS

* **Severity & Category:** Medium · Scientific & Benchmark Methodology

* **Exact Location:** `scripts/bench_vs_openblas.py:4, 80-121`

* **Evidence:** Docstring tuyên bố `"comparing NVXK v2 ... against OpenBLAS 0.3.27 ... on identical matrices and thread counts"`, nhưng mã nguồn không thiết lập `OPENBLAS_NUM_THREADS` / `OMP_NUM_THREADS` (hoặc `threadpoolctl`), đồng thời gọi `lib.nvxk_sgemm` (chế độ `Auto` tự đổi số luồng theo kích thước) đối đầu trực tiếp với `np.matmul` (chạy theo số luồng mặc định của OpenBLAS).

* **Root Cause:** Thiếu kiểm soát biến môi trường luồng và không dùng `nvxk_sgemm_manual` để ép cùng số luồng khi so sánh 1-1.

* **Real-World Impact:** Số liệu trong `results/nvxk_vs_openblas.csv` có nguy cơ so sánh số luồng không tương đương (ví dụ NVXK 1T vs OpenBLAS 4T ở 128³, hoặc NVXK 4T vs OpenBLAS 8T ở 1024³).

* **Reproduction Steps:** Đọc `scripts/bench_vs_openblas.py:80-121` và kiểm tra giá trị `nvxk_threads` so với số luồng thực tế của NumPy/OpenBLAS.

#### `[MED-10]` `import_csv_results` gán cứng dữ liệu giả cho `precision`, `sample_count` và `validation.passed`

* **Severity & Category:** Medium · Scientific Integrity / Data Fidelity

* **Exact Location:** `benchmark/runner/workbench_engine.cpp:843, 858-864`

* **Evidence:**

  ```
  r.precision = "f32";
  ...
  r.validation.executed = true;
  r.validation.passed = true; // luôn true bất kể cols[14] là gì!
  r.validation.max_rel_error = std::stod(cols[14]);
  r.sample_count = 7;
  r.total_calls = 7;
  
  ```

* **Root Cause:** Giả định mọi tệp CSV trong `results/` đều có đúng định dạng `nvxk` f32 với 7 lần chạy và đã pass. Thực tế trong `results/` có nhiều tệp CSV khác cấu trúc (`nvxk_vs_openblas.csv`, `memory_budget_tradeoff.csv`, `unified_bench.csv`, `v5_unified_bench.csv`, `v3_blas_generalized.csv`), khi người dùng chọn các tệp này ở dropdown `Import CSV` sẽ bị bỏ qua (`imported: 0`) hoặc parse lệch cột.

* **Real-World Impact:** Không nhập được nhiều tệp CSV có sẵn trong `results/` và gán nhãn `PASS` giả cho dữ liệu nhập không rõ nguồn kiểm định.

* **Reproduction Steps:** Trong Benchmark Lab, chọn `v5_unified_bench.csv` hoặc `nvxk_vs_openblas.csv` ở dropdown và bấm **Import CSV**: trả về `Đã nhập 0 dòng`.

#### `[MED-11]` Lỗ hổng thoát ký tự HTML (`escHtml`) và xuất CSV không bọc dấu ngoặc kép

* **Severity & Category:** Medium · Security & Data Export Hygiene

* **Exact Location:** `ui/web/index.html:1155-1157, 1300, 1429`, `benchmark/reports/report_exporter.cpp:101-115`

* **Evidence:**

  * `escHtml(s)` chỉ thay `&`, `<`, `>` — bỏ sót `"` và `'`, trong khi được nhúng trực tiếp vào thuộc tính `<option value="${escHtml(f)}">` (`dòng 1300`).

  * `export_report_csv()` ghi thẳng `r.session_name`, `r.function_name`, `r.backend` nối bằng dấu phẩy mà không áp dụng chuẩn RFC 4180 (bọc `"..."` và thoát `""`).

* **Root Cause:** Hàm escape chưa đầy đủ cho ngữ cảnh HTML attribute và CSV.

* **Real-World Impact:** Tên tệp trong `results/` chứa dấu `"` có thể phá vỡ thẻ `<option>` (DOM XSS cục bộ); tên phiên chứa dấu phẩy sẽ làm lệch cột tệp CSV xuất ra.

* **Reproduction Steps:** Tạo tệp `results/test"x.csv` và gọi `/api/results/files` trên Web UI.

#### `[MED-12]` `LayerNormF32` chia cho `0` sinh `NaN` khi `eps == 0` và thiếu tích lũy độ chính xác kép

* **Severity & Category:** Medium · Numerical Accuracy & Edge Cases

* **Exact Location:** `src/backends/highway/nvxk_highway_kernels-inl.h:265-284`

* **Evidence:**

  ```
  const float mean = SumImpl(x, n) / static_cast<float>(n);
  ...
  const float inv_std = 1.0f / std::sqrt(var_sum / static_cast<float>(n) + eps);
  
  ```

* **Root Cause:** Không bảo vệ trường hợp `var_sum == 0 && eps == 0` (`0 * Inf = NaN`), và dùng `float` (24-bit mantissa) để cộng dồn `mean` và `var_sum` (khác với nhánh Scalar tại `nvxk_highway_backend.cpp:379-388` vốn tích lũy bằng `double`).

* **Real-World Impact:** Với vector hằng số và `eps = 0`, kết quả là toàn bộ `NaN`; với vector dài có giá trị nền lớn (ví dụ `1e5 + noise`), tích lũy `float` bị mất độ chính xác nặng (catastrophic cancellation).

* **Reproduction Steps:** Gọi `nvxk::simd::layernorm(x, y, 1024, 0.0f, nullptr, nullptr, BackendKind::Highway)` với `x` toàn `1.0f`.

### LOW

#### `[LOW-01]` Các bất nhất UI/UX nhỏ: đồng bộ nút, nhãn nền tảng cứng, tham số bị khóa cứng và footprint mặc định

* **Severity & Category:** Low · UI/UX Consistency & Polish

* **Exact Location:** `ui/web/index.html:433, 545, 570, 1204-1209, 1344-1353, 1522, 2014, 2041, 2061`

* **Evidence:**

  1. `toggleMonitoring()` (`1204-1209`) chỉ cập nhật `btnPauseMonitor` ở topbar, quên cập nhật `btnMonPause` ở Live Monitor (`545`).

  2. `monThreadInfo` (`570`) ghi cứng `"OS /proc/stat"` ngay cả khi chạy trên Windows (`GetSystemTimes`).

  3. `sideVersion` (`433`) ghi cứng `"Core v3.0.0 / Unified v5.0.0"`, không đọc từ `st.version` / `st.unified_version`.

  4. `renderMemoryPipeline()` (`1522`) gán giả `footprint = 256 * 256 * 3 * 4` (768 KiB) khi `state.history` rỗng, khiến trang Memory Intelligence hiển thị trạng thái `L3-resident` giả dù chưa chạy workload nào.

  5. `runMatrixLab` (`2014`) khóa cứng `threads: 2`; `runBlasLab` (`2041`) khóa cứng `precision: 'f32'` (không cho chọn `f64` dù backend hỗ trợ); `runReliabilitySuite` (`2061`) khóa cứng `precision: 'f32', backend: 'auto_asm', seed: 42`.

  6. `updateLiveIndicators` (`1344-1353`) chia cho `1048576`/`1073741824` (nhị phân) nhưng gắn nhãn `MB`/`GB`, trong khi `fmtBytes` (`1142-1144`) dùng `GiB`/`MiB`/`KiB`.

  7. `run_matrix_lab_operation` cho `vector_add` (`nvxk_adapter.cpp:364-435`) bỏ qua trường `backend` người dùng chọn và luôn gọi `vector_add_avx2`.

* **Root Cause:** Các chi tiết hoàn thiện giao diện bị bỏ sót khi chuyển từ bản cũ sang v5.0.

* **Real-World Impact:** Giảm tính chuyên nghiệp và độ tin cậy khi trình diễn trực tiếp trước hội đồng.

* **Reproduction Steps:** Mở lần lượt các trang Live Monitor, Matrix & Reliability, Memory Intelligence và kiểm tra các nhãn/điều khiển nêu trên.

#### `[LOW-02]` Nội dung gợi ý của `InsightsEngine` tham chiếu tên tab cũ và biểu đồ không tồn tại trên Web UI

* **Severity & Category:** Low · UI ↔ Backend Consistency

* **Exact Location:** `benchmark/insights/insights_engine.cpp:50, 72, 101, 161, 202`

* **Evidence:**

  * Dòng 101: `"Open Numerical Reliability tab to inspect the error heatmap..."` — Web UI không có tab `"Numerical Reliability"` (tên thật là `"Matrix & Reliability"`) và **không vẽ biểu đồ `error_heatmap`** ở bất cứ đâu (dù `http_server.cpp:149` có xuất mảng `error_heatmap`!).

  * Dòng 161: `"Inspect Memory Analysis tab"` (tên thật: `"Memory Intelligence"`).

  * Dòng 202: `"Inspect Top Functions and Kernel Analysis"` (không tồn tại trên Web UI).

  * Dòng 133 & 191: `scalar_row` lấy dòng scalar cuối cùng trong `latest_sess` mà không đối chiếu khớp `(M, K, N, precision, threads)` với `best_row`.

* **Root Cause:** `insights_engine.cpp` giữ lại văn bản từ giao diện ImGui/v4 cũ.

* **Real-World Impact:** Gợi ý điều tra trên Command Center dẫn người dùng tới các tab/biểu đồ không tồn tại.

* **Reproduction Steps:** Chạy 1 phiên benchmark và đọc cột **Engineering Insights & Bottleneck Signals** trên Command Center.

#### `[LOW-03]` Tồn đọng hệ thống Build & Vệ sinh Repository (`InstallationLog.txt`, tùy chọn chết, lệch phiên bản)

* **Severity & Category:** Low · Build System & Repository Hygiene

* **Exact Location:** `CMakeLists.txt:15, 22, 143-162`, `makefile:1, 12`, `InstallationLog.txt:1-8`

* **Evidence:**

  * `InstallationLog.txt` là log lỗi cài MSYS2 trên Windows, chứa đường dẫn cá nhân `C:\Users\PHONG\AppData\Local\Temp\WinGet\...`.

  * `CMakeLists.txt:22`: `option(NVXK_PORTABLE_BINARY ... ON)` được khai báo nhưng **không bao giờ được sử dụng** trong phần còn lại của tệp.

  * `CMakeLists.txt:143-162`: `NVXK_USE_OPENBLAS` chỉ link vào `nvxk_core`, không link vào `nvxk_shared`.

  * `makefile:1` ghi `v4.0.0` và mặc định `ENABLE_HWLOC ?= 0`, trong khi `CMakeLists.txt:2, 15` ghi `VERSION 5.0.0` và `NVXK_ENABLE_HWLOC ON`.

* **Root Cause:** Cập nhật không đồng bộ giữa `CMakeLists.txt`, `makefile` và không thêm `InstallationLog.txt` vào `.gitignore`.

* **Real-World Impact:** Lộ tên người dùng máy phát triển khi công khai mã nguồn; gây nhầm lẫn về phiên bản và hành vi mặc định giữa CMake và Make.

* **Reproduction Steps:** Kiểm tra trực tiếp nội dung `InstallationLog.txt`, `CMakeLists.txt:22` và `makefile:1`.

## 5. UI/UX Deep-Dive Matrix (Kiểm toán Toàn bộ 11 Màn hình)

### Phân loại Nguồn Dữ liệu Hiển thị trên Web UI

| Loại dữ liệu | Các thành phần cụ thể | 
| ----- | ----- | 
| **Real Data (Dữ liệu thật từ Backend/OS)** | CPU % tổng & từng nhân (`/proc/stat`, `GetSystemTimes`), Process RSS/Peak RSS, System RAM, CPUID/XGETBV/Cache L1–L3, kết quả đo GEMM & 12 kernel Highway SIMD, kế hoạch `XK_plan_gemm`, log sự kiện, kết quả Matrix Lab & 7-Shape Suite. | 
| **Static Data (Dữ liệu tĩnh)** | 18 bài viết trong Knowledge Center (`KB_ARTICLES`), phiên bản ở sidebar footer (`sideVersion`), nhãn `"OS /proc/stat"` (`monThreadInfo`), mô tả Adaptive UI ở tab Config. | 
| **Fallback / Synthetic Default (Dữ liệu mặc định dễ gây hiểu nhầm)** | `footprint = 256*256*3*4` (768 KiB) trong `renderMemoryPipeline()` khi chưa chạy benchmark; `sample_count=7` & `passed=true` khi import CSV; KPI giữ số cũ sau `Clear History`. | 
| **Unavailable Data (Xử lý trung thực)** | Hardware PMU Counters (báo rõ `UNAVAILABLE`), Per-core breakdown trên Windows (fallback về CPU tổng hợp). | 

### Ma trận Đánh giá Từng Màn hình (`ui/web/index.html`)

| \# | Màn hình | Mục đích & Khả năng đọc | Vấn đề Bố cục / Trực quan / UX / Trạng thái | 
| ----- | ----- | ----- | ----- | 
| **01** | **Command Center** (`view-overview`) | Tổng quan KPI + 3 biểu đồ (Pulse, Thread Map, Perf) + Insights. Phân cấp thông tin rõ ràng. | KPI không reset sau `Clear History` (`MED-05`); không có trạng thái `OFFLINE` khi server dừng (`MED-06`); Insights dẫn tới tab cũ (`LOW-02`); `ovPerf` chỉ hiện 10 dòng cuối không lọc phiên. | 
| **02** | **Live Monitor** (`view-monitor`) | Quan sát sóng đa kênh (CPU %, GFLOPS, RSS) và tải từng nhân. | Nút `btnMonPause` không đổi nhãn khi bấm Pause (`LOW-01`); nhãn `"OS /proc/stat"` hardcode cả trên Windows; thiếu trục Y bên phải cho 2 kênh phụ (GFLOPS & RSS đang chuẩn hóa chung trên trục 0–100% dễ gây hiểu nhầm đơn vị). | 
| **03** | **Benchmark Lab** (`view-benchmark`) | Cấu hình đo GEMM, Scaling Sweep, bảng lịch sử, Import CSV. | Biểu đồ `cvBmScaling` trộn lẫn shape/precision và tràn chú giải khi >5 backend (`MED-08`); cột `WS KiB` hiện `0.0` cho `avx2`/`avx2_asm`/`omp` (`HIGH-08`); dropdown Import CSV liệt kê cả các tệp CSV không tương thích định dạng (`MED-10`). | 
| **04** | **Matrix & Reliability** (`view-matrix`) | Tính ma trận tùy chỉnh, Generalized BLAS v3, 7-Shape Suite. | **Lỗi nghiêm trọng:** Generalized BLAS luôn chạy `N=64` do lỗi JSON parser (`CRIT-01`); thiếu chọn `precision` cho BLAS & Reliability, thiếu chọn `backend` cho Reliability, hardcode `threads=2` cho Matrix Lab (`LOW-01`); backend có trả `error_heatmap` nhưng UI không hiển thị. | 
| **05** | **Kernel Library** (`view-kernels`) | Đo 12 kernel Google Highway SIMD vs Scalar & danh sách GEMM backends. | Nhãn trục X trên `cvSimdSpeedup` bị cắt 10 ký tự (`kernel_name.slice(0, 10)`) và xoay `-0.45 rad` dễ chạm đáy canvas; nếu API lỗi, nút `btnRunSimd` bị khóa vĩnh viễn (`MED-06`); `gemv` so sánh đa luồng vs đơn luồng (`HIGH-02`). | 
| **06** | **Performance Planner** (`view-planner`) | Truy vấn trực tiếp `XK_plan_gemm` (MC×KC×NC, AI, Roofline). | Hoạt động tốt và rõ ràng; tuy nhiên không phản ánh `RuntimeConfig` từ tab Configuration (`HIGH-01`); nút preset `Low Budget 128 KiB` đổi `plBudget` nhưng 2 preset còn lại không reset `plBudget` về 65536 KiB. | 
| **07** | **CPU Architecture** (`view-cpu`) | Topology, Cache, Calibration, bảng 5-Stage ISA Matrix. | Bảng ISA Matrix báo `AVX-512F = NO` mâu thuẫn với `ActiveTarget = AVX3_SPR` của Highway v5 (`MED-02`). | 
| **08** | **Memory Intelligence** (`view-memory`) | Theo dõi RSS, RAM, Workspace, Working-Set Pipeline 5 tầng. | `.mem-pipe` cố định 5 cột bị vỡ trên màn hình hẹp (`MED-07`); hiển thị footprint giả `768.0 KiB` khi chưa có phiên đo (`LOW-01`); đơn vị trộn lẫn `MB`/`GB` với `MiB`/`GiB`. | 
| **09** | **Logs & Diagnostics** (`view-logs`) | Luồng log sự kiện từ backend & trạng thái PMU. | **Thiếu ô tìm kiếm (Search)** theo từ khóa (chỉ có lọc theo Level `ALL/INFO/WARN/ERROR`); không tự động làm mới khi đang đứng ở tab Logs; `.log-row` không wrap trên màn hình nhỏ. | 
| **10** | **Configuration** (`view-config`) | Sửa `nvxk::RuntimeConfig`. | **Lỗi tích hợp:** cấu hình không tác động tới Workbench (`HIGH-01`); dropdown `cfgGemmBackend` bị trắng khi chọn `native` (`HIGH-05`); thiếu nút **Reset to Defaults** và không lưu bền vững qua lần khởi động lại server. | 
| **11** | **Knowledge Center** (`view-knowledge`) | Bách khoa toàn thư 18 bài cho người dùng cuối. | Tìm kiếm & lọc danh mục hoạt động tốt; cần thay các handler inline `onclick="selectKbCategory('${c}')"` bằng `data-*` để sạch và an toàn hơn. | 

### Đánh giá Tổng thể Accessibility & Frontend Engineering

* **Accessibility:** Thiếu hoàn toàn CSS `:focus-visible` cho điều hướng bàn phím trên `.nav-item`, `.btn`, `.kb-link`, `.kb-item`; các thẻ `<label>` trong `.field` không liên kết `for="id"` với `<input>`/`<select>`; thiếu `aria-current="page"` cho mục sidebar đang chọn và thiếu `aria-live="polite"` cho `#toastBox`.

* **Thiết kế & Màu sắc:** Giữ đúng phong cách Engineering Dashboard với nền tối sâu (`#04060A` / `#090E18`), cyan (`#00F0FF`) và dark violet (`#B829FF`), có hỗ trợ Light theme. Tuy nhiên một số chữ `--txt-mut: #546682` trên nền `--bg-sub: #0E1626` có tỷ lệ tương phản hơi thấp (\~3.1:1, dưới ngưỡng WCAG AA 4.5:1 cho cỡ chữ 10–11px).

## 6. Scientific & Benchmark Integrity Audit (Kiểm toán Tính Khoa học & Bảo vệ Hội đồng)

Mục này tổng hợp các điểm yếu về phương pháp luận thực nghiệm cần xử lý triệt để trước khi trình diễn hoặc bảo vệ trước hội đồng KHKT/chuyên môn:

1. **So sánh không cùng số luồng trên `gemv` (`HIGH-02`):** Highway `GemvF32` chạy đa luồng OpenMP (`M*K >= 65536`) trong khi Scalar baseline chạy 1 luồng — không thể gọi tỉ số này là "SIMD Speedup".

2. **Nhiễu phép đo do `std::copy` trong timer `vec_axpy` (`HIGH-03`):** Làm sai lệch cả tốc độ lẫn băng thông hiệu dụng (GB/s) của `vec_axpy`.

3. **So sánh OpenBLAS không khóa số luồng (`MED-09`):** `scripts/bench_vs_openblas.py` tuyên bố so sánh cùng số luồng nhưng không ràng buộc số luồng của OpenBLAS và để NVXK chạy `Auto`.

4. **Cột `Workspace (KiB)` báo `0.0` sai thực tế (`HIGH-08`):** Khiến `avx2`, `avx2_asm`, `blocked`, `omp` trông như không cần bộ nhớ tạm, làm sai lệch phân tích đánh đổi bộ nhớ – hiệu năng (memory-performance tradeoff).

5. **Độ đo `measured_bandwidth_gbs` cho GEMM dễ gây hiểu nhầm (`benchmark/runner/workbench_engine.cpp:475-477`):** Công thức `(M*K + K*N + M*N) * elem_bytes / median_sec` chỉ là băng thông tối thiểu lý thuyết (compulsory traffic). Ở chế độ warm-cache (dữ liệu nằm trong L2/L3), con số này không phải băng thông DRAM thực đo; nên đặt tên rõ là *Effective Matrix Footprint Bandwidth* và chỉ diễn giải là DRAM bandwidth ở chế độ `--cold-cache`.

6. **Kiểm định giả ở `i32_i64` (`HIGH-07`) và `import_csv_results` (`MED-10`):** Tuyệt đối không được gắn nhãn `PASS` khi chưa thực hiện phép đối chiếu độc lập.

7. **Mâu thuẫn 5-Stage ISA Matrix với Highway AVX-512 (`MED-02`):** Cần tách rõ tầng *GEMM Core (AVX2+FMA)* và tầng *Vector/AI Highway (AVX-512 / AVX3_SPR)* trong bảng ISA để nhất quán 100% giữa Command Center và CPU Architecture.

8. **Thiếu warm-up & đo 1 lần duy nhất trong Matrix Lab / Generalized BLAS (`nvxk_adapter.cpp:488, 536, 638, 697`):** Ghi nhận rõ trên UI đây là *single-shot interactive latency*, không dùng số GFLOPS từ Matrix Lab làm số liệu benchmark chính thức.

## 7. Unknowns / Unverifiable Areas (Các hạng mục chưa thể kiểm chứng trực tiếp)

| Hạng mục | Lý do chưa thể kiểm chứng trực tiếp trong VM | Mức độ kiểm tra đã thực hiện | 
| ----- | ----- | ----- | 
| **Dựng hình trực quan trên trình duyệt (Live Visual Render)** | Headless Chromium trong container bị giới hạn sandbox nên không dựng được DOM kể cả với `file://` (trả về trang trống). | Kiểm toán tĩnh toàn bộ 2.380 dòng HTML/CSS/JS + gọi kiểm thử sống toàn bộ REST API trên `nvxk_workbench`. | 
| **Nhánh Windows (Win32 / Winsock2 / MSVC / MSYS2 UCRT64)** | Môi trường kiểm thử là Linux x86_64 (`g++ 12.2.0`), không có toolchain MSVC/MinGW hay kernel Windows. | Kiểm toán tĩnh các nhánh `#ifdef _WIN32` trong `http_server.cpp`, `main.cpp`, `cpu_diagnostics.cpp`, `nvxk_hw.cpp`, `nvxk_workspace.cpp`, `nvxk_topology.cpp`. | 
| **Backend tùy chọn BLIS (`NVXK_ENABLE_BLIS=ON`) & `libhwloc` (`NVXK_ENABLE_HWLOC=ON`)** | Hệ thống VM không cài đặt sẵn `libblis` và `libhwloc`, và không có kết nối internet để cài thêm gói. | Kiểm toán tĩnh `nvxk_blis_backend.cpp`, `nvxk_topology.cpp`, `CMakeLists.txt`, `cmake/FindBLIS.cmake`, `cmake/FindHWLOC.cmake`. | 
| **Đo hiệu năng thực tế trên Intel Core i7-7700 / Core i3** | VM chạy trên Intel Xeon Platinum 8481C (2 vCPUs, AVX-512), không phải phần cứng vật lý i7-7700/i3. | Đã xác nhận tính đúng đắn thuật toán, biên dịch và hành vi planner trên Xeon 2 vCPUs; các con số GFLOPS thực tế của i7-7700 cần đo lại trên máy đích. | 

## 8. Trạng thái Giai đoạn 1 (PASS 1 GATE)

* **Hoàn thành PASS 1:** Đã lập bản đồ kiến trúc thực tế, kiểm toán mã nguồn C++, kiểm toán UI/UX, kiểm toán tích hợp UI ↔ Backend và kiểm toán tính khoa học benchmark.

* **Tuân thủ giới hạn:** Không có bất kỳ tệp mã nguồn nào trong repository bị chỉnh sửa.

* **Bước tiếp theo:** Dừng tại đây và chờ lệnh **`START PASS 2`** từ người dùng để tiến hành Giai đoạn 2 (Phân tích chuyên sâu thuật toán, logic & tối ưu hiệu năng).