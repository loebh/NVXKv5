# NVXK V5.0.0 Architecture

## Layered Structure
1. **Core Compute Layer (`include/nvxk.h`, `include/nvxk_c.h`, `src/nvxk_*.cpp`, C++17)**:
   - `nvxk_api.cpp`: Input/aliasing validation, `XK_gemm_blas` canonicalization (`ColMajor` -> `RowMajor` via transpose identity), fast-path dispatch, and C ABI wrappers.
   - `nvxk_hw.cpp`: CPUID/XGETBV ISA discovery, cache hierarchy probing, bounded runtime calibration, and thread-safe active profile storage.
   - `nvxk_planner.cpp`: Roofline + OpenMP fork/barrier + SMT L2-halving analytical planner with graceful memory-budget clamping.
   - `nvxk_workspace.cpp`: 64-byte aligned, false-sharing-padded scratchpad allocator reused across GEMM invocations.
   - `nvxk_kernels_avx2.cpp`: Runtime-dispatched BLIS `6x16` f32 (Intrinsics + x86-64 Inline ASM), `6x8` f64, `Thin-M`/`Thin-N` streaming kernels, 64-byte scratchpack, and native elementwise AVX2 routing where appropriate.
   - `nvxk_kernels_scalar.cpp`: Portable OpenMP/single-thread scalar IKJ and generalized BLAS fallbacks.
2. **Workbench Engine Layer (`adapters/`, `diagnostics/`, `benchmark/`, C++17)**:
   - Decoupled from UI; handles 64B `AlignedBuffer<T>`, `f64` numerical verification, truthful OS telemetry, async benchmark execution, event logging, insights, and Markdown/CSV export.
3. **Presentation Layer (`ui/server/`, `ui/web/`)**:
   - Loopback HTTP/REST (`127.0.0.1:8765`) + offline bilingual Web UI. The legacy Dear ImGui desktop GUI is not part of the active V5.0.0 build.

## V5.0.0 implementation status
- Medium FP32 square GEMM in the 384–512 dimension range uses N-axis partitioning when a small physical-core thread count is requested; FP64 retains M-axis after direct 512³ M/N measurement showed M-axis faster.
- Native AVX2 add/sub/mul routing is active for large elementwise workloads under `Auto`; explicit Scalar and Highway selections remain authoritative.
- BLIS is optional and the native kernel path remains the default in the standard build.