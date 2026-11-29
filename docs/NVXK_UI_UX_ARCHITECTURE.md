# NVXK — UI/UX & Backend Integration Architecture (v5.1.0)

## 1. Triết lý Thiết kế & Bảo toàn Bản sắc
- **Phong cách:** Modern Dark Cyberpunk Medical / Vital-Signs Engineering Telemetry (`#04060A` / `#090E18`, Cyan `#00F0FF`, Dark Purple `#B829FF`, hỗ trợ chuyển đổi Light theme).
- **Zero External Dependencies:** 100% offline single-file (`ui/web/index.html`), không CDN, không framework nặng.
- **Engine Pulse Trung thực:** Mọi dạng sóng Canvas 2D chỉ cập nhật theo sự kiện dữ liệu thật từ `/api/telemetry` (`/proc/stat` trên Linux, `GetSystemTimes` trên Windows), tự động giữ nguyên nhịp khi bật **Measurement Mode**, không có animation giả hoặc dữ liệu telemetry giả.
- **Điều hướng Trực tiếp:** Không dùng hamburger menu; trên màn hình hẹp (`<=768px`) thanh sidebar tự chuyển thành thanh điều hướng ngang cuộn mượt.

## 2. Các Cải tiến UI/UX & Tích hợp Đã Triển khai (Wave 2)
1. **Kết nối Thật `RuntimeConfig` ↔ Workbench (`HIGH-01`, `HIGH-05`):**
   - Dropdown `#cfgGemmBackend` đồng bộ đúng giá trị `"nvxk-native"`.
   - Bổ sung nút **Reset Defaults** kết nối `POST /api/config/reset`.
   - Mọi thay đổi ở tab **Configuration** (`gemm_backend`, `max_threads`, `memory_budget_mb`, `enable_hwloc_affinity`) tác động trực tiếp vào **Performance Planner**, **Benchmark Lab** và **Matrix Lab**.
2. **Độ tin cậy Trạng thái & Xử lý Lỗi (`MED-05`, `MED-06`, `MED-11`):**
   - Theo dõi `state.connected`: khi server dừng, topbar chuyển ngay sang chấm đỏ `OFFLINE` / `DISCONNECTED`.
   - Bọc `try/catch/finally` cho toàn bộ thao tác `apiPost`, loại bỏ tình trạng nút `btnRunSimd` bị khóa vĩnh viễn khi mất kết nối.
   - `Clear History` đặt lại toàn bộ KPI về `--`; `renderMemoryPipeline()` hiển thị `0 B (Chưa có phiên đo)` thay vì footprint giả `768 KiB`.
   - `escHtml()` thoát đầy đủ `& < > " '` chống DOM XSS trên thuộc tính HTML.
3. **Trực quan hóa Kỹ thuật & Responsive (`MED-07`, `MED-08`, `W2.3`, `W2.4`):**
   - Bổ sung **16×16 Validation Error Heatmap Canvas** (`#cvErrHeatmap`) trên tab **Matrix & Reliability**.
   - Bổ sung bộ chọn `Precision` (`f32`/`f64`) cho Generalized BLAS và bộ chọn `Precision` + `Backend` cho 7-Shape Reliability Suite; ghi rõ nhãn `[Single-shot]` cho interactive latency.
   - `drawScalingChart` lọc theo phiên gần nhất + khớp `(M, K, N, precision)` và tự động xuống dòng chú giải.
   - Bổ sung ô **Search Logs** tìm kiếm từ khóa theo thời gian thực trên **Logs & Diagnostics**.
   - Bổ sung `:focus-visible`, `aria-current="page"`, `aria-live="polite"` và nâng độ tương phản `--txt-mut` lên `#869AB5` (đạt chuẩn WCAG AA).