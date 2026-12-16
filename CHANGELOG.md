# NVXK Changelog

## [V5.0.0] — Final square-GEMM and vector dispatch refinement

### Verified 2026-12-14
- **FP32 medium-square N-axis planner:** 384–512 dimensional FP32 square plans can select N-axis for 2–4 thread workloads. Controlled i7-7700 512³ 4T M/N test: M-axis `159.885 GFLOPS`, N-axis `174.545 GFLOPS` (+9.17%). NumPy/SciPy-OpenBLAS 0.3.34 comparison: NVXK `196.91 GFLOPS`, OpenBLAS `164.74 GFLOPS` (119.5%) at 512³; 1024³ was 178.32 vs 177.86 (100.3%). FP32 512×256×512 reached 163.32 vs 163.33.
- **FP64 axis isolation:** 15-run 512³ FP64 4T test retained M-axis: M `92.974 GFLOPS`, N `87.893 GFLOPS` (M +5.78%). No FP64 axis change was made.
- **Elementwise AVX2 routing:** FP32/FP64 add/sub/mul use native AVX2 under Auto for large vectors; explicit Scalar/Highway selections remain authoritative. Exact 4096-element add/sub/mul equivalence and Scalar runtime-override tests pass.
- **Release metadata:** CMake project, C/C++ APIs, CLI, workbench REST/UI and SBOM consistently identify `NVXK V5.0.0`.

## [v5] — Deep Audit, 24-Symbol C ABI & AxisM Double-Buffering
### Added & Optimized
- **Budget-Aware Double-Buffered `B_packed` in `AxisM` (`src/nvxk_kernels_avx2.cpp`)**: Implemented 64-byte-aligned ping-pong `B_packed` buffers across all 4 `AxisM` loops (`f32`/`f64`, standard & generalized BLAS), cutting OpenMP barrier synchronizations by 50% with automatic single-buffer fallback under tight memory budgets. Verified on Intel Core i7-7700 (4T): **315.01 GFLOPS (`141.9%` OpenBLAS)** on `f32 1024³`, **298.76 GFLOPS (`114.4%`)** on `f32 512³`, **117.03 GFLOPS (`128.8%`)** on `f64 512³`, and **58.18 GFLOPS (`283.5%`)** on `f32 4×1024×1024`.
- **Expanded Stable C99 ABI (`include/nvxk_c.h`, `src/nvxk_api.cpp`)**: Added 10 `NVXK_API` wrappers (`nvxk_ssyrk`, `nvxk_dsyrk`, `nvxk_strsm_lower_left`, `nvxk_dtrsm_lower_left`, `nvxk_svec_add`, `nvxk_svec_dot`, `nvxk_sgelu`, `nvxk_ssoftmax`, `nvxk_slayernorm`, `nvxk_sgemv`) and enabled `-fvisibility=hidden` on `libnvxk.so`/DLL (exactly 24 public symbols exported, 0 internal symbols leaked).

### Fixed
- **Workbench & Security**: Added localhost `Host`/`Origin` CSRF & DNS-rebinding guards (`403 Forbidden`), `X-Content-Type-Options: nosniff`, `Referrer-Policy: no-referrer`, `budget_kb` overflow clamping, strict `--port` (`1..65535`) validation, post-bind browser launch, `RuntimeConfig` propagation for `auto_asm`, thread-local `gemv` 1T override (eliminating global config race), and CSV formula-injection escaping.
- **Web UI**: Added floating `☰ Hiện Menu` restore button when `sidebar-hidden` is active, fixed `openKnowledge('gflops')` Roofline link, guarded `actualUs > 0` in `verifyPlanLive`, reset Experiment Studio KPIs/table on Clear History, enabled HiDPI scaling on `drawErrorHeatmap`, and fixed `MiB`/`GiB` labels.
- **Build, Scripts & Hygiene**: Restored `nvxk-test-san` to `make test-san`, unified duplicate `hwloc` singletons in `src/topology/nvxk_topology.cpp`, fixed linking in `scripts/bench_memory_budget.py` and binary path in `scripts/run_experiments.sh`, added `_MSVC_LANG` handling in `cpu_diagnostics.cpp`, and synced `docs/NVXK_MASTER_AUDIT.md`.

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

# Changelog

All notable changes to NVXK are documented in this file.

## [3.0.0] - 2026-11-24
### Added
- **Generalized BLAS GEMM (`XK_gemm_blas`)** for `FP32` and `FP64` supporting `XK_Layout::RowMajor`/`ColMajor`, `XK_Transpose::NoTrans`/`Trans`, arbitrary `lda`/`ldb`/`ldc`, `alpha`/`beta`, NaN-safe `beta == 0`, and zero-overhead fast-path routing to BLIS/ASM/Thin-M kernels.
- **C ABI v3.0 (`include/nvxk_c.h`)**: `NVXK_VERSION_MAJOR/MINOR/PATCH`, `nvxk_version_major/minor/patch/string()`, `nvxk_get_hw_info()`, `nvxk_sgemm_ex()`, `nvxk_dgemm_ex()`.
- **Workbench & UI Upgrades**:
  - `GET /api/logs`, `POST /api/matrix_lab/blas`, and `"version":"3.0.0"` in `GET /api/state`.
  - Dark/Light theme toggle with `localStorage` (Web) and `nvxk_workbench.ini` (ImGui Desktop) persistence.
  - Keyboard shortcuts (`Ctrl+B`, `Ctrl+K`, `Alt+T`, `?`/`Esc`) and built-in Help + Generalized BLAS Quick-Tester modal.
  - Dynamic `bench_bk_flags_` vector in ImGui (`INC-09`) and dynamic `physical_cores` default in Web Quick Benchmark (`INC-10`).
- **Build & Portability**: Added `debug`, `release`, `simd`, `scalar`, and `NO_OMP=1` targets in `makefile`; added `.gitignore`; updated `CMakeLists.txt` to `VERSION 3.0.0`.
- **Audit & Documentation**: Added complete Phase 1–2 audit suite (`docs/audit/*`) and consolidated 10-document canonical docs suite.

### Fixed
- Eliminated `-Wunused-parameter` warnings in `src/nvxk_kernels_avx2.cpp` when compiling with `NO_OMP=1`.
- Guarded OpenMP-only `AxisN` assertion in `tests/nvxk_test.cpp` so `NO_OMP=1` builds pass 100% of unit tests.
- Fixed `scripts/bench_vs_openblas.py` to auto-resolve `nvxk.dll` (Windows), `libnvxk.dylib` (macOS), and `libnvxk.so` (Linux) (`INC-08`).
- Added non-blocking Linux `xdg-open` browser launch when `DISPLAY` is set (`INC-07`).
- Resolved all 10 documentation/code inconsistencies (`INC-01`..`INC-10`).

## [2.0.0] - Previous Audit Baseline
- Modularized core into 6 modules (`nvxk_api`, `nvxk_hw`, `nvxk_planner`, `nvxk_workspace`, `nvxk_kernels_avx2`, `nvxk_kernels_scalar`).
- Added x86-64 inline ASM `6x16` microkernel, `Thin-M` zero-pack streaming, Roofline/SMT planner, and C++17 Engineering Workbench (Web + Dear ImGui).