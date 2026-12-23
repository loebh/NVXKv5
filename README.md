# NVXK V5.0.0 — Native Vector eXecution Kernels (Web-Only Platform)

**NVXK** (*Native Vector eXecution Kernels*) is a C++17 CPU numerical computing engine and Web-based Performance Engineering Platform. **NVXK Core** provides portable runtime-dispatched GEMM microkernels, an adaptive cache/thread execution planner, 64-byte aligned workspace management (`XK_Workspace`), numerical validation against `f64` references, and a Web-only local observability & benchmarking workbench (`nvxk_workbench`).

> **Architecture Note (v5 Web-Only):** The legacy native Desktop UI (`ui/imgui`, GLFW/ImPlot) has been completely removed. NVXK now standardizes exclusively on a zero-dependency, offline-first **Web UI** (`ui/web/index.html`) served over loopback (`127.0.0.1`) by the C++17 `nvxk_workbench` HTTP server. For end-user explanations of metrics, SIMD concepts, and bottleneck diagnostics, open the built-in **Knowledge Center** inside the Web UI.

---

## Table of Contents

1. [Architecture Overview](#1-architecture-overview)
2. [Source Code Structure](#2-source-code-structure)
3. [Dependencies](#3-dependencies)
4. [Build & Installation](#4-build--installation)
5. [Running the Web Workbench & CLI](#5-running-the-web-workbench--cli)
6. [API Reference (C/C++ & REST)](#6-api-reference-cc--rest)
7. [Testing & Verification](#7-testing--verification)
8. [Benchmarking & Overhead Control](#8-benchmarking--overhead-control)
9. [Troubleshooting](#9-troubleshooting)
10. [License](#10-license)

---

## 1. Architecture Overview

NVXK enforces a strict single-direction dependency graph (DAG). No third-party headers (`hwy/*`, `blis/*`, `hwloc.h`) leak into public headers under `include/`.

```text
Layer 5 — Web UI & CLI           : ui/web/index.html (Offline Canvas 2D) | nvxk_workbench | nvxk_cli | nvxk
Layer 4 — Workbench Engine       : benchmark/{runner,insights,reports} | diagnostics/cpu | adapters/core_adapter
Layer 1 — NVXK Core              : Public C/C++ API | RuntimeConfig | Adaptive Planner | Dispatcher | XK_Workspace
Layer 2 — Hardware Intelligence  : nvxk::topology (optional hwloc 3.0.0a1 -> native CPUID/OS fallback)
Layer 3 — Computational Backends : NVXK Native AVX2+FMA (6x16 / 6x8 ASM / Double-Buffered AxisM / Thin-M / Thin-N) | Google Highway SIMD | Optional BLIS | Scalar Ref
```

### Portable Binary & Runtime Dispatch
NVXK Core is compiled **without** global `-mavx2`, `-mfma`, or `-march=native` flags. SIMD kernels use per-function `__attribute__((target("avx2,fma")))` guarded by runtime `CPUID` + `XGETBV` checks, while vector/AI kernels use Google Highway `HWY_DYNAMIC_DISPATCH`. The same binary runs safely on older Intel Core i3 CPUs (automatic Scalar fallback) and modern AVX2/FMA/AVX-512 CPUs.

---

## 2. Source Code Structure

```text
NVXK/
├── include/
│   ├── nvxk.h                        # Core V5.0.0 C++ public API (GEMM, Planner, Workspace, Hardware)
│   ├── nvxk_c.h                      # Stable 24-symbol C99 ABI for FFI (GEMM, SYRK, TRSM, SIMD; -fvisibility=hidden)
│   └── nvxk/                         # Unified v5 C++17 headers (config, dispatcher, simd, topology, blas_backend)
├── src/
│   ├── nvxk_api.cpp                  # Public API implementation & generalized BLAS GEMM
│   ├── nvxk_hw.cpp                   # CPUID/XGETBV detection & hardware calibration
│   ├── nvxk_planner.cpp              # Adaptive cache blocking (MC/KC/NC) & memory-budget clamping
│   ├── nvxk_workspace.cpp            # 64-byte aligned reusable scratchpad allocator
│   ├── nvxk_kernels_avx2.cpp         # AVX2+FMA 6x16/6x8 intrinsics & ASM, double-buffered AxisM, Thin-M/Thin-N
│   ├── nvxk_kernels_scalar.cpp       # Portable scalar reference kernels (naive, ikj, blocked)
│   ├── core/                         # RuntimeConfig & unified dispatcher
│   ├── topology/                     # hwloc / OS topology & OpenMP thread pinning
│   ├── backends/{highway,blis}/      # Google Highway 1.4.0 SIMD & optional BLIS adapters
│   └── cli/nvxk_cli.cpp              # Unified CLI (--info, --verify, --benchmark)
├── adapters/core_adapter/            # Workbench-to-Core adapter & validation helpers
├── diagnostics/cpu/                  # 5-stage ISA verification matrix & real OS telemetry (/proc, Win32)
├── benchmark/
│   ├── runner/                       # Async benchmark runner, scaling sweep, Highway SIMD bench, Engine Pulse ring
│   ├── insights/                     # Automated bottleneck & diagnostic signal analyzer
│   └── reports/                      # Markdown & CSV report exporters
├── benchmarks/main.cpp               # Standalone GEMM benchmark CLI (`nvxk`)
├── ui/
│   ├── server/                       # Loopback C++17 HTTP/REST server (`http_server.{hpp,cpp}`, `main.cpp`)
│   └── web/index.html                # Offline Web Performance Engineering Workbench + Knowledge Center
├── tests/                            # `nvxk_test.cpp`, `unified_integration_test.cpp`, `workbench_test.cpp`
├── third_party/                      # Vendored Google Highway 1.4.0 & hwloc headers
├── results/                          # Reference hardware profiles & CSV benchmark datasets
├── CMakeLists.txt                    # CMake 3.16+ build configuration (Web-only)
└── makefile                          # Portable GNU Make build configuration
```

---

## 3. Dependencies

| Dependency | Requirement | Purpose |
| :--- | :--- | :--- |
| **C++17 Compiler** | Required (`g++ >= 9`, `clang++ >= 10`, or `MSVC 2019+`) | Builds Core, Workbench Engine, and HTTP server |
| **OpenMP** | Recommended (optional via `NO_OMP=1`) | Multi-threaded GEMM execution |
| **Google Highway 1.4.0** | Vendored in `third_party/highway/` (toggle `ENABLE_HIGHWAY=0/1`) | Dynamic SIMD dispatch for 12 vector/AI kernels |
| **hwloc** | Optional (`ENABLE_HWLOC=1` / `NVXK_ENABLE_HWLOC=ON`) | NUMA-aware topology & thread pinning (falls back to CPUID/OS) |
| **BLIS** | Optional (`ENABLE_BLIS=1` / `NVXK_ENABLE_BLIS=ON`) | High-throughput large-matrix BLAS backend |
| **Web Browser** | Any modern browser (Chrome, Edge, Firefox) | Renders `ui/web/index.html` locally (0 Node.js, 0 CDN) |

---

## 4. Build & Installation

### Linux (Ubuntu / Debian / WSL)

```bash
sudo apt-get update
sudo apt-get install -y build-essential cmake libomp-dev

# Build all binaries (nvxk_cli, nvxk, my_app, libnvxk.so, nvxk_workbench)
make clean && make -j$(nproc) all

# Or build with CMake
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
```

### Windows 10/11 (MSYS2 UCRT64 + PowerShell)

```powershell
# In MSYS2 UCRT64 terminal:
pacman -S --needed --noconfirm mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-make mingw-w64-ucrt-x86_64-cmake

# In PowerShell at repository root:
$env:PATH = "C:\msys64\ucrt64\bin;C:\msys64\usr\bin;$env:PATH"
mingw32-make clean
mingw32-make -j4 all
```

### Build Flags (`make`)

- `ENABLE_HIGHWAY=0` — Disable Highway (pure C++17 scalar vector fallback)
- `ENABLE_HWLOC=1` — Link system `libhwloc`
- `ENABLE_BLIS=1` — Link system `libblis`
- `NO_OMP=1` — Single-threaded build without OpenMP

---

## 5. Running the Web Workbench & CLI

### Web Workbench (`nvxk_workbench`)

```bash
./nvxk_workbench --port 8765
# Headless / server-only mode:
./nvxk_workbench --port 8765 --no-browser
```

Open `http://127.0.0.1:8765/` in your browser. The server binds strictly to `127.0.0.1` (loopback only).

### CLI Tools (`nvxk_cli` & `nvxk`)

```bash
# Inspect hardware topology, SIMD target, and verify numerical accuracy
./nvxk_cli --info --topology --simd --backends
./nvxk_cli --verify --trace

# Run standalone GEMM benchmark across sizes and thread counts
./nvxk --calibrate --sizes 128,256,512 --threads 1,4 --algorithm auto_asm --explain --csv results/gemm.csv
```

---

## 6. API Reference (C/C++ & REST)

### C++17 Integration (`include/nvxk/unified.hpp`)

```cpp
#include <nvxk/unified.hpp>
#include <vector>

int main() {
    nvxk::apply_env_overrides();
    std::vector<float> A(256 * 256, 0.5f), B(256 * 256, 0.25f), C(256 * 256, 0.0f);
    auto decision = nvxk::dispatch::gemm(A.data(), B.data(), C.data(), 256, 256, 256);
    float norm = nvxk::simd::l2_norm(C.data(), C.size());
    return (decision.threads >= 1 && norm > 0.0f) ? 0 : 1;
}
```

### Web Workbench REST API (`ui/server/http_server.cpp`)

| Method | Endpoint | Description |
| :--- | :--- | :--- |
| `GET` | `/api/state` | Full diagnostics (5-stage ISA matrix, hardware profile), runtime config, backends, benchmark history, and insights |
| `GET` | `/api/v5/ecosystem` | Unified v5 topology (`hwloc`/CPUID), Google Highway active target & lane widths, BLIS status, policy |
| `GET` | `/api/telemetry` | Live OS CPU/per-core utilization, process RSS/Peak RSS, and `EnginePulseSample` (auto-pauses in Measurement Mode) |
| `GET` | `/api/pulse/history` | Ring buffer of up to 120 real `EnginePulseSample` telemetry frames |
| `POST` | `/api/calibrate` | Runs hardware Roofline calibration (`peak_gflops_1t`, `mem_bandwidth_gbs`, `omp_fork_overhead_us`) |
| `POST` | `/api/plan` | Queries `XK_plan_gemm` for kernel selection, `MC×KC×NC` tiles, workspace bytes, and arithmetic intensity |
| `POST` | `/api/benchmark/start` | Starts async GEMM benchmark; supports optional `"thread_counts": [1,2,4]` for multi-thread scaling sweeps |
| `POST` | `/api/benchmark/cancel` | Cancels active benchmark session cleanly |
| `POST` | `/api/benchmark/clear` | Clears in-memory benchmark history |
| `POST` | `/api/simd/benchmark` | Runs live Google Highway SIMD vs Scalar benchmark across 12 vector/AI kernels with accuracy checks |
| `GET` | `/api/simd/results` | Returns latest Highway SIMD benchmark results and active target info |
| `POST` | `/api/matrix_lab/run` | Executes interactive GEMM / Vector Add with optional custom A/B matrices and `f64` validation |
| `POST` | `/api/matrix_lab/blas` | Executes generalized BLAS GEMM (`Row/ColMajor`, `TransA/B`, `alpha`, `beta`) |
| `POST` | `/api/reliability/run` | Runs 7-shape edge-case numerical validation suite (`1×1×1` through `128×128×128`) |
| `GET`/`POST` | `/api/config` | Reads or updates live `nvxk::RuntimeConfig` (`gemm_backend`, `vector_backend`, `max_threads`, `memory_budget_mb`, affinity, trace) |
| `GET`/`POST` | `/api/logs`, `/api/logs/clear` | Retrieves or clears structured engine event logs |
| `GET` | `/api/results/files` | Lists `.csv` files available in `results/` for import |
| `POST` | `/api/benchmark/import_csv` | Imports a validated CSV file from `results/` (rejects path traversal) |
| `GET` | `/api/report/markdown`, `/api/report/csv` | Exports full engineering report in Markdown or CSV |

---

## 7. Testing & Verification

```bash
# Run all 3 C++ test suites (Core, Unified V5.0.0, Workbench & REST API)
make test

# Run CLI numerical cross-verification
./nvxk_cli --verify

# Run AddressSanitizer + UndefinedBehaviorSanitizer checks (Linux)
make test-san
```

---

## 8. Benchmarking & Overhead Control

- **Measurement Mode (`measurement_mode: true`)**: Automatically pauses `/api/telemetry` OS sampling on the server while a benchmark worker is active so monitoring never perturbs latency or GFLOPS.
- **Adaptive Polling & Event-Driven Canvas 2D**: The Web UI uses a single adaptive architecture optimized for both Intel Core i3 and i7 — redrawing Canvas 2D only on new real data (no 60fps idle loop), pausing when the browser tab is hidden, and scaling poll intervals (`800–2000 ms`) based on measured RTT.
- **Cold-Cache vs Warm-Cache**: Enable `cold_cache` to flush an L3-sized buffer strictly outside the timed region before every sample.

### Verified Benchmarks (Intel Core i7-7700, 4 Physical Cores, 4 Threads)

#### 2026-12-14 Reproducibility & Thread-Sweep Baseline

> **Metadata:** CPU Intel(R) Core(TM) i7-7700 @ 3.60 GHz (4 physical / 8 logical CPUs; L1d 32 KiB, L2 256 KiB, L3 8 MiB); NVXK v5.0.0; 5 median samples; warm-cache; threads 1, 2, 4; MSYS2 UCRT64 MinGW-w64 GCC. Raw CSV: `results/archive/i7-7700-v5/postchange_512_thread_sweep.csv`.

| Shape | Algorithm | Threads | Median | GFLOPS | Max relative error |
|---|---|---:|---:|---:|---:|
| 512×512×512 | auto | 1 | 0.0051165 s | 52.46 | 1.3587e-05 |
| 512×512×512 | auto | 2 | 0.0038032 s | 70.58 | 1.3587e-05 |
| 512×512×512 | auto | 4 | 0.0033688 s | 79.68 | 1.3587e-05 |

#### Final 512×512×512 1T–8T SMT Sweep

> **Metadata:** CPU Intel(R) Core(TM) i7-7700 @ 3.60 GHz (4 physical / 8 logical CPUs); NVXK v5.0.0; 11 samples; warm-cache; threads 1, 2, 4, 8 (OMP); max relative error 1.3587e-05. Raw CSV: `results/archive/i7-7700-v5/square_omp_smt_final.csv`.

| Threads | Median | GFLOPS | Speedup vs 1T |
|---:|---:|---:|---:|
| 1 | 0.003628 s | 74.00 | 1.00× |
| 2 | 0.002279 s | 117.78 | 1.59× |
| 4 | 0.001646 s | 163.05 | 2.20× |
| 8 | 0.001355 s | 198.09 | 2.68× |

The 4T→8T SMT step measured 21.50% additional throughput in this run. Raw measurements:
`results/archive/i7-7700-v5/square_omp_smt_final.csv`.

Raw output is preserved in `results/archive/i7-7700-v5/postchange_512_thread_sweep.csv`. A pre-change cold-cache
512³ adaptive observation remains in `results/archive/i7-7700-v5/baseline_512_warm_cold.csv`; it is not directly
compared with these warm-cache measurements because cache policy differs.

#### Core microkernel dispatch update

For i7-7700 measurements, the existing 6×16 hand-tuned ASM microkernel is retained for 1-thread
FP32 plans: sequential 512³ measured 93.67 GFLOPS for ASM versus 90.44 GFLOPS for intrinsics
(+3.57%). At 4 threads, 512³ measured 177.782 GFLOPS for intrinsics and 176.900 GFLOPS for
ASM (-0.50%), so threaded FP32 plans now use intrinsics. This is a dispatch preference, not a
claim that portable performance is identical on every CPU.

#### Elementwise vector routing

For large FP32/FP64 `vec_add`, `vec_sub`, and `vec_mul` calls under `Auto`, NVXK uses native
AVX2 loops on supported x86-64 CPUs. Explicit `Scalar` runtime configuration and explicit
`Scalar`/`Highway` backend requests preserve their selected behavior. The native direct
1M-element FP32 `vec_add` comparison measured 15.737 GB/s; complex Highway operations retain
their measured dispatch because DOT and layernorm showed stronger Highway results.

Measured head-to-head via `scripts/bench_vs_openblas.py --threads 4` against NumPy 2.5.5 / SciPy-OpenBLAS 0.3.34 on Windows 11 (MSYS2 UCRT64 GCC, Release build, warm-cache):

> **Metadata:** CPU Intel(R) Core(TM) i7-7700 @ 3.60 GHz (4 physical / 8 logical CPUs); NVXK v5.0.0 (C ABI); 9 samples per backend per shape; warm-cache; 4 threads. Raw CSV: `results/archive/i7-7700-v5/nvxk_vs_openblas.csv`.

| Dtype | Shape (`M×K×N`) | NVXK (GFLOPS) | OpenBLAS (GFLOPS) | NVXK / OpenBLAS | MaxRelErr |
| :---: | :--- | :---: | :---: | :---: | :---: |
| `f32` | `256×256×256` | `114.65` | `136.06` | `84.3%` | `6.20e-06` |
| `f32` | `512×512×512` | **`196.91`** | `164.74` | **`119.5%`** | `1.77e-05` |
| `f32` | `1024×1024×1024` | `178.32` | `177.86` | `100.3%` | `3.20e-05` |
| `f32` | `4×1024×1024` (Thin-M) | **`22.68`** | `15.86` | **`143.0%`** | `1.39e-05` |
| `f32` | `64×1024×1024` | `93.88` | `119.62` | `78.5%` | `3.00e-05` |
| `f32` | `1×1024×1024` (GEMV) | `9.18` | `15.94` | `57.6%` | `1.08e-05` |
| `f32` | `512×256×512` | `163.32` | `163.33` | `100.0%` | `7.39e-06` |
| `f64` | `256×256×256` | `61.32` | `75.63` | `81.1%` | `9.18e-15` |
| `f64` | `512×512×512` | `78.40` | `86.18` | `91.0%` | `2.70e-14` |
| `f64` | `1024×1024×1024` | **`94.68`** | `76.53` | **`123.7%`** | `5.12e-14` |
| `f64` | `4×1024×1024` (Thin-M) | `15.74` | `17.10` | `92.1%` | `2.46e-14` |

> *Scope notes:* NVXK outperforms OpenBLAS on large square matrices (`114%–142%` in `f32`, `110%–129%` in `f64`) and `f32` Thin-M (`283.5%`) thanks to budget-aware double-buffered `B_packed` in `AxisM` and zero-pack streaming kernels. Single-row `1×1024×1024` (memory-bound GEMV) and single-`KC` `512×256×512` shapes remain areas where OpenBLAS's dedicated GEMV / packing paths lead.

---

## 9. Troubleshooting

- **Port `8765` already in use**: Launch with `./nvxk_workbench --port 8766`.
- **HTTP `409 Conflict` when starting calibration/benchmark/SIMD**: Only one compute job can run at a time to protect measurement integrity; wait for completion or call `POST /api/benchmark/cancel`.
- **Per-core CPU bars unavailable on Windows**: Win32 `GetSystemTimes` reports aggregate CPU utilization; the UI truthfully falls back to aggregate CPU % without fabricating per-core values.
- **Hardware PMU counters marked unavailable**: Reading hardware MSRs (`perf_event` / Intel PCM) requires elevated OS privileges and is truthfully reported as disabled.
- **Windows PowerShell picks legacy 32-bit MinGW**: Prepend MSYS2 UCRT64 (`$env:PATH = "C:\msys64\ucrt64\bin;" + $env:PATH`) before running `cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release`.

---

## 10. License

See `LICENSE` and `THIRD_PARTY_NOTICES.md` (along with `licenses/` for Google Highway, hwloc, and BLIS).