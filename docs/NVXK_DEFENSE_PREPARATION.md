# NVXK — Hồ sơ Chuẩn bị Bảo vệ Hội đồng Chuyên môn / KHKT

## 1. Điểm Nhấn Kỹ thuật Đã Chứng minh Thực nghiệm
1. **Kiến trúc Phân tầng Minh bạch (v5.1.0):**
   - **GEMM Core:** AVX2+FMA 6×16 (FP32) và 6×8 (FP64) inline ASM đạt **0 register spill** + `prefetcht0`, hướng tới tính khả chuyển và parity trên Intel Core i3/i5/i7.
   - **Zero-Pack Streaming cho Ma trận Lệch:** Hỗ trợ đối xứng cả **Thin-M** (`4×1024×1024`: `64.31 GFLOPS`, 0 KiB) và **Thin-N** (`1024×1024×4`: `112.36 GFLOPS`, tăng **8.66×**, 0 KiB).
   - **Zero-Staging BLAS:** Loại bỏ hoàn toàn cấp phát staging copy toàn ma trận cho `TransA/TransB/alpha/beta`, khôi phục `TT α=1.5, β=0.5` tăng **+119% đến +140%**.
   - **Vector/AI Động:** Google Highway `HWY_DYNAMIC_DISPATCH` tự động tận dụng AVX-512 (`AVX3_SPR`, 16 lanes `f32`) khi có phần cứng.
2. **Độ tin cậy Chuẩn Production:** RFC 8259 JSON parser, bounded worker pool (0 `.detach()`, thoát `SIGTERM` trong 1 ms), `SIGPIPE` + socket timeout, khóa độc quyền tác vụ nặng (`409 Conflict`), ASan/UBSan sạch 100%.

## 2. Bộ Hỏi – Đáp Phản biện Hội đồng (Defense Q&A)

| Câu hỏi Phản biện Dự kiến | Trả lời Khoa học & Trung thực |
| :--- | :--- |
| *"Vì sao bảng ISA báo AVX-512 nhưng GEMM Core chỉ dùng AVX2+FMA?"* | NVXK phân tầng rõ ràng: GEMM Core tối ưu 256-bit AVX2+FMA để chạy tối đa hiệu năng trên CPU phổ thông (Core i7-7700/i3), trong khi 12 kernel Vector/AI dùng Google Highway `HWY_DYNAMIC_DISPATCH` tự mở rộng lên AVX-512F (`AVX3_SPR`) khi phần cứng hỗ trợ. Bảng 5-Stage ISA Matrix hiển thị rõ sự phân tách này. |
| *"Phép đo SIMD có công bằng không, có lẫn đa luồng hay copy bộ nhớ không?"* | Toàn bộ 12 kernel trong SIMD Benchmark đo công bằng 1T Highway vs 1T Scalar (`gemv_256x256_1T` khóa `max_threads=1`), `vec_axpy` đo thuần kernel không có `std::copy` trong timer, và mọi kết quả đều đối chiếu sai số tuyệt đối với Scalar reference. |
| *"Khi chạy Generalized BLAS có chuyển vị (`TN/NT/TT`) có bị tốn thêm RAM gấp 3 lần không?"* | Không. Phiên bản v5.1.0 đã tích hợp stride `(rs, cs)` và nhân `alpha` ngay trong hàm đóng gói panel `XK_Workspace`, kết hợp pre-scale `beta` tại chỗ (NaN-safe khi `beta=0`), nên **tốn 0 byte bộ nhớ staging phụ** và tăng tốc `TT` lên gấp **2.2×–2.4×**. |
| *"Làm sao đảm bảo Web UI không làm nhiễu số liệu đo benchmark?"* | Khi bật **Measurement Mode**, polling tạm dừng đọc `/proc/stat`, mọi tác vụ tính toán nặng bị khóa độc quyền qua cờ nguyên tử `busy_` (trả `409 Conflict` nếu gọi chồng), và Canvas 2D chỉ vẽ lại theo sự kiện, không chạy vòng lặp 60fps. |
| *"So sánh với OpenBLAS có công bằng về số luồng không?"* | Script `scripts/bench_vs_openblas.py` khóa chặt `OPENBLAS_NUM_THREADS = OMP_NUM_THREADS = --threads` trước khi nạp NumPy và ép `nvxk_sgemm_ex`/`nvxk_dgemm_ex` chạy đúng cùng số luồng trên cùng bộ ma trận. |