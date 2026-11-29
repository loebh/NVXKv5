# NVXK — Algorithmic, SIMD & Microarchitecture Optimization Report

## 1. Tổng hợp 6 Tối ưu Cốt lõi Đã Triển khai (Wave 3)

### 1.1 Hiệu chuẩn OpenMP Chống Nhiễu (`src/nvxk_hw.cpp`, `src/nvxk_planner.cpp`)
- **Vấn đề (PASS 2):** Đo `omp_fork_overhead_us` bằng trung bình cộng 1 chuỗi 40 lần lặp làm 1 cú OS preemption đẩy `omp_fork` lên `1475.3 µs`, khiến Planner chọn sai 1T ở `512³` (mất 47% hiệu năng).
- **Giải pháp:** Đo **trung vị (median) của 9 batch độc lập** (mỗi batch 8 lần lặp) kèm kẹp biên an toàn `omp_barrier ∈ [1.0, 150.0] µs` và `omp_fork ∈ [5.0, 250.0] µs`. Điều chỉnh ngưỡng tốc độ đa luồng cho CPU ≤ 2 nhân từ `1.25×` xuống `1.15×`.
- **Kết quả đo thực tế:** `./nvxk --size 512 --algorithm auto_asm --calibrate` đo ổn định `OMP fork = 5.0 µs`, chọn chính xác `2T` (`a/2`) đạt **145.83 GFLOPS**.

### 1.2 Zero-Staging Stride-Aware Generalized BLAS (`src/nvxk_kernels_avx2.cpp`, `src/nvxk_api.cpp`)
- **Vấn đề (PASS 2):** `XK_gemm_blas` cấp phát tới 3 bộ đệm toàn ma trận (`a_buf`, `b_buf`, `c_buf`) và chuyển vị scalar gây cache thrashing (`512³ TT α=1.5, β=0.5` tụt từ `183.97` xuống `61.78 GFLOPS`).
- **Giải pháp:** Triển khai `pack_a_panel_6_strided_{f32,f64}` (tích hợp nhân `alpha` ngay trong thanh ghi lúc đóng gói), `pack_b_slab_{16,8}_strided_{f32,f64}` (chuyển vị khối 4×4 SSE / 2×2 AVX2 cho `TransB`), và pre-scale `C *= beta` 1 lần bằng AVX2+OpenMP trước vòng `pc` (giữ nguyên tính bất biến NaN-safe khi `beta == 0`).
- **Kết quả đo thực tế (`512³`, 2T):**
  - `TN (α=1, β=0)`: `101.29` → **`132.55–164.31 GFLOPS`** (**+31% đến +62%**, 0 byte staging).
  - `NT (α=1, β=0)`: `100.50` → **`142.87–162.59 GFLOPS`** (**+42% đến +62%**, 0 byte staging).
  - `TT (α=1.5, β=0.5)`: `61.78` → **`135.52–148.31 GFLOPS`** (**+119% đến +140% / 2.19×–2.40×**, 0 byte staging).

### 1.3 Zero-Pack Thin-N Streaming Kernel (`Avx2ThinN`, `src/nvxk_kernels_avx2.cpp`, `src/nvxk_planner.cpp`)
- **Vấn đề (PASS 2):** Ma trận cao-gầy `1024×1024×4` rơi vào `micro_6x16_edge_f32` lãng phí 75% làn FMA và đóng gói toàn bộ `A` (`384 KiB` workspace), chỉ đạt `12.97 GFLOPS`.
- **Giải pháp:** Bổ sung `XK_KernelKind::Avx2ThinN` cho `N ∈ [1..4], M ≥ 16, K ≥ 8`: chuyển vị khối `B` theo lát `KC_TN = 1024` vào mảng stack L1-resident `alignas(32) float Bt[4][1024]` (16 KiB, **0 byte workspace**), nhân 2 hàng `A` × 4 cột `B` đồng thời bằng AVX2 FMA song song theo trục `M`.
- **Kết quả đo thực tế (`1024×1024×4`):** `12.97 GFLOPS` (384 KiB WS, 1T) → **`112.36–113.78 GFLOPS` (0 KiB WS, 2T)** — **tăng tốc 8.66×–8.77×**, sai số `7.87e-06` (PASS).
- **Quyết định thực nghiệm trên Thin-M (`4×1024×1024`):** Thử nghiệm đổi nhánh `M=4` sang `4×16` làm giảm hiệu năng từ `61.06` xuống `45.23 GFLOPS` do tăng 50% lưu lượng đọc `A`. Đã hoàn tác về `4×24`, duy trì **`64.31 GFLOPS`** (0 hồi quy).

### 1.4 Microkernel `prefetcht0`, FP64 Inline ASM `6×8` & Masked Edge (`src/nvxk_kernels_avx2.cpp`)
- Bổ sung 3 lệnh `prefetcht0` thật (`384(%[a])`, `512(%[b])`, `576(%[b])`) vào vòng lặp unroll 4× của `micro_6x16_full_asm_f32`.
- Vector hóa `pack_a_panel_6_f64` bằng SSE2/AVX2 `_mm_unpacklo_pd`/`_mm_unpackhi_pd` và triển khai `micro_6x8_full_asm_f64` (**0 register spill**, 3 `prefetcht0`).
- Thay mảng tạm `tmp_c[96]` ở `micro_6x16_edge_f32` bằng `_mm256_maskload_ps`/`_mm256_maskstore_ps`.
- Nối `XK_gemm_avx2`, `XK_gemm_avx2_asm`, `XK_gemm_omp` đọc `(MC, KC, NC)` tối ưu theo cache từ `XK_plan_gemm`.

### 1.5 Tối ưu Google Highway v5 Kernels (`src/backends/highway/nvxk_highway_kernels-inl.h`)
- **`LayerNormF32`:** Chuyển từ 3-pass `float` sang **2-pass dịch tâm (`x - x0`) tích lũy `double` theo chunk 256 phần tử**, giảm 33% băng thông đọc RAM và chống chia 0 khi `eps == 0`. Thực đo (`N=1M`): `0.571 ms` → **`0.492 ms` (+16.1% nhanh hơn)**.
- **`GemvF32`:** Áp dụng **4-row blocking** (`Gemv4RowsF32`, tái sử dụng vector `x` gấp 4 lần trong thanh ghi) và tôn trọng `RuntimeConfig::max_threads`. Thực đo (`1024×1024`, 2T): `0.058 ms (36.11 GFLOPS)` → **`0.048 ms (43.44 GFLOPS, +20.3%)`**.
- **`DotImpl` & `SumImpl`:** Mở rộng từ 2 lên 4 thanh ghi tích lũy độc lập (`acc0..acc3`) che độ trễ pipeline FMA.

## 2. Kiểm toán Mã máy Assembly Sau Tối ưu (`g++ -std=c++17 -O3 -fopenmp -S -masm=intel`)

| Microkernel | Tổng lệnh | `vfmadd` | `prefetcht0` | Truy cập Stack (`[rsp]`/`[rbp]`) | Đánh giá |
| :--- | :---: | :---: | :---: | :---: | :--- |
| `micro_6x16_full_asm_f32` | 180 | 60 | **3** (Trước: 0) | **0** | 0 register spill, prefetch thật hoạt động |
| `micro_6x8_full_asm_f64` | 180 | 60 | **3** (Trước: 0) | **0** (Trước: 19) | Loại bỏ 100% stack spill trên FP64 DGEMM |