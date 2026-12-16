# NVXK Changelog — V5.0.0

## [V5.0.0] — N-axis square-GEMM, native elementwise SIMD and release synchronization
- FP32 384–512 square workloads use N-axis in small threaded plans. Verified i7-7700 512³: M-axis 159.885, N-axis 174.545 GFLOPS (+9.17%). Against NumPy/SciPy-OpenBLAS 0.3.34: NVXK 196.91 vs 164.74 GFLOPS (119.5%) for 512³.
- FP64 512³ 4T M/N test retained M-axis: M 92.974 vs N 87.893 GFLOPS.
- Native AVX2 add/sub/mul is used for large Auto elementwise vectors; exact add/sub/mul equivalence and Scalar override tests pass.

## [v5] — NVXK Unified Computing Engine v5 (Audited & Optimized)
### Critical & High Security / Reliability Fixes (Wave 1)
- **CRIT-01:** Replaced naive string-find JSON extractors in `ui/server/http_server.cpp` with a compliant RFC 8259 recursive-descent `JsonParser`; unified `/api/matrix_lab/blas` response with `"ok"` + `"success"`.
- **CRIT-02:** Fixed `state_mutex_` self-deadlock inside `WorkbenchEngine::worker_loop` `catch` block.
- **CRIT-03:** Eliminated `.detach()` threads in `WorkbenchHttpServer` in favor of a bounded 8-worker thread pool joined cleanly on `stop()`; implemented async-signal-safe `request_stop()` + `poll()`/`select()` 150 ms loop (verified `SIGTERM` clean exit in `0.001s`).
- **HIGH-04:** Added `SIGPIPE -> SIG_IGN` (POSIX), `MSG_NOSIGNAL` (Linux), 5-second `SO_RCVTIMEO`/`SO_SNDTIMEO`, and connection queue cap (64).
- **HIGH-06:** Added atomic `busy_` mutual exclusion across Calibration, Benchmark, Matrix Lab, Generalized BLAS, Reliability Suite, and SIMD Benchmark (`409 Conflict` on overlap).
- **HIGH-07:** Replaced hardcoded `i32_i64` pass flag with independent `int64_t` reference verification + error heatmap.
- **MED-01 / MED-02 / MED-03 / MED-04 / MED-12:** Guarded unsigned CPU delta underflow + `[0, 100]` clamp; updated 5-Stage ISA Matrix for Highway AVX-512F; guarded BLIS global thread setter with mutex; cached single `hwloc_topology_t` handle + `CPU_SETSIZE` check; hardened `LayerNormF32` against `eps == 0` NaN.

### Algorithmic & SIMD Performance Optimizations (Wave 3)
- **W3.1:** Stabilized `XK_calibrate_hardware` OpenMP fork/barrier measurement using median of 9 batches + `[1, 250] µs` clamp; tuned 2-core Auto MT threshold to `1.15×`.
- **W3.2:** Eliminated full-matrix staging buffers in `XK_gemm_blas` via stride-aware packing (`TransA`/`TransB` SIMD transpose + in-register `alpha` scaling + NaN-safe `beta` pre-scale): **+119% to +140%** on `512³ TT`.
- **W3.3:** Added Zero-Pack `Avx2ThinN` streaming kernel (`N ∈ [1..4]`, 0 KiB workspace): `1024×1024×4` jumped **12.97 → 112.36–113.78 GFLOPS (8.66×–8.77×)**.
- **W3.4:** Added real `prefetcht0` to `micro_6x16_full_asm_f32`, vectorized `pack_a_panel_6_f64`, added 0-spill `micro_6x8_full_asm_f64` ASM kernel, masked `micro_6x16_edge_f32`, and cache-tuned `XK_gemm_avx2`/`omp` tiles via `XK_plan_gemm`.
- **W3.5:** Fixed fair 1T `gemv` and pure `vec_axpy` timing in SIMD benchmark, true `workspace_bytes` reporting, honest CSV import validation, 2-pass `LayerNormF32` (+16.1%), and 4-row-blocked `GemvF32` (+20.3%).

### UI/UX, Integration & Hygiene (Wave 2 & Wave 4)
- Connected `nvxk::RuntimeConfig` to Planner/Benchmark/BLAS; fixed `cfgGemmBackend` (`nvxk-native`) + added `POST /api/config/reset`; added `OFFLINE` state detection, `try/catch/finally` guards, KPI reset on `Clear History`, 16×16 Error Heatmap canvas, Log keyword search, session/shape-filtered Scaling Chart, WCAG AA contrast, `:focus-visible`/ARIA, and responsive `<=768px`/`<=480px` horizontal nav (no hamburger menu).
- Removed stray `InstallationLog.txt`; synced `makefile` (`v5` + `workbench-test-san`) and `CMakeLists.txt` (`NVXK_PORTABLE_BINARY`, `nvxk_shared` OpenBLAS); locked thread counts in `scripts/bench_vs_openblas.py`; archived original PASS 1–3 untouched in `docs/audit/archive/`.