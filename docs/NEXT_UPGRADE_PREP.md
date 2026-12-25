# NVXK v5 — Next-upgrade preparation / handover

State at preparation time: branch `fix/planner-256-axisn` @ `421e004`, plus
`4eccb1d` (hosted-CI fix, see below)
(version stays **5.0.0** everywhere: `PROJECT_VERSION 5.0.0`,
`NVXK_UNIFIED_VERSION_STRING "5.0.0"`, portable binary ON by default —
`-march=native` is only added when `NVXK_PORTABLE_BINARY=OFF`, and AVX2
kernels use `__attribute__((target("avx2,fma")))` + runtime dispatch).

## Branch map (linear, no divergence)

```
origin/main                     1e6da9d
  └─ fix/audit-plan             6ac7b19  Stage 1 (audit fixes, CI, docs/results archive)
       └─ perf/stage2a-ai-cpu   fcdd469  Avx2GemvRow1, AxisN small-M, fused baseline, XK_PackedMatrixB
            └─ perf/stage2b-…   9a7df31  calibration hardening, GEMV 1T lock, Planner Regret harness
                 └─ fix/planner-256-axisn 421e004  256^3 AxisN + scalar-test guard
```

Local milestone branches above remain valid checkpoints; the tip branch
contains all of them. A next stage should branch from `421e004`
(e.g. `perf/stage2c-<topic>`), not from `origin/main`.

## Verified before handover (2026-12-25, i7-7700, MSYS2 UCRT64 GCC 16.2)

From-scratch configure+build in empty directories:

| Configuration | Result |
|---|---|
| Default (Ninja, Release) | 3/3 ctest pass |
| Scalar CI mirror (`FORCE_SCALAR`, workbench/highway/blis off, OpenMP off) | 2/2 ctest pass |
| Scalar + OpenMP (extra-hardening config) | 2/2 ctest pass after `421e004` |
| `cmake --install` + `tests/install_smoke` (`find_package(NVXK)`) | PASS |

Commands (PowerShell, prepend `C:\msys64\ucrt64\bin` to PATH):

```powershell
cmake -S . -B build-default -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build-default -j 8
ctest --test-dir build-default --output-on-failure

cmake -S . -B build-scalar -G Ninja -DCMAKE_BUILD_TYPE=Release `
  -DNVXK_FORCE_SCALAR_FALLBACK=ON -DNVXK_BUILD_WORKBENCH=OFF `
  -DNVXK_ENABLE_HIGHWAY=OFF -DNVXK_ENABLE_BLIS=OFF -DNVXK_ENABLE_OPENMP=OFF
cmake --build build-scalar -j 8
ctest --test-dir build-scalar --output-on-failure
```

## Hosted CI: green (verified 2026-12-25)

The first push triggered CI run #1, which failed in the two Linux jobs
(built everywhere, `workbench_test` failed only on Linux). Root cause:
`resolve_results_csv_path` let `..\secret.csv` through on POSIX because
`\` is not a separator there. Fixed by `4eccb1d` (reject `\` in CSV import
names on all platforms; reproduced and verified under WSL Ubuntu for both
GCC-default and Clang ASan+UBSan). CI run #2 at `4eccb1d`: **all 4 jobs
pass** (Linux GCC default, Linux Clang ASan+UBSan, Linux scalar + install
smoke, Windows UCRT64). Keep it that way: push early, watch CI before
adding features.

## Known open items (do not rediscover)

1. **Planner Regret residuals.** Interleaved harness (`nvxk_planner_regret`,
   9 rounds, 4T): `256³` fixed by `ecf3694`. Remaining intermittent cases:
   `4x1024x1024` (1T sometimes beats 4T-N by up to ~22%) and small GEMVs
   (`1x1024x1024` 1T-vs-4T-N flips with host noise). Investigate the
   Thin-M MT threshold next; do not widen the axis gate again without
   interleaved measurements.
2. **Calibration slow-clock windows.** Even with warm-up + IQR median, a
   whole ~10–30 ms window can sit ~30% slow (tight IQR, wrong level).
   Paired A/B CV: peak 32.0% → 15.2%, BW 24.0% → 17.0%, tau 13.9% → 12.5%.
   `--calibrate` prints `IQR/median` and warns; trust level is per-run.
3. **Do not re-cherry-pick `9d0b364`.** It was squashed into `42c1a38`.
   The uncommitted `XK_PackedMatrixB` work in worktree `lucky-circuit` is
   superseded by `fcdd469`; cherry-picking it now would duplicate/conflict.
   Likewise `f8d08ac`/`5351385` are already inside `42c1a38`.
4. **`lucky-circuit` planner edit is superseded too.** Its small-M AxisN
   heuristic in `choose_axis` was replaced by the Stage-2A cost-model
   comparison (`cb6ebce`) and generalized by `ecf3694`.
5. **Benchmarks must be interleaved on this host.** Sequential runs drift
   ±50% (same binary, 512³ 4T: 0.85–1.32 ms). Any before/after claim needs
   interleaved candidates + what the CSV records (`max_rel_err`, not abs).

## Suggested order for the next upgrade

1. Keep hosted CI green (push early and often; the Linux jobs caught a
   real platform bug that Windows testing could not). Keep version at
   **5.0.x** unless a release stage explicitly decides otherwise; do not
   touch `PROJECT_VERSION`, `NVXKConfigVersion.cmake` generation, README
   version lines, or UI text for feature work.
2. Thin-M MT threshold for `4x1024x1024`-class shapes (regret item 1),
   measured with `nvxk_planner_regret` before/after.
3. Re-verify `1024³` axis choice on a quieter host (currently AxisM by
   both interleaved runs: 10.65 vs 10.94 ms, 10.50 vs 10.69 ms).
4. Only then consider the next feature stage (e.g. batched/strided fused
   paths were prototyped in `gentle-forest` — re-derive cleanly on top of
   `fcdd469` rather than cherry-picking whole files).
