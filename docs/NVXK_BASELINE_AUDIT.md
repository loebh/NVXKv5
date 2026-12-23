# NVXK v5 Baseline Engineering Audit

**Audit date:** 2026-12-14

**Execution environment:**

- CPU: Intel(R) Core(TM) i7-7700 @ 3.60 GHz
- Physical/logical CPUs: 4 / 8
- Detected cache: L1d 32 KiB, L2 256 KiB, L3 8192 KiB
- ISA: AVX2 + FMA available
- Compiler: MSYS2 UCRT64 MinGW-W64 GCC
- Baseline build: existing `build/` CMake artifacts

## Architecture

NVXK is a C++17 numerical kernel library with C/C++ public APIs, an adaptive GEMM planner, scalar and AVX2+FMA backends, a 64-byte aligned reusable workspace, an optional Highway vector backend, optional BLIS/hwloc integrations, and a loopback C++ web workbench. The core and web engine are separate target libraries, while the benchmark and UI layers consume the core through public APIs and an adapter.

## Source audit findings

1. **Benchmark reproducibility:** `--threads` currently applies only to the `omp` algorithm. Adaptive `auto`/`auto_asm` runs choose their own thread count and ignore the benchmark thread list.
2. **Baseline verification:** all three CTest suites pass when the MinGW runtime directory is present in `PATH`. The first baseline run without that runtime failed to start with Windows status `0xc000007b`; this is a deployment/runtime-path issue, not a numerical test failure.
3. **Multithreading:** the scalar, thin-M/N, and packed BLIS kernels use OpenMP and report the actual team size. The planner can select axis M/N and has explicit workspace sizing for thread-local A panels plus a shared B panel.
4. **GEMM architecture:** the main f32 path uses a packed 6x16 microkernel; f64 uses a 6x8 packing/microkernel path. Intrinsics and a guarded inline-assembly f32 path are both available. Thin-M and Thin-N streaming kernels avoid packing for 1–4-row or 1–4-column work.
5. **Cache blocking:** planner defaults derive KC/MC/NC from detected cache sizes and memory budget. Manual overrides are retained, and exact minimum-tile budget failures can degrade to scalar kernels.
6. **Workspace ownership:** the workspace uses 64-byte alignment and pads thread-local A slots to cache-line boundaries. Allocation is reusable and budget checked.
7. **UI localization:** the web UI has a persisted VI/EN settings mechanism and centralized dictionary entries for the primary navigation and selected dashboard cards, but dynamic telemetry, benchmark statuses, Matrix/Planner sections, knowledge articles, and some empty/error states still contain hardcoded Vietnamese or English text.
8. **Backend separation:** public core headers do not require BLIS, Highway, or hwloc headers. The workbench has a separate engine/server target.
9. **Existing generated artifacts:** `build/`, portable distributions, benchmark CSV/JSON outputs, and vendored third-party source are present. Baseline changes must preserve existing worktree edits and benchmark history.

## Highest-priority work

1. Fix benchmark thread sweep and report it consistently for adaptive and explicit algorithms.
2. Expand localization beyond the currently small dictionary and ensure missing keys have fallback behavior.
3. Improve localization of dynamically generated UI content without changing backend computation or benchmark behavior.
4. Add focused numerical edge tests for BLAS/C-layout behavior and workspace-budget/thread edge cases.
5. Preserve or improve 512x512 f32 AVX2 throughput based on measured post-change comparisons.

## Baseline validation

- CTest baseline: 3/3 suites passed.
- 128x128x128 warm-cache, 1 thread, AVX2 algorithm: median 51.42 GFLOPS, max relative error `2.96e-06`.
- 512x512x512 cold-cache, adaptive algorithm: median 115.28 GFLOPS, max relative error `1.36e-05`; planner selected 8 threads and completed in 0.0023286 s median.
- Raw 512 result: `results/archive/i7-7700-v5/baseline_512_warm_cold.csv`
- Raw 128 result: `results/archive/i7-7700-v5/baseline_128.csv`

These are baseline measurements, not promises of portable performance. Hardware counters and OpenBLAS/BLIS comparisons were not available in the initial run and remain explicitly unverified.
