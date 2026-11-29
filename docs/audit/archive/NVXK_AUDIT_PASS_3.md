# NVXK — TỔNG HỢP CHIẾN LƯỢC TỐI ƯU, LỘ TRÌNH KHẮC PHỤC & CHUẨN BỊ BẢO VỆ (PASS 3)
**Phạm vi:** Cross-Pass Synthesis (Pass 1 + Pass 2), Phased Engineering Roadmap, Regression & Reproducibility Protocol, và Technical Defense Readiness  
**Trạng thái:** Hoàn tất Chu trình Kiểm toán 3 Giai đoạn (KHÔNG sửa đổi mã nguồn trong quá trình audit)

---

## 1. Tổng hợp Toàn cục (Cross-Pass Synthesis)

Qua 2 giai đoạn kiểm toán tĩnh, phân tích mã máy assembly và đo kiểm thực nghiệm trên 338 tệp của dự án NVXK, bức tranh kỹ thuật thực tế của hệ thống được xác định như sau:

- **Điểm mạnh cốt lõi (Nền tảng vững chắc):**
  - **C++ Core v3** biên dịch sạch (`-Wall -Wextra`, 0 cảnh báo), vượt qua 100% 3 bộ kiểm thử và ASan/UBSan. Microkernel `micro_6x16_full_asm_f32` đạt **0 register spill**, đẩy hiệu năng thực đo trên 2 nhân Xeon 8481C lên **173–185 GFLOPS** (FP32) và **90 GFLOPS** (FP64), với sai số tương đối $\le 1.36 \times 10^{-5}$.
  - **Zero-Pack Thin-M** (`M <= 4`) đạt **62.83 GFLOPS** (`4×1024×1024`, nhanh hơn BLIS packing **3.43×** với 0 KiB workspace); **Google Highway v5** đạt **22.6×** trên `gelu` và **10.3×** trên `softmax` nhờ `HWY_DYNAMIC_DISPATCH`.
  - **Kiến trúc Web UI offline-first** (`ui/web/index.html`, 0 CDN, Canvas 2D hướng sự kiện, phong cách cyan/dark-purple) có hướng tiếp cận đúng đắn cho Engineering Dashboard.

- **4 Nhóm Nguyên nhân Gốc (Root-Cause Clusters) cần xử lý triệt để:**
  1. **Độ tin cậy tầng Server & Concurrency (`CRIT-01`, `CRIT-02`, `CRIT-03`, `HIGH-04`, `HIGH-06`, `MED-01`, `MED-03`):** Parser JSON tìm chuỗi thô làm sai `N=64` ở `/api/matrix_lab/blas`; self-deadlock `state_mutex_` khi `worker_loop` gặp ngoại lệ; luồng `.detach()` gây Use-After-Free và `SIGTERM` treo ở `accept()`; thiếu bảo vệ `SIGPIPE`; thiếu khóa loại trừ giữa các tác vụ tính toán.
  2. **Đứt gãy Tích hợp v3 ↔ v5 (`HIGH-01`, `HIGH-05`, `MED-02`, `LOW-02`):** `WorkbenchEngine` chạy đường v3 độc lập nên toàn bộ tab **Configuration** (`nvxk::RuntimeConfig`) bị bỏ qua; dropdown `"native"` lệch chuỗi `"nvxk-native"`; bảng 5-Stage ISA Matrix còn ghi nhận kiến trúc v2 (phủ nhận AVX-512F dù Highway v5 đang chạy `AVX3_SPR`); `InsightsEngine` trỏ sang tên tab và biểu đồ không tồn tại.
  3. **Bốn Điểm nghẽn Hiệu năng Lớn đã Chứng minh Thực nghiệm (Pass 2):**
     - Hiệu chuẩn `omp_fork_overhead_us` bằng mean bị nhiễu vọt lên `1475.3 µs` → Planner chọn sai 1T ở `512³`, **mất 47% hiệu năng**.
     - `XK_gemm_blas` cấp phát staging copy toàn ma trận + chuyển vị scalar → `TT α=1.5, β=0.5` tụt từ `171.61` xuống `63.62 GFLOPS` (**mất 62.9%**).
     - Thiếu **Thin-N** (`N <= 4`) → `1024×1024×4` chỉ đạt `13.89 GFLOPS` (**chậm gấp 4.52×** so với `4×1024×1024`); `thin_m_strip_f32` tràn 146 stack spills.
     - Thiếu `prefetcht0` thật trong ASM `6×16`, `pack_a_panel_6_f64` thuần scalar, và `hwloc_topology_load()` lặp lại mỗi lần pin/alloc.
  4. **Lỗ hổng Tính khoa học & Hoàn thiện UI/UX (`HIGH-02`, `HIGH-03`, `HIGH-07`, `HIGH-08`, `MED-05..12`, `LOW-01`, `LOW-03`):** So sánh `gemv` đa luồng vs đơn luồng; `std::copy` nằm trong timer `vec_axpy`; `workspace_bytes = 0` giả cho `avx2`/`omp`; `i32_i64` và `import_csv` tự báo `PASS`; `bench_vs_openblas.py` không khóa số luồng; UI thiếu trạng thái `OFFLINE`, không reset KPI sau `Clear History`, vỡ bố cục mobile, thiếu ô tìm kiếm Logs và thiếu `focus-visible`/ARIA.

---

## 2. Lộ trình Triển khai Sửa lỗi & Tối ưu Theo Đợt (Phased Action Plan)

Tất cả các thay đổi dưới đây **bảo toàn 100% chữ ký API công khai (`nvxk.h`, `nvxk_c.h`, `nvxk/unified.hpp`)**, không thêm dependency ngoài bắt buộc, và không đánh đổi correctness lấy speed.

### Wave 1 — An toàn Hệ thống, Concurrency & Tính Đúng đắn (Ưu tiên P0 — Bắt buộc trước mọi bước khác)
| Mã việc | Tệp đích | Hành động kỹ thuật cụ thể | Tiêu chí kiểm chứng |
| :--- | :--- | :--- | :--- |
| **W1.1** | `ui/server/http_server.cpp` | Thay các hàm `json_get_*` bằng bộ phân tích JSON đệ quy nhẹ (tokenizer đúng chuẩn RFC 8259, phân biệt rõ key vs value, xử lý escape `\"`, `null`, mảng lồng nhau). Thống nhất `/api/matrix_lab/blas` trả thêm `"ok": r.success` song song `"success"` để tương thích ngược. | `POST /api/matrix_lab/blas` với `trans_a:"N", N:32` trả đúng `"N":32`; test fuzz JSON `null`/escape đều pass. |
| **W1.2** | `benchmark/runner/workbench_engine.cpp` | Trong khối `catch` của `worker_loop` (`dòng 537-544`), mở khóa `state_mutex_` trước khi gọi `add_log()` (hoặc ghi thẳng vào `logs_` trong cùng lock). | Test unit mô phỏng exception trong `worker_loop` không gây deadlock; server vẫn trả lời `/api/state`. |
| **W1.3** | `ui/server/http_server.hpp`, `http_server.cpp`, `main.cpp` | Loại bỏ `.detach()`: chuyển sang thread pool giới hạn (ví dụ 8–16 worker) hoặc danh sách luồng có `join()` trong `stop()`/`~WorkbenchHttpServer()`. Dùng `volatile sig_atomic_t g_stop_flag` trong `signal_handler` + `poll()`/`select()` timeout 200 ms trước `accept()`. Bật `SIGPIPE -> SIG_IGN` / `MSG_NOSIGNAL` và đặt `SO_RCVTIMEO`/`SO_SNDTIMEO = 5s`. | Gửi `SIGTERM` trên Linux tiến trình thoát sạch trong `< 0.5s` dưới ASan/UBSan với 0 Use-After-Free; ngắt kết nối đột ngột không làm sập server. |
| **W1.4** | `benchmark/runner/workbench_engine.hpp`, `.cpp`, `http_server.cpp` | Bổ sung `std::atomic<bool> busy_` (hoặc `std::mutex exec_mutex_`) dùng chung cho `start_benchmark`, `run_calibration`, `run_matrix_lab`, `run_generalized_gemm_lab`, `run_reliability_suite`, `run_simd_benchmark`. | Gọi đồng thời `/api/matrix_lab/blas` hoặc `/api/calibrate` khi benchmark đang chạy đều trả `409 Conflict`. |
| **W1.5** | `diagnostics/cpu/cpu_diagnostics.cpp` | Kiểm tra `cur >= prev` và `d_idle <= d_total` trước mọi phép trừ `uint64_t`/`ULONGLONG`; kẹp `cpu_util_percent` trong `[0.0, 100.0]`. | Không bao giờ xảy ra wrap-around `1e18%` khi `/proc/stat` dao động. |
| **W1.6** | `adapters/core_adapter/nvxk_adapter.cpp`, `nvxk_highway_kernels-inl.h` | Thực thi đối chiếu độc lập thật cho `i32_i64` (tính `C_ref` bằng `__int128` hoặc vòng lặp `int64_t` độc lập); trong `LayerNormF32`, bảo vệ `var + eps <= 0` (trả 0 thay vì `NaN`) và tích lũy `mean`/`var` bằng `double` hoặc 2-pass dịch tâm. | Test `LayerNormF32` với mảng hằng số + `eps=0` trả 0 hữu hạn; test `i32_i64` phát hiện được lỗi nếu cố tình làm sai `C`. |

### Wave 2 — Đồng bộ UI ↔ Backend & Nâng cấp Engineering Dashboard (Ưu tiên P1)
| Mã việc | Tệp đích | Hành động kỹ thuật cụ thể | Tiêu chí kiểm chứng |
| :--- | :--- | :--- | :--- |
| **W2.1** | `benchmark/runner/workbench_engine.cpp`, `adapters/core_adapter/nvxk_adapter.cpp` | Đọc `nvxk::get_runtime_config()` trong Planner/Benchmark/Matrix Lab khi người dùng chọn chế độ mặc định/auto: áp dụng `max_threads` (nếu `>0`), `memory_budget_bytes`, `enable_hwloc_affinity` (`pin_openmp_team`), `gemm_backend` (`scalar`/`blis`/`native`/`auto`) và `enable_trace`. | Đổi `GEMM Backend Policy = scalar` hoặc `Max Threads = 1` ở tab Configuration phản ánh tức thời trên Planner & Benchmark Lab. |
| **W2.2** | `ui/web/index.html` | Sửa `<option value="nvxk-native">nvxk-native</option>` trong `#cfgGemmBackend`; thêm nhánh `else` reset toàn bộ KPI về `--` khi `state.history.length === 0`; thêm trạng thái `OFFLINE` (chấm đỏ) khi `pollTelemetryNow()` thất bại; bọc toàn bộ `apiPost`/`apiGet` bằng `try/catch/finally` (luôn mở khóa `btnRunSimd`); đồng bộ nhãn `btnMonPause`. | `Clear History` xóa sạch KPI cũ; tắt server sau 1–2s topbar hiện `OFFLINE`; nút không bao giờ kẹt disabled. |
| **W2.3** | `ui/web/index.html`, `diagnostics/cpu/cpu_diagnostics.cpp`, `insights_engine.cpp` | Cập nhật 5-Stage ISA Matrix tách rõ `AVX-512F (Highway Vector/AI)` khỏi `AVX2+FMA (GEMM Core)`; đồng bộ tên tab trong `insights_engine.cpp` (`Matrix & Reliability`, `Memory Intelligence`, `Benchmark Lab`) và vẽ thêm **Error Heatmap 16×16** từ trường `error_heatmap` có sẵn của API! | Command Center, CPU Architecture và Insights nhất quán 100%; người dùng xem được trực quan Error Heatmap sau khi chạy Validation. |
| **W2.4** | `ui/web/index.html`, `report_exporter.cpp` | Sửa `drawScalingChart` lọc theo phiên gần nhất + cùng `(M,K,N,precision)` và tự động xuống dòng chú giải; bỏ footprint giả 768 KiB khi chưa có dữ liệu; thêm chọn `precision`/`backend` ở BLAS & Reliability; thêm ô **Search** ở Logs; thêm responsive breakpoint `<=768px` & `<=480px` (sidebar thu gọn thành thanh nav ngang cuộn được, `.mem-pipe` 2 cột / 1 cột, `.topbar` wrap gọn); thêm `:focus-visible`, `aria-current`, `aria-live`, `<label for>`; tăng độ tương phản `--txt-mut` lên `#7B8FA8`; nâng cấp `escHtml()` thoát cả `"` và `'`; bọc dấu ngoặc kép RFC 4180 trong `export_report_csv()`. | Kiểm tra sạch trên 1920×1080, 1366×768, 720px, 390×844 (0 tràn ngang); điều hướng hoàn toàn bằng phím `Tab`; CSV mở chuẩn trên Excel. |

### Wave 3 — Tối ưu Thuật toán & Chuẩn hóa Tính Khoa học Benchmark (Ưu tiên P1–P2)
| Mã việc | Tệp đích | Hành động kỹ thuật cụ thể | Mức cải thiện kỳ vọng (có căn cứ) |
| :--- | :--- | :--- | :--- |
| **W3.1** | `src/nvxk_hw.cpp`, `src/nvxk_planner.cpp` | Đo `omp_fork_overhead_us` và `omp_barrier_overhead_us` bằng **median của 9 batch** (mỗi batch 8 lần lặp) + kẹp trần `[1.0, 250.0] µs`. Điều chỉnh ngưỡng đa luồng Auto từ `1.25×` xuống `1.15×` cho CPU 2 nhân. | Loại bỏ hoàn toàn hiện tượng chọn nhầm 1T ở `512³` (khôi phục **+80% GFLOPS** khi calibrated). |
| **W3.2** | `src/nvxk_api.cpp`, `src/nvxk_kernels_avx2.cpp` | Tích hợp `(row_stride, col_stride)` trực tiếp vào `pack_a_panel` / `pack_b_slab` và hợp nhất `alpha/beta/ldc` vào epilogue của microkernel để loại bỏ cấp phát `a_buf`/`b_buf`/`c_buf` trong `XK_gemm_blas`. | Khôi phục **+60% đến +160% GFLOPS** cho `TN/NT/TT` (`63.6 → ~165 GFLOPS` ở `512³`), giảm RAM phụ về 0. |
| **W3.3** | `src/nvxk_kernels_avx2.cpp`, `src/nvxk_planner.cpp` | Bổ sung kernel **Zero-Pack Thin-N (`N <= 4`)** song song trục `M`; đổi nhánh `M = 4` trong `thin_m_strip_f32` sang `4×16` + unroll 2×K để triệt tiêu 146 stack spills. | Tăng **3×–4.5×** cho `1024×1024×4` (`13.9 → ~50–60 GFLOPS`) với 0 KiB workspace. |
| **W3.4** | `src/nvxk_kernels_avx2.cpp`, `src/nvxk_api.cpp` | Thêm lệnh `prefetcht0` thật vào `micro_6x16_full_asm_f32`; vector hóa `pack_a_panel_6_f64` bằng AVX2 và bổ sung microkernel ASM `6×8` cho FP64; dùng `_mm256_maskstore_ps` ở `micro_6x16_edge_f32`; để `XK_gemm_avx2`/`omp` lấy `(MC,KC,NC)` từ `XK_plan_gemm`. | Tăng **+5%–15%** trên `f64`, cold-cache `512³+` và kích thước lẻ (`63×65×67`). |
| **W3.5** | `benchmark/runner/workbench_engine.cpp`, `benchmarks/main.cpp`, `scripts/bench_vs_openblas.py` | Sửa công bằng `gemv` trong SIMD benchmark (so sánh 1T Highway vs 1T Scalar, hoặc tách rõ nhãn `GEMV 1T` và `GEMV MT`); tách `std::copy` ra khỏi timer `vec_axpy` (reset trước mỗi sample ngoài vùng đo); tính và hiển thị đúng `workspace_bytes` cho `avx2`/`avx2_asm`/`blocked`/`omp`; khóa `OPENBLAS_NUM_THREADS` khớp `nvxk_sgemm_manual` trong `bench_vs_openblas.py`; bỏ hardcode `passed=true` khi `import_csv_results`. | Đạt chuẩn khoa học 100%, không còn lỗ hổng phương pháp luận nào để bị bắt bẻ khi bảo vệ. |
| **W3.6** | `src/topology/nvxk_topology.cpp`, `src/backends/blis/nvxk_blis_backend.cpp` | Cache duy nhất 1 handle `hwloc_topology_t` (bảo vệ bằng `std::once_flag` / hủy khi thoát), kiểm tra `os_id < CPU_SETSIZE`, và bảo vệ `bli_thread_set_num_threads` (hoặc dùng `rntm_t` cục bộ của BLIS). | Loại bỏ chi phí hàng chục ms mỗi lần pin/alloc NUMA và loại bỏ data race trên BLIS. |

### Wave 4 — Vệ sinh Repository & Đồng bộ Build/Docs (Ưu tiên P3)
- Xóa `InstallationLog.txt` khỏi repository và bổ sung vào `.gitignore`.
- Đồng bộ `makefile` lên `v5.0.0`, xử lý hoặc bỏ tùy chọn chết `NVXK_PORTABLE_BINARY` trong `CMakeLists.txt`, bổ sung link `NVXK_USE_OPENBLAS` cho `nvxk_shared`.
- Hợp nhất các tệp tài liệu trùng lặp trong `docs/` (chỉ giữ 1 bản chuẩn duy nhất cho API, Installation, Testing, Troubleshooting, User Manual và chuyển các báo cáo audit lịch sử vào 1 thư mục lưu trữ rõ ràng).

---

## 3. Giao thức Kiểm chứng, Chống Hồi quy & Tái lập Benchmark

Mỗi đợt triển khai (Wave 1–4) chỉ được coi là hoàn tất khi vượt qua đầy đủ 4 cổng kiểm tra sau:

1. **Cổng Đúng đắn & An toàn Bộ nhớ (C++ CI Gate):**
   - Biên dịch sạch với `-Wall -Wextra -Werror` trên GCC và Clang (và `/W4` trên MSVC nếu có).
   - Chạy `nvxk-test`, `nvxk-unified-test`, `workbench-test` cả bản Release (`-O3`) lẫn bản ASan + UBSan (`-fsanitize=address,undefined`).
   - Bổ sung 6 test hồi quy mới ứng với các lỗi Pass 1–2: (1) `/api/matrix_lab/blas` với `trans_a:"N", N:32`; (2) `SIGTERM` thoát sạch `< 1s`; (3) `worker_loop` exception không deadlock; (4) `i32_i64` validation thật; (5) `LayerNormF32` với mảng hằng + `eps=0`; (6) `POST /api/config` ảnh hưởng thật tới `XK_plan_gemm` / Benchmark.
2. **Cổng Đối chứng Hiệu năng Trước–Sau (Before/After Benchmark Gate):**
   - Đo trên cùng một máy, cắm nguồn, Power Plan = High Performance, bật **Measurement Mode**, tối thiểu `runs >= 9`, ghi nhận đủ **Median, IQR/StdDev, P95, MaxRelErr, Workspace KiB**.
   - Bắt buộc đo cả 2 chế độ **Warm-Cache** và **Cold-Cache** cho `256³`, `512³`, `1024³`, `4×1024×1024`, `1024×1024×4`, `63×65×67` và `XK_gemm_blas (NN/TN/NT/TT)`.
   - Chỉ công bố tối ưu thành công khi mức tăng Median vượt quá $2 \times \text{StdDev}_{\text{combined}}$ và `MaxRelErr` giữ nguyên trong ngưỡng IEEE-754.
3. **Cổng Kiểm thử Giao diện (UI/UX Gate):**
   - Kiểm tra trực tiếp trên trình duyệt thật (Chrome/Edge/Firefox) ở 4 khung hình (`1920×1080`, `1366×768`, `720×800`, `390×844`), cả Dark và Light theme, 0 lỗi console, kiểm tra kịch bản ngắt kết nối máy chủ giữa chừng và `Clear History`.

---

## 4. Chuẩn bị Bảo vệ Trước Hội đồng Chuyên môn / KHKT (Defense Q&A)

| Câu hỏi Phản biện Dự kiến từ Hội đồng | Điểm yếu hiện tại nếu chưa sửa | Câu trả lời Khoa học & Trung thực (sau khi hoàn tất Wave 1–3) |
| :--- | :--- | :--- |
| *"Vì sao NVXK không viết thẳng AVX-512 cho GEMM mà chỉ viết AVX2+FMA?"* | Bảng ISA Matrix hiện phủ nhận AVX-512F dù Highway đang chạy `AVX3_SPR` (`MED-02`). | NVXK chủ đích phân tầng rõ: **GEMM Core** nhắm tới AVX2+FMA để tối ưu tính khả chuyển và parity trên CPU phổ thông (Core i3/i5/i7 từ Haswell trở lên), trong khi tầng **Vector/AI (12 kernel)** dùng **Google Highway `HWY_DYNAMIC_DISPATCH`** để tự động mở rộng lên AVX-512 (`AVX3_SPR`, 16 lanes `f32`) khi phần cứng hỗ trợ. |
| *"Số liệu tăng tốc SIMD của các em có công bằng không, hay đang so đa luồng với đơn luồng?"* | `gemv` đang so Highway+OMP đa luồng với Scalar 1 luồng (`HIGH-02`), và `vec_axpy` dính `std::copy` trong timer (`HIGH-03`). | Toàn bộ 12 kernel SIMD được đo cùng điều kiện 1 luồng (và tách riêng dòng `GEMV MT+OMP` khi bật đa luồng), warm-up + lặp thích ứng $\ge 15$ ms, reset buffer ngoài vùng bấm giờ, và đối chiếu sai số tuyệt đối/tương đối với bản Scalar chuẩn. |
| *"So sánh với OpenBLAS có công bằng về số luồng và bố cục bộ nhớ không?"* | `bench_vs_openblas.py` chưa khóa `OPENBLAS_NUM_THREADS` (`MED-09`). | Đã khóa chặt `OPENBLAS_NUM_THREADS = OMP_NUM_THREADS = T` cho từng mốc $T \in \{1, 2, 4\}$, chạy trên cùng vùng đệm căn chỉnh 64B và cùng ma trận ngẫu nhiên cố định seed, báo cáo trung vị và độ lệch chuẩn qua 9 lần chạy. |
| *"Tại sao một ma trận lớn `512³` sau khi Calibrate lại chạy chậm đi nếu máy có tiến trình nền?"* | `omp_fork_overhead_us` dùng mean bị vọt lên `1475 µs` (`Pass 2`). | Bộ hiệu chuẩn đo chi phí fork/barrier bằng **trung vị (median)** trên nhiều batch độc lập kèm ngưỡng lọc ngoại lai, loại bỏ nhiễu lập lịch của hệ điều hành để Planner luôn chọn đúng số luồng tối ưu. |
| *"Giao diện Web đo theo thời gian thực có làm nhiễu kết quả benchmark không?"* | Nếu tắt Measurement Mode hoặc chạy song song BLAS Lab vẫn gây nhiễu (`HIGH-06`). | Khi bật **Measurement Mode**, server tự động tạm dừng đọc `/proc/stat` và khóa độc quyền `exec_mutex_` ngăn mọi tác vụ tính toán khác chạy chồng; Canvas 2D chỉ vẽ lại theo sự kiện, không chạy vòng lặp 60fps. |

---

## 5. Kết thúc Chu trình Kiểm toán 3 Giai đoạn

Chu trình kiểm toán độc lập 3 giai đoạn đã hoàn tất đầy đủ gồm:
- **`NVXK_AUDIT_PASS_1.md`**: Kiểm toán cấu trúc, mã nguồn C++, UI/UX, tích hợp UI ↔ Backend và vệ sinh repository (26 phát hiện có bằng chứng `file:line`).
- **`NVXK_AUDIT_PASS_2.md`**: Kiểm toán chuyên sâu 7 nhóm thuật toán, mã máy assembly (`g++ -O3 -S`) và đo kiểm thực nghiệm hiệu năng.
- **`NVXK_AUDIT_PASS_3.md`**: Tổng hợp nguyên nhân gốc, lộ trình triển khai 4 Wave, giao thức kiểm chứng chống hồi quy và bộ chuẩn bị bảo vệ hội đồng.

Toàn bộ mã nguồn gốc của dự án được giữ nguyên vẹn trong suốt quá trình kiểm toán. Khi bạn muốn bắt đầu **triển khai thực tế mã nguồn** (ví dụ: áp dụng Wave 1 trước, hoặc toàn bộ Wave 1–4 kèm chạy lại test & benchmark đo kiểm trước–sau), hãy cho tôi biết phạm vi bạn muốn thực hiện.