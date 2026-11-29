# NVXK — KIỂM TOÁN CHUYÊN SÂU THUẬT TOÁN, LOGIC & HIỆU NĂNG (PASS 2)
**Phạm vi:** Algorithm Mathematical Foundation, Complexity, Deep Logic Correctness, Microarchitecture Assembly & Performance Optimization Analysis  
**Trạng thái:** Chỉ kiểm toán & đo kiểm thực nghiệm (KHÔNG sửa mã nguồn) · Chờ lệnh chuyển sang PASS 3

---

## 1. Môi trường Đo kiểm Thực nghiệm & Đường cơ sở Roofline

Mọi số liệu hiệu năng trong báo cáo này đều được **đo trực tiếp** trên môi trường thực thi (không nội suy hay bịa số liệu); các phân tích lý thuyết được ghi rõ là *lý thuyết*.

- **Phần cứng đo kiểm:** Intel(R) Xeon(R) Platinum 8481C (2 vCPUs: 2 nhân vật lý / 2 luồng logic, SMT = 1×), L1d = 48 KiB, L2 = 2.048 KiB, L3 = 107.520 KiB, tập lệnh AVX2 + FMA + AVX-512 (`AVX3_SPR`).
- **Trình biên dịch:** `g++ 12.2.0` (`-std=c++17 -O3 -fopenmp -Wall -Wextra`, không bật `-march=native`).
- **Hiệu chuẩn thực đo (1T GEMM peak & streaming BW):**
  - Đỉnh GEMM FP32 1T đo được: **93.3–101.2 GFLOPS** (`256³`–`512³`); 2T đạt **173.1–185.9 GFLOPS** (hiệu suất mở rộng 1.85×–1.95× trên 2 nhân).
  - Đỉnh GEMM FP64 1T đo được: **45.8–50.5 GFLOPS**; 2T đạt **89.5–90.3 GFLOPS** (tỉ lệ ~0.50× so với FP32, khớp độ rộng thanh ghi 4×f64 vs 8×f32 trên AVX2).
  - Băng thông streaming L3/RAM đo qua `nvxk_cli --benchmark` (`vec_add`, 1M floats = 12 MiB working set nằm trong L3 107 MiB): **30.5–32.5 GB/s** (1T).

---

## 2. Phân tích Vi kiến trúc & Mã máy Assembly (`g++ -O3 -S`)

Thống kê mã máy x86-64 thực tế sinh ra từ `src/nvxk_kernels_avx2.cpp` với `g++ -std=c++17 -O3 -fopenmp -S -masm=intel`:

| Hàm / Microkernel | Tổng số lệnh | `vfmadd` | `vmov`/`vbcast` | Truy cập Stack (`[rsp]`/`[rbp]`) | `prefetch` | Nhận xét vi kiến trúc |
| :--- | :---: | :---: | :---: | :---: | :---: | :--- |
| `micro_6x16_full_asm_f32` | 180 | 60 | 64 | **0** | **0** | **0 register spill** (ymm4..15 giữ trọn 12 thanh ghi tích lũy). **Lưu ý:** Comment dòng 337 ghi *"with software prefetch"* nhưng thực tế có **0 lệnh prefetch**. |
| `micro_6x16_full_f32` (Intrinsics) | 296 | 96 | 105 | **23** | 0 | GCC tràn thanh ghi ra stack (23 lệnh `[rsp]`/`[rbp]`), giải thích vì sao `avx2_asm` nhanh hơn `avx2` ~5% ở `256³`–`512³`. |
| `micro_6x8_full_f64` (Intrinsics) | 294 | 96 | 105 | **19** | 0 | Tương tự `f32`, GCC bị tràn 19 truy cập stack; chưa có bản inline ASM `6×8` cho `f64`. |
| `thin_m_strip_f32` | 1.123 | 73 | 205 | **146** | 0 | Áp lực thanh ghi rất cao ở nhánh `M=4` (`12 C + 3 B + 1 A = 16/16 YMM`), không unroll vòng `k` (1× K), gây 146 truy cập stack. |
| `pack_a_panel_6_f32` | 107 | 0 | 39 | 6 | 0 | Có SIMD transpose 4×4 (`_MM_TRANSPOSE4_PS`) + `unpacklo/hi` cho 2 hàng cuối. |
| `pack_a_panel_6_f64` | 92 | 0 | 10 | 6 | 0 | **Thuần scalar** (`A_packed[0..5] = a0..a5[k]`), không dùng AVX2 transpose 2×2/4×4. |
| `pack_b_slab_16_f32` | 151 | 0 | 32 | 10 | 0 | Tốt: unroll 4× theo `k`, nạp unaligned từ `B` và ghi aligned 32B `_mm256_store_ps` vào `B_packed`. |

---

## 3. Kiểm toán Chuyên sâu Từng Thuật toán Cốt lõi

### Thuật toán 1: BLIS-Style Blocked GEMM FP32 (`6×16` Intrinsics & x86-64 Inline ASM)
- **Tệp liên quan:** `src/nvxk_kernels_avx2.cpp:112-551, 760-1005`
- **1. Mathematical Foundation & Invariants:**
  - Mục tiêu: Tính $C = A \cdot B$ với $A \in \mathbb{R}^{M \times K}$, $B \in \mathbb{R}^{K \times N}$, $C \in \mathbb{R}^{M \times N}$ (row-major).
  - Phân rã 5 vòng lặp chuẩn GotoBLAS/BLIS: $jc \in [0, N)$ bước $NC$ (L3), $pc \in [0, K)$ bước $KC$ (L1), $ic \in [0, M)$ bước $MC$ (L2), $jr$ bước $N_R=16$, $ir$ bước $M_R=6$.
  - **Invariant:** (a) $B_{\text{packed}}$ luôn căn chỉnh 64B (vì `jr` là bội 16 nên `jr * kc * 4` là bội 64B); (b) khi $pc = 0$, cờ `init_c = true` không đọc $C$ cũ (đảm bảo NaN-safe); (c) phần dư $mr < 6$ hoặc $nr < 16$ được đệm số `0.0f` trong lúc pack và ghi an toàn qua đệm tạm `tmp_c[6*16]` trong `micro_6x16_edge_f32`.
- **2. Algorithmic Complexity:**
  - Thời gian: $\Theta(MKN)$ phép toán (chính xác $2MKN$ FLOPs), chi phí packing $\Theta(MK \cdot \lceil N/NC \rceil + KN)$ phép đọc/ghi bộ nhớ.
  - Bộ nhớ phụ (Workspace): $\Theta(KC \cdot NC + T \cdot MC \cdot KC)$ bytes (cấp phát lại qua `XK_Workspace`).
  - Best/Average/Worst-case: Đồng nhất $\Theta(MKN)$ cho mọi dữ liệu đầu vào; worst-case về tỉ lệ hiệu dụng xảy ra khi $M \bmod 6 = 1$ hoặc $N \bmod 16 = 1$ (lãng phí tới 83%–93% làn FMA ở gạch biên).
- **3. Implementation Correctness:**
  - Đúng đặc tả toán học (đã xác minh sai số tương đối $\le 1.36 \times 10^{-5}$ ở $512^3$ và PASS toàn bộ 7 hình dạng biên lẻ `1×1×1`, `7×13×19`, `63×65×67`).
  - **Cảnh báo nhỏ:** Trong `pack_a_panel_6_f32` (`dòng 136, 139, 142, 145`), ép kiểu `reinterpret_cast<__m64*>(A_packed + 4)` an toàn trên GCC nhờ `__may_alias__`, nhưng nên dùng `_mm_storel_epi64` hoặc `_mm_storeu_si64` chuẩn hơn.
- **4. Bottleneck & Optimization Proposals:**
  - **Điểm nghẽn 1 (Thiếu prefetch thật):** Dù chú thích dòng 337 ghi có software prefetch, mã ASM không có lệnh `prefetcht0` nào cho khối $A_{\text{packed}}$ và $B_{\text{packed}}$ (và khối $C$ trước khi store). Trên workload lớn vượt L2/L3 (như cold-cache `512³`: `141.02` vs warm-cache `173.05 GFLOPS`), thêm `prefetcht0` cho $A$ (`+384B`), $B$ (`+512B`) và $C$ ở đầu microkernel giúp che độ trễ L2/L3.
  - **Điểm nghẽn 2 (Khóa cứng tile ở API v1/v2):** `XK_gemm_avx2`, `XK_gemm_avx2_asm`, `XK_gemm_omp` (`src/nvxk_api.cpp:539, 558, 675`) gán cứng `(MC=120, KC=256, NC=1024)` thay vì đọc kích thước L1/L2/L3 thực tế từ `XK_plan_gemm` (trên Xeon L1d=48KiB/L2=2MiB, Planner chọn `(240, 384, 2048)` giúp `auto_asm` đạt `100.27 GFLOPS` so với `avx2_asm` `93.45 GFLOPS` ở `256³`, tăng **+7.3%**).
  - **Điểm nghẽn 3 (Edge tile copy ở `micro_6x16_edge_f32`):** Ở kích thước lẻ như `63×65×67`, `auto_asm` chỉ đạt `56.43 GFLOPS` (giảm 35% so với `64³` `76.09 GFLOPS`) do `micro_6x16_edge_f32` ghi qua mảng tạm `tmp_c[96]` bằng 2 vòng lặp scalar ở mọi bước `pc`. Có thể tối ưu đường biên bằng `_mm256_maskload_ps`/`_mm256_maskstore_ps` cho phần `nr < 16` (giữ nguyên tính đúng đắn 100%, không cần `tmp_c`).
  - **Chi phí chuyển đổi:** Thấp (cục bộ trong `src/nvxk_kernels_avx2.cpp`, giữ nguyên 100% API & sai số IEEE-754).

---

### Thuật toán 2: BLIS-Style Blocked GEMM FP64 (`6×8` AVX2+FMA)
- **Tệp liên quan:** `src/nvxk_kernels_avx2.cpp:1010-1405`
- **1. Mathematical Foundation & Invariants:** Tương tự Thuật toán 1 trên $\mathbb{R}^{M \times K} \times \mathbb{R}^{K \times N}$ kiểu `double` (64-bit) với microkernel $M_R=6, N_R=8$ (12 thanh ghi `ymm` tích lũy × 4 doubles = 48 phần tử $C$).
- **2. Algorithmic Complexity:** Thời gian $\Theta(MKN)$ ($2MKN$ FLOPs), bộ nhớ phụ $\Theta(KC \cdot NC + T \cdot MC \cdot KC) \times 8$ bytes.
- **3. Implementation Correctness:** Đúng đặc tả, căn chỉnh `B_packed` luôn là bội 64B (`jr` bội 8 × 8B = 64B). Không có lỗi biên hay tràn chỉ số.
- **4. Bottleneck & Optimization Proposals:**
  - **Đo kiểm thực tế:** `256³` đạt `50.46 GFLOPS` (1T) / `90.27 GFLOPS` (2T); `512³` đạt `45.83 GFLOPS` (1T) / `89.50 GFLOPS` (2T).
  - **Điểm nghẽn 1:** `pack_a_panel_6_f64` (`dòng 1020-1028`) viết **thuần scalar** (không vector hóa 4×2 transpose bằng `_mm256_unpacklo_pd`/`_mm256_permute2f128_pd`).
  - **Điểm nghẽn 2:** `micro_6x8_full_f64` bị GCC tràn **19 truy cập stack**; một microkernel inline ASM `6×8` f64 (cấu trúc tương tự `micro_6x16_full_asm_f32`, thay `vmovaps/vfmadd231ps` bằng `vmovapd/vfmadd231pd`) sẽ loại bỏ 100% stack spill và tăng hiệu năng FP64 thêm ~5–10%.
  - **Chi phí chuyển đổi:** Trung bình (thêm đường `use_asm_kernel` cho f64, giữ fallback intrinsics).

---

### Thuật toán 3: Zero-Pack Thin-M Streaming GEMM (`M ∈ [1..4]`) & Khoảng trống Thin-N
- **Tệp liên quan:** `src/nvxk_kernels_avx2.cpp:557-755, 1473-1515`, `src/nvxk_planner.cpp:245-250`
- **1. Mathematical Foundation & Invariants:**
  - Khi $M \in \{1,2,3,4\}$, số phép tính trên mỗi phần tử $B$ rất thấp ($AI \approx 0.5$–$2.0$ FLOP/Byte → hoàn toàn memory-bound). Chi phí nén $B$ vào workspace vượt trội thời gian tính toán.
  - `thin_m_strip_f32` đọc trực tiếp luồng $B$ theo từng dải cột (`strip_unit = 32` cho $M \le 2$, `24` cho $M \in \{3,4\}$) với **0 byte workspace** và song song hóa theo trục $N$ không cần barrier nội vòng lặp.
- **2. Algorithmic Complexity:** Thời gian $\Theta(MKN)$, bộ nhớ phụ **$O(1)$** (0 byte workspace).
- **3. Implementation Correctness:** Đúng đặc tả và biên `j_end` lẻ (có vòng lặp đuôi 8-wide và scalar 1-wide). Sai số thực đo ở `4×1024×1024`: `1.11e-5` (PASS).
- **4. Bottleneck & Optimization Proposals:**
  - **Kết quả đo kiểm thực tế (Điểm sáng & Điểm nghẽn cực lớn):**
    - `1×1024×1024`: `auto_asm` (Thin-M, 2T, 0 KiB) đạt **23.82 GFLOPS** vs `avx2` (BLIS, 1T) `4.59 GFLOPS` (**nhanh gấp 5.19×**).
    - `4×1024×1024`: `auto_asm` (Thin-M, 2T, 0 KiB) đạt **62.83 GFLOPS** vs `avx2` (BLIS, 1T) `18.34 GFLOPS` (**nhanh gấp 3.43×**).
    - **NHƯNG ở hình dạng đối xứng `1024×1024×4` (Thin-N):** `auto_asm` rơi xuống chỉ còn **13.89 GFLOPS** (`0.604 ms`, tốn `384 KiB` workspace, 1T) — **chậm gấp 4.52× so với `4×1024×1024`!**
  - **Nguyên nhân sâu:**
    1. Không có kernel **Zero-Pack Thin-N** cho trường hợp $N \in [1..4]$ (mọi tile đều rơi vào `micro_6x16_edge_f32` đệm 12 cột 0 vô ích = 75% FMA bị phí + đóng gói toàn bộ $A$).
    2. Trong `thin_m_strip_f32` ở nhánh `M = 4` (`dòng 710-733`), dùng `4×24` chiếm trọn **16/16 thanh ghi YMM**, làm GCC tràn **146 truy cập stack** trong hàm và không unroll vòng `k`. Chuyển nhánh `M = 4` sang `4×16` (8 accumulators + 2 B + 4 A = 14 YMM, dư 2 thanh ghi) kết hợp unroll 2× theo `k` sẽ triệt tiêu stack spill và giảm số lệnh vòng lặp.
  - **Phương án thay thế / Tối ưu:** Bổ sung kernel **Zero-Pack Thin-N (`N ∈ [1..4]`)** tính song song theo trục $M$ (mỗi hàng $i$ của $A$ nhân vô hướng đồng thời với $N$ cột của $B$ — hoặc tái sử dụng `Highway DotF32` / AVX2 4-accumulator dot product). Chi phí chuyển đổi thấp, tăng tốc dự kiến **3×–4×** cho mọi ma trận cao-gầy ($N \le 4$) trong khi vẫn giữ 0 byte workspace.

---

### Thuật toán 4: Generalized BLAS GEMM (`XK_gemm_blas`: $C = \alpha \cdot \text{op}(A)\text{op}(B) + \beta \cdot C$)
- **Tệp liên quan:** `src/nvxk_api.cpp:191-436`
- **1. Mathematical Foundation & Invariants:**
  - Chuẩn hóa ColMajor về RowMajor bằng đồng nhất thức toán học $C^T = \alpha \cdot \text{op}(B)^T \text{op}(A)^T + \beta \cdot C^T$ (`dòng 207-215`) — rất thanh lịch và chính xác.
  - Đảm bảo bất biến NaN-safe của chuẩn BLAS: khi $\beta = 0$, không bao giờ đọc giá trị cũ của $C$ (`dòng 261-265, 388-395`).
- **2. Algorithmic Complexity:**
  - Fast-path (`NoTrans/NoTrans, α=1, β=0, tight ld`): $\Theta(MKN)$ thời gian, $\Theta(WS)$ bộ nhớ.
  - General-path (`Trans` hoặc `α≠1` hoặc `β≠0` hoặc strided `ld`): $\Theta(MKN)$ thời gian nhưng **phát sinh thêm $\Theta(MK + KN + MN)$ bộ nhớ phụ** (tối đa bằng 3 toàn bộ ma trận!) và **2 lần sao chép/nén dữ liệu**.
- **3. Implementation Correctness:** Đúng đặc tả BLAS, kiểm tra đầy đủ `lda/ldb/ldc`, aliasing overlap, tràn `size_t` và `K==0`/`alpha==0`.
- **4. Bottleneck & Optimization Proposals (Bằng chứng thực nghiệm rõ rệt):**
  Kết quả đo thực tế trên `512×512×512` FP32 (2 luồng):

  | Biến thể `XK_gemm_blas` (`512³`, 2T) | Median (ms) | GFLOPS | Hao hụt so với Fast-Path |
  | :--- | :---: | :---: | :---: |
  | `NN, α=1, β=0` (Fast-Path) | 1.564 | **171.61** | Cơ sở (0%) |
  | `NN, α=1.5, β=0.5` | 1.646 | 163.09 | -5.0% (cấp phát + copy `c_buf`) |
  | `TN, α=1, β=0` | 2.485 | 108.04 | **-37.0%** (chuyển vị scalar `a_buf` + pack lại) |
  | `NT, α=1, β=0` | 2.538 | 105.78 | **-38.4%** (chuyển vị scalar `b_buf` + pack lại) |
  | `TT, α=1.5, β=0.5` | 4.219 | **63.62** | **-62.9%** (cấp phát 3 `std::vector` + chuyển vị scalar + double packing) |

  - **Nguyên nhân:** Vòng lặp chuyển vị `a_buf` (`dòng 340-345`) và `b_buf` (`dòng 358-363`) ghi theo bước nhảy stride lớn (`a_buf[i * K + k]` với `i` ở vòng trong) gây **cache thrashing nặng**, lại cấp phát `std::vector` mới trên heap mỗi lần gọi, sau đó `XK_gemm_ex` tiếp tục đóng gói lần 2 vào `XK_Workspace`.
  - **Phương án tối ưu có căn cứ:** Tích hợp tham số bước nhảy `(rs, cs)` (row-stride, col-stride) trực tiếp vào `pack_a_panel` và `pack_b_slab`, và hợp nhất phép nhân $\alpha, \beta$ vào phần epilogue khi ghi $C$ ở vòng `pc` cuối cùng. Lợi ích: **0 byte staging phụ**, loại bỏ hoàn toàn double-packing, khôi phục hiệu năng `TN/NT/TT` lên sát mức `160–170 GFLOPS` (+100% đến +160% cho trường hợp `TT`). Chi phí chuyển đổi: Trung bình.

---

### Thuật toán 5: Adaptive Execution Planner & Hardware Calibration
- **Tệp liên quan:** `src/nvxk_planner.cpp:44-420`, `src/nvxk_hw.cpp:283-413`
- **1. Mathematical Foundation & Invariants:**
  - Mô hình Roofline + chi phí đồng bộ hóa:
    $$T_{\text{pred}}(t) = \max\left(\frac{2MKN}{P_{1T} \cdot E_{\text{cores}}(t) \cdot \eta_{kc} / \text{imb}},\; \frac{B_{\text{tot}}}{BW_{\text{eff}}(t)}\right) \cdot S_{\text{smt}} + T_{\text{omp}}(t)$$
  - Bất biến quan trọng: luôn kẹp `(NC, MC, KC)` giảm dần nếu `blis_workspace_bytes > memory_budget_bytes`, và hạ xuống `ScalarIkj` (0 byte) nếu ngay cả gạch tối thiểu `(mr, 1, nr)` cũng vượt ngân sách (`src/nvxk_planner.cpp:90-107, 364-367`).
- **2. Algorithmic Complexity:** $O(\log(NC \cdot MC \cdot KC) \cdot |\text{candidates}|) = O(1)$ (vài micro-giây, vì `candidates.size() <= log2(P) + 2`).
- **3. Implementation Correctness & Deep Logic Flaw (ĐÃ TÁI HIỆN THỰC TẾ):**
  - **Lỗi nghiêm trọng ở `XK_calibrate_hardware` (`src/nvxk_hw.cpp:352-377`):** Đo `omp_fork_overhead_us` bằng **trung bình cộng (mean)** của 1 chuỗi 40 lần `#pragma omp parallel` liên tiếp và **không có ngưỡng chặn trên (upper clamp)**. Trong lần chạy thực tế `nvxk --calibrate`, chỉ cần 1 lần OS tạm dừng luồng (preemption), `omp_fork_overhead_us` vọt lên **1.475,3 µs** (gấp 42× giá trị mặc định 35 µs)!
  - **Hậu quả thực nghiệm đã đo được:** Ở `512×512×512`, `omp 2T` chạy thực tế mất `1.551 ms` (**173.05 GFLOPS**) nhanh hơn 1T (`2.829 ms`, `94.90 GFLOPS`), nhưng vì `omp_fork = 1475.3 µs` làm $T_{\text{pred}}(2T) > T_{\text{pred}}(1T)/1.25$, Planner **quyết định sai là chạy 1T** (`91.70 GFLOPS` — **mất 47% hiệu năng!**).
  - **Sai lệch thêm trong mô hình:** `predict_time_us` dùng hằng số `coherency_us = 32.0` (`dòng 206-207`) cố định bất kể kiến trúc CPU, và bỏ qua chi phí packing $O(KN)$ khi chọn giữa `1T` và `MT` trên ma trận trung bình.
- **4. Optimization Proposals:**
  - Đo `omp_fork_overhead_us` và `omp_barrier_overhead_us` bằng **trung vị (median) của 7–9 batch độc lập** (mỗi batch 5–10 lần lặp) thay vì 1 tổng mean duy nhất, và áp trần hợp lý (ví dụ `[1.0, 250.0] µs`) để chống nhiễu OS scheduler.
  - Chuẩn hóa lại tham số `bw_scale` và ngưỡng speedup `1.25×` (`dòng 346`: trên máy 2 nhân như Core i3 hoặc VM 2 vCPUs, mức ngưỡng `1.15×` phù hợp hơn để không bỏ lỡ tăng tốc 1.3×–1.8× ở cỡ `128³`–`256³`).

---

### Thuật toán 6: Google Highway v5.0 Vector & AI Kernels (12 Kernels)
- **Tệp liên quan:** `src/backends/highway/nvxk_highway_kernels-inl.h:24-352`, `src/backends/highway/nvxk_highway_backend.cpp:50-440`
- **1. Mathematical Foundation & Complexity:**
  - Toàn bộ 11 kernel vector (`vec_add`, `vec_sub`, `vec_mul`, `vec_axpy`, `vec_scale`, `dot`, `sum`, `max_val`, `relu`, `vec_exp`, `vec_sigmoid`, `gelu_approx`, `softmax`, `layernorm`) đều có độ phức tạp thời gian $\Theta(N)$ và bộ nhớ phụ $O(1)$; `gemv` có độ phức tạp $\Theta(MK)$ và bộ nhớ $O(1)$.
  - Sử dụng `HWY_DYNAMIC_DISPATCH` tự động chọn làn rộng nhất lúc chạy (`AVX3_SPR`: 16 làn `f32` / 8 làn `f64` trên Xeon; `AVX2`: 8 làn `f32` trên i7-7700).
- **2. Implementation Correctness:**
  - `DotImpl` và `SumImpl` dùng 2 thanh ghi tích lũy (`acc0, acc1`) để che độ trễ cộng/FMA (tốt).
  - **Vấn đề số học đã phát hiện:**
    - `LayerNormF32` (`dòng 268, 283`): tích lũy `mean` và `var_sum` bằng `float` 32-bit (dễ mất độ chính xác với $N$ lớn hoặc dữ liệu có offset lớn) và không chặn `var_sum == 0 && eps == 0` (sinh `NaN`).
    - `MaxValImpl` (`dòng 156-174`): hành vi với `NaN` không nhất quán giữa phần vector `hn::Max` và vòng lặp đuôi `if (x[i] > best)`.
- **3. Bottleneck & Optimization Proposals (Kết hợp số đo thực tế `nvxk_cli --benchmark`, $N = 1.048.576$):**
  - `gelu`: Highway `0.615 ms` (`17.05 GFLOPS`) vs Scalar `13.917 ms` (**tăng tốc 22.6×** — hiệu quả rất cao).
  - `softmax`: Highway `0.599 ms` vs Scalar `6.145 ms` (**10.3×**), nhưng hiện thực hiện **3 lần duyệt mảng đầy đủ** (`MaxVal` → `Exp+Sum` → `Scale`), đọc/ghi 4× kích thước mảng (16 MiB). Khi $N$ vượt L2/L3, chuyển sang **Online Softmax (2-pass: 1 pass tính max+sum tích lũy hoặc tiling theo block L1)** giảm 25–33% lưu lượng bộ nhớ.
  - `layernorm`: Highway `0.581 ms` vs Scalar `1.661 ms` (**2.86×**), hiện thực hiện **3 lần duyệt mảng** (`Sum` → `Sum((x-mean)^2)` → `Normalize`). Tối ưu: gộp tính `mean` và `var` bằng công thức dịch tâm $\tilde{x}_i = x_i - x_0$ trong **1 lần duyệt duy nhất** (tích lũy `double` hoặc 2-pass thay vì 3-pass), giảm 33% băng thông đọc từ RAM và tăng độ chính xác số học.
  - `dot` / `sum`: Tăng từ 2 bộ tích lũy lên **4 bộ tích lũy độc lập (`acc0..acc3`)** để bão hòa hoàn toàn 2 cổng FMA (latency 4 chu kỳ × throughput 2/chu kỳ = cần 8 chuỗi độc lập tối đa, 4 bộ là điểm cân bằng tốt trên AVX2/AVX-512).
  - `gemv` (`dòng 313-351`): Hiện `GemvF32` dùng `#pragma omp parallel for` nhưng **không tôn trọng `RuntimeConfig::max_threads`**, và mỗi hàng chỉ chạy 1 `DotImpl` trên 1 hàng $A$ (nạp lại vector $x$ nhiều lần khi $K$ lớn vượt L1d). Tối ưu: (a) tôn trọng `cfg.max_threads`; (b) xử lý **4 hàng $A$ cùng lúc** (4× reuse vector $x$ trong thanh ghi/L1d), tăng đáng kể hiệu năng khi $K$ lớn.

---

### Thuật toán 7: Portable Scalar, Integer GEMM & BLIS Fallback (`syrk`, `trsm`)
- **Tệp liên quan:** `include/nvxk.h:432-513`, `src/nvxk_kernels_scalar.cpp:12-207`, `src/backends/blis/nvxk_blis_backend.cpp:108-224`
- **Phân tích ngắn gọn:**
  - `XK_gemm_ikj`: Thứ tự vòng lặp `i-k-j` truy cập tuần tự `B[k*N+j]` và `C[i*N+j]`, đạt `14.45 GFLOPS` ở `512³` (nhanh hơn `XK_gemm_naive` `2.99 GFLOPS` đúng **4.83×** nhờ cache locality).
  - `XK_gemm_i32_i64` (`nvxk_kernels_scalar.cpp:192-207`): Kiểm tra tràn số nguyên `add_checked` ở mọi phép cộng bên trong vòng lặp trong cùng `j` — đảm bảo an toàn tràn số 100% nhưng cản trở auto-vectorization. Có thể kiểm tra điều kiện đủ không tràn trước vòng lặp theo cận trên ($\max|A| \cdot \max|B| \cdot K \le \text{INT64\_MAX}$) để chạy nhánh SIMD/unrolled an toàn khi không thể tràn, giữ nhánh `add_checked` khi cận vượt ngưỡng.
  - `syrk_fallback` & `trsm_lower_left_fallback` (`nvxk_blis_backend.cpp:108-189`): Thuần scalar 3 vòng lặp `i-j-k`, chưa đa luồng OpenMP và chưa chia khối (blocking). Phù hợp làm đường dự phòng đúng đắn khi không link BLIS, nhưng cần ghi rõ trong tài liệu đây là đường tham chiếu scalar, không tối ưu hiệu năng cao.

---

## 4. Phân tích Song song hóa OpenMP, Cache & Bộ nhớ

1. **Quản lý `XK_Workspace` (`src/nvxk_workspace.cpp`):** Thiết kế tốt — căn chỉnh 64B, đệm `a_slot_stride_` theo bội 64B (cache line) để tránh **false sharing** giữa các luồng OpenMP khi mỗi luồng ghi vào `a_packed_for_thread(tid)`.
2. **Chi phí Barrier trong OpenMP M-axis (`src/nvxk_kernels_avx2.cpp:960-1001`):**
   - Trong mỗi cặp vòng lặp `(jc, pc)`, tất cả các luồng cùng hợp tác đóng gói `B` (`#pragma omp for`, có implicit barrier) rồi tính phần hàng `m_start..m_end`, sau đó đồng bộ thêm 1 `#pragma omp barrier` tường minh ở dòng 999 (đã có tối ưu bỏ barrier ở bước cuối `pc + KC < K || jc + NC < N`).
   - Tổng số barrier = $2 \cdot \lceil N/NC \rceil \cdot \lceil K/KC \rceil - 1$. Với ma trận vuông lớn ($N, K \ge 1024$), số barrier nhỏ nên hiệu suất mở rộng tốt (1.85×–1.95× trên 2 nhân). Với ma trận nhỏ/trung bình, chi phí barrier + fork là lý do bắt buộc Planner phải hiệu chuẩn `omp_fork_overhead_us` chính xác (lỗi ở Thuật toán 5).
3. **Oversubscription trên CLI benchmark (`benchmarks/main.cpp:200`):** Mặc định `thread_counts = {1, 2, 4, 8}` không kẹp theo `logical_threads`, dẫn tới chạy 4T và 8T trên máy 2 nhân (`512³`: `2T = 173.05` → `8T = 150.20 GFLOPS`; `64³`: `2T = 70.36` → `8T = 10.99 GFLOPS`).
4. **Thread Pinning (`src/core/nvxk_dispatcher.cpp:28-36` & `src/topology/nvxk_topology.cpp:210-258`):** `maybe_pin_team_once` dùng `static std::atomic<int>` chỉ kiểm tra số luồng gần nhất, không re-pin khi bật/tắt `enable_hwloc_affinity` và trên nhánh `hwloc` khởi tạo lại `hwloc_topology_t` mỗi lần gọi (`MED-04` ở Pass 1).

---

## 5. Ma trận Ưu tiên Tối ưu hóa (Có Căn cứ Thực nghiệm & Bảo toàn Hợp đồng)

| Ưu tiên | Hạng mục Tối ưu | Tác động Hiệu năng / Chất lượng | Chi phí Chuyển đổi | Bảo toàn Hợp đồng Kỹ thuật |
| :---: | :--- | :--- | :---: | :--- |
| **P0** | Sửa hiệu chuẩn `omp_fork_overhead_us` bằng median nhiều batch + trần an toàn (`nvxk_hw.cpp`) | **Khôi phục +80% hiệu năng** khi `auto_asm` bị chọn nhầm 1T ở `512³` (từ 91.7 → ~173 GFLOPS trên 2T) | Rất thấp | Giữ nguyên 100% API, correctness, portability |
| **P0** | Loại bỏ staging copy toàn ma trận trong `XK_gemm_blas` bằng stride-aware packing + fused $\alpha/\beta$ epilogue (`nvxk_api.cpp`, `nvxk_kernels_avx2.cpp`) | **Tăng +60% đến +160%** cho `TN/NT/TT` (`63.6 → ~165 GFLOPS` ở `512³`) và giảm RAM phụ về 0 | Trung bình | Giữ nguyên 100% chuẩn BLAS, NaN-safe khi $\beta=0$ |
| **P1** | Bổ sung Zero-Pack **Thin-N** streaming kernel ($N \le 4$) + tối ưu `thin_m_strip_f32` nhánh `M=4` sang `4×16` unroll 2×K | **Tăng 3×–4.5×** cho ma trận cao-gầy (`1024×1024×4`: từ 13.9 → ~50–60 GFLOPS) và loại bỏ 146 stack spills ở Thin-M | Trung bình | Giữ nguyên 100% độ chính xác & 0 KiB workspace |
| **P1** | Thêm lệnh `prefetcht0` thật vào `micro_6x16_full_asm_f32` và viết `pack_a_panel_6_f64` SIMD + ASM `6×8` cho FP64 | **Tăng +5%–15%** trên ma trận lớn vượt L2/L3 (cold-cache / $N \ge 1024$) và FP64 DGEMM | Trung bình | Giữ nguyên fallback intrinsics/scalar & sai số IEEE-754 |
| **P2** | Tối ưu Highway `LayerNormF32` (2-pass dịch tâm tích lũy `double`, chống chia 0 `eps=0`), `SoftmaxF32` (giảm pass), `GemvF32` (tôn trọng `max_threads` + 4-row blocking) | Giảm 33% lưu lượng RAM cho LayerNorm/Softmax, tăng độ chính xác số học và hiệu năng GEMV $K$ lớn | Thấp – Trung bình | Nâng cao độ chính xác số học, sửa lỗi `NaN` biên |
| **P2** | Dùng `XK_plan_gemm` cho `XK_gemm_avx2`/`avx2_asm`/`omp` thay vì gán cứng `(120,256,1024)` và dùng masked store ở `micro_6x16_edge_f32` | **Tăng +7%–20%** trên CPU có L1/L2 lớn (Xeon/Alder Lake+) và các kích thước lẻ không chia hết cho 6/16 | Thấp | Giữ nguyên chữ ký API công khai và ngân sách bộ nhớ |

---

## 6. Trạng thái Giai đoạn 2 (PASS 2 GATE)

- **Hoàn thành PASS 2:** Đã kiểm toán chuyên sâu 7 nhóm thuật toán cốt lõi của NVXK kèm bằng chứng đo kiểm thực nghiệm và phân tích mã máy assembly (`g++ -O3 -S`).
- **Tuân thủ giới hạn:** Không có bất kỳ tệp mã nguồn nào trong repository bị chỉnh sửa.
- **Bước tiếp theo:** Chờ xác nhận từ bạn để tiến hành **Giai đoạn 3 (PASS 3)** (lập kế hoạch triển khai chi tiết / thực thi sửa lỗi & tối ưu theo mức ưu tiên và đo kiểm chứng trước–sau).