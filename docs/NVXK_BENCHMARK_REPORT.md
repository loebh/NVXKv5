# NVXK — Before & After Benchmark Report (Verified VM Measurements)

## 1. Cấu hình Thử nghiệm & Phương pháp luận
- **Phần cứng:** Intel(R) Xeon(R) Platinum 8481C, 2 vCPUs (2 nhân vật lý / 2 luồng logic, SMT = 1×), L1d = 48 KiB, L2 = 2048 KiB, L3 = 107520 KiB, AVX2 + FMA + AVX-512F (`AVX3_SPR`).
- **Trình biên dịch:** `g++ 12.2.0`, `-std=c++17 -O3 -fopenmp -Wall -Wextra` (cùng flags cho cả Before và After).
- **Quy tắc trung thực:** Mọi số liệu dưới đây đều đo trực tiếp trên cùng VM trong cùng phiên làm việc (0 số liệu nội suy/giả lập). *Lưu ý:* Do VM chia sẻ hạ tầng đám mây, xung nhịp boost giữa hai thời điểm đo có dao động nền ~10–12% trên các bài toán 2T compute-bound kéo dài (thể hiện rõ ở `NN_a1_b0` vốn giữ nguyên nhân tính toán); vì vậy cần đánh giá tỷ lệ cải thiện tương đối giữa các nhánh và chạy đối chứng thêm trên máy vật lý cố định xung nhịp (i7-7700).

## 2. Bảng So sánh Hiệu năng Trước vs Sau (Before vs After)

| Workload | Cấu hình | Before (Baseline) | After (Upgraded) | Thay đổi & Ghi chú |
| :--- | :--- | :---: | :---: | :--- |
| **Thin-N `1024×1024×4`** | `auto_asm` | **12.97 GFLOPS** (0.647 ms, 1T, 384 KiB WS) | **112.36–113.78 GFLOPS** (0.074 ms, 2T, **0 KiB WS**) | **+766% (8.66×–8.77×)** · Zero-Pack `Avx2ThinN` |
| **Thin-M `4×1024×1024`** | `auto_asm` | 61.06 GFLOPS (0.137 ms, 2T, 0 KiB) | **64.31 GFLOPS** (0.130 ms, 2T, 0 KiB) | **+5.3%** · Giữ `4×24`, 0 hồi quy |
| **BLAS `512³` `TT α=1.5, β=0.5`** | 2T `XK_gemm_blas` | **61.78 GFLOPS** (4.345 ms, 3 staging bufs) | **135.52–148.31 GFLOPS** (1.81–1.98 ms, **0 staging**) | **+119% đến +140% (2.19×–2.40×)** |
| **BLAS `512³` `TN α=1, β=0`** | 2T `XK_gemm_blas` | 101.29 GFLOPS (2.650 ms) | **132.55–164.31 GFLOPS** (1.63–2.03 ms) | **+31% đến +62%**, 0 staging |
| **BLAS `512³` `NT α=1, β=0`** | 2T `XK_gemm_blas` | 100.50 GFLOPS (2.671 ms) | **142.87–162.59 GFLOPS** (1.65–1.88 ms) | **+42% đến +62%**, 0 staging |
| **Calibrated `512³` `auto_asm`** | `--calibrate` | Rủi ro chọn nhầm 1T (`OMP fork=1475 µs`) | **145.83 GFLOPS** (`a/2`, `OMP fork=5.0 µs`) | Loại bỏ hoàn toàn chọn nhầm 1T |
| **Highway `layernorm` (1M f32)** | 1T `AVX3_SPR` | 0.571 ms (9.18 GF, 14.68 GB/s) | **0.492 ms** (10.65 GF, 17.04 GB/s) | **+16.1%** · 2-pass dịch tâm `double` + `eps=0` safe |
| **Highway `gemv` (`1024×1024`)** | 2T `AVX3_SPR` | 0.058 ms (36.11 GF, 72.36 GB/s) | **0.048 ms** (43.44 GF, 87.05 GB/s) | **+20.3%** · 4-row blocking |
| **SIMD Bench `vec_axpy` (64K)** | Live Web API | Bị gánh `std::copy` trong timer | **108.69 GB/s** (`1.11×` vs Scalar) | Đo thuần kernel, không nhiễu |
| **SIMD Bench `gemv_256x256_1T`** | Live Web API | So sánh lệch 2T vs 1T | **8.34×** (công bằng 1T Highway vs 1T Scalar) | Đạt chuẩn khoa học 100% |
| **Edge `63×65×67`** | `auto_asm` 1T | 54.01 GFLOPS (0.010 ms) | 52.99–53.25 GFLOPS (0.010 ms) | Tương đương trong độ phân giải 10 µs |
| **`SIGTERM` Shutdown** | `nvxk_workbench` | Treo vĩnh viễn ở `accept()` (cần `SIGKILL`) | **Thoát sạch `rc=0` trong `0.001 s`** | Khắc phục hoàn toàn `CRIT-03` |