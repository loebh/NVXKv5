# NVXK — Regression & Verification Protocol

## 1. Bộ Cổng Kiểm chứng Bắt buộc (CI Gates)
1. **Build Gate:** Biên dịch sạch 0 warning với `-Wall -Wextra` cho toàn bộ 5 target chính (`nvxk_cli`, `nvxk`, `my_app`, `libnvxk.so`/`nvxk.dll`, `nvxk_workbench`) và 3 bộ test (`nvxk-test`, `nvxk-unified-test`, `workbench-test`).
2. **Correctness & Memory Safety Gate:** Chạy đủ 3 bộ test Release và 2 bộ test Sanitizer (`nvxk-unified-test-san`, `workbench-test-san` với `-fsanitize=address,undefined`).
3. **Live Integration & Lifecycle Gate:** Khởi chạy `nvxk_workbench --no-browser`, kiểm thử REST API (`/api/state`, `/api/matrix_lab/blas`, `/api/simd/benchmark`, `/api/config`, `/api/plan`) và gửi `SIGTERM` xác nhận thoát `rc=0` trong `< 1.0s`.

## 2. Kết quả Kiểm thử Thực tế Phiên bản V5.0.0

| Bộ kiểm thử | Chế độ | Kết quả | Hạng mục hồi quy mới đã bao phủ |
| :--- | :---: | :---: | :--- |
| `nvxk-test` | Release `-O2` | **PASS** | Core v3 GEMM, C ABI, edge shapes, aliasing/overflow |
| `nvxk-unified-test` | Release `-O2` | **PASS** | Topology, Highway 12 kernels, `LayerNormF32(eps=0)`, `Avx2ThinN(0 KiB WS)`, Dispatcher |
| `workbench-test` | Release `-O2` | **PASS** | `CRIT-01` JSON `N=32`, `HIGH-01` Config→Plan sync, `POST /api/config/reset`, `HIGH-07` `i32_i64` exact int64 |
| `nvxk-unified-test-san` | ASan + UBSan | **PASS** | 0 memory leak, 0 UB, 0 heap-buffer-overflow |
| `workbench-test-san` | ASan + UBSan | **PASS** | 0 UAF, 0 deadlock, 0 UB trên HTTP/Engine |
| Live HTTP + `SIGTERM` | `nvxk_workbench` | **PASS** | `CRIT-01` (`N=32`), `MED-02` (`AVX-512F=True`), `HIGH-02/03` (12/12 SIMD PASS), `CRIT-03` (`0.001s`) |