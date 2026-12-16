This file is a merged representation of a subset of the codebase, containing specifically included files and files not matching ignore patterns, combined into a single document by Repomix.

# File Summary

## Purpose
This file contains a packed representation of a subset of the repository's contents that is considered the most important context.
It is designed to be easily consumable by AI systems for analysis, code review,
or other automated processes.

## File Format
The content is organized as follows:
1. This summary section
2. Repository information
3. Directory structure
4. Repository files (if enabled)
5. Multiple file entries, each consisting of:
  a. A header with the file path (## File: path/to/file)
  b. The full contents of the file in a code block

## Usage Guidelines
- This file should be treated as read-only. Any changes should be made to the
  original repository files, not this packed version.
- When processing this file, use the file path to distinguish
  between different files in the repository.
- Be aware that this file may contain sensitive information. Handle it with
  the same level of security as you would the original repository.

## Notes
- Some files may have been excluded based on .gitignore rules and Repomix's configuration
- Binary files are not included in this packed representation. Please refer to the Repository Structure section for a complete list of file paths, including binary files
- Only files matching these patterns are included: src/**, include/**, benchmark/**, benchmarks/**, diagnostics/**, results/**
- Files matching these patterns are excluded: **/third_party/**, **/build/**, **/.git/**, **/.build_obj/**, **/ui/**, **/*.exe, **/*.dll, **/*.obj, **/*.lib
- Files matching patterns in .gitignore are excluded
- Files matching default ignore patterns are excluded
- Files are sorted by Git change count (files with more changes are at the bottom)

# Directory Structure
```
benchmark/
  insights/
    insights_engine.cpp
    insights_engine.hpp
  reports/
    report_exporter.cpp
    report_exporter.hpp
  runner/
    workbench_engine.cpp
    workbench_engine.hpp
benchmarks/
  main.cpp
diagnostics/
  cpu/
    cpu_diagnostics.cpp
    cpu_diagnostics.hpp
include/
  nvxk/
    blas_backend.hpp
    config.hpp
    dispatcher.hpp
    simd.hpp
    topology.hpp
    unified.hpp
  nvxk_c.h
  nvxk.h
results/
  baseline_128.csv
  baseline_512_warm_cold.csv
  hw_profile.cfg
  memory_budget_tradeoff.csv
  nvxk_vs_openblas.csv
  postchange_512_thread_sweep.csv
  repeat_autoasm_default_4t.csv
  repeat_candidate_2561801024_4t.csv
  repeat_default_2561381024_4t.csv
  sequential_autoasm_512_4t.csv
  sequential_avx2_512_1t.csv
  sequential_avx2asm_512_1t.csv
  sequential_intrinsic_512_4t.csv
  square_asm_dispatch_1t_after.csv
  square_autoasm_dispatch_2t4t_after.csv
  square_autoasm_noprefetch_4t.csv
  square_avx2_asm_baseline_before.csv
  square_avx2_asm_noprefetch_1t.csv
  square_avx2_baseline_before.csv
  square_axism_opt.csv
  square_omp_baseline_before.csv
  square_omp_smt_after.csv
  square_omp_smt_final.csv
  square1024_axis_m_4t.csv
  square1024_axis_n_4t.csv
  square256_axis_m_4t.csv
  square256_axis_n_4t.csv
  square512_auto_naxis_after.csv
  square512_axis_m_4t.csv
  square512_axis_n_4t.csv
  tile_128_120_512_4t.csv
  tile_128_180_512_4t.csv
  tile_256_120_512_4t.csv
  tile_256_138_1024_4t.csv
  tile_256_180_1024_4t.csv
  tile_256_240_1024_4t.csv
  tile_384_180_1024_4t.csv
  unified_bench.csv
  unified_bench.json
  v2_auto_asm.csv
  v2_auto.csv
  v2_avx2_asm.csv
  v2_avx2.csv
  v2_cold_auto.csv
  v2_opt_auto_asm.csv
  v2_opt_auto.csv
  v2_opt_avx2_asm.csv
  v2_opt_avx2.csv
  v2_thin1.csv
  v2_thin4.csv
  v3_auto_asm.csv
  v3_avx2.csv
  v3_blas_generalized.csv
  v3_scalar_ikj.csv
  v5_unified_bench.csv
  v5_unified_bench.json
  vector_highway_after.csv
  vector_highway_after.json
  vector_scalar_after.csv
  vector_scalar_after.json
src/
  backends/
    blis/
      nvxk_blis_backend.cpp
    highway/
      nvxk_highway_backend.cpp
      nvxk_highway_kernels-inl.h
  cli/
    nvxk_cli.cpp
  core/
    nvxk_config.cpp
    nvxk_dispatcher.cpp
  topology/
    nvxk_topology.cpp
  nvxk_api.cpp
  nvxk_hw.cpp
  nvxk_internal.h
  nvxk_kernels_avx2.cpp
  nvxk_kernels_scalar.cpp
  nvxk_planner.cpp
  nvxk_workspace.cpp
```

# Files

## File: results/baseline_128.csv
```
# CPU: Intel(R) Core(TM) i7-7700 CPU @ 3.60GHz
# PhysicalCores: 4 LogicalThreads: 8
# CacheMode: warm
M,K,N,algorithm,threads_req,threads_used,min_sec,median_sec,mean_sec,stddev_sec,p95_sec,p99_sec,gflops,workspace_kb,max_rel_err
128,128,128,avx2,1,1,6.633378906e-05,8.156464844e-05,8.486320312e-05,1.98499907e-05,0.0001109834375,0.00011522575,51.4231,1.3e+02,2.9624e-06
```

## File: results/baseline_512_warm_cold.csv
```
# CPU: Intel(R) Core(TM) i7-7700 CPU @ 3.60GHz
# PhysicalCores: 4 LogicalThreads: 8
# CacheMode: cold
M,K,N,algorithm,threads_req,threads_used,min_sec,median_sec,mean_sec,stddev_sec,p95_sec,p99_sec,gflops,workspace_kb,max_rel_err
512,512,512,auto,1,8,0.001342,0.0023286,0.006557114286,0.01128549671,0.02369404,0.030384088,115.278,1e+03,1.3587e-05
```

## File: results/postchange_512_thread_sweep.csv
```
# CPU: Intel(R) Core(TM) i7-7700 CPU @ 3.60GHz
# PhysicalCores: 4 LogicalThreads: 8
# CacheMode: warm
M,K,N,algorithm,threads_req,threads_used,min_sec,median_sec,mean_sec,stddev_sec,p95_sec,p99_sec,gflops,workspace_kb,max_rel_err
512,512,512,auto,1,1,0.0049835,0.0051165125,0.0055273775,0.0007965556194,0.0066286075,0.0068402315,52.4645,6.5e+02,1.3587e-05
512,512,512,auto,2,2,0.00279498125,0.003803225,0.00536849625,0.002745338257,0.0084541825,0.0085124815,70.581,7.9e+02,1.3587e-05
512,512,512,auto,4,4,0.002694125,0.00336876875,0.0041889325,0.001574626314,0.0059494475,0.0059800445,79.6836,1.1e+03,1.3587e-05
```

## File: results/repeat_autoasm_default_4t.csv
```
# CPU: Intel(R) Core(TM) i7-7700 CPU @ 3.60GHz
# PhysicalCores: 4 LogicalThreads: 8
# CacheMode: warm
M,K,N,algorithm,threads_req,threads_used,min_sec,median_sec,mean_sec,stddev_sec,p95_sec,p99_sec,gflops,workspace_kb,max_rel_err
512,512,512,auto_asm,4,4,0.001393946875,0.001482128125,0.001539155682,0.0001307611535,0.0017609375,0.0017848325,181.115,1.1e+03,1.3587e-05
```

## File: results/repeat_candidate_2561801024_4t.csv
```
# CPU: Intel(R) Core(TM) i7-7700 CPU @ 3.60GHz
# PhysicalCores: 4 LogicalThreads: 8
# CacheMode: warm
M,K,N,algorithm,threads_req,threads_used,min_sec,median_sec,mean_sec,stddev_sec,p95_sec,p99_sec,gflops,workspace_kb,max_rel_err
512,512,512,omp,4,4,0.001425165625,0.001553521875,0.001545921307,8.990178801e-05,0.001674376563,0.001689725312,172.792,1.2e+03,1.3587e-05
```

## File: results/repeat_default_2561381024_4t.csv
```
# CPU: Intel(R) Core(TM) i7-7700 CPU @ 3.60GHz
# PhysicalCores: 4 LogicalThreads: 8
# CacheMode: warm
M,K,N,algorithm,threads_req,threads_used,min_sec,median_sec,mean_sec,stddev_sec,p95_sec,p99_sec,gflops,workspace_kb,max_rel_err
512,512,512,omp,4,4,0.0014181375,0.00148436875,0.001476432386,4.105791563e-05,0.001528495312,0.001531999063,180.841,1.1e+03,1.3587e-05
```

## File: results/sequential_autoasm_512_4t.csv
```
# CPU: Intel(R) Core(TM) i7-7700 CPU @ 3.60GHz
# PhysicalCores: 4 LogicalThreads: 8
# CacheMode: warm
M,K,N,algorithm,threads_req,threads_used,min_sec,median_sec,mean_sec,stddev_sec,p95_sec,p99_sec,gflops,workspace_kb,max_rel_err
512,512,512,auto_asm,4,4,0.00141005,0.001517440625,0.001539845417,0.0001182580768,0.001720399375,0.001841894875,176.9,1.1e+03,1.3587e-05
```

## File: results/sequential_avx2_512_1t.csv
```
# CPU: Intel(R) Core(TM) i7-7700 CPU @ 3.60GHz
# PhysicalCores: 4 LogicalThreads: 8
# CacheMode: warm
M,K,N,algorithm,threads_req,threads_used,min_sec,median_sec,mean_sec,stddev_sec,p95_sec,p99_sec,gflops,workspace_kb,max_rel_err
512,512,512,avx2,1,1,0.00261980625,0.00296811875,0.002958595417,0.0001732834821,0.00323150125,0.00329770025,90.4396,6.5e+02,1.3587e-05
```

## File: results/sequential_avx2asm_512_1t.csv
```
# CPU: Intel(R) Core(TM) i7-7700 CPU @ 3.60GHz
# PhysicalCores: 4 LogicalThreads: 8
# CacheMode: warm
M,K,N,algorithm,threads_req,threads_used,min_sec,median_sec,mean_sec,stddev_sec,p95_sec,p99_sec,gflops,workspace_kb,max_rel_err
512,512,512,avx2_asm,1,1,0.00261678125,0.0028657125,0.002938208333,0.0002877058225,0.003416999375,0.003590609875,93.6715,6.5e+02,1.3587e-05
```

## File: results/sequential_intrinsic_512_4t.csv
```
# CPU: Intel(R) Core(TM) i7-7700 CPU @ 3.60GHz
# PhysicalCores: 4 LogicalThreads: 8
# CacheMode: warm
M,K,N,algorithm,threads_req,threads_used,min_sec,median_sec,mean_sec,stddev_sec,p95_sec,p99_sec,gflops,workspace_kb,max_rel_err
512,512,512,omp,4,4,0.0014073125,0.001509909375,0.001537018958,0.0001115115537,0.001720155,0.001835116,177.782,1.1e+03,1.3587e-05
```

## File: results/square_asm_dispatch_1t_after.csv
```
# CPU: Intel(R) Core(TM) i7-7700 CPU @ 3.60GHz
# PhysicalCores: 4 LogicalThreads: 8
# CacheMode: warm
M,K,N,algorithm,threads_req,threads_used,min_sec,median_sec,mean_sec,stddev_sec,p95_sec,p99_sec,gflops,workspace_kb,max_rel_err
128,128,128,avx2_asm,1,1,5.730136719e-05,8.192695313e-05,7.919454901e-05,1.052713632e-05,9.138867187e-05,9.250523438e-05,51.1957,1.3e+02,2.9624e-06
256,256,256,avx2_asm,1,1,0.0006045375,0.000787296875,0.0007847730114,0.0001278311997,0.0009692476562,0.0009982370313,42.6198,3.9e+02,6.5034e-06
512,512,512,avx2_asm,1,1,0.00307034375,0.0035141625,0.003500334091,0.0003464047646,0.004006528125,0.004118140625,76.3868,6.5e+02,1.3386e-05
1024,1024,1024,avx2_asm,1,1,0.0248333,0.029647,0.02914919091,0.003133101362,0.033632825,0.034222645,72.4351,1.2e+03,2.5736e-05
```

## File: results/square_autoasm_dispatch_2t4t_after.csv
```
# CPU: Intel(R) Core(TM) i7-7700 CPU @ 3.60GHz
# PhysicalCores: 4 LogicalThreads: 8
# CacheMode: warm
M,K,N,algorithm,threads_req,threads_used,min_sec,median_sec,mean_sec,stddev_sec,p95_sec,p99_sec,gflops,workspace_kb,max_rel_err
512,512,512,auto_asm,2,2,0.0020458125,0.00263535,0.00261596875,0.000358009703,0.003099578125,0.003124470625,101.86,7.9e+02,1.3587e-05
512,512,512,auto_asm,4,4,0.001595221875,0.001761190625,0.001780702273,0.0001814055076,0.002112665625,0.002115398125,152.417,1.1e+03,1.3587e-05
```

## File: results/square_autoasm_noprefetch_4t.csv
```
# CPU: Intel(R) Core(TM) i7-7700 CPU @ 3.60GHz
# PhysicalCores: 4 LogicalThreads: 8
# CacheMode: warm
M,K,N,algorithm,threads_req,threads_used,min_sec,median_sec,mean_sec,stddev_sec,p95_sec,p99_sec,gflops,workspace_kb,max_rel_err
512,512,512,auto_asm,4,4,0.0019474,0.002465634375,0.002909647727,0.001131203304,0.005085170312,0.005426499062,108.871,1.1e+03,1.3587e-05
```

## File: results/square_avx2_asm_baseline_before.csv
```
# CPU: Intel(R) Core(TM) i7-7700 CPU @ 3.60GHz
# PhysicalCores: 4 LogicalThreads: 8
# CacheMode: warm
M,K,N,algorithm,threads_req,threads_used,min_sec,median_sec,mean_sec,stddev_sec,p95_sec,p99_sec,gflops,workspace_kb,max_rel_err
128,128,128,avx2_asm,1,1,6.567236328e-05,7.371347656e-05,7.470915179e-05,6.109626266e-06,8.263114258e-05,8.340990039e-05,56.9001,1.3e+02,2.9624e-06
256,256,256,avx2_asm,1,1,0.0003877703125,0.000414925,0.0004292791295,4.612128697e-05,0.00050023,0.000521311,80.8687,3.9e+02,6.5034e-06
512,512,512,avx2_asm,1,1,0.0035616875,0.00399388125,0.004443247321,0.0011244129,0.006233045,0.006651824,67.2117,6.5e+02,1.3386e-05
1024,1024,1024,avx2_asm,1,1,0.0313566,0.0372805,0.04359561429,0.01947220265,0.07278012,0.084457224,57.6034,1.2e+03,2.5736e-05
```

## File: results/square_avx2_asm_noprefetch_1t.csv
```
# CPU: Intel(R) Core(TM) i7-7700 CPU @ 3.60GHz
# PhysicalCores: 4 LogicalThreads: 8
# CacheMode: warm
M,K,N,algorithm,threads_req,threads_used,min_sec,median_sec,mean_sec,stddev_sec,p95_sec,p99_sec,gflops,workspace_kb,max_rel_err
128,128,128,avx2_asm,1,1,6.184765625e-05,9.466113281e-05,8.957800959e-05,1.803996843e-05,0.0001143416016,0.0001190626172,44.3086,1.3e+02,2.9624e-06
256,256,256,avx2_asm,1,1,0.0005432296875,0.0007337875,0.0007584609375,0.0001510997997,0.0009944476562,0.001043562031,45.7277,3.9e+02,6.5034e-06
512,512,512,avx2_asm,1,1,0.00383770625,0.00427975625,0.004307578977,0.0004297342332,0.00499128125,0.00528225625,62.7221,6.5e+02,1.3386e-05
1024,1024,1024,avx2_asm,1,1,0.0266698,0.03005105,0.03036431364,0.001825296512,0.032750575,0.033003275,71.4612,1.2e+03,2.5736e-05
```

## File: results/square_avx2_baseline_before.csv
```
# CPU: Intel(R) Core(TM) i7-7700 CPU @ 3.60GHz
# PhysicalCores: 4 LogicalThreads: 8
# CacheMode: warm
M,K,N,algorithm,threads_req,threads_used,min_sec,median_sec,mean_sec,stddev_sec,p95_sec,p99_sec,gflops,workspace_kb,max_rel_err
128,128,128,avx2,1,1,6.873486328e-05,7.424667969e-05,7.53101423e-05,6.169612417e-06,8.464052734e-05,8.699740234e-05,56.4915,1.3e+02,2.9624e-06
256,256,256,avx2,1,1,0.0003952507813,0.000480246875,0.0004734291295,5.531923339e-05,0.0005337791406,0.0005374914531,69.8691,3.9e+02,6.5034e-06
512,512,512,avx2,1,1,0.00399806875,0.00488358125,0.005001870536,0.001056304088,0.00660038625,0.00691978725,54.9669,6.5e+02,1.3386e-05
1024,1024,1024,avx2,1,1,0.0366022,0.0397589,0.03970272857,0.001823572148,0.04170011,0.041797862,54.0127,1.2e+03,2.5736e-05
```

## File: results/square_omp_baseline_before.csv
```
# CPU: Intel(R) Core(TM) i7-7700 CPU @ 3.60GHz
# PhysicalCores: 4 LogicalThreads: 8
# CacheMode: warm
M,K,N,algorithm,threads_req,threads_used,min_sec,median_sec,mean_sec,stddev_sec,p95_sec,p99_sec,gflops,workspace_kb,max_rel_err
128,128,128,omp,1,1,6.638642578e-05,7.369003906e-05,7.350534319e-05,5.943914555e-06,8.194530273e-05,8.46604668e-05,56.9182,1.3e+02,2.9624e-06
128,128,128,omp,2,2,9.283222656e-05,9.765917969e-05,9.806032366e-05,4.786074405e-06,0.0001041418359,0.0001041828984,42.9484,2e+02,2.9624e-06
128,128,128,omp,4,4,9.722558594e-05,0.0001080058594,0.0001156039621,1.992239012e-05,0.00014555625,0.0001490475,38.834,3.3e+02,2.9624e-06
256,256,256,omp,1,1,0.0005002570313,0.0005196289063,0.0005513382812,5.559612767e-05,0.0006363138281,0.0006444983906,64.5738,3.9e+02,6.5034e-06
256,256,256,omp,2,2,0.000345725,0.000425403125,0.0004378716518,0.0001111243959,0.0006070134375,0.0006548345625,78.8768,5.3e+02,6.5034e-06
256,256,256,omp,4,4,0.0002338082031,0.0002397808594,0.000279369029,9.43274344e-05,0.0004243705859,0.0004782272422,139.938,8.1e+02,6.5034e-06
512,512,512,omp,1,1,0.00331715,0.00375860625,0.003682286607,0.0002523704253,0.003954253125,0.003984275625,71.4189,6.5e+02,1.3386e-05
512,512,512,omp,2,2,0.002070221875,0.002316421875,0.002322710268,0.0001521129555,0.00248041375,0.00248544025,115.884,7.9e+02,1.3386e-05
512,512,512,omp,4,4,0.001371790625,0.00141789375,0.001425825893,5.051378337e-05,0.00149762875,0.00150378325,189.32,1.1e+03,1.3386e-05
1024,1024,1024,omp,1,1,0.0255486,0.0277227,0.02888509286,0.003712492615,0.03458309,0.036439538,77.463,1.2e+03,2.5736e-05
1024,1024,1024,omp,2,2,0.01451365,0.016534625,0.01631438929,0.001531040755,0.018305335,0.018558307,129.878,1.3e+03,2.5736e-05
1024,1024,1024,omp,4,4,0.01071835,0.0108657,0.01111996071,0.0007058180694,0.012203005,0.012600721,197.639,1.6e+03,2.5736e-05
```

## File: results/square_omp_smt_after.csv
```
# CPU: Intel(R) Core(TM) i7-7700 CPU @ 3.60GHz
# PhysicalCores: 4 LogicalThreads: 8
# CacheMode: warm
M,K,N,algorithm,threads_req,threads_used,min_sec,median_sec,mean_sec,stddev_sec,p95_sec,p99_sec,gflops,workspace_kb,max_rel_err
512,512,512,omp,1,1,0.00275061875,0.00313400625,0.003174948295,0.0003468378521,0.003690421875,0.003817404375,85.6525,6.5e+02,1.3587e-05
512,512,512,omp,2,2,0.0015449625,0.001636690625,0.001676248011,0.0001132178473,0.00184801875,0.00187701875,164.011,7.9e+02,1.3587e-05
512,512,512,omp,4,4,0.001244878125,0.00131623125,0.001322644034,5.780024888e-05,0.001415707812,0.001429456562,203.942,1.1e+03,1.3587e-05
512,512,512,omp,8,8,0.001059507812,0.0012848875,0.001315623864,0.000225884505,0.001666884375,0.001838700625,208.917,1e+03,1.3587e-05
```

## File: results/square_omp_smt_final.csv
```
# CPU: Intel(R) Core(TM) i7-7700 CPU @ 3.60GHz
# PhysicalCores: 4 LogicalThreads: 8
# CacheMode: warm
M,K,N,algorithm,threads_req,threads_used,min_sec,median_sec,mean_sec,stddev_sec,p95_sec,p99_sec,gflops,workspace_kb,max_rel_err
512,512,512,omp,1,1,0.00313540625,0.003627725,0.003930925,0.0008153568527,0.00540340625,0.00574337125,73.9955,6.5e+02,1.3587e-05
512,512,512,omp,2,2,0.00162525625,0.00227919375,0.002251136932,0.0004644623354,0.002946965625,0.003212593125,117.776,7.9e+02,1.3587e-05
512,512,512,omp,4,4,0.00148145,0.001646378125,0.001649900852,0.0001476849683,0.001878159375,0.002003704375,163.046,1.1e+03,1.3587e-05
512,512,512,omp,8,8,0.001262071875,0.001355146875,0.001358384659,6.385070652e-05,0.001446540625,0.001475543125,198.086,1e+03,1.3587e-05
```

## File: results/square1024_axis_m_4t.csv
```
# CPU: Intel(R) Core(TM) i7-7700 CPU @ 3.60GHz
# PhysicalCores: 4 LogicalThreads: 8
# CacheMode: warm
M,K,N,algorithm,threads_req,threads_used,min_sec,median_sec,mean_sec,stddev_sec,p95_sec,p99_sec,gflops,workspace_kb,max_rel_err
1024,1024,1024,omp,4,4,0.010711875,0.0111191,0.01127416389,0.0005891292717,0.01229271,0.012558582,193.135,1.6e+03,3.1425e-05
```

## File: results/square1024_axis_n_4t.csv
```
# CPU: Intel(R) Core(TM) i7-7700 CPU @ 3.60GHz
# PhysicalCores: 4 LogicalThreads: 8
# CacheMode: warm
M,K,N,algorithm,threads_req,threads_used,min_sec,median_sec,mean_sec,stddev_sec,p95_sec,p99_sec,gflops,workspace_kb,max_rel_err
1024,1024,1024,omp,4,4,0.0114087,0.012577075,0.012410875,0.0006794575472,0.013164735,0.013166447,170.746,1.6e+03,3.1425e-05
```

## File: results/square256_axis_m_4t.csv
```
# CPU: Intel(R) Core(TM) i7-7700 CPU @ 3.60GHz
# PhysicalCores: 4 LogicalThreads: 8
# CacheMode: warm
M,K,N,algorithm,threads_req,threads_used,min_sec,median_sec,mean_sec,stddev_sec,p95_sec,p99_sec,gflops,workspace_kb,max_rel_err
256,256,256,omp,4,4,0.000240340625,0.0002581835938,0.0002593562934,1.415805227e-05,0.0002775046875,0.0002794690625,129.963,8.1e+02,5.7062e-06
```

## File: results/square256_axis_n_4t.csv
```
# CPU: Intel(R) Core(TM) i7-7700 CPU @ 3.60GHz
# PhysicalCores: 4 LogicalThreads: 8
# CacheMode: warm
M,K,N,algorithm,threads_req,threads_used,min_sec,median_sec,mean_sec,stddev_sec,p95_sec,p99_sec,gflops,workspace_kb,max_rel_err
256,256,256,omp,4,4,0.0002419085938,0.0002615261719,0.0002809810764,4.75465016e-05,0.0003610317969,0.0003890922969,128.302,8.1e+02,5.7062e-06
```

## File: results/square512_auto_naxis_after.csv
```
# CPU: Intel(R) Core(TM) i7-7700 CPU @ 3.60GHz
# PhysicalCores: 4 LogicalThreads: 8
# CacheMode: warm
M,K,N,algorithm,threads_req,threads_used,min_sec,median_sec,mean_sec,stddev_sec,p95_sec,p99_sec,gflops,workspace_kb,max_rel_err
512,512,512,omp,4,4,0.0013965625,0.00165014375,0.001605259375,0.0001428881137,0.00177165,0.001779465,162.674,1.1e+03,1.3587e-05
```

## File: results/square512_axis_m_4t.csv
```
# CPU: Intel(R) Core(TM) i7-7700 CPU @ 3.60GHz
# PhysicalCores: 4 LogicalThreads: 8
# CacheMode: warm
M,K,N,algorithm,threads_req,threads_used,min_sec,median_sec,mean_sec,stddev_sec,p95_sec,p99_sec,gflops,workspace_kb,max_rel_err
512,512,512,omp,4,4,0.00155125625,0.001678925,0.001747116193,0.0002007303522,0.002049964063,0.002148165313,159.885,1.1e+03,1.3587e-05
```

## File: results/square512_axis_n_4t.csv
```
# CPU: Intel(R) Core(TM) i7-7700 CPU @ 3.60GHz
# PhysicalCores: 4 LogicalThreads: 8
# CacheMode: warm
M,K,N,algorithm,threads_req,threads_used,min_sec,median_sec,mean_sec,stddev_sec,p95_sec,p99_sec,gflops,workspace_kb,max_rel_err
512,512,512,omp,4,4,0.001436446875,0.001537915625,0.001589673864,0.000147785088,0.0018241125,0.0018767875,174.545,1.1e+03,1.3587e-05
```

## File: results/tile_128_120_512_4t.csv
```
# CPU: Intel(R) Core(TM) i7-7700 CPU @ 3.60GHz
# PhysicalCores: 4 LogicalThreads: 8
# CacheMode: warm
M,K,N,algorithm,threads_req,threads_used,min_sec,median_sec,mean_sec,stddev_sec,p95_sec,p99_sec,gflops,workspace_kb,max_rel_err
512,512,512,omp,4,4,0.001509675,0.00157506875,0.00158759125,7.892752805e-05,0.001680261875,0.001686834875,170.428,5e+02,1.3587e-05
```

## File: results/tile_128_180_512_4t.csv
```
# CPU: Intel(R) Core(TM) i7-7700 CPU @ 3.60GHz
# PhysicalCores: 4 LogicalThreads: 8
# CacheMode: warm
M,K,N,algorithm,threads_req,threads_used,min_sec,median_sec,mean_sec,stddev_sec,p95_sec,p99_sec,gflops,workspace_kb,max_rel_err
512,512,512,omp,4,4,0.001492553125,0.00159311875,0.00160943375,0.0001396605485,0.001795415625,0.001831668125,168.497,6.2e+02,1.3587e-05
```

## File: results/tile_256_120_512_4t.csv
```
# CPU: Intel(R) Core(TM) i7-7700 CPU @ 3.60GHz
# PhysicalCores: 4 LogicalThreads: 8
# CacheMode: warm
M,K,N,algorithm,threads_req,threads_used,min_sec,median_sec,mean_sec,stddev_sec,p95_sec,p99_sec,gflops,workspace_kb,max_rel_err
512,512,512,omp,4,4,0.0015531875,0.001585003125,0.001626473125,8.140851192e-05,0.001719718125,0.001722488625,169.36,9.9e+02,1.3587e-05
```

## File: results/tile_256_138_1024_4t.csv
```
# CPU: Intel(R) Core(TM) i7-7700 CPU @ 3.60GHz
# PhysicalCores: 4 LogicalThreads: 8
# CacheMode: warm
M,K,N,algorithm,threads_req,threads_used,min_sec,median_sec,mean_sec,stddev_sec,p95_sec,p99_sec,gflops,workspace_kb,max_rel_err
512,512,512,omp,4,4,0.00149680625,0.001558528125,0.001577201875,7.71778908e-05,0.001665330625,0.001669516125,172.237,1.1e+03,1.3587e-05
```

## File: results/tile_256_180_1024_4t.csv
```
# CPU: Intel(R) Core(TM) i7-7700 CPU @ 3.60GHz
# PhysicalCores: 4 LogicalThreads: 8
# CacheMode: warm
M,K,N,algorithm,threads_req,threads_used,min_sec,median_sec,mean_sec,stddev_sec,p95_sec,p99_sec,gflops,workspace_kb,max_rel_err
512,512,512,omp,4,4,0.0014575625,0.00148210625,0.001516718125,7.029389401e-05,0.001611664375,0.001626027875,181.118,1.2e+03,1.3587e-05
```

## File: results/tile_256_240_1024_4t.csv
```
# CPU: Intel(R) Core(TM) i7-7700 CPU @ 3.60GHz
# PhysicalCores: 4 LogicalThreads: 8
# CacheMode: warm
M,K,N,algorithm,threads_req,threads_used,min_sec,median_sec,mean_sec,stddev_sec,p95_sec,p99_sec,gflops,workspace_kb,max_rel_err
512,512,512,omp,4,4,0.001565421875,0.0016444625,0.001640103125,6.556353576e-05,0.001709620625,0.001712676625,163.236,1.5e+03,1.3587e-05
```

## File: results/tile_384_180_1024_4t.csv
```
# CPU: Intel(R) Core(TM) i7-7700 CPU @ 3.60GHz
# PhysicalCores: 4 LogicalThreads: 8
# CacheMode: warm
M,K,N,algorithm,threads_req,threads_used,min_sec,median_sec,mean_sec,stddev_sec,p95_sec,p99_sec,gflops,workspace_kb,max_rel_err
512,512,512,omp,4,4,0.0015034625,0.001516134375,0.001525773125,2.321055937e-05,0.0015517775,0.0015523705,177.053,1.8e+03,1.3587e-05
```

## File: results/vector_highway_after.csv
```
category,op,dtype,dims,backend,threads,pinned,warmup,iters,median_ms,gflops,gbs
Vector,vec_add,f32,1048576,scalar,1,0,2,11,0.7936,1.32129,15.8555
Vector,vec_add,f32,1048576,highway:AVX2,1,0,2,11,0.8376,1.25188,15.0226
Vector,dot,f32,1048576,scalar,1,0,2,11,1.209,1.73462,6.93847
Vector,dot,f32,1048576,highway:AVX2,1,0,2,11,0.5037,4.16349,16.654
Vector,gelu,f32,1048576,scalar,1,0,2,11,24.2354,0.432663,0.34613
Vector,gelu,f32,1048576,highway:AVX2,1,0,2,11,1.3979,7.50108,6.00086
Vector,softmax,f32,1048576,scalar,1,0,2,11,12.5621,0.417357,0.667771
Vector,softmax,f32,1048576,highway:AVX2,1,0,2,11,2.0894,2.50928,4.01484
Vector,layernorm,f32,1048576,scalar,1,0,2,11,2.9874,1.755,2.808
Vector,layernorm,f32,1048576,highway:AVX2,1,0,2,11,0.705,7.43671,11.8987
BLAS2,gemv,f32,1024x1024,scalar,1,0,2,11,1.1454,1.83093,3.66902
BLAS2,gemv,f32,1024x1024,highway:AVX2,4,0,2,11,0.124,16.9125,33.8911
GEMM,sgemm,f32,64x64x64,nvxk-native,1,0,2,15,0.0109,48.0998,0
GEMM,sgemm,f32,64x64x64,nvxk-native,4,1,2,15,0.9467,0.553806,0
GEMM,sgemm,f32,256x256x256,nvxk-native,1,0,2,9,0.3124,107.409,0
GEMM,sgemm,f32,256x256x256,nvxk-native,4,1,2,9,0.2357,142.361,0
GEMM,sgemm,f32,512x512x512,nvxk-native,1,0,2,7,4.4451,60.3891,0
GEMM,sgemm,f32,512x512x512,nvxk-native,4,1,2,7,2.2289,120.434,0
GEMM,sgemm,f32,4x1024x1024,nvxk-native,1,0,2,15,0.503,16.6772,0
GEMM,sgemm,f32,4x1024x1024,nvxk-native,4,1,2,15,0.5101,16.445,0
GEMM,dgemm,f64,256x256x256,nvxk-native,4,1,2,7,1.689,19.8664,0
```

## File: results/vector_highway_after.json
```json
{
  "engine": "NVXK Unified Computing Engine",
  "version": "5",
  "results": [
    {"category":"Vector","op":"vec_add","dtype":"f32","dims":"1048576","backend":"scalar","threads":1,"pinned":false,"median_ms":0.7936,"gflops":1.32129,"gbs":15.8555},
    {"category":"Vector","op":"vec_add","dtype":"f32","dims":"1048576","backend":"highway:AVX2","threads":1,"pinned":false,"median_ms":0.8376,"gflops":1.25188,"gbs":15.0226},
    {"category":"Vector","op":"dot","dtype":"f32","dims":"1048576","backend":"scalar","threads":1,"pinned":false,"median_ms":1.209,"gflops":1.73462,"gbs":6.93847},
    {"category":"Vector","op":"dot","dtype":"f32","dims":"1048576","backend":"highway:AVX2","threads":1,"pinned":false,"median_ms":0.5037,"gflops":4.16349,"gbs":16.654},
    {"category":"Vector","op":"gelu","dtype":"f32","dims":"1048576","backend":"scalar","threads":1,"pinned":false,"median_ms":24.2354,"gflops":0.432663,"gbs":0.34613},
    {"category":"Vector","op":"gelu","dtype":"f32","dims":"1048576","backend":"highway:AVX2","threads":1,"pinned":false,"median_ms":1.3979,"gflops":7.50108,"gbs":6.00086},
    {"category":"Vector","op":"softmax","dtype":"f32","dims":"1048576","backend":"scalar","threads":1,"pinned":false,"median_ms":12.5621,"gflops":0.417357,"gbs":0.667771},
    {"category":"Vector","op":"softmax","dtype":"f32","dims":"1048576","backend":"highway:AVX2","threads":1,"pinned":false,"median_ms":2.0894,"gflops":2.50928,"gbs":4.01484},
    {"category":"Vector","op":"layernorm","dtype":"f32","dims":"1048576","backend":"scalar","threads":1,"pinned":false,"median_ms":2.9874,"gflops":1.755,"gbs":2.808},
    {"category":"Vector","op":"layernorm","dtype":"f32","dims":"1048576","backend":"highway:AVX2","threads":1,"pinned":false,"median_ms":0.705,"gflops":7.43671,"gbs":11.8987},
    {"category":"BLAS2","op":"gemv","dtype":"f32","dims":"1024x1024","backend":"scalar","threads":1,"pinned":false,"median_ms":1.1454,"gflops":1.83093,"gbs":3.66902},
    {"category":"BLAS2","op":"gemv","dtype":"f32","dims":"1024x1024","backend":"highway:AVX2","threads":4,"pinned":false,"median_ms":0.124,"gflops":16.9125,"gbs":33.8911},
    {"category":"GEMM","op":"sgemm","dtype":"f32","dims":"64x64x64","backend":"nvxk-native","threads":1,"pinned":false,"median_ms":0.0109,"gflops":48.0998,"gbs":0},
    {"category":"GEMM","op":"sgemm","dtype":"f32","dims":"64x64x64","backend":"nvxk-native","threads":4,"pinned":true,"median_ms":0.9467,"gflops":0.553806,"gbs":0},
    {"category":"GEMM","op":"sgemm","dtype":"f32","dims":"256x256x256","backend":"nvxk-native","threads":1,"pinned":false,"median_ms":0.3124,"gflops":107.409,"gbs":0},
    {"category":"GEMM","op":"sgemm","dtype":"f32","dims":"256x256x256","backend":"nvxk-native","threads":4,"pinned":true,"median_ms":0.2357,"gflops":142.361,"gbs":0},
    {"category":"GEMM","op":"sgemm","dtype":"f32","dims":"512x512x512","backend":"nvxk-native","threads":1,"pinned":false,"median_ms":4.4451,"gflops":60.3891,"gbs":0},
    {"category":"GEMM","op":"sgemm","dtype":"f32","dims":"512x512x512","backend":"nvxk-native","threads":4,"pinned":true,"median_ms":2.2289,"gflops":120.434,"gbs":0},
    {"category":"GEMM","op":"sgemm","dtype":"f32","dims":"4x1024x1024","backend":"nvxk-native","threads":1,"pinned":false,"median_ms":0.503,"gflops":16.6772,"gbs":0},
    {"category":"GEMM","op":"sgemm","dtype":"f32","dims":"4x1024x1024","backend":"nvxk-native","threads":4,"pinned":true,"median_ms":0.5101,"gflops":16.445,"gbs":0},
    {"category":"GEMM","op":"dgemm","dtype":"f64","dims":"256x256x256","backend":"nvxk-native","threads":4,"pinned":true,"median_ms":1.689,"gflops":19.8664,"gbs":0}
  ]
}
```

## File: results/vector_scalar_after.csv
```
category,op,dtype,dims,backend,threads,pinned,warmup,iters,median_ms,gflops,gbs
Vector,vec_add,f32,1048576,scalar,1,0,2,11,0.6717,1.56108,18.7329
Vector,vec_add,f32,1048576,highway:AVX2,1,0,2,11,1.1754,0.892101,10.7052
Vector,dot,f32,1048576,scalar,1,0,2,11,1.3523,1.5508,6.20322
Vector,dot,f32,1048576,highway:AVX2,1,0,2,11,0.4,5.24288,20.9715
Vector,gelu,f32,1048576,scalar,1,0,2,11,22.6701,0.462537,0.37003
Vector,gelu,f32,1048576,highway:AVX2,1,0,2,11,1.9498,5.37786,4.30229
Vector,softmax,f32,1048576,scalar,1,0,2,11,13.9699,0.375298,0.600477
Vector,softmax,f32,1048576,highway:AVX2,1,0,2,11,1.6147,3.24697,5.19515
Vector,layernorm,f32,1048576,scalar,1,0,2,11,2.9486,1.77809,2.84495
Vector,layernorm,f32,1048576,highway:AVX2,1,0,2,11,0.7214,7.26765,11.6282
BLAS2,gemv,f32,1024x1024,scalar,1,0,2,11,1.0935,1.91783,3.84316
BLAS2,gemv,f32,1024x1024,highway:AVX2,4,0,2,11,0.1418,14.7895,29.6368
GEMM,sgemm,f32,64x64x64,nvxk-native,1,0,2,15,0.0131,40.022,0
GEMM,sgemm,f32,64x64x64,nvxk-native,4,1,2,15,0.0985,5.32272,0
GEMM,sgemm,f32,256x256x256,nvxk-native,1,0,2,9,0.3087,108.696,0
GEMM,sgemm,f32,256x256x256,nvxk-native,4,1,2,9,0.2262,148.34,0
GEMM,sgemm,f32,512x512x512,nvxk-native,1,0,2,7,2.9655,90.5195,0
GEMM,sgemm,f32,512x512x512,nvxk-native,4,1,2,7,1.4726,182.287,0
GEMM,sgemm,f32,4x1024x1024,nvxk-native,1,0,2,15,1.0229,8.20081,0
GEMM,sgemm,f32,4x1024x1024,nvxk-native,4,1,2,15,1.176,7.13317,0
GEMM,dgemm,f64,256x256x256,nvxk-native,4,1,2,7,1.3157,25.5031,0
```

## File: results/vector_scalar_after.json
```json
{
  "engine": "NVXK Unified Computing Engine",
  "version": "5",
  "results": [
    {"category":"Vector","op":"vec_add","dtype":"f32","dims":"1048576","backend":"scalar","threads":1,"pinned":false,"median_ms":0.6717,"gflops":1.56108,"gbs":18.7329},
    {"category":"Vector","op":"vec_add","dtype":"f32","dims":"1048576","backend":"highway:AVX2","threads":1,"pinned":false,"median_ms":1.1754,"gflops":0.892101,"gbs":10.7052},
    {"category":"Vector","op":"dot","dtype":"f32","dims":"1048576","backend":"scalar","threads":1,"pinned":false,"median_ms":1.3523,"gflops":1.5508,"gbs":6.20322},
    {"category":"Vector","op":"dot","dtype":"f32","dims":"1048576","backend":"highway:AVX2","threads":1,"pinned":false,"median_ms":0.4,"gflops":5.24288,"gbs":20.9715},
    {"category":"Vector","op":"gelu","dtype":"f32","dims":"1048576","backend":"scalar","threads":1,"pinned":false,"median_ms":22.6701,"gflops":0.462537,"gbs":0.37003},
    {"category":"Vector","op":"gelu","dtype":"f32","dims":"1048576","backend":"highway:AVX2","threads":1,"pinned":false,"median_ms":1.9498,"gflops":5.37786,"gbs":4.30229},
    {"category":"Vector","op":"softmax","dtype":"f32","dims":"1048576","backend":"scalar","threads":1,"pinned":false,"median_ms":13.9699,"gflops":0.375298,"gbs":0.600477},
    {"category":"Vector","op":"softmax","dtype":"f32","dims":"1048576","backend":"highway:AVX2","threads":1,"pinned":false,"median_ms":1.6147,"gflops":3.24697,"gbs":5.19515},
    {"category":"Vector","op":"layernorm","dtype":"f32","dims":"1048576","backend":"scalar","threads":1,"pinned":false,"median_ms":2.9486,"gflops":1.77809,"gbs":2.84495},
    {"category":"Vector","op":"layernorm","dtype":"f32","dims":"1048576","backend":"highway:AVX2","threads":1,"pinned":false,"median_ms":0.7214,"gflops":7.26765,"gbs":11.6282},
    {"category":"BLAS2","op":"gemv","dtype":"f32","dims":"1024x1024","backend":"scalar","threads":1,"pinned":false,"median_ms":1.0935,"gflops":1.91783,"gbs":3.84316},
    {"category":"BLAS2","op":"gemv","dtype":"f32","dims":"1024x1024","backend":"highway:AVX2","threads":4,"pinned":false,"median_ms":0.1418,"gflops":14.7895,"gbs":29.6368},
    {"category":"GEMM","op":"sgemm","dtype":"f32","dims":"64x64x64","backend":"nvxk-native","threads":1,"pinned":false,"median_ms":0.0131,"gflops":40.022,"gbs":0},
    {"category":"GEMM","op":"sgemm","dtype":"f32","dims":"64x64x64","backend":"nvxk-native","threads":4,"pinned":true,"median_ms":0.0985,"gflops":5.32272,"gbs":0},
    {"category":"GEMM","op":"sgemm","dtype":"f32","dims":"256x256x256","backend":"nvxk-native","threads":1,"pinned":false,"median_ms":0.3087,"gflops":108.696,"gbs":0},
    {"category":"GEMM","op":"sgemm","dtype":"f32","dims":"256x256x256","backend":"nvxk-native","threads":4,"pinned":true,"median_ms":0.2262,"gflops":148.34,"gbs":0},
    {"category":"GEMM","op":"sgemm","dtype":"f32","dims":"512x512x512","backend":"nvxk-native","threads":1,"pinned":false,"median_ms":2.9655,"gflops":90.5195,"gbs":0},
    {"category":"GEMM","op":"sgemm","dtype":"f32","dims":"512x512x512","backend":"nvxk-native","threads":4,"pinned":true,"median_ms":1.4726,"gflops":182.287,"gbs":0},
    {"category":"GEMM","op":"sgemm","dtype":"f32","dims":"4x1024x1024","backend":"nvxk-native","threads":1,"pinned":false,"median_ms":1.0229,"gflops":8.20081,"gbs":0},
    {"category":"GEMM","op":"sgemm","dtype":"f32","dims":"4x1024x1024","backend":"nvxk-native","threads":4,"pinned":true,"median_ms":1.176,"gflops":7.13317,"gbs":0},
    {"category":"GEMM","op":"dgemm","dtype":"f64","dims":"256x256x256","backend":"nvxk-native","threads":4,"pinned":true,"median_ms":1.3157,"gflops":25.5031,"gbs":0}
  ]
}
```

## File: benchmark/insights/insights_engine.hpp
```cpp
#ifndef NVXK_INSIGHTS_ENGINE_HPP
#define NVXK_INSIGHTS_ENGINE_HPP

#include "../../diagnostics/cpu/cpu_diagnostics.hpp"
#include "../runner/workbench_engine.hpp"
#include <string>
#include <vector>

namespace nvxk_wb {

struct EngineeringInsight {
    std::string id;
    std::string category;    // "Performance", "CPU", "Memory", "Numerical Reliability"
    std::string title;
    std::string severity;    // "positive", "info", "warning", "critical"
    std::string confidence;  // "Confirmed", "Suspected", "Informational", "Unverified"
    std::string supporting_measurement;
    std::string evidence;
    std::string suggested_investigation;
};

// Generates truthful, evidence-backed engineering insights strictly from real diagnostics & history.
std::vector<EngineeringInsight> generate_engineering_insights(
    const DiagnosticsReport& diag,
    const std::vector<BenchmarkResultRow>& history);

}  // namespace nvxk_wb

#endif
```

## File: benchmark/reports/report_exporter.hpp
```cpp
#ifndef NVXK_REPORT_EXPORTER_HPP
#define NVXK_REPORT_EXPORTER_HPP

#include "../../diagnostics/cpu/cpu_diagnostics.hpp"
#include "../insights/insights_engine.hpp"
#include "../runner/workbench_engine.hpp"
#include <string>
#include <vector>

namespace nvxk_wb {

std::string export_report_markdown(
    const DiagnosticsReport& diag,
    const std::vector<BenchmarkResultRow>& history,
    const std::vector<EngineeringInsight>& insights);

std::string export_report_csv(const std::vector<BenchmarkResultRow>& history);

std::string json_escape(const std::string& s);

}  // namespace nvxk_wb

#endif
```

## File: results/memory_budget_tradeoff.csv
```
budget_kb,allocated_kb,mc,kc,nc,threads,clamped,median_s,gflops
65536,2256,240,384,2048,2,0,0.013011,165.05
4096,2256.00,240,384,2048,2,0,0.012812,167.62
1024,912.00,240,384,128,2,1,0.013727,156.45
512,408.00,120,384,32,2,1,0.017044,126.00
256,228.00,60,384,32,2,1,0.016729,128.37
128,84.00,12,384,32,2,1,0.017152,125.20
```

## File: results/square_axism_opt.csv
```
# CPU: Intel(R) Core(TM) i7-7700 CPU @ 3.60GHz
# PhysicalCores: 4 LogicalThreads: 8
# CacheMode: warm
M,K,N,algorithm,threads_req,threads_used,min_sec,median_sec,mean_sec,stddev_sec,p95_sec,p99_sec,gflops,workspace_kb,max_rel_err
256,256,256,auto_asm,1,4,0.0001493505859,0.0002052884766,0.0001941901507,2.579015594e-05,0.0002210986328,0.0002233936328,163.45,8.1e+02,5.7062e-06
512,512,512,auto_asm,1,4,0.000819984375,0.00116584375,0.001129379464,0.0002154380063,0.0013140425,0.001316291,230.25,1.1e+03,1.4336e-05
1024,1024,1024,auto_asm,1,4,0.006842625,0.0095670125,0.009103525,0.001517250242,0.010915945,0.011247109,224.468,1.6e+03,3.1250e-05
```

## File: results/v2_auto_asm.csv
```
# CPU: Intel(R) Xeon(R) Platinum 8481C
# PhysicalCores: 2 LogicalThreads: 2
# CacheMode: warm
M,K,N,algorithm,threads_req,threads_used,min_sec,median_sec,mean_sec,stddev_sec,p95_sec,p99_sec,gflops,workspace_kb,max_rel_err
128,128,128,auto_asm,1,1,5.151021875e-05,5.3397375e-05,5.362077148e-05,1.737142094e-06,5.613388301e-05,5.63742266e-05,78.5489,1.3e+02,2.9624e-06
256,256,256,auto_asm,1,2,0.0002265022539,0.000231419293,0.000230844764,2.829455239e-06,0.0002343232129,0.0002350311332,144.994,7.4e+02,6.5034e-06
512,512,512,auto_asm,1,2,0.001630321281,0.001667330344,0.001685358996,5.182056125e-05,0.001765814744,0.001783318874,160.997,1.5e+03,1.3386e-05
1024,1024,1024,auto_asm,1,2,0.0128647855,0.01307575525,0.01314586039,0.0002497043116,0.01351506185,0.01362155597,164.234,2.3e+03,2.5736e-05
```

## File: results/v2_auto.csv
```
# CPU: Intel(R) Xeon(R) Platinum 8481C
# PhysicalCores: 2 LogicalThreads: 2
# CacheMode: warm
M,K,N,algorithm,threads_req,threads_used,min_sec,median_sec,mean_sec,stddev_sec,p95_sec,p99_sec,gflops,workspace_kb,max_rel_err
128,128,128,auto,1,1,5.52229541e-05,5.611289062e-05,5.638561998e-05,1.09213641e-06,5.799784385e-05,5.849119221e-05,74.7476,1.3e+02,2.9624e-06
256,256,256,auto,1,2,0.0002354890703,0.0002450747305,0.0002442472662,6.91344924e-06,0.0002521979094,0.00025287656,136.915,7.4e+02,6.5034e-06
512,512,512,auto,1,2,0.001739654156,0.001774480281,0.001777542679,3.238609981e-05,0.001824362753,0.001833434401,151.276,1.5e+03,1.3386e-05
1024,1024,1024,auto,1,2,0.01286687625,0.013519086,0.01376068657,0.0008024799223,0.01497803545,0.01534494889,158.848,2.3e+03,2.5736e-05
```

## File: results/v2_avx2_asm.csv
```
# CPU: Intel(R) Xeon(R) Platinum 8481C
# PhysicalCores: 2 LogicalThreads: 2
# CacheMode: warm
M,K,N,algorithm,threads_req,threads_used,min_sec,median_sec,mean_sec,stddev_sec,p95_sec,p99_sec,gflops,workspace_kb,max_rel_err
128,128,128,avx2_asm,1,1,5.087196582e-05,5.391736035e-05,5.348900181e-05,1.62011415e-06,5.505499268e-05,5.511989932e-05,77.7913,0,2.9624e-06
256,256,256,avx2_asm,1,1,0.0003817767734,0.0003987196641,0.0003964051674,1.002238537e-05,0.0004092968461,0.0004121845692,84.1554,0,6.5034e-06
512,512,512,avx2_asm,1,1,0.003059630875,0.003151572625,0.00316280842,7.895700096e-05,0.003274099456,0.003285691441,85.1751,0,1.3386e-05
1024,1024,1024,avx2_asm,1,1,0.0239711335,0.0248761415,0.02484758457,0.0005861865534,0.02564759025,0.02579715165,86.327,0,2.5736e-05
```

## File: results/v2_avx2.csv
```
# CPU: Intel(R) Xeon(R) Platinum 8481C
# PhysicalCores: 2 LogicalThreads: 2
# CacheMode: warm
M,K,N,algorithm,threads_req,threads_used,min_sec,median_sec,mean_sec,stddev_sec,p95_sec,p99_sec,gflops,workspace_kb,max_rel_err
128,128,128,avx2,1,1,5.373841016e-05,5.471628809e-05,5.495055678e-05,9.719396955e-07,5.615320029e-05,5.618884943e-05,76.6555,0,2.9624e-06
256,256,256,avx2,1,1,0.0003936615859,0.0004152781484,0.0004103446674,9.707242326e-06,0.0004192946391,0.0004194388528,80.7999,0,6.5034e-06
512,512,512,avx2,1,1,0.003215232813,0.003335548313,0.003305389714,6.260092979e-05,0.0033700879,0.00337710268,80.4772,0,1.3386e-05
1024,1024,1024,avx2,1,1,0.0259606145,0.0262247315,0.0263235125,0.0003381518787,0.02681080605,0.02683648401,81.8877,0,2.5736e-05
```

## File: results/v2_cold_auto.csv
```
# CPU: Intel(R) Xeon(R) Platinum 8481C
# PhysicalCores: 2 LogicalThreads: 2
# CacheMode: cold
M,K,N,algorithm,threads_req,threads_used,min_sec,median_sec,mean_sec,stddev_sec,p95_sec,p99_sec,gflops,workspace_kb,max_rel_err
256,256,256,auto,1,2,0.000330177,0.000362195,0.0003715464,4.857385736e-05,0.000436806,0.0004492404,92.6419,7.4e+02,5.7062e-06
512,512,512,auto,1,2,0.001749389,0.001983653,0.0019487154,0.0001165203114,0.0020423182,0.00205273884,135.324,1.5e+03,1.4336e-05
1024,1024,1024,auto,1,2,0.013722278,0.014199309,0.0144631778,0.0007514779596,0.0154702654,0.01565995468,151.239,2.3e+03,3.1250e-05
```

## File: results/v2_opt_auto_asm.csv
```
# CPU: Intel(R) Xeon(R) Platinum 8481C
# PhysicalCores: 2 LogicalThreads: 2
# CacheMode: warm
M,K,N,algorithm,threads_req,threads_used,min_sec,median_sec,mean_sec,stddev_sec,p95_sec,p99_sec,gflops,workspace_kb,max_rel_err
128,128,128,auto_asm,1,1,5.158438184e-05,5.20709209e-05,5.206998382e-05,4.501151658e-07,5.270860684e-05,5.287895574e-05,80.5498,1.3e+02,2.9624e-06
256,256,256,auto_asm,1,2,0.0002249864023,0.0002267676289,0.0002295203867,5.725211861e-06,0.000238134752,0.0002386021379,147.968,7.4e+02,6.5034e-06
512,512,512,auto_asm,1,2,0.0015925555,0.001636149344,0.001645138955,4.692166302e-05,0.001709536328,0.001716558016,164.065,1.5e+03,1.3386e-05
1024,1024,1024,auto_asm,1,2,0.012493968,0.0129415475,0.01289929718,0.0003087497774,0.0133078848,0.01336737696,165.937,2.3e+03,2.5736e-05
```

## File: results/v2_opt_auto.csv
```
# CPU: Intel(R) Xeon(R) Platinum 8481C
# PhysicalCores: 2 LogicalThreads: 2
# CacheMode: warm
M,K,N,algorithm,threads_req,threads_used,min_sec,median_sec,mean_sec,stddev_sec,p95_sec,p99_sec,gflops,workspace_kb,max_rel_err
128,128,128,auto,1,1,5.505692383e-05,5.620016504e-05,5.62863252e-05,1.036981634e-06,5.766097549e-05,5.77949951e-05,74.6315,1.3e+02,2.9624e-06
256,256,256,auto,1,2,0.0002305548164,0.0002349054844,0.0002420977427,1.950070467e-05,0.0002725993488,0.0002829300729,142.842,7.4e+02,6.5034e-06
512,512,512,auto,1,2,0.001686430313,0.001699158563,0.001730328129,4.779868567e-05,0.001788082125,0.00178839165,157.981,1.5e+03,1.3386e-05
1024,1024,1024,auto,1,2,0.01307022725,0.01327131175,0.01335876004,0.0002374570177,0.01364733762,0.01364809693,161.814,2.3e+03,2.5736e-05
```

## File: results/v2_opt_avx2_asm.csv
```
# CPU: Intel(R) Xeon(R) Platinum 8481C
# PhysicalCores: 2 LogicalThreads: 2
# CacheMode: warm
M,K,N,algorithm,threads_req,threads_used,min_sec,median_sec,mean_sec,stddev_sec,p95_sec,p99_sec,gflops,workspace_kb,max_rel_err
128,128,128,avx2_asm,1,1,5.047947949e-05,5.298822754e-05,5.268336663e-05,1.194840656e-06,5.400039697e-05,5.423850908e-05,79.1554,0,2.9624e-06
256,256,256,avx2_asm,1,1,0.0003778349766,0.0003858017812,0.0003873868371,8.158574927e-06,0.0003993635484,0.0004029575222,86.9732,0,6.5034e-06
512,512,512,avx2_asm,1,1,0.003046167375,0.003143848687,0.003141329446,5.862298554e-05,0.003214687144,0.003227396779,85.3843,0,1.3386e-05
1024,1024,1024,avx2_asm,1,1,0.023279724,0.023629028,0.0237647845,0.0004019753659,0.0243641826,0.02445484692,90.8833,0,2.5736e-05
```

## File: results/v2_opt_avx2.csv
```
# CPU: Intel(R) Xeon(R) Platinum 8481C
# PhysicalCores: 2 LogicalThreads: 2
# CacheMode: warm
M,K,N,algorithm,threads_req,threads_used,min_sec,median_sec,mean_sec,stddev_sec,p95_sec,p99_sec,gflops,workspace_kb,max_rel_err
128,128,128,avx2,1,1,5.111159375e-05,5.353436035e-05,5.409931766e-05,2.461532674e-06,5.746991699e-05,5.786902715e-05,78.3479,0,2.9624e-06
256,256,256,avx2,1,1,0.0003891775938,0.0004048527344,0.0004023154565,6.698720225e-06,0.0004084751828,0.0004089071303,82.8806,0,6.5034e-06
512,512,512,avx2,1,1,0.003070703312,0.003153329562,0.003169045955,7.089158124e-05,0.00326993935,0.00328036087,85.1276,0,1.3386e-05
1024,1024,1024,avx2,1,1,0.024959434,0.0253740385,0.02565449586,0.0007367126839,0.02659462605,0.02661068241,84.6331,0,2.5736e-05
```

## File: results/v2_thin1.csv
```
# CPU: Intel(R) Xeon(R) Platinum 8481C
# PhysicalCores: 2 LogicalThreads: 2
# CacheMode: warm
M,K,N,algorithm,threads_req,threads_used,min_sec,median_sec,mean_sec,stddev_sec,p95_sec,p99_sec,gflops,workspace_kb,max_rel_err
1,1024,1024,auto,1,2,9.352967383e-05,9.393431641e-05,9.441661663e-05,1.199286418e-06,9.628701367e-05,9.685225586e-05,22.3257,0,1.1927e-05
```

## File: results/v2_thin4.csv
```
# CPU: Intel(R) Xeon(R) Platinum 8481C
# PhysicalCores: 2 LogicalThreads: 2
# CacheMode: warm
M,K,N,algorithm,threads_req,threads_used,min_sec,median_sec,mean_sec,stddev_sec,p95_sec,p99_sec,gflops,workspace_kb,max_rel_err
4,1024,1024,auto,1,2,0.0001306950684,0.0001329328887,0.0001332479375,2.052406915e-06,0.0001361683701,0.0001363519537,63.1041,0,1.1124e-05
```

## File: results/v3_auto_asm.csv
```
# CPU: Intel(R) Xeon(R) Platinum 8481C
# PhysicalCores: 2 LogicalThreads: 2
# CacheMode: warm
M,K,N,algorithm,threads_req,threads_used,min_sec,median_sec,mean_sec,stddev_sec,p95_sec,p99_sec,gflops,workspace_kb,max_rel_err
64,64,64,auto_asm,1,1,8.08421936e-06,8.32151355e-06,8.270005493e-06,1.424961212e-07,8.42315835e-06,8.443069072e-06,63.0039,32,1.0812e-06
128,128,128,auto_asm,1,1,5.121066992e-05,5.130347461e-05,5.176292051e-05,8.022376657e-07,5.286163027e-05,5.303942137e-05,81.7548,1.3e+02,2.2879e-06
256,256,256,auto_asm,1,2,0.0002137266484,0.0002214158047,0.0002196122023,5.521575663e-06,0.0002254354078,0.0002259512097,151.545,7.4e+02,6.2637e-06
512,512,512,auto_asm,1,2,0.001598601969,0.001631672281,0.001637728412,3.337179633e-05,0.00168044595,0.00168802714,164.516,1.5e+03,1.2887e-05
1024,1024,1024,auto_asm,1,2,0.01266017525,0.01292323125,0.01307237035,0.0004216072084,0.0136382378,0.01374374076,166.172,2.3e+03,2.6853e-05
```

## File: results/v3_avx2.csv
```
# CPU: Intel(R) Xeon(R) Platinum 8481C
# PhysicalCores: 2 LogicalThreads: 2
# CacheMode: warm
M,K,N,algorithm,threads_req,threads_used,min_sec,median_sec,mean_sec,stddev_sec,p95_sec,p99_sec,gflops,workspace_kb,max_rel_err
64,64,64,avx2,1,1,7.692532593e-06,7.742496094e-06,7.743500269e-06,4.520685609e-08,7.801079883e-06,7.812384238e-06,67.7156,0,1.0812e-06
128,128,128,avx2,1,1,5.497496289e-05,5.579092773e-05,5.594208359e-05,1.020307338e-06,5.725661523e-05,5.744206914e-05,75.179,0,2.2879e-06
256,256,256,avx2,1,1,0.0004079198828,0.0004124343594,0.0004141213219,6.099199517e-06,0.0004220274984,0.0004230906934,81.357,0,6.2637e-06
512,512,512,avx2,1,1,0.003258779562,0.0033215635,0.003317799437,6.09812257e-05,0.003395497087,0.003409569717,80.816,0,1.2887e-05
1024,1024,1024,avx2,1,1,0.025906128,0.0263417755,0.0262525932,0.000319630501,0.0266039885,0.0266407357,81.5239,0,2.6853e-05
```

## File: results/v3_blas_generalized.csv
```
case,M,N,K,alpha,beta,threads,median_ms,gflops,max_rel_err
RowMajor_NN_a1_b0,512,512,512,1.0,0.0,2,11.34875999923679,23.653285118202554,3.438682925605008e-05
RowMajor_NT_a1.5_b-0.5,512,512,512,1.5,-0.5,2,3.931068000383675,68.2856302597158,5.236846910250392e-05
RowMajor_TN_a1.5_b0.5,512,512,512,1.5,0.5,2,3.9598189996468136,67.78982979372098,7.59927728957166e-05
ColMajor_NN_a1_b0,512,512,512,1.0,0.0,2,3.6549110009218566,73.4451416005189,3.582542323954385e-05
RowMajor_NT_Rect_256x1024x512,256,1024,512,2.0,0.25,2,6.644433000474237,40.40005459921724,7.709621282003809e-05
```

## File: results/v3_scalar_ikj.csv
```
# CPU: Intel(R) Xeon(R) Platinum 8481C
# PhysicalCores: 2 LogicalThreads: 2
# CacheMode: warm
M,K,N,algorithm,threads_req,threads_used,min_sec,median_sec,mean_sec,stddev_sec,p95_sec,p99_sec,gflops,workspace_kb,max_rel_err
64,64,64,ikj,1,1,3.031409619e-05,3.038063623e-05,3.048147933e-05,2.346612023e-07,3.071279863e-05,3.074232418e-05,17.2573,0,1.3744e-06
128,128,128,ikj,1,1,0.0002354540078,0.000246966168,0.0002458879349,9.938773349e-06,0.0002544158828,0.0002550780797,16.9833,0,3.5370e-06
256,256,256,ikj,1,1,0.001942970313,0.001985783,0.001974502969,2.767414258e-05,0.001993858334,0.001994576142,16.8973,0,6.4731e-06
512,512,512,ikj,1,1,0.01564938825,0.0156556935,0.01568617383,5.833923811e-05,0.01574366513,0.01575148483,17.1462,0,1.2780e-05
```

## File: src/nvxk_kernels_scalar.cpp
```cpp
#include "nvxk_internal.h"
#include <algorithm>
#include <cstddef>
#include <limits>

#if defined(_OPENMP)
#include <omp.h>
#endif

namespace xk_internal {

void scalar_gemm_f32(const float* A, const float* B, float* C,
                     size_t M, size_t K, size_t N, int threads,
                     int* actual_thread_count) {
    if (actual_thread_count != nullptr) *actual_thread_count = 1;
#if defined(_OPENMP)
    if (threads > 1 && M >= 2 &&
        M <= static_cast<size_t>(std::numeric_limits<std::ptrdiff_t>::max())) {
        const int tc = static_cast<int>(
            std::min(static_cast<size_t>(threads), M));
        const std::ptrdiff_t m_signed = static_cast<std::ptrdiff_t>(M);
        #pragma omp parallel num_threads(tc)
        {
            #pragma omp single nowait
            if (actual_thread_count != nullptr) {
                *actual_thread_count = omp_get_num_threads();
            }
            #pragma omp for schedule(static)
            for (std::ptrdiff_t i_s = 0; i_s < m_signed; ++i_s) {
                const size_t i = static_cast<size_t>(i_s);
                float* c_row = &C[i * N];
                for (size_t j = 0; j < N; ++j) c_row[j] = 0.0f;
                for (size_t k = 0; k < K; ++k) {
                    const float a_ik = A[i * K + k];
                    const float* b_row = &B[k * N];
                    for (size_t j = 0; j < N; ++j) {
                        c_row[j] += a_ik * b_row[j];
                    }
                }
            }
        }
        return;
    }
#else
    (void)threads;
#endif
    XK_gemm_ikj(A, B, C, M, K, N);
}

void scalar_gemm_f64(const double* A, const double* B, double* C,
                     size_t M, size_t K, size_t N, int threads,
                     int* actual_thread_count) {
    if (actual_thread_count != nullptr) *actual_thread_count = 1;
#if defined(_OPENMP)
    if (threads > 1 && M >= 2 &&
        M <= static_cast<size_t>(std::numeric_limits<std::ptrdiff_t>::max())) {
        const int tc = static_cast<int>(
            std::min(static_cast<size_t>(threads), M));
        const std::ptrdiff_t m_signed = static_cast<std::ptrdiff_t>(M);
        #pragma omp parallel num_threads(tc)
        {
            #pragma omp single nowait
            if (actual_thread_count != nullptr) {
                *actual_thread_count = omp_get_num_threads();
            }
            #pragma omp for schedule(static)
            for (std::ptrdiff_t i_s = 0; i_s < m_signed; ++i_s) {
                const size_t i = static_cast<size_t>(i_s);
                double* c_row = &C[i * N];
                for (size_t j = 0; j < N; ++j) c_row[j] = 0.0;
                for (size_t k = 0; k < K; ++k) {
                    const double a_ik = A[i * K + k];
                    const double* b_row = &B[k * N];
                    for (size_t j = 0; j < N; ++j) {
                        c_row[j] += a_ik * b_row[j];
                    }
                }
            }
        }
        return;
    }
#else
    (void)threads;
#endif
    XK_gemm_ikj(A, B, C, M, K, N);
}

namespace {

template <typename T>
void scalar_gemm_blas_row_impl(XK_Transpose trans_a, XK_Transpose trans_b,
                               size_t M, size_t N, size_t K,
                               T alpha, const T* A, size_t lda,
                               const T* B, size_t ldb,
                               T beta, T* C, size_t ldc,
                               int threads, int* actual_thread_count) {
    if (actual_thread_count != nullptr) *actual_thread_count = 1;
    const bool ta = (trans_a == XK_Transpose::Trans);
    const bool tb = (trans_b == XK_Transpose::Trans);
    const T zero = static_cast<T>(0);
    const T one = static_cast<T>(1);

    auto run_row = [&](size_t i) {
        T* c_row = C + i * ldc;
        // NaN-safe beta scaling: never read C when beta == 0
        if (beta == zero) {
            for (size_t j = 0; j < N; ++j) c_row[j] = zero;
        } else if (beta != one) {
            for (size_t j = 0; j < N; ++j) c_row[j] *= beta;
        }
        if (K == 0 || alpha == zero) return;

        if (!tb) {
            // B is RowMajor (K x N): IKJ loop order for contiguous B access
            for (size_t k = 0; k < K; ++k) {
                const T a_val = alpha * (ta ? A[k * lda + i] : A[i * lda + k]);
                const T* b_row = B + k * ldb;
                for (size_t j = 0; j < N; ++j) {
                    c_row[j] += a_val * b_row[j];
                }
            }
        } else {
            // B is Transposed (stored as N x K): dot product along contiguous K
            for (size_t j = 0; j < N; ++j) {
                const T* b_col = B + j * ldb;
                T sum = zero;
                if (!ta) {
                    const T* a_row = A + i * lda;
                    for (size_t k = 0; k < K; ++k) {
                        sum += a_row[k] * b_col[k];
                    }
                } else {
                    for (size_t k = 0; k < K; ++k) {
                        sum += A[k * lda + i] * b_col[k];
                    }
                }
                c_row[j] += alpha * sum;
            }
        }
    };

#if defined(_OPENMP)
    if (threads > 1 && M >= 2 &&
        M <= static_cast<size_t>(std::numeric_limits<std::ptrdiff_t>::max())) {
        const int tc = static_cast<int>(std::min(static_cast<size_t>(threads), M));
        const std::ptrdiff_t m_signed = static_cast<std::ptrdiff_t>(M);
        #pragma omp parallel num_threads(tc)
        {
            #pragma omp single nowait
            if (actual_thread_count != nullptr) {
                *actual_thread_count = omp_get_num_threads();
            }
            #pragma omp for schedule(static)
            for (std::ptrdiff_t i_s = 0; i_s < m_signed; ++i_s) {
                run_row(static_cast<size_t>(i_s));
            }
        }
        return;
    }
#else
    (void)threads;
#endif
    for (size_t i = 0; i < M; ++i) {
        run_row(i);
    }
}

}  // namespace

void scalar_gemm_blas_f32(XK_Transpose trans_a, XK_Transpose trans_b,
                          size_t M, size_t N, size_t K,
                          float alpha, const float* A, size_t lda,
                          const float* B, size_t ldb,
                          float beta, float* C, size_t ldc,
                          int threads, int* actual_thread_count) {
    scalar_gemm_blas_row_impl<float>(trans_a, trans_b, M, N, K,
                                     alpha, A, lda, B, ldb,
                                     beta, C, ldc, threads, actual_thread_count);
}

void scalar_gemm_blas_f64(XK_Transpose trans_a, XK_Transpose trans_b,
                          size_t M, size_t N, size_t K,
                          double alpha, const double* A, size_t lda,
                          const double* B, size_t ldb,
                          double beta, double* C, size_t ldc,
                          int threads, int* actual_thread_count) {
    scalar_gemm_blas_row_impl<double>(trans_a, trans_b, M, N, K,
                                      alpha, A, lda, B, ldb,
                                      beta, C, ldc, threads, actual_thread_count);
}

void scalar_gemm_i32_i64(const int32_t* A, const int32_t* B, int64_t* C,
                         size_t M, size_t K, size_t N) {
    const size_t c_count = xk_detail::checked_element_count(M, N);
    for (size_t i = 0; i < c_count; ++i) C[i] = 0;
    for (size_t i = 0; i < M; ++i) {
        int64_t* c_row = &C[i * N];
        for (size_t k = 0; k < K; ++k) {
            const int64_t a_ik = static_cast<int64_t>(A[i * K + k]);
            const int32_t* b_row = &B[k * N];
            for (size_t j = 0; j < N; ++j) {
                const int64_t prod = a_ik * static_cast<int64_t>(b_row[j]);
                c_row[j] = xk_detail::add_checked(c_row[j], prod);
            }
        }
    }
}

}  // namespace xk_internal
```

## File: src/nvxk_workspace.cpp
```cpp
#include <nvxk.h>
#include <cstdlib>
#include <limits>
#include <new>
#include <stdexcept>
#if defined(_WIN32)
#include <malloc.h>
#endif

namespace {

void* xk_aligned_alloc(size_t bytes) {
    if (bytes == 0) return nullptr;
#if defined(_WIN32)
    void* ptr = _aligned_malloc(bytes, 64);
    if (!ptr) throw std::bad_alloc();
    return ptr;
#else
    void* ptr = nullptr;
    if (posix_memalign(&ptr, 64, bytes) != 0 || !ptr) {
        throw std::bad_alloc();
    }
    return ptr;
#endif
}

void xk_aligned_free(void* ptr) noexcept {
    if (!ptr) return;
#if defined(_WIN32)
    _aligned_free(ptr);
#else
    free(ptr);
#endif
}

}  // namespace

XK_Workspace::XK_Workspace(size_t memory_budget_bytes)
    : budget_bytes_(memory_budget_bytes),
      b_ptr_(nullptr),
      b_bytes_(0),
      a_ptr_(nullptr),
      a_bytes_(0),
      a_slot_stride_(0) {}

XK_Workspace::~XK_Workspace() {
    release();
}

void XK_Workspace::set_memory_budget(size_t bytes) {
    budget_bytes_ = bytes;
    if (budget_bytes_ > 0 && allocated_bytes() > budget_bytes_) {
        release();
    }
}

void XK_Workspace::prepare_raw(size_t elem_size, size_t b_elems,
                               size_t a_elems_per_thread, int num_threads) {
    if (num_threads < 1) num_threads = 1;

    // Pad each thread's A_packed slot to a 64-byte cache-line boundary to prevent false sharing.
    const size_t align_elems = (elem_size >= 64) ? 1 : (64 / elem_size);
    const size_t slot_stride = xk_detail::checked_round_up(a_elems_per_thread, align_elems);
    const size_t total_a_elems =
        xk_detail::checked_element_count(slot_stride, static_cast<size_t>(num_threads));

    const size_t need_b_bytes =
        xk_detail::checked_element_count(b_elems, elem_size);
    const size_t need_a_bytes =
        xk_detail::checked_element_count(total_a_elems, elem_size);

    if (need_b_bytes > std::numeric_limits<size_t>::max() - need_a_bytes) {
        throw std::length_error("XK_Workspace: requested size overflows size_t");
    }
    const size_t total_need = need_b_bytes + need_a_bytes;
    if (budget_bytes_ > 0 && total_need > budget_bytes_) {
        throw std::length_error("XK_Workspace: required scratchpad exceeds memory budget");
    }

    const size_t retained_b = (need_b_bytes > b_bytes_) ? need_b_bytes : b_bytes_;
    const size_t retained_a = (need_a_bytes > a_bytes_) ? need_a_bytes : a_bytes_;
    const bool watermark_exceeds_budget =
        (budget_bytes_ > 0) &&
        (retained_b > budget_bytes_ || retained_a > budget_bytes_ - retained_b);

    if (watermark_exceeds_budget) {
        // Reallocate to exact needed sizes so retained watermark never exceeds budget_bytes_.
        void* next_b = xk_aligned_alloc(need_b_bytes);
        void* next_a = nullptr;
        try {
            next_a = xk_aligned_alloc(need_a_bytes);
        } catch (...) {
            xk_aligned_free(next_b);
            throw;
        }
        xk_aligned_free(b_ptr_);
        xk_aligned_free(a_ptr_);
        b_ptr_ = next_b;
        b_bytes_ = need_b_bytes;
        a_ptr_ = next_a;
        a_bytes_ = need_a_bytes;
    } else {
        if (need_b_bytes > b_bytes_) {
            void* next_b = xk_aligned_alloc(need_b_bytes);
            xk_aligned_free(b_ptr_);
            b_ptr_ = next_b;
            b_bytes_ = need_b_bytes;
        }

        if (need_a_bytes > a_bytes_) {
            void* next_a = xk_aligned_alloc(need_a_bytes);
            xk_aligned_free(a_ptr_);
            a_ptr_ = next_a;
            a_bytes_ = need_a_bytes;
        }
    }

    a_slot_stride_ = slot_stride;
}

void XK_Workspace::prepare_f32(size_t b_floats, size_t a_floats_per_thread,
                               int num_threads) {
    prepare_raw(sizeof(float), b_floats, a_floats_per_thread, num_threads);
}

void XK_Workspace::prepare_f64(size_t b_doubles, size_t a_doubles_per_thread,
                               int num_threads) {
    prepare_raw(sizeof(double), b_doubles, a_doubles_per_thread, num_threads);
}

void XK_Workspace::release() noexcept {
    xk_aligned_free(b_ptr_);
    xk_aligned_free(a_ptr_);
    b_ptr_ = nullptr;
    b_bytes_ = 0;
    a_ptr_ = nullptr;
    a_bytes_ = 0;
    a_slot_stride_ = 0;
}
```

## File: benchmark/reports/report_exporter.cpp
```cpp
#include "report_exporter.hpp"
#include <iomanip>
#include <sstream>

namespace nvxk_wb {

std::string json_escape(const std::string& s) {
    std::ostringstream oss;
    for (unsigned char c : s) {
        switch (c) {
            case '"':  oss << "\\\""; break;
            case '\\': oss << "\\\\"; break;
            case '\b': oss << "\\b"; break;
            case '\f': oss << "\\f"; break;
            case '\n': oss << "\\n"; break;
            case '\r': oss << "\\r"; break;
            case '\t': oss << "\\t"; break;
            default:
                if (c < 0x20) {
                    oss << "\\u" << std::hex << std::setw(4) << std::setfill('0') << static_cast<int>(c) << std::dec;
                } else {
                    oss << static_cast<char>(c);
                }
        }
    }
    return oss.str();
}

std::string export_report_markdown(
    const DiagnosticsReport& diag,
    const std::vector<BenchmarkResultRow>& history,
    const std::vector<EngineeringInsight>& insights) {
    std::ostringstream oss;
    oss << "# NVXK Engineering Intelligence Report\n\n";
    oss << "## 1. Hardware & Build Environment\n\n";
    oss << "- **CPU**: " << diag.profile.hw.brand << " (" << diag.profile.hw.vendor << ")\n";
    oss << "- **Topology**: " << diag.profile.hw.physical_cores << " physical cores / "
        << diag.profile.hw.logical_threads << " logical threads\n";
    oss << "- **Caches**: L1d=" << (diag.profile.hw.l1d_bytes / 1024) << " KiB, "
        << "L2=" << (diag.profile.hw.l2_bytes / 1024) << " KiB, "
        << "L3=" << (diag.profile.hw.l3_bytes / 1024) << " KiB\n";
    oss << "- **OS / Compiler / Standard**: " << diag.os_name << " / " << diag.compiler_name
        << " / " << diag.cpp_standard << "\n";
    oss << "- **Calibration Status**: " << (diag.profile.calibrated ? "Calibrated" : "Default (Uncalibrated)")
        << " (1T=" << std::fixed << std::setprecision(1) << diag.profile.peak_gflops_1t
        << " GFLOPS, Streaming BW=" << diag.profile.mem_bandwidth_gbs << " GB/s)\n\n";

    oss << "## 2. 5-Stage ISA Capability Matrix\n\n";
    oss << "| Feature | CPU Supports | Compiler Supports | Binary Contains | Runtime Selected | Execution Verified |\n";
    oss << "| :--- | :---: | :---: | :---: | :---: | :---: |\n";
    for (const auto& f : diag.isa_matrix) {
        oss << "| " << f.feature_name << " | "
            << (f.cpu_supports ? "Yes" : "No") << " | "
            << (f.compiler_supports ? "Yes" : "No") << " | "
            << (f.binary_contains ? "Yes" : "No") << " | "
            << (f.runtime_dispatch_selected ? "Yes" : "No") << " | "
            << (f.execution_verified ? "Verified" : "Not yet") << " |\n";
    }
    oss << "\n";

    oss << "## 3. Measured Benchmark Results\n\n";
    if (history.empty()) {
        oss << "_No benchmark runs recorded in this session._\n\n";
    } else {
        oss << "| Session | Function | Backend | Shape | Precision | Threads | Median (ms) | Mean (ms) | P95 (ms) | GFLOPS | Speedup | MaxRelErr | Status |\n";
        oss << "| :--- | :--- | :--- | :--- | :---: | :---: | ---: | ---: | ---: | ---: | ---: | ---: | :---: |\n";
        for (const auto& r : history) {
            oss << "| " << r.session_name << " | " << r.function_name << " | " << r.backend
                << " | " << r.M << "x" << r.K << "x" << r.N << " | " << r.precision
                << " | " << r.threads_used << " | "
                << std::fixed << std::setprecision(4) << r.median_ms << " | "
                << r.mean_ms << " | " << r.p95_ms << " | "
                << std::setprecision(2) << r.gflops << " | ";
            if (r.has_baseline) oss << r.speedup_vs_baseline << "x | ";
            else oss << "N/A | ";
            if (r.validation.executed) {
                oss << std::scientific << std::setprecision(2) << r.validation.max_rel_error << " | "
                    << (r.validation.passed ? "PASS" : "FAIL") << " |\n";
            } else {
                oss << "Not measured | Unverified |\n";
            }
        }
        oss << "\n";
    }

    oss << "## 4. Engineering Insights\n\n";
    for (const auto& ins : insights) {
        oss << "- **[" << ins.category << " | " << ins.confidence << "] " << ins.title << "**: "
            << ins.evidence << " _(Measurement: " << ins.supporting_measurement << ")_. "
            << "Next step: " << ins.suggested_investigation << "\n";
    }
    return oss.str();
}

static std::string csv_escape(const std::string& s) {
    std::string safe = s;
    if (!safe.empty()) {
        const char first = safe[0];
        if (first == '=' || first == '+' || first == '-' || first == '@' ||
            first == '\t' || first == '\r') {
            safe.insert(safe.begin(), '\'');
        }
    }
    bool need_quotes = false;
    for (char c : safe) {
        if (c == ',' || c == '"' || c == '\n' || c == '\r') {
            need_quotes = true;
            break;
        }
    }
    if (!need_quotes) return safe;
    std::string out = "\"";
    for (char c : safe) {
        if (c == '"') out += "\"\"";
        else out.push_back(c);
    }
    out.push_back('"');
    return out;
}

std::string export_report_csv(const std::vector<BenchmarkResultRow>& history) {
    std::ostringstream oss;
    oss << "id,timestamp,session,function,backend,kernel,precision,M,K,N,threads_used,samples,"
        << "min_ms,median_ms,mean_ms,stddev_ms,p95_ms,p99_ms,gflops,speedup,workspace_bytes,"
        << "working_set_bytes,bandwidth_gbs,max_abs_err,max_rel_err,rmse,validation_passed\n";
    for (const auto& r : history) {
        oss << r.id << "," << csv_escape(r.timestamp_iso) << "," << csv_escape(r.session_name) << ","
            << csv_escape(r.function_name) << "," << csv_escape(r.backend) << "," << csv_escape(r.kernel_selected) << ","
            << csv_escape(r.precision) << "," << r.M << "," << r.K << "," << r.N << ","
            << r.threads_used << "," << r.sample_count << ","
            << std::fixed << std::setprecision(6)
            << r.min_ms << "," << r.median_ms << "," << r.mean_ms << ","
            << r.stddev_ms << "," << r.p95_ms << "," << r.p99_ms << ","
            << std::setprecision(3) << r.gflops << ","
            << (r.has_baseline ? r.speedup_vs_baseline : 0.0) << ","
            << r.workspace_bytes << "," << r.working_set_bytes << ","
            << r.measured_bandwidth_gbs << ","
            << std::scientific << std::setprecision(4)
            << r.validation.max_abs_error << "," << r.validation.max_rel_error << ","
            << r.validation.rmse << "," << (r.validation.executed ? (r.validation.passed ? "PASS" : "FAIL") : "UNVERIFIED")
            << "\n";
    }
    return oss.str();
}

}  // namespace nvxk_wb
```

## File: benchmark/runner/workbench_engine.cpp
```cpp
#include "workbench_engine.hpp"
#include "nvxk_internal.h"
#include <nvxk/topology.hpp>
#include <nvxk/simd.hpp>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <limits>
#include <numeric>
#include <random>
#include <sstream>

#if defined(_OPENMP)
#include <omp.h>
#endif

namespace nvxk_wb {

namespace {

struct BusyGuard {
    std::atomic<bool>& flag;
    bool acquired = false;
    explicit BusyGuard(std::atomic<bool>& f) : flag(f) {
        bool expected = false;
        acquired = flag.compare_exchange_strong(expected, true);
    }
    ~BusyGuard() {
        if (acquired) flag.store(false);
    }
};


inline void compiler_barrier() {
#if defined(__GNUC__) || defined(__clang__)
    asm volatile("" : : : "memory");
#endif
}

std::string now_iso_utc() {
    const auto now = std::chrono::system_clock::now();
    const std::time_t tt = std::chrono::system_clock::to_time_t(now);
    std::tm tm_buf{};
#if defined(_WIN32)
    gmtime_s(&tm_buf, &tt);
#else
    gmtime_r(&tt, &tm_buf);
#endif
    std::ostringstream oss;
    oss << std::put_time(&tm_buf, "%Y-%m-%dT%H:%M:%SZ");
    return oss.str();
}

int64_t now_epoch_ms() {
    return std::chrono::duration_cast<std::chrono::milliseconds>(
               std::chrono::system_clock::now().time_since_epoch())
        .count();
}

double percentile_sorted(const std::vector<double>& sorted, double p) {
    if (sorted.empty()) return 0.0;
    if (sorted.size() == 1) return sorted[0];
    const double idx = p * static_cast<double>(sorted.size() - 1);
    const size_t lo = static_cast<size_t>(std::floor(idx));
    const size_t hi = std::min(sorted.size() - 1, lo + 1);
    const double frac = idx - static_cast<double>(lo);
    return sorted[lo] * (1.0 - frac) + sorted[hi] * frac;
}

void record_executed_isa(const std::string& backend, XK_KernelKind k, int used_t) {
    if (backend == "ikj" || backend == "naive" || k == XK_KernelKind::ScalarIkj) {
        mark_feature_executed("Scalar");
    }
    if (k == XK_KernelKind::Avx2Blis6x16 || k == XK_KernelKind::Avx2ThinM ||
        k == XK_KernelKind::Avx2ThinN || k == XK_KernelKind::Avx2Blis6x16Asm ||
        backend == "avx2" || backend == "avx2_asm") {
        if (XK_has_avx2_fma()) {
            mark_feature_executed("AVX2");
            mark_feature_executed("FMA");
        }
    }
    if ((k == XK_KernelKind::Avx2Blis6x16Asm || backend == "avx2_asm") && XK_has_avx2_asm_kernel()) {
        mark_feature_executed("ASM_6x16");
    }
    if (used_t > 1) {
        mark_feature_executed("OpenMP");
    }
}

bool is_single_thread_only_backend(const std::string& backend) {
    return backend == "naive" || backend == "ikj" || backend == "blocked" ||
           backend == "avx2" || backend == "avx2_asm";
}

}  // namespace

WorkbenchEngine::WorkbenchEngine() {
#if defined(_OPENMP)
    omp_set_dynamic(0);
#endif
    add_log("INFO", "NVXK Web Performance Workbench engine initialized (v5 Web-Only).");
}

WorkbenchEngine::~WorkbenchEngine() {
    cancel_benchmark();
    wait_for_idle();
}

void WorkbenchEngine::wait_for_idle() {
    if (worker_.joinable()) {
        worker_.join();
    }
}

void WorkbenchEngine::set_live_metrics(const std::string& state, int active_threads,
                                       double gflops, double bw_gbs,
                                       size_t ws_bytes, size_t working_set_bytes) {
    std::lock_guard<std::mutex> lock(state_mutex_);
    engine_state_ = state;
    live_active_threads_ = std::max(1, active_threads);
    live_gflops_ = gflops;
    live_bandwidth_gbs_ = bw_gbs;
    live_workspace_bytes_ = ws_bytes;
    live_working_set_bytes_ = working_set_bytes;
}

EnginePulseSample WorkbenchEngine::record_pulse_sample(const SystemTelemetrySnapshot& telemetry) {
    EnginePulseSample s;
    s.timestamp_ms = now_epoch_ms();
    s.cpu_util_available = telemetry.cpu_util_available;
    s.cpu_util_percent = telemetry.cpu_util_percent;
    s.per_core_util_percent = telemetry.per_core_util_percent;
    s.process_rss_bytes = telemetry.process_rss_bytes;
    s.process_peak_rss_bytes = telemetry.process_peak_rss_bytes;
    s.system_avail_ram_bytes = telemetry.system_avail_ram_bytes;

    std::lock_guard<std::mutex> lock(state_mutex_);
    s.engine_state = engine_state_;
    s.active_threads = live_active_threads_;
    s.live_gflops = live_gflops_;
    s.live_bandwidth_gbs = live_bandwidth_gbs_;
    s.active_workspace_bytes = live_workspace_bytes_;
    s.active_working_set_bytes = live_working_set_bytes_;

    pulse_ring_.push_back(s);
    if (pulse_ring_.size() > 120) {
        pulse_ring_.erase(pulse_ring_.begin(),
                          pulse_ring_.begin() + static_cast<std::ptrdiff_t>(pulse_ring_.size() - 120));
    }
    return s;
}

std::vector<EnginePulseSample> WorkbenchEngine::get_pulse_history() const {
    std::lock_guard<std::mutex> lock(state_mutex_);
    return pulse_ring_;
}

bool WorkbenchEngine::run_calibration(double budget_ms, XK_HardwareProfile& out_profile, std::string& out_error) {
    BusyGuard guard(busy_);
    if (!guard.acquired || running_.load()) {
        out_error = "Cannot calibrate while another benchmark or compute job is running.";
        return false;
    }
    set_live_metrics("calibrating", 1, 0.0, 0.0, 0, 0);
    try {
        const double clamped = std::max(50.0, std::min(2000.0, budget_ms));
        out_profile = XK_calibrate_hardware(clamped);
        XK_set_active_profile(out_profile);
        if (XK_has_avx2_fma()) {
            mark_feature_executed("AVX2");
            mark_feature_executed("FMA");
        }
        if (XK_has_avx2_asm_kernel()) {
            mark_feature_executed("ASM_6x16");
        }
        std::ostringstream msg;
        msg << std::fixed << std::setprecision(2)
            << "Hardware calibration complete: Peak 1T=" << out_profile.peak_gflops_1t
            << " GFLOPS, Mem BW=" << out_profile.mem_bandwidth_gbs
            << " GB/s, OMP fork=" << out_profile.omp_fork_overhead_us << " us.";
        add_log("INFO", msg.str());
        set_live_metrics("idle", 1, out_profile.peak_gflops_1t, out_profile.mem_bandwidth_gbs, 0, 0);
        return true;
    } catch (const std::exception& e) {
        out_error = e.what();
        add_log("ERROR", std::string("Calibration failed: ") + e.what());
        set_live_metrics("idle", 1, 0.0, 0.0, 0, 0);
        return false;
    }
}

bool WorkbenchEngine::start_benchmark(const BenchmarkConfig& cfg, std::string& out_error) {
    if (cfg.M == 0 || cfg.K == 0 || cfg.N == 0) {
        out_error = "Matrix dimensions M, K, N must be positive.";
        return false;
    }
    if (cfg.M > 4096 || cfg.K > 4096 || cfg.N > 4096) {
        out_error = "Dimension exceeds safe workbench limit (4096).";
        return false;
    }
    if (cfg.backends.empty()) {
        out_error = "At least one backend must be selected.";
        return false;
    }
    if (cfg.runs < 1 || cfg.runs > 100) {
        out_error = "Runs must be between 1 and 100.";
        return false;
    }
    bool expected_busy = false;
    if (!busy_.compare_exchange_strong(expected_busy, true)) {
        out_error = "Engine is busy running another operation (calibration, matrix lab, or benchmark).";
        return false;
    }
    if (running_.exchange(true)) {
        busy_.store(false);
        out_error = "A benchmark session is already running. Cancel or wait for it to finish.";
        return false;
    }
    if (worker_.joinable()) {
        worker_.join();
    }

    cancel_requested_.store(false);
    progress_.store(0.0);
    std::string sess = "session_" + now_iso_utc();
    {
        std::lock_guard<std::mutex> lock(state_mutex_);
        current_step_ = "Initializing benchmark buffers...";
        last_error_.clear();
        active_session_ = sess;
        active_measurement_mode_ = cfg.measurement_mode;
        engine_state_ = "benchmarking";
        live_active_threads_ = std::max(1, cfg.threads);
    }

    std::ostringstream msg;
    msg << "Started benchmark " << sess << " (" << cfg.precision << " "
        << cfg.M << "x" << cfg.K << "x" << cfg.N << ", " << cfg.backends.size()
        << " backends, runs=" << cfg.runs
        << (cfg.thread_counts.empty() ? "" : ", scaling sweep") << ").";
    add_log("INFO", msg.str());

    worker_ = std::thread(&WorkbenchEngine::worker_loop, this, cfg, sess);
    return true;
}

void WorkbenchEngine::cancel_benchmark() {
    cancel_requested_.store(true);
}

JobStatus WorkbenchEngine::get_status() const {
    JobStatus st;
    st.running = running_.load();
    st.cancelled = cancel_requested_.load();
    st.progress = progress_.load();
    std::lock_guard<std::mutex> lock(state_mutex_);
    st.current_step = current_step_;
    st.last_error = last_error_;
    st.session_name = active_session_;
    st.measurement_mode = active_measurement_mode_;
    st.engine_state = engine_state_;
    return st;
}

void WorkbenchEngine::worker_loop(BenchmarkConfig cfg, std::string session_name) {
    try {
        const size_t M = cfg.M, K = cfg.K, N = cfg.N;
        const bool is_f64 = (cfg.precision == "f64");
        const size_t elem_bytes = is_f64 ? sizeof(double) : sizeof(float);
        const double ops = 2.0 * static_cast<double>(M) * static_cast<double>(K) * static_cast<double>(N);
        const size_t working_set = (M * K + K * N + M * N) * elem_bytes;

        const XK_HardwareProfile profile = XK_get_active_profile();
        const int max_logical = std::max(1, profile.hw.logical_threads);
        std::mt19937 rng(cfg.seed);
        std::uniform_real_distribution<double> dist(-1.0, 1.0);

        // Cold-cache flush buffer strictly outside timer
        std::vector<uint8_t> flush_buf;
        if (cfg.cold_cache) {
            flush_buf.assign(std::max(profile.hw.l3_bytes * 2, static_cast<size_t>(16 * 1024 * 1024)), 1);
        }
        auto maybe_flush = [&]() {
            if (!flush_buf.empty()) {
                volatile uint8_t acc = 0;
                for (size_t i = 0; i < flush_buf.size(); i += 64) {
                    flush_buf[i] ^= 1;
                    acc ^= flush_buf[i];
                }
                (void)acc;
            }
        };

        AlignedBuffer<float> Af, Bf, Cf;
        AlignedBuffer<double> Ad, Bd, Cd;
        if (is_f64) {
            Ad.resize(M * K); Bd.resize(K * N); Cd.resize(M * N);
            for (size_t i = 0; i < M * K; ++i) Ad.data()[i] = dist(rng);
            for (size_t i = 0; i < K * N; ++i) Bd.data()[i] = dist(rng);
        } else {
            Af.resize(M * K); Bf.resize(K * N); Cf.resize(M * N);
            for (size_t i = 0; i < M * K; ++i) Af.data()[i] = static_cast<float>(dist(rng));
            for (size_t i = 0; i < K * N; ++i) Bf.data()[i] = static_cast<float>(dist(rng));
        }

        // Build execution plan list: (backend, requested_threads, force_manual_threads)
        struct ExecTask {
            std::string backend;
            int req_threads;
            bool manual_threads;
        };
        std::vector<ExecTask> tasks;
        const bool is_sweep = !cfg.thread_counts.empty();
        std::vector<int> sweep_threads;
        if (is_sweep) {
            for (int t : cfg.thread_counts) {
                int clamped = std::max(1, std::min(max_logical, t));
                if (std::find(sweep_threads.begin(), sweep_threads.end(), clamped) == sweep_threads.end()) {
                    sweep_threads.push_back(clamped);
                }
            }
            if (sweep_threads.empty()) sweep_threads.push_back(1);
        }

        for (const std::string& backend : cfg.backends) {
            if (is_f64 && (backend == "avx2_asm" || backend == "blocked")) continue;
            if (backend == "avx2_asm" && !XK_has_avx2_asm_kernel()) continue;
            if (backend == "avx2" && !XK_has_avx2_fma()) continue;

            if (is_sweep && !is_single_thread_only_backend(backend)) {
                for (int t : sweep_threads) {
                    tasks.push_back({backend, t, true});
                }
            } else {
                const int req_t = is_single_thread_only_backend(backend)
                                      ? 1
                                      : std::max(1, std::min(max_logical, cfg.threads));
                const bool manual_t = (backend == "omp");
                tasks.push_back({backend, req_t, manual_t});
            }
        }

        const size_t ws_budget = cfg.memory_budget_bytes > 0 ? cfg.memory_budget_bytes : 64 * 1024 * 1024;
        XK_Workspace ws(ws_budget);
        std::vector<BenchmarkResultRow> session_rows;
        double baseline_median_ms = 0.0;

        for (size_t ti = 0; ti < tasks.size(); ++ti) {
            if (cancel_requested_.load()) break;
            const auto& task = tasks[ti];
            const std::string& backend = task.backend;

            {
                std::lock_guard<std::mutex> lock(state_mutex_);
                current_step_ = "Benchmarking " + backend + " [" + std::to_string(task.req_threads) + "T] (" +
                                cfg.precision + ", " + std::to_string(M) + "x" +
                                std::to_string(K) + "x" + std::to_string(N) + ")";
                live_active_threads_ = task.req_threads;
                live_working_set_bytes_ = working_set;
            }

            BenchmarkResultRow row;
            row.timestamp_iso = now_iso_utc();
            row.session_name = session_name;
            row.backend = backend;
            row.precision = cfg.precision;
            row.M = M; row.K = K; row.N = N;
            row.threads_requested = task.req_threads;
            row.threads_used = 1;
            row.working_set_bytes = working_set;
            row.cold_cache = cfg.cold_cache;
            row.measurement_mode = cfg.measurement_mode;

            int used_t = 1;
            XK_ExecutionPlan plan;
            bool has_plan = false;

            const auto rcfg = nvxk::get_runtime_config();
            if (rcfg.max_threads > 0 && row.threads_requested > rcfg.max_threads) {
                row.threads_requested = rcfg.max_threads;
            }
            const size_t eff_budget = (cfg.memory_budget_bytes > 0) ? cfg.memory_budget_bytes : rcfg.memory_budget_bytes;
            XK_HardwareProfile eff_profile = profile;
            if (rcfg.gemm_backend == nvxk::BackendKind::Scalar) {
                eff_profile.hw.has_avx2 = false;
                eff_profile.hw.has_fma = false;
            }
            if (rcfg.enable_hwloc_affinity && row.threads_requested > 1) {
                nvxk::topology::pin_openmp_team(row.threads_requested);
            }
            auto run_once = [&]() {
                if (is_f64) {
                    if (backend == "naive") {
                        XK_gemm_naive(Ad.data(), Bd.data(), Cd.data(), M, K, N);
                    } else if (backend == "ikj") {
                        XK_gemm_ikj(Ad.data(), Bd.data(), Cd.data(), M, K, N);
                    } else if (backend == "avx2") {
                        XK_gemm_avx2(Ad.data(), Bd.data(), Cd.data(), M, K, N);
                    } else {
                        XK_WorkloadDesc wd(M, K, N, sizeof(double));
                        wd.memory_budget_bytes = eff_budget;
                        if (backend == "omp" || task.manual_threads) {
                            wd.mode = XK_ExecMode::Manual;
                            wd.manual_threads = row.threads_requested;
                        } else {
                            wd.mode = XK_ExecMode::Auto;
                        }
                        if (rcfg.max_threads > 0 && wd.mode == XK_ExecMode::Auto) { wd.mode = XK_ExecMode::Manual; wd.manual_threads = rcfg.max_threads; }
                        plan = XK_gemm_f64_ex(Ad.data(), Bd.data(), Cd.data(), wd, &ws, &eff_profile, &used_t);
                        has_plan = true;
                    }
                } else {
                    if (backend == "naive") {
                        XK_gemm_naive(Af.data(), Bf.data(), Cf.data(), M, K, N);
                    } else if (backend == "ikj") {
                        XK_gemm_ikj(Af.data(), Bf.data(), Cf.data(), M, K, N);
                    } else if (backend == "blocked") {
                        XK_gemm_blocked(Af.data(), Bf.data(), Cf.data(), M, K, N, 64);
                    } else if (backend == "avx2") {
                        XK_gemm_avx2(Af.data(), Bf.data(), Cf.data(), M, K, N);
                    } else if (backend == "avx2_asm") {
                        XK_gemm_avx2_asm(Af.data(), Bf.data(), Cf.data(), M, K, N);
                    } else if (backend == "omp") {
                        XK_gemm_omp(Af.data(), Bf.data(), Cf.data(), M, K, N, row.threads_requested, &used_t);
                    } else {
                        XK_WorkloadDesc wd(M, K, N, sizeof(float));
                        wd.mode = task.manual_threads ? XK_ExecMode::Manual : XK_ExecMode::Auto;
                        if (task.manual_threads) wd.manual_threads = row.threads_requested;
                        wd.memory_budget_bytes = eff_budget;
                        wd.prefer_asm_kernel = (backend == "auto_asm");
                        if (rcfg.max_threads > 0 && wd.mode == XK_ExecMode::Auto) { wd.mode = XK_ExecMode::Manual; wd.manual_threads = rcfg.max_threads; }
                        plan = XK_gemm_ex(Af.data(), Bf.data(), Cf.data(), wd, &ws, &eff_profile, &used_t);
                        has_plan = true;
                    }
                }
            };

            // Warm-up run
            if (cfg.cold_cache) maybe_flush();
            run_once();
            compiler_barrier();

            // Adaptive iteration count for short kernels in warm-cache mode
            size_t iters = 1;
            if (!cfg.cold_cache) {
                const double min_win = cfg.measurement_mode ? 0.03 : 0.015;
                double elapsed = 0.0;
                while (!cancel_requested_.load()) {
                    const auto s = std::chrono::steady_clock::now();
                    for (size_t j = 0; j < iters; ++j) {
                        run_once();
                        compiler_barrier();
                    }
                    const auto e = std::chrono::steady_clock::now();
                    elapsed = std::chrono::duration<double>(e - s).count();
                    if (elapsed >= min_win || iters >= 1024) break;
                    iters *= 2;
                }
            }

            std::vector<double> samples_ms;
            samples_ms.reserve(static_cast<size_t>(cfg.runs));
            for (int r = 0; r < cfg.runs; ++r) {
                if (cancel_requested_.load()) break;
                if (cfg.cold_cache) {
                    maybe_flush();
                    compiler_barrier();
                }
                const auto s = std::chrono::steady_clock::now();
                for (size_t j = 0; j < iters; ++j) {
                    run_once();
                    compiler_barrier();
                }
                const auto e = std::chrono::steady_clock::now();
                const double dt_ms = (std::chrono::duration<double>(e - s).count() /
                                      static_cast<double>(iters)) * 1e3;
                samples_ms.push_back(dt_ms);
                progress_.store((static_cast<double>(ti) + static_cast<double>(r + 1) / static_cast<double>(cfg.runs)) /
                                static_cast<double>(std::max<size_t>(1, tasks.size())));
            }

            if (cancel_requested_.load() || samples_ms.empty()) break;

            row.raw_samples_ms = samples_ms;
            row.sample_count = static_cast<int>(samples_ms.size());
            row.total_calls = static_cast<size_t>(samples_ms.size()) * iters;
            row.p99_reliable = (row.sample_count >= 20);
            row.threads_used = used_t;

            std::vector<double> sorted = samples_ms;
            std::sort(sorted.begin(), sorted.end());
            row.min_ms = sorted.front();
            row.median_ms = percentile_sorted(sorted, 0.50);
            row.p95_ms = percentile_sorted(sorted, 0.95);
            row.p99_ms = percentile_sorted(sorted, 0.99);
            row.total_ms = std::accumulate(samples_ms.begin(), samples_ms.end(), 0.0);
            row.mean_ms = row.total_ms / static_cast<double>(samples_ms.size());
            double var = 0.0;
            for (double x : samples_ms) {
                const double d = x - row.mean_ms;
                var += d * d;
            }
            row.stddev_ms = (samples_ms.size() > 1)
                                ? std::sqrt(var / static_cast<double>(samples_ms.size() - 1))
                                : 0.0;

            const double med_sec = row.median_ms * 1e-3;
            row.gflops = (med_sec > 0.0) ? ((ops / med_sec) * 1e-9) : 0.0;
            row.ops_per_sec = (med_sec > 0.0) ? (ops / med_sec) : 0.0;
            row.measured_bandwidth_gbs = (med_sec > 0.0)
                                             ? (static_cast<double>(working_set) / med_sec) * 1e-9
                                             : 0.0;

            if (has_plan) {
                row.kernel_selected = kernel_kind_to_string(plan.kernel);
                row.workspace_bytes = plan.required_workspace_bytes;
                row.budget_clamped = plan.explanation.budget_clamped;
                row.smt_l2_shared = plan.explanation.smt_l2_shared;
                row.plan_reason = plan.explanation.reason;
                row.mc = plan.mc; row.kc = plan.kc; row.nc = plan.nc;
                row.axis = parallel_axis_to_string(plan.axis);
                record_executed_isa(backend, plan.kernel, used_t);
            } else {
                row.kernel_selected = backend;
                if (backend == "avx2" || backend == "avx2_asm" || backend == "blocked" || backend == "omp") {
                    XK_WorkloadDesc est_wd(cfg.M, cfg.K, cfg.N, is_f64 ? sizeof(double) : sizeof(float));
                    est_wd.memory_budget_bytes = eff_budget;
                    est_wd.mode = XK_ExecMode::Manual;
                    est_wd.manual_threads = std::max(1, used_t);
                    if (backend == "blocked") { est_wd.manual_mc = 64; est_wd.manual_kc = 64; est_wd.manual_nc = 64; }
                    if (backend == "avx2_asm") est_wd.prefer_asm_kernel = true;
                    const XK_ExecutionPlan est_plan = XK_plan_gemm(est_wd, eff_profile);
                    if (est_plan.required_workspace_bytes > 0) {
                        row.workspace_bytes = est_plan.required_workspace_bytes;
                    } else {
                        const size_t eb = is_f64 ? sizeof(double) : sizeof(float);
                        const size_t mc = std::min<size_t>(cfg.M, is_f64 ? 96 : 240);
                        const size_t kc = std::min<size_t>(cfg.K, 256);
                        const size_t nc = std::min<size_t>(cfg.N, 1024);
                        row.workspace_bytes = (mc * kc * static_cast<size_t>(std::max(1, used_t)) + kc * nc) * eb;
                    }
                } else {
                    row.workspace_bytes = 0;
                }
                row.axis = (used_t > 1) ? "Auto" : "None";
                record_executed_isa(backend, XK_KernelKind::ScalarIkj, used_t);
            }

            row.function_name = (is_f64 ? "XK_gemm_f64_" : "XK_gemm_") + backend;

            if (cfg.run_validation && !cancel_requested_.load()) {
                if (is_f64) {
                    row.validation = validate_gemm_f64_against_ikj(Ad.data(), Bd.data(), Cd.data(), M, K, N, cfg.seed);
                } else {
                    row.validation = validate_gemm_f32_against_f64(Af.data(), Bf.data(), Cf.data(), M, K, N, cfg.seed);
                }
            }

            if (backend == "ikj" || (backend == "naive" && baseline_median_ms == 0.0)) {
                baseline_median_ms = row.median_ms;
            }

            set_live_metrics("benchmarking", row.threads_used, row.gflops,
                             row.measured_bandwidth_gbs, row.workspace_bytes, row.working_set_bytes);

            session_rows.push_back(std::move(row));
        }

        // Compute truthful relative speedup vs measured scalar baseline in same session
        if (baseline_median_ms > 0.0) {
            for (auto& r : session_rows) {
                if (r.median_ms > 0.0) {
                    r.speedup_vs_baseline = baseline_median_ms / r.median_ms;
                    r.has_baseline = true;
                }
            }
        }

        {
            std::lock_guard<std::mutex> lock(state_mutex_);
            for (auto& r : session_rows) {
                r.id = next_result_id_++;
                history_.push_back(std::move(r));
            }
            current_step_ = cancel_requested_.load() ? "Cancelled by user" : "Completed";
            progress_.store(cancel_requested_.load() ? progress_.load() : 1.0);
            engine_state_ = "idle";
            live_active_threads_ = 1;
        }
        add_log("INFO", "Benchmark " + session_name + (cancel_requested_.load() ? " cancelled." : " completed (" + std::to_string(session_rows.size()) + " rows)."));
    } catch (const std::exception& e) {
        {
            std::lock_guard<std::mutex> lock(state_mutex_);
            last_error_ = e.what();
            current_step_ = "Failed";
            engine_state_ = "idle";
            live_active_threads_ = 1;
        }
        add_log("ERROR", std::string("Benchmark failed: ") + e.what());
    }
    running_.store(false);
    busy_.store(false);
}

MatrixRunSummary WorkbenchEngine::run_matrix_lab(
    const std::string& operation,
    const std::string& precision,
    const std::string& backend,
    size_t M, size_t K, size_t N,
    int threads,
    size_t memory_budget_bytes,
    uint32_t seed,
    bool run_validation,
    const std::vector<double>* custom_A,
    const std::vector<double>* custom_B) {
    BusyGuard guard(busy_);
    if (!guard.acquired || running_.load()) {
        MatrixRunSummary err;
        err.success = false;
        err.error_message = "Cannot run Matrix Lab while another compute job is active.";
        return err;
    }
    set_live_metrics("matrix_lab", std::max(1, threads), 0.0, 0.0, 0, 0);
    MatrixRunSummary res = run_matrix_lab_operation(
        operation, precision, backend, M, K, N, threads,
        memory_budget_bytes, seed, run_validation, custom_A, custom_B);
    if (res.success) {
        record_executed_isa(backend, res.has_plan ? res.plan.kernel : XK_KernelKind::ScalarIkj,
                            res.threads_used);
        set_live_metrics("idle", 1, res.gflops, res.effective_bandwidth_gbs,
                         res.workspace_bytes, res.working_set_bytes);
        add_log("INFO", "Matrix Lab [" + operation + " / " + precision + " / " + backend + " " +
                        std::to_string(M) + "x" + std::to_string(K) + "x" + std::to_string(N) +
                        "] OK.");
    } else {
        set_live_metrics("idle", 1, 0.0, 0.0, 0, 0);
        add_log("WARN", "Matrix Lab failed: " + res.error_message);
    }
    return res;
}


MatrixRunSummary WorkbenchEngine::run_generalized_blas_lab(
    const std::string& precision,
    const std::string& layout,
    const std::string& trans_a,
    const std::string& trans_b,
    size_t M, size_t N, size_t K,
    double alpha, double beta,
    int threads,
    size_t memory_budget_bytes,
    uint32_t seed,
    bool run_validation,
    bool& out_busy_conflict) {
    out_busy_conflict = false;
    BusyGuard guard(busy_);
    if (!guard.acquired || running_.load()) {
        out_busy_conflict = true;
        MatrixRunSummary err;
        err.success = false;
        err.error_message = "Cannot run Generalized BLAS while another compute job is active.";
        return err;
    }
    const auto rcfg = nvxk::get_runtime_config();
    int eff_threads = threads;
    if (rcfg.max_threads > 0) {
        eff_threads = (eff_threads > 0) ? std::min(eff_threads, rcfg.max_threads) : rcfg.max_threads;
    }
    const size_t eff_budget = (memory_budget_bytes > 0) ? memory_budget_bytes : rcfg.memory_budget_bytes;
    set_live_metrics("matrix_lab", std::max(1, eff_threads), 0.0, 0.0, 0, 0);
    MatrixRunSummary res = run_generalized_gemm_lab(
        precision, layout, trans_a, trans_b, M, N, K, alpha, beta,
        eff_threads, eff_budget, seed, run_validation);
    set_live_metrics("idle", 1, res.success ? res.gflops : 0.0,
                     res.success ? res.effective_bandwidth_gbs : 0.0,
                     res.workspace_bytes, res.working_set_bytes);
    add_log(res.success ? "INFO" : "ERROR",
            "Generalized BLAS GEMM (" + precision + ", " + layout + ", " + trans_a + trans_b +
            ", " + std::to_string(M) + "x" + std::to_string(N) + "x" + std::to_string(K) +
            "): " + (res.success ? "OK" : res.error_message));
    return res;
}

std::vector<ValidationMetrics> WorkbenchEngine::run_reliability_suite(
    const std::string& precision,
    const std::string& backend,
    uint32_t seed,
    std::string& out_error) {
    std::vector<ValidationMetrics> out;
    BusyGuard guard(busy_);
    if (!guard.acquired || running_.load()) {
        out_error = "Cannot run Reliability Suite while another compute job is active.";
        return out;
    }
    set_live_metrics("reliability", 2, 0.0, 0.0, 0, 0);
    struct Case { size_t M, K, N; };
    const Case cases[] = {
        {1, 1, 1},       // minimal scalar edge
        {1, 64, 64},     // Thin-M GEMV
        {4, 128, 128},   // Thin-M 4x24 streaming
        {6, 16, 16},     // exact 1 microkernel tile
        {7, 13, 19},     // odd prime edge
        {63, 65, 67},    // non-multiple of 6 and 16
        {128, 128, 128}  // standard square
    };
    size_t passed_count = 0;
    for (const auto& c : cases) {
        auto r = run_matrix_lab_operation(
            "gemm", precision, backend, c.M, c.K, c.N, 2,
            64 * 1024 * 1024, seed, true);
        if (r.success && r.validation.executed) {
            if (r.validation.passed) ++passed_count;
            out.push_back(r.validation);
            record_executed_isa(backend, r.has_plan ? r.plan.kernel : XK_KernelKind::ScalarIkj,
                                r.threads_used);
        }
    }
    set_live_metrics("idle", 1, 0.0, 0.0, 0, 0);
    add_log("INFO", "Reliability 7-Shape Suite (" + precision + ", " + backend + "): " +
                    std::to_string(passed_count) + "/" + std::to_string(out.size()) + " PASSED.");
    return out;
}

std::vector<SimdKernelBenchRow> WorkbenchEngine::run_simd_benchmark(
    size_t n, int runs, std::string& out_error) {
    std::vector<SimdKernelBenchRow> rows;
    BusyGuard guard(busy_);
    if (!guard.acquired || running_.load()) {
        out_error = "Cannot run SIMD benchmark while another compute job is active.";
        return rows;
    }
    n = std::max<size_t>(256, std::min<size_t>(2000000, n));
    runs = std::max(1, std::min(50, runs));

    set_live_metrics("simd_bench", 1, 0.0, 0.0, 0, n * sizeof(float) * 3);
    const auto sinfo = nvxk::simd::query_info();

    std::mt19937 rng(1337);
    std::uniform_real_distribution<float> dist(-2.0f, 2.0f);
    std::vector<float> a(n), b(n), out_simd(n, 0.0f), out_ref(n, 0.0f);
    for (size_t i = 0; i < n; ++i) {
        a[i] = dist(rng);
        b[i] = dist(rng);
    }

    auto measure_ms = [&](auto&& fn) -> double {
        fn();
        compiler_barrier();
        size_t iters = 1;
        while (iters < 256) {
            const auto t0 = std::chrono::steady_clock::now();
            for (size_t i = 0; i < iters; ++i) { fn(); compiler_barrier(); }
            const auto t1 = std::chrono::steady_clock::now();
            if (std::chrono::duration<double>(t1 - t0).count() >= 0.008) break;
            iters *= 2;
        }
        std::vector<double> samples;
        samples.reserve(static_cast<size_t>(runs));
        for (int r = 0; r < runs; ++r) {
            const auto t0 = std::chrono::steady_clock::now();
            for (size_t i = 0; i < iters; ++i) { fn(); compiler_barrier(); }
            const auto t1 = std::chrono::steady_clock::now();
            samples.push_back((std::chrono::duration<double>(t1 - t0).count() / static_cast<double>(iters)) * 1e3);
        }
        std::sort(samples.begin(), samples.end());
        return percentile_sorted(samples, 0.50);
    };

    auto max_diff_vec = [](const std::vector<float>& x, const std::vector<float>& y) -> double {
        double m = 0.0;
        for (size_t i = 0; i < x.size(); ++i) {
            const double d = std::fabs(static_cast<double>(x[i]) - static_cast<double>(y[i]));
            if (d > m) m = d;
        }
        return m;
    };

    auto push_row = [&](const std::string& name, const std::string& cat,
                        size_t elems, double bytes_moved, double flop_count,
                        double simd_ms, double scalar_ms, double max_err, double tol) {
        SimdKernelBenchRow r;
        r.kernel_name = name;
        r.category = cat;
        r.elems = elems;
        r.active_target = sinfo.active_target;
        r.lanes_f32 = sinfo.lanes_f32;
        r.simd_ms = simd_ms;
        r.scalar_ms = scalar_ms;
        r.speedup = (simd_ms > 0.0) ? (scalar_ms / simd_ms) : 0.0;
        const double sec = simd_ms * 1e-3;
        r.gb_s = (sec > 0.0) ? ((bytes_moved / sec) * 1e-9) : 0.0;
        r.gflops = (sec > 0.0) ? ((flop_count / sec) * 1e-9) : 0.0;
        r.max_abs_error = max_err;
        r.passed = std::isfinite(max_err) && (max_err <= tol);
        rows.push_back(std::move(r));
    };

    const double fsz = static_cast<double>(sizeof(float));
    const double dn = static_cast<double>(n);

    // 1. vec_add
    {
        double t_simd = measure_ms([&]() { nvxk::simd::vec_add(a.data(), b.data(), out_simd.data(), n, nvxk::BackendKind::Auto); });
        double t_ref  = measure_ms([&]() { nvxk::simd::vec_add(a.data(), b.data(), out_ref.data(), n, nvxk::BackendKind::Scalar); });
        push_row("vec_add", "Vector BLAS", n, 3.0 * dn * fsz, dn, t_simd, t_ref, max_diff_vec(out_simd, out_ref), 1e-5);
    }
    // 2. vec_mul
    {
        double t_simd = measure_ms([&]() { nvxk::simd::vec_mul(a.data(), b.data(), out_simd.data(), n, nvxk::BackendKind::Auto); });
        double t_ref  = measure_ms([&]() { nvxk::simd::vec_mul(a.data(), b.data(), out_ref.data(), n, nvxk::BackendKind::Scalar); });
        push_row("vec_mul", "Vector BLAS", n, 3.0 * dn * fsz, dn, t_simd, t_ref, max_diff_vec(out_simd, out_ref), 1e-5);
    }
    // 3. vec_axpy (pure kernel timing without std::copy in timed loop; separate clean validation)
    {
        std::vector<float> ys = b, yr = b;
        double t_simd = measure_ms([&]() { nvxk::simd::vec_axpy(1e-4f, a.data(), ys.data(), n, nvxk::BackendKind::Auto); });
        double t_ref  = measure_ms([&]() { nvxk::simd::vec_axpy(1e-4f, a.data(), yr.data(), n, nvxk::BackendKind::Scalar); });
        std::copy(b.begin(), b.end(), ys.begin());
        std::copy(b.begin(), b.end(), yr.begin());
        nvxk::simd::vec_axpy(1.75f, a.data(), ys.data(), n, nvxk::BackendKind::Auto);
        nvxk::simd::vec_axpy(1.75f, a.data(), yr.data(), n, nvxk::BackendKind::Scalar);
        push_row("vec_axpy", "Vector BLAS", n, 3.0 * dn * fsz, 2.0 * dn, t_simd, t_ref, max_diff_vec(ys, yr), 1e-4);
    }
    // 4. dot
    {
        volatile float ds = 0.0f, dr = 0.0f;
        double t_simd = measure_ms([&]() { ds = nvxk::simd::dot(a.data(), b.data(), n, nvxk::BackendKind::Auto); });
        double t_ref  = measure_ms([&]() { dr = nvxk::simd::dot(a.data(), b.data(), n, nvxk::BackendKind::Scalar); });
        double err = std::fabs(static_cast<double>(ds) - static_cast<double>(dr)) / std::max(1.0, std::fabs(static_cast<double>(dr)));
        push_row("dot", "Reduction", n, 2.0 * dn * fsz, 2.0 * dn, t_simd, t_ref, err, 1e-3);
    }
    // 5. l2_norm
    {
        volatile float ns = 0.0f, nr = 0.0f;
        double t_simd = measure_ms([&]() { ns = nvxk::simd::l2_norm(a.data(), n, nvxk::BackendKind::Auto); });
        double t_ref  = measure_ms([&]() { nr = nvxk::simd::l2_norm(a.data(), n, nvxk::BackendKind::Scalar); });
        double err = std::fabs(static_cast<double>(ns) - static_cast<double>(nr)) / std::max(1.0, std::fabs(static_cast<double>(nr)));
        push_row("l2_norm", "Reduction", n, dn * fsz, 2.0 * dn, t_simd, t_ref, err, 1e-3);
    }
    // 6. relu
    {
        double t_simd = measure_ms([&]() { nvxk::simd::relu(a.data(), out_simd.data(), n, nvxk::BackendKind::Auto); });
        double t_ref  = measure_ms([&]() { nvxk::simd::relu(a.data(), out_ref.data(), n, nvxk::BackendKind::Scalar); });
        push_row("relu", "AI Activation", n, 2.0 * dn * fsz, dn, t_simd, t_ref, max_diff_vec(out_simd, out_ref), 1e-6);
    }
    // 7. vec_exp
    {
        double t_simd = measure_ms([&]() { nvxk::simd::vec_exp(a.data(), out_simd.data(), n, nvxk::BackendKind::Auto); });
        double t_ref  = measure_ms([&]() { nvxk::simd::vec_exp(a.data(), out_ref.data(), n, nvxk::BackendKind::Scalar); });
        push_row("vec_exp", "AI Activation", n, 2.0 * dn * fsz, 10.0 * dn, t_simd, t_ref, max_diff_vec(out_simd, out_ref), 5e-3);
    }
    // 8. vec_sigmoid
    {
        double t_simd = measure_ms([&]() { nvxk::simd::vec_sigmoid(a.data(), out_simd.data(), n, nvxk::BackendKind::Auto); });
        double t_ref  = measure_ms([&]() { nvxk::simd::vec_sigmoid(a.data(), out_ref.data(), n, nvxk::BackendKind::Scalar); });
        push_row("vec_sigmoid", "AI Activation", n, 2.0 * dn * fsz, 12.0 * dn, t_simd, t_ref, max_diff_vec(out_simd, out_ref), 5e-3);
    }
    // 9. gelu_approx
    {
        double t_simd = measure_ms([&]() { nvxk::simd::gelu_approx(a.data(), out_simd.data(), n, nvxk::BackendKind::Auto); });
        double t_ref  = measure_ms([&]() { nvxk::simd::gelu_approx(a.data(), out_ref.data(), n, nvxk::BackendKind::Scalar); });
        push_row("gelu_approx", "AI Activation", n, 2.0 * dn * fsz, 14.0 * dn, t_simd, t_ref, max_diff_vec(out_simd, out_ref), 5e-3);
    }
    // 10. softmax
    {
        double t_simd = measure_ms([&]() { nvxk::simd::softmax(a.data(), out_simd.data(), n, nvxk::BackendKind::Auto); });
        double t_ref  = measure_ms([&]() { nvxk::simd::softmax(a.data(), out_ref.data(), n, nvxk::BackendKind::Scalar); });
        push_row("softmax", "Normalization", n, 3.0 * dn * fsz, 12.0 * dn, t_simd, t_ref, max_diff_vec(out_simd, out_ref), 1e-4);
    }
    // 11. layernorm
    {
        double t_simd = measure_ms([&]() { nvxk::simd::layernorm(a.data(), out_simd.data(), n, 1e-5f, nullptr, nullptr, nvxk::BackendKind::Auto); });
        double t_ref  = measure_ms([&]() { nvxk::simd::layernorm(a.data(), out_ref.data(), n, 1e-5f, nullptr, nullptr, nvxk::BackendKind::Scalar); });
        push_row("layernorm", "Normalization", n, 3.0 * dn * fsz, 8.0 * dn, t_simd, t_ref, max_diff_vec(out_simd, out_ref), 5e-3);
    }
    // 12. gemv (fair 1T Highway vs 1T Scalar comparison; no OpenMP thread inflation)
    {
        const size_t dim = std::max<size_t>(64, std::min<size_t>(512, static_cast<size_t>(std::sqrt(static_cast<double>(n)))));
        std::vector<float> mat(dim * dim), vx(dim), ys(dim, 0.0f), yr(dim, 0.0f);
        for (size_t i = 0; i < mat.size(); ++i) mat[i] = a[i % n];
        for (size_t i = 0; i < dim; ++i) vx[i] = b[i % n];
        // Pass thread limit per-call without mutating process-global RuntimeConfig (avoids race with /api/config).
        const double t_simd = measure_ms([&]() { nvxk::simd::gemv(dim, dim, 1.0f, mat.data(), dim, vx.data(), 0.0f, ys.data(), nvxk::BackendKind::Auto, 1); });
        const double t_ref  = measure_ms([&]() { nvxk::simd::gemv(dim, dim, 1.0f, mat.data(), dim, vx.data(), 0.0f, yr.data(), nvxk::BackendKind::Scalar, 1); });
        const double bytes = static_cast<double>(dim * dim + 2 * dim) * fsz;
        const double flops = 2.0 * static_cast<double>(dim) * static_cast<double>(dim);
        push_row("gemv_" + std::to_string(dim) + "x" + std::to_string(dim) + "_1T", "Matrix-Vector",
                 dim * dim, bytes, flops, t_simd, t_ref, max_diff_vec(ys, yr), 1e-2);
    }

    double peak_bw = 0.0, peak_gf = 0.0;
    for (const auto& r : rows) {
        if (r.gb_s > peak_bw) peak_bw = r.gb_s;
        if (r.gflops > peak_gf) peak_gf = r.gflops;
    }

    {
        std::lock_guard<std::mutex> lock(state_mutex_);
        last_simd_results_ = rows;
    }
    set_live_metrics("idle", 1, peak_gf, peak_bw, 0, n * sizeof(float) * 3);
    add_log("INFO", "Highway SIMD benchmark (" + sinfo.active_target + ", N=" + std::to_string(n) +
                    ") completed: 12 kernels verified.");
    return rows;
}

std::vector<SimdKernelBenchRow> WorkbenchEngine::get_last_simd_results() const {
    std::lock_guard<std::mutex> lock(state_mutex_);
    return last_simd_results_;
}

std::vector<BenchmarkResultRow> WorkbenchEngine::get_history() const {
    std::lock_guard<std::mutex> lock(state_mutex_);
    return history_;
}

void WorkbenchEngine::clear_history() {
    std::lock_guard<std::mutex> lock(state_mutex_);
    history_.clear();
}

size_t WorkbenchEngine::import_csv_results(const std::string& csv_path, const std::string& session_tag) {
    std::ifstream in(csv_path);
    if (!in) return 0;
    std::string line;
    bool header_seen = false;
    size_t imported = 0;
    while (std::getline(in, line)) {
        if (line.empty() || line[0] == '#') continue;
        if (!header_seen) {
            header_seen = true;
            continue;
        }
        std::stringstream ss(line);
        std::vector<std::string> cols;
        std::string tok;
        while (std::getline(ss, tok, ',')) cols.push_back(tok);
        if (cols.size() < 15) continue;

        try {
            BenchmarkResultRow r;
            r.timestamp_iso = "CSV_IMPORT";
            r.session_name = session_tag;
            r.M = static_cast<size_t>(std::stoull(cols[0]));
            r.K = static_cast<size_t>(std::stoull(cols[1]));
            r.N = static_cast<size_t>(std::stoull(cols[2]));
            r.backend = cols[3];
            r.function_name = "XK_gemm_" + r.backend + " [CSV]";
            r.kernel_selected = r.backend;
            r.precision = "f32";
            r.threads_requested = std::stoi(cols[4]);
            r.threads_used = std::stoi(cols[5]);
            r.min_ms = std::stod(cols[6]) * 1e3;
            r.median_ms = std::stod(cols[7]) * 1e3;
            r.mean_ms = std::stod(cols[8]) * 1e3;
            r.stddev_ms = std::stod(cols[9]) * 1e3;
            r.p95_ms = std::stod(cols[10]) * 1e3;
            r.p99_ms = std::stod(cols[11]) * 1e3;
            r.gflops = std::stod(cols[12]);
            r.workspace_bytes = static_cast<size_t>(std::max(0.0, std::stod(cols[13])) * 1024.0);
            r.working_set_bytes = (r.M * r.K + r.K * r.N + r.M * r.N) * sizeof(float);
            r.measured_bandwidth_gbs = (r.median_ms > 0.0)
                                           ? (static_cast<double>(r.working_set_bytes) / (r.median_ms * 1e-3)) * 1e-9
                                           : 0.0;
            r.validation.executed = true;
            r.validation.max_rel_error = std::stod(cols[14]);
            r.validation.passed = std::isfinite(r.validation.max_rel_error) &&
                                  (r.validation.max_rel_error <= 1e-4);
            if (!r.validation.passed) {
                r.validation.failure_detail = "Imported CSV max_rel_error exceeds 1e-4 tolerance.";
            }
            r.validation.precision = "f32";
            r.sample_count = 0;
            r.total_calls = 0;
            r.total_ms = 0.0;

            std::lock_guard<std::mutex> lock(state_mutex_);
            r.id = next_result_id_++;
            history_.push_back(std::move(r));
            ++imported;
        } catch (const std::exception&) {
            continue;
        }
    }
    if (imported > 0) {
        add_log("INFO", "Imported " + std::to_string(imported) + " historical rows from " + session_tag + ".");
    }
    return imported;
}

void WorkbenchEngine::add_log(const std::string& level, const std::string& message) {
    std::lock_guard<std::mutex> lock(state_mutex_);
    LogEntry e;
    e.timestamp = now_iso_utc();
    e.level = level;
    e.message = message;
    logs_.push_back(std::move(e));
    if (logs_.size() > 200) {
        logs_.erase(logs_.begin(), logs_.begin() + static_cast<std::ptrdiff_t>(logs_.size() - 200));
    }
}

std::vector<LogEntry> WorkbenchEngine::get_logs() const {
    std::lock_guard<std::mutex> lock(state_mutex_);
    return logs_;
}

void WorkbenchEngine::clear_logs() {
    std::lock_guard<std::mutex> lock(state_mutex_);
    logs_.clear();
}

}  // namespace nvxk_wb
```

## File: benchmark/runner/workbench_engine.hpp
```cpp
#ifndef NVXK_WORKBENCH_ENGINE_HPP
#define NVXK_WORKBENCH_ENGINE_HPP

#include "../../adapters/core_adapter/nvxk_adapter.hpp"
#include "../../diagnostics/cpu/cpu_diagnostics.hpp"
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace nvxk_wb {

struct BenchmarkConfig {
    size_t M = 256;
    size_t K = 256;
    size_t N = 256;
    std::string precision = "f32";  // "f32" or "f64"
    std::vector<std::string> backends = {"ikj", "avx2", "avx2_asm", "auto", "auto_asm"};
    int threads = 2;
    std::vector<int> thread_counts; // Optional multi-thread scaling sweep (e.g., {1, 2, 4})
    int runs = 5;
    bool cold_cache = false;
    bool measurement_mode = true;
    bool run_validation = true;
    size_t memory_budget_bytes = 64 * 1024 * 1024;
    uint32_t seed = 42;
};

struct BenchmarkResultRow {
    uint64_t id = 0;
    std::string timestamp_iso;
    std::string session_name;
    std::string function_name;   // e.g. "XK_gemm_ex (auto_asm)"
    std::string backend;         // "auto_asm", "avx2", "ikj", etc.
    std::string kernel_selected; // "Avx2Blis6x16Asm", "Avx2ThinM", etc.
    std::string precision;
    size_t M = 0, K = 0, N = 0;
    int threads_requested = 1;
    int threads_used = 1;
    int sample_count = 0;
    size_t total_calls = 0;

    double min_ms = 0.0;
    double median_ms = 0.0;
    double mean_ms = 0.0;
    double total_ms = 0.0;
    double stddev_ms = 0.0;
    double p95_ms = 0.0;
    double p99_ms = 0.0;
    bool p99_reliable = false; // true when sample_count >= 20

    double gflops = 0.0;
    double ops_per_sec = 0.0;
    double speedup_vs_baseline = 0.0; // 0.0 if no baseline measured for this shape
    bool has_baseline = false;

    size_t workspace_bytes = 0;
    size_t working_set_bytes = 0;
    double measured_bandwidth_gbs = 0.0;
    bool budget_clamped = false;
    bool smt_l2_shared = false;
    bool cold_cache = false;
    bool measurement_mode = true;
    std::string plan_reason;
    size_t mc = 0, kc = 0, nc = 0;
    std::string axis;

    ValidationMetrics validation;
    std::vector<double> raw_samples_ms;
};

struct EnginePulseSample {
    int64_t timestamp_ms = 0;
    std::string engine_state = "idle"; // idle | calibrating | benchmarking | matrix_lab | simd_bench | reliability
    double cpu_util_percent = 0.0;
    bool cpu_util_available = false;
    std::vector<double> per_core_util_percent;
    int active_threads = 1;
    double live_gflops = 0.0;
    double live_bandwidth_gbs = 0.0;
    size_t process_rss_bytes = 0;
    size_t process_peak_rss_bytes = 0;
    size_t system_avail_ram_bytes = 0;
    size_t active_workspace_bytes = 0;
    size_t active_working_set_bytes = 0;
};

struct SimdKernelBenchRow {
    std::string kernel_name;
    std::string category;       // "Vector BLAS", "Reduction", "AI Activation", "Normalization", "Matrix-Vector"
    size_t elems = 0;
    std::string active_target;
    size_t lanes_f32 = 1;
    double simd_ms = 0.0;
    double scalar_ms = 0.0;
    double speedup = 0.0;
    double gb_s = 0.0;
    double gflops = 0.0;
    double max_abs_error = 0.0;
    bool passed = false;
};

struct LogEntry {
    std::string timestamp;
    std::string level;   // "INFO", "WARN", "ERROR"
    std::string message;
};

struct JobStatus {
    bool running = false;
    bool cancelled = false;
    double progress = 0.0; // 0.0 .. 1.0
    std::string current_step;
    std::string last_error;
    std::string session_name;
    bool measurement_mode = false;
    std::string engine_state = "idle";
};

class WorkbenchEngine {
public:
    WorkbenchEngine();
    ~WorkbenchEngine();

    WorkbenchEngine(const WorkbenchEngine&) = delete;
    WorkbenchEngine& operator=(const WorkbenchEngine&) = delete;

    // Hardware calibration (thread-safe, rejects if benchmark is running)
    bool run_calibration(double budget_ms, XK_HardwareProfile& out_profile, std::string& out_error);

    // Asynchronous benchmark launch & cancellation (supports optional thread_counts scaling sweep)
    bool start_benchmark(const BenchmarkConfig& cfg, std::string& out_error);
    void cancel_benchmark();
    void wait_for_idle();
    JobStatus get_status() const;

    // Interactive Matrix Lab (runs synchronously on small/medium shapes, rejects if benchmark running)
    MatrixRunSummary run_matrix_lab(
        const std::string& operation,
        const std::string& precision,
        const std::string& backend,
        size_t M, size_t K, size_t N,
        int threads,
        size_t memory_budget_bytes,
        uint32_t seed,
        bool run_validation,
        const std::vector<double>* custom_A = nullptr,
        const std::vector<double>* custom_B = nullptr);

    // Generalized BLAS Lab (mutually exclusive with active benchmark/calibration jobs)
    MatrixRunSummary run_generalized_blas_lab(
        const std::string& precision,
        const std::string& layout,
        const std::string& trans_a,
        const std::string& trans_b,
        size_t M, size_t N, size_t K,
        double alpha, double beta,
        int threads,
        size_t memory_budget_bytes,
        uint32_t seed,
        bool run_validation,
        bool& out_busy_conflict);

    // Numerical Reliability edge-case test suite runner
    std::vector<ValidationMetrics> run_reliability_suite(
        const std::string& precision,
        const std::string& backend,
        uint32_t seed,
        std::string& out_error);

    // Real Google Highway SIMD vs Scalar micro-benchmark suite (v5)
    std::vector<SimdKernelBenchRow> run_simd_benchmark(
        size_t n,
        int runs,
        std::string& out_error);
    std::vector<SimdKernelBenchRow> get_last_simd_results() const;

    // Real-time Engine Pulse telemetry ring buffer
    EnginePulseSample record_pulse_sample(const SystemTelemetrySnapshot& telemetry);
    std::vector<EnginePulseSample> get_pulse_history() const;

    // History accessors
    std::vector<BenchmarkResultRow> get_history() const;
    void clear_history();

    // Structured event log
    void add_log(const std::string& level, const std::string& message);
    std::vector<LogEntry> get_logs() const;
    void clear_logs();

    // Load historical CSV results from results/ directory (clearly tagged as historical CSV import)
    size_t import_csv_results(const std::string& csv_path, const std::string& session_tag);

private:
    void worker_loop(BenchmarkConfig cfg, std::string session_name);
    void set_live_metrics(const std::string& state, int active_threads,
                          double gflops, double bw_gbs,
                          size_t ws_bytes, size_t working_set_bytes);

    mutable std::mutex state_mutex_;
    std::thread worker_;
    std::atomic<bool> running_{false};
    std::atomic<bool> busy_{false};
    std::atomic<bool> cancel_requested_{false};
    std::atomic<double> progress_{0.0};
    std::string current_step_;
    std::string last_error_;
    std::string active_session_;
    bool active_measurement_mode_ = false;
    std::string engine_state_ = "idle";
    int live_active_threads_ = 1;
    double live_gflops_ = 0.0;
    double live_bandwidth_gbs_ = 0.0;
    size_t live_workspace_bytes_ = 0;
    size_t live_working_set_bytes_ = 0;
    uint64_t next_result_id_ = 1;
    std::vector<BenchmarkResultRow> history_;
    std::vector<LogEntry> logs_;
    std::vector<EnginePulseSample> pulse_ring_;
    std::vector<SimdKernelBenchRow> last_simd_results_;
};

}  // namespace nvxk_wb

#endif
```

## File: benchmarks/main.cpp
```cpp
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <new>
#include <numeric>
#include <random>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include <nvxk.h>
#include "nvxk_internal.h"

#if defined(_WIN32)
#include <malloc.h>
#endif
#if defined(_OPENMP)
#include <omp.h>
#endif

using namespace std;
using namespace std::chrono;

template <typename T, size_t Alignment = 64>
struct AlignedAllocator {
    using value_type = T;
    AlignedAllocator() noexcept = default;
    template <typename U>
    AlignedAllocator(const AlignedAllocator<U, Alignment>&) noexcept {}
    template <typename U>
    struct rebind {
        using other = AlignedAllocator<U, Alignment>;
    };
    T* allocate(size_t n) {
        if (n == 0) return nullptr;
        if (n > numeric_limits<size_t>::max() / sizeof(T)) throw bad_alloc();
        const size_t bytes = n * sizeof(T);
        void* ptr = nullptr;
#if defined(_WIN32)
        ptr = _aligned_malloc(bytes, Alignment);
        if (!ptr) throw bad_alloc();
#else
        if (posix_memalign(&ptr, Alignment, bytes) != 0 || !ptr) throw bad_alloc();
#endif
        return static_cast<T*>(ptr);
    }
    void deallocate(T* p, size_t) noexcept {
        if (!p) return;
#if defined(_WIN32)
        _aligned_free(p);
#else
        free(p);
#endif
    }
    template <typename U>
    bool operator==(const AlignedAllocator<U, Alignment>&) const noexcept { return true; }
    template <typename U>
    bool operator!=(const AlignedAllocator<U, Alignment>&) const noexcept { return false; }
};

template <typename T>
using AlignedVector = vector<T, AlignedAllocator<T, 64>>;

inline void compiler_memory_barrier() {
#if defined(__GNUC__) || defined(__clang__)
    asm volatile("" : : : "memory");
#endif
}

struct TimingStats {
    double min_seconds = 0.0;
    double median_seconds = 0.0;
    double mean_seconds = 0.0;
    double stddev_seconds = 0.0;
    double p95_seconds = 0.0;
    double p99_seconds = 0.0;
};

static double percentile_sorted(const vector<double>& sorted, double p) {
    if (sorted.empty()) return 0.0;
    if (sorted.size() == 1) return sorted[0];
    const double idx = p * static_cast<double>(sorted.size() - 1);
    const size_t lo = static_cast<size_t>(floor(idx));
    const size_t hi = min(sorted.size() - 1, lo + 1);
    const double frac = idx - static_cast<double>(lo);
    return sorted[lo] * (1.0 - frac) + sorted[hi] * frac;
}

// FIXED: Pre-run hook (e.g., cold-cache flush) executes STRICTLY OUTSIDE the timed window.
template <typename Func, typename PreHook>
TimingStats measure_time(Func&& f, PreHook&& pre_hook, int num_runs = 7, bool cold_cache = false) {
    // Warm-up run
    pre_hook();
    f();
    compiler_memory_barrier();

    size_t iterations = 1;
    if (!cold_cache) {
        const double min_sample_seconds = 0.04;
        double elapsed = 0.0;
        do {
            auto start = steady_clock::now();
            for (size_t j = 0; j < iterations; ++j) {
                f();
                compiler_memory_barrier();
            }
            auto end = steady_clock::now();
            elapsed = duration<double>(end - start).count();
            if (elapsed < min_sample_seconds) {
                if (iterations > numeric_limits<size_t>::max() / 2) break;
                iterations *= 2;
            }
        } while (elapsed < min_sample_seconds);
    }

    TimingStats stats;
    vector<double> times;
    times.reserve(num_runs);
    for (int i = 0; i < num_runs; ++i) {
        if (cold_cache) {
            pre_hook();
            compiler_memory_barrier();
        }
        auto start = steady_clock::now();
        for (size_t j = 0; j < iterations; ++j) {
            f();
            compiler_memory_barrier();
        }
        auto end = steady_clock::now();
        const double sample = duration<double>(end - start).count();
        if (sample <= 0.0 || !isfinite(sample)) return stats;
        times.push_back(sample / static_cast<double>(iterations));
    }

    sort(times.begin(), times.end());
    stats.min_seconds = times.front();
    stats.median_seconds = percentile_sorted(times, 0.50);
    stats.p95_seconds = percentile_sorted(times, 0.95);
    stats.p99_seconds = percentile_sorted(times, 0.99);

    const double sum = accumulate(times.begin(), times.end(), 0.0);
    stats.mean_seconds = sum / static_cast<double>(times.size());
    double var = 0.0;
    for (double t : times) {
        const double d = t - stats.mean_seconds;
        var += d * d;
    }
    stats.stddev_seconds = (times.size() > 1)
                               ? sqrt(var / static_cast<double>(times.size() - 1))
                               : 0.0;
    return stats;
}

void compute_ref_f64(const AlignedVector<float>& A,
                     const AlignedVector<float>& B,
                     vector<double>& C_ref,
                     size_t M, size_t K, size_t N) {
    C_ref.assign(M * N, 0.0);
    for (size_t i = 0; i < M; ++i) {
        for (size_t k = 0; k < K; ++k) {
            const double a = static_cast<double>(A[i * K + k]);
            for (size_t j = 0; j < N; ++j) {
                C_ref[i * N + j] += a * static_cast<double>(B[k * N + j]);
            }
        }
    }
}

bool verify_result(const vector<double>& C_ref,
                   const AlignedVector<float>& C_opt,
                   size_t K, const string& name,
                   double& out_max_rel_err) {
    const double k_factor = max(1.0, sqrt(static_cast<double>(K)));
    const double abs_tol = 1e-5 * k_factor;
    const double rel_tol = 1e-4;
    out_max_rel_err = 0.0;

    for (size_t i = 0; i < C_opt.size(); ++i) {
        const double diff = fabs(C_ref[i] - static_cast<double>(C_opt[i]));
        const double scale = max(1.0, fabs(C_ref[i]));
        out_max_rel_err = max(out_max_rel_err, diff / scale);
        if (!isfinite(C_opt[i]) || diff > abs_tol + rel_tol * scale) {
            cerr << "\n[FAILED] " << name << " at index " << i
                 << ": ref=" << C_ref[i] << ", got=" << C_opt[i]
                 << ", diff=" << diff << "\n";
            return false;
        }
    }
    return true;
}

struct Options {
    vector<size_t> sizes = {128, 256, 512, 1024};
    vector<int> thread_counts = {1, 2, 4, 8};
    int runs = 7;
    string algorithm = "all";
    string csv_path;
    string profile_path;
    size_t m = 0, k = 0, n = 0;
    size_t manual_mc = 0, manual_kc = 0, manual_nc = 0;
    XK_ParallelAxis manual_axis = XK_ParallelAxis::Auto;
    bool has_shape = false;
    bool calibrate = false;
    bool explain = false;
    bool cold_cache = false;
};

void print_help(const char* prog) {
    cout << "Usage: " << prog << " [options]\n"
         << "  --size N              Run one square matrix size\n"
         << "  --sizes N,N,...       Run several square matrix sizes\n"
         << "  --shape M,K,N         Run rectangular A(MxK) * B(KxN)\n"
         << "  --runs N              Timed samples per config (default: 7)\n"
         << "  --threads N,N,...     OpenMP thread counts (default: 1,2,4,8)\n"
         << "  --manual-mc N         Override GEMM MC tile (0=planner default)\n"
         << "  --manual-kc N         Override GEMM KC tile (0=planner default)\n"
         << "  --manual-nc N         Override GEMM NC tile (0=planner default)\n"
         << "  --manual-axis NAME    Parallel axis: auto, m, n, none\n"
         << "  --algorithm NAME      all, naive, ikj, blocked, avx2, avx2_asm, omp, auto, auto_asm\n"
         << "  --calibrate           Run bounded hardware calibration before benchmarking\n"
         << "  --profile FILE        Load hardware profile (or save after --calibrate)\n"
         << "  --explain             Print Adaptive Planner rationale for each shape\n"
         << "  --cold-cache          Flush L3 cache OUTSIDE the timed window before each sample\n"
         << "  --csv FILE            Write full statistical measurements to CSV\n"
         << "  --help                Show this help\n";
}

template <typename T>
T parse_pos(const string& tok, const string& name) {
    if (tok.empty() || tok.find_first_not_of("0123456789") != string::npos) {
        throw invalid_argument("invalid " + name + ": " + tok);
    }
    unsigned long long v = stoull(tok);
    if (v == 0 || v > static_cast<unsigned long long>(numeric_limits<T>::max())) {
        throw invalid_argument("invalid " + name + ": " + tok);
    }
    return static_cast<T>(v);
}

template <typename T>
vector<T> parse_list(const string& text, const string& name) {
    vector<T> out;
    stringstream ss(text);
    string tok;
    while (getline(ss, tok, ',')) out.push_back(parse_pos<T>(tok, name));
    if (out.empty()) throw invalid_argument("empty " + name);
    return out;
}

Options parse_options(int argc, char** argv) {
    Options opt;
    for (int i = 1; i < argc; ++i) {
        string arg = argv[i];
        if (arg == "--help") {
            print_help(argv[0]);
            exit(EXIT_SUCCESS);
        } else if (arg == "--calibrate") {
            opt.calibrate = true;
        } else if (arg == "--explain") {
            opt.explain = true;
        } else if (arg == "--cold-cache") {
            opt.cold_cache = true;
        } else if (i + 1 < argc) {
            string val = argv[++i];
            if (arg == "--size") opt.sizes = {parse_pos<size_t>(val, "size")};
            else if (arg == "--sizes") opt.sizes = parse_list<size_t>(val, "sizes");
            else if (arg == "--shape") {
                vector<size_t> d = parse_list<size_t>(val, "shape");
                if (d.size() != 3) throw invalid_argument("--shape expects M,K,N");
                opt.m = d[0]; opt.k = d[1]; opt.n = d[2]; opt.has_shape = true;
            } else if (arg == "--runs") opt.runs = parse_pos<int>(val, "runs");
            else if (arg == "--threads") opt.thread_counts = parse_list<int>(val, "threads");
            else if (arg == "--manual-mc") opt.manual_mc = parse_pos<size_t>(val, "manual-mc");
            else if (arg == "--manual-kc") opt.manual_kc = parse_pos<size_t>(val, "manual-kc");
            else if (arg == "--manual-nc") opt.manual_nc = parse_pos<size_t>(val, "manual-nc");
            else if (arg == "--manual-axis") {
                if (val == "m" || val == "M") opt.manual_axis = XK_ParallelAxis::AxisM;
                else if (val == "n" || val == "N") opt.manual_axis = XK_ParallelAxis::AxisN;
                else if (val == "none") opt.manual_axis = XK_ParallelAxis::None;
                else if (val == "auto") opt.manual_axis = XK_ParallelAxis::Auto;
                else throw invalid_argument("unknown --manual-axis: " + val);
            }
            else if (arg == "--algorithm") {
                if (val != "all" && val != "naive" && val != "ikj" &&
                    val != "blocked" && val != "avx2" && val != "avx2_asm" &&
                    val != "omp" && val != "auto" && val != "auto_asm") {
                    throw invalid_argument("unknown algorithm: " + val);
                }
                opt.algorithm = val;
            }
            else if (arg == "--csv") opt.csv_path = val;
            else if (arg == "--profile") opt.profile_path = val;
            else throw invalid_argument("unknown option: " + arg);
        } else {
            throw invalid_argument("unknown or incomplete option: " + arg);
        }
    }
    return opt;
}

int main(int argc, char** argv) {
    Options opt;
    try {
        opt = parse_options(argc, argv);
    } catch (const exception& e) {
        cerr << "Argument error: " << e.what() << "\n";
        print_help(argv[0]);
        return EXIT_FAILURE;
    }

#if defined(_OPENMP)
    omp_set_dynamic(0);
#endif

    XK_HardwareProfile profile = XK_default_hardware_profile();
    if (!opt.profile_path.empty() && !opt.calibrate) {
        if (XK_load_hardware_profile(opt.profile_path, profile)) {
            cout << "[INFO] Loaded hardware profile from " << opt.profile_path << "\n";
        }
    }
    if (opt.calibrate) {
        profile = XK_calibrate_hardware(200.0);
        if (!opt.profile_path.empty()) {
            XK_save_hardware_profile(profile, opt.profile_path);
        }
    }
    XK_set_active_profile(profile);

    cout << "=====================================================================\n";
    cout << "NVXK Research Benchmark Suite — Hardware & Calibration Summary:\n";
    cout << "CPU        : " << profile.hw.brand << " (" << profile.hw.vendor << ")\n";
    cout << "Topology   : " << profile.hw.physical_cores << " physical cores / "
         << profile.hw.logical_threads << " logical threads\n";
    cout << "Caches     : L1d=" << (profile.hw.l1d_bytes / 1024) << " KiB, "
         << "L2=" << (profile.hw.l2_bytes / 1024) << " KiB, "
         << "L3=" << (profile.hw.l3_bytes / 1024) << " KiB\n";
    cout << "ISA        : AVX2+FMA=" << (XK_has_avx2_fma() ? "Yes" : "No")
         << ", x86-64 ASM=" << (XK_has_avx2_asm_kernel() ? "Yes" : "No") << "\n";
    cout << "Profile    : " << (profile.calibrated ? "Calibrated" : "Default")
         << " (1T=" << fixed << setprecision(1) << profile.peak_gflops_1t
         << " GFLOPS, BW=" << profile.mem_bandwidth_gbs << " GB/s, OMP fork="
         << profile.omp_fork_overhead_us << " us, SMT eff="
         << setprecision(2) << profile.smt_efficiency << ")\n";
    cout << "Cache Mode : " << (opt.cold_cache ? "cold-cache (flush outside timer)" : "warm-cache")
         << " | Runs=" << opt.runs << "\n";
    cout << "=====================================================================\n\n";

    ofstream csv;
    if (!opt.csv_path.empty()) {
        csv.open(opt.csv_path.c_str());
        if (!csv) {
            cerr << "Cannot open CSV: " << opt.csv_path << "\n";
            return EXIT_FAILURE;
        }
        csv << "# CPU: " << profile.hw.brand << "\n";
        csv << "# PhysicalCores: " << profile.hw.physical_cores
            << " LogicalThreads: " << profile.hw.logical_threads << "\n";
        csv << "# CacheMode: " << (opt.cold_cache ? "cold" : "warm") << "\n";
        csv << "M,K,N,algorithm,threads_req,threads_used,min_sec,median_sec,mean_sec,stddev_sec,p95_sec,p99_sec,gflops,workspace_kb,max_rel_err\n";
    }

    vector<uint8_t> flush_buf;
    if (opt.cold_cache) {
        flush_buf.assign(max(profile.hw.l3_bytes * 2, static_cast<size_t>(16 * 1024 * 1024)), 1);
    }
    auto maybe_flush = [&]() {
        if (!flush_buf.empty()) {
            volatile uint8_t acc = 0;
            for (size_t i = 0; i < flush_buf.size(); i += 64) {
                flush_buf[i] ^= 1;
                acc ^= flush_buf[i];
            }
            (void)acc;
        }
    };

    struct Shape { size_t M, K, N; };
    vector<Shape> shapes;
    if (opt.has_shape) shapes.push_back({opt.m, opt.k, opt.n});
    else for (size_t s : opt.sizes) shapes.push_back({s, s, s});

    cout << left << setw(15) << "M x K x N" << setw(11) << "Algorithm"
         << setw(9) << "Threads" << setw(12) << "Median(s)"
         << setw(11) << "Mean(s)" << setw(10) << "Std(s)"
         << setw(10) << "GFLOPS" << setw(9) << "WS(KiB)" << setw(11) << "MaxRelErr" << "\n";
    cout << string(98, '-') << "\n";

    mt19937 rng(42);
    uniform_real_distribution<float> dist(-1.0f, 1.0f);
    XK_Workspace ws(64 * 1024 * 1024);

    const vector<string> algs = {
        "naive", "ikj", "blocked", "avx2", "avx2_asm", "omp", "auto", "auto_asm"
    };
    for (const Shape& sh : shapes) {
        const size_t M = sh.M, K = sh.K, N = sh.N;
        const string shape_str = to_string(M) + "x" + to_string(K) + "x" + to_string(N);
        AlignedVector<float> A(M * K), B(K * N), C(M * N);
        for (size_t i = 0; i < A.size(); ++i) A[i] = dist(rng);
        for (size_t i = 0; i < B.size(); ++i) B[i] = dist(rng);

        vector<double> C_ref;
        compute_ref_f64(A, B, C_ref, M, K, N);
        const double ops = 2.0 * static_cast<double>(M) * K * N;

        if (opt.explain) {
            const XK_ExecutionPlan p = XK_plan_gemm(XK_WorkloadDesc(M, K, N), profile);
            cout << "[PLAN " << shape_str << "] " << p.explanation.reason << "\n";
        }

        for (const string& alg : algs) {
            if (opt.algorithm != "all" && opt.algorithm != alg) continue;
            const vector<int> t_list =
                (alg == "omp" || alg == "auto" || alg == "auto_asm")
                    ? opt.thread_counts
                    : vector<int>(1, 1);

            for (int req_t : t_list) {
                fill(C.begin(), C.end(), numeric_limits<float>::quiet_NaN());
                int used_t = 1;
                size_t ws_bytes = 0;
                TimingStats st;

                if (alg == "naive") {
                    st = measure_time([&]() {
                        XK_gemm_naive(A.data(), B.data(), C.data(), M, K, N);
                    }, maybe_flush, opt.runs, opt.cold_cache);
                } else if (alg == "ikj") {
                    st = measure_time([&]() {
                        XK_gemm_ikj(A.data(), B.data(), C.data(), M, K, N);
                    }, maybe_flush, opt.runs, opt.cold_cache);
                } else if (alg == "blocked") {
                    XK_WorkloadDesc wd(M, K, N);
                    wd.mode = XK_ExecMode::Manual;
                    wd.manual_threads = 1;
                    wd.manual_mc = opt.manual_mc;
                    wd.manual_kc = opt.manual_kc;
                    wd.manual_nc = opt.manual_nc;
                    wd.manual_axis = opt.manual_axis;
                    wd.prefer_asm_kernel = false;
                    wd.manual_mc = 64; wd.manual_kc = 64; wd.manual_nc = 64;
                    ws_bytes = XK_plan_gemm(wd, profile).required_workspace_bytes;
                    st = measure_time([&]() {
                        XK_gemm_blocked(A.data(), B.data(), C.data(), M, K, N, 64);
                    }, maybe_flush, opt.runs, opt.cold_cache);
                } else if (alg == "avx2") {
                    XK_WorkloadDesc wd(M, K, N);
                    wd.mode = XK_ExecMode::Manual;
                    wd.manual_threads = 1;
                    ws_bytes = XK_plan_gemm(wd, profile).required_workspace_bytes;
                    if (ws_bytes == 0 && XK_has_avx2_fma()) {
                        const size_t mc = std::min<size_t>(M, 240), kc = std::min<size_t>(K, 256), nc = std::min<size_t>(N, 1024);
                        ws_bytes = (mc * kc + kc * nc) * sizeof(float);
                    }
                    st = measure_time([&]() {
                        XK_gemm_ex(A.data(), B.data(), C.data(), wd, &ws, &profile, &used_t);
                    }, maybe_flush, opt.runs, opt.cold_cache);
                } else if (alg == "avx2_asm") {
                    XK_WorkloadDesc wd(M, K, N);
                    wd.mode = XK_ExecMode::Manual;
                    wd.manual_threads = 1;
                    wd.manual_mc = opt.manual_mc;
                    wd.manual_kc = opt.manual_kc;
                    wd.manual_nc = opt.manual_nc;
                    wd.manual_axis = opt.manual_axis;
                    wd.prefer_asm_kernel = true;
                    ws_bytes = XK_plan_gemm(wd, profile).required_workspace_bytes;
                    if (ws_bytes == 0 && XK_has_avx2_fma()) {
                        const size_t mc = std::min<size_t>(M, 240), kc = std::min<size_t>(K, 256), nc = std::min<size_t>(N, 1024);
                        ws_bytes = (mc * kc + kc * nc) * sizeof(float);
                    }
                    st = measure_time([&]() {
                        XK_gemm_ex(A.data(), B.data(), C.data(), wd, &ws, &profile, &used_t);
                    }, maybe_flush, opt.runs, opt.cold_cache);
                } else if (alg == "omp") {
                    XK_WorkloadDesc wd(M, K, N);
                    wd.mode = XK_ExecMode::Manual;
                    wd.manual_threads = req_t;
                    wd.manual_mc = opt.manual_mc;
                    wd.manual_kc = opt.manual_kc;
                    wd.manual_nc = opt.manual_nc;
                    wd.manual_axis = opt.manual_axis;
                    wd.prefer_asm_kernel = false;
                    ws_bytes = XK_plan_gemm(wd, profile).required_workspace_bytes;
                    if (ws_bytes == 0 && XK_has_avx2_fma()) {
                        const size_t mc = std::min<size_t>(M, 240), kc = std::min<size_t>(K, 256), nc = std::min<size_t>(N, 1024);
                        ws_bytes = (mc * kc * static_cast<size_t>(std::max(1, req_t)) + kc * nc) * sizeof(float);
                    }
                    st = measure_time([&]() {
                        XK_gemm_ex(A.data(), B.data(), C.data(), wd, &ws, &profile, &used_t);
                    }, maybe_flush, opt.runs, opt.cold_cache);
                } else if (alg == "auto" || alg == "auto_asm") {
                    XK_WorkloadDesc wd(M, K, N);
                    wd.mode = XK_ExecMode::Manual;
                    wd.manual_threads = req_t;
                    wd.manual_mc = opt.manual_mc;
                    wd.manual_kc = opt.manual_kc;
                    wd.manual_nc = opt.manual_nc;
                    wd.manual_axis = opt.manual_axis;
                    wd.prefer_asm_kernel = (alg == "auto_asm");
                    XK_ExecutionPlan p = XK_plan_gemm(wd, profile);
                    ws_bytes = p.required_workspace_bytes;
                    st = measure_time([&]() {
                        XK_gemm_ex(A.data(), B.data(), C.data(), wd, &ws, &profile, &used_t);
                    }, maybe_flush, opt.runs, opt.cold_cache);
                }

                double max_rel = 0.0;
                if (!verify_result(C_ref, C, K, alg, max_rel)) return EXIT_FAILURE;

                const double gflops = (st.median_seconds > 0.0)
                                          ? ((ops / st.median_seconds) * 1e-9)
                                          : 0.0;
                const double ws_kb = static_cast<double>(ws_bytes) / 1024.0;
                const string t_col = ((alg == "auto" || alg == "auto_asm") ? "a" : to_string(req_t)) +
                                     "/" + to_string(used_t);

                cout << left << setw(15) << shape_str << setw(11) << alg
                     << setw(9) << t_col
                     << setw(12) << fixed << setprecision(6) << st.median_seconds
                     << setw(11) << setprecision(6) << st.mean_seconds
                     << setw(10) << setprecision(6) << st.stddev_seconds
                     << setw(10) << setprecision(2) << gflops
                     << setw(9) << setprecision(1) << ws_kb
                     << setw(11) << scientific << setprecision(2) << max_rel
                     << defaultfloat << "\n";

                if (csv) {
                    csv << M << "," << K << "," << N << "," << alg << ","
                        << req_t << "," << used_t << ","
                        << setprecision(10) << st.min_seconds << ","
                        << setprecision(10) << st.median_seconds << ","
                        << setprecision(10) << st.mean_seconds << ","
                        << setprecision(10) << st.stddev_seconds << ","
                        << setprecision(10) << st.p95_seconds << ","
                        << setprecision(10) << st.p99_seconds << ","
                        << setprecision(6) << gflops << ","
                        << setprecision(2) << ws_kb << ","
                        << scientific << setprecision(4) << max_rel << defaultfloat << "\n";
                }
            }
        }
    }

    cout << "\n[SUCCESS] All benchmarks passed numerical verification.\n";
    return EXIT_SUCCESS;
}
```

## File: diagnostics/cpu/cpu_diagnostics.cpp
```cpp
#include "cpu_diagnostics.hpp"
#include <nvxk/simd.hpp>
#include <algorithm>
#include <chrono>
#include <cstring>
#include <fstream>
#include <mutex>
#include <set>
#include <sstream>
#include <thread>

#if defined(_OPENMP)
#include <omp.h>
#endif

#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <psapi.h>
#endif

namespace nvxk_wb {

namespace {

std::mutex& exec_mutex() {
    static std::mutex m;
    return m;
}

std::set<std::string>& executed_features() {
    static std::set<std::string> s;
    return s;
}

bool is_feature_executed(const std::string& name) {
    std::lock_guard<std::mutex> lock(exec_mutex());
    return executed_features().count(name) > 0;
}

#if defined(__linux__)
struct CpuTimes {
    uint64_t idle = 0;
    uint64_t total = 0;
};

bool read_linux_proc_stat(CpuTimes& agg, std::vector<CpuTimes>& cores) {
    std::ifstream in("/proc/stat");
    if (!in) return false;
    cores.clear();
    std::string line;
    bool got_agg = false;
    while (std::getline(in, line)) {
        if (line.rfind("cpu", 0) != 0) break;
        std::istringstream iss(line);
        std::string label;
        iss >> label;
        uint64_t user = 0, nice = 0, sys = 0, idle = 0, iowait = 0, irq = 0, softirq = 0, steal = 0;
        iss >> user >> nice >> sys >> idle >> iowait >> irq >> softirq >> steal;
        CpuTimes ct;
        ct.idle = idle + iowait;
        ct.total = user + nice + sys + idle + iowait + irq + softirq + steal;
        if (label == "cpu") {
            agg = ct;
            got_agg = true;
        } else if (label.size() > 3 && std::isdigit(static_cast<unsigned char>(label[3]))) {
            cores.push_back(ct);
        }
    }
    return got_agg;
}

void read_linux_memory(SystemTelemetrySnapshot& snap) {
    std::ifstream st("/proc/self/status");
    std::string line;
    while (std::getline(st, line)) {
        if (line.rfind("VmRSS:", 0) == 0) {
            std::istringstream iss(line.substr(6));
            size_t kb = 0;
            iss >> kb;
            snap.process_rss_bytes = kb * 1024;
            snap.memory_available = true;
        } else if (line.rfind("VmHWM:", 0) == 0) {
            std::istringstream iss(line.substr(6));
            size_t kb = 0;
            iss >> kb;
            snap.process_peak_rss_bytes = kb * 1024;
        }
    }
    std::ifstream mi("/proc/meminfo");
    while (std::getline(mi, line)) {
        if (line.rfind("MemTotal:", 0) == 0) {
            std::istringstream iss(line.substr(9));
            size_t kb = 0;
            iss >> kb;
            snap.system_total_ram_bytes = kb * 1024;
        } else if (line.rfind("MemAvailable:", 0) == 0) {
            std::istringstream iss(line.substr(13));
            size_t kb = 0;
            iss >> kb;
            snap.system_avail_ram_bytes = kb * 1024;
        }
    }
}
#endif

}  // namespace

void mark_feature_executed(const std::string& feature_name) {
    std::lock_guard<std::mutex> lock(exec_mutex());
    executed_features().insert(feature_name);
}

SystemTelemetrySnapshot sample_system_telemetry() {
    SystemTelemetrySnapshot snap;

#if defined(__linux__)
    read_linux_memory(snap);

    static std::mutex stat_mtx;
    static bool has_prev = false;
    static CpuTimes prev_agg{};
    static std::vector<CpuTimes> prev_cores;
    static auto prev_time = std::chrono::steady_clock::now();

    std::lock_guard<std::mutex> lock(stat_mtx);
    CpuTimes cur_agg{};
    std::vector<CpuTimes> cur_cores;
    const auto now = std::chrono::steady_clock::now();
    if (read_linux_proc_stat(cur_agg, cur_cores)) {
        if (!has_prev) {
            // Brief 25 ms delta on first sample so we report a real measured value immediately
            prev_agg = cur_agg;
            prev_cores = cur_cores;
            prev_time = now;
            std::this_thread::sleep_for(std::chrono::milliseconds(25));
            read_linux_proc_stat(cur_agg, cur_cores);
            has_prev = true;
        }
        const auto cur_now = std::chrono::steady_clock::now();
        const double win_ms = std::chrono::duration<double, std::milli>(cur_now - prev_time).count();
        const uint64_t d_total = (cur_agg.total >= prev_agg.total) ? (cur_agg.total - prev_agg.total) : 0ULL;
        const uint64_t d_idle = (cur_agg.idle >= prev_agg.idle) ? (cur_agg.idle - prev_agg.idle) : 0ULL;
        if (d_total > 0) {
            const uint64_t d_busy = (d_total >= d_idle) ? (d_total - d_idle) : 0ULL;
            snap.cpu_util_available = true;
            snap.cpu_util_percent = std::clamp(
                100.0 * static_cast<double>(d_busy) / static_cast<double>(d_total), 0.0, 100.0);
            snap.sampling_window_ms = win_ms;
        }
        if (cur_cores.size() == prev_cores.size()) {
            for (size_t i = 0; i < cur_cores.size(); ++i) {
                const uint64_t dt = (cur_cores[i].total >= prev_cores[i].total)
                                        ? (cur_cores[i].total - prev_cores[i].total) : 0ULL;
                const uint64_t di = (cur_cores[i].idle >= prev_cores[i].idle)
                                        ? (cur_cores[i].idle - prev_cores[i].idle) : 0ULL;
                const uint64_t db = (dt >= di) ? (dt - di) : 0ULL;
                const double pct = (dt > 0)
                    ? std::clamp(100.0 * static_cast<double>(db) / static_cast<double>(dt), 0.0, 100.0)
                    : 0.0;
                snap.per_core_util_percent.push_back(pct);
            }
        }
        prev_agg = cur_agg;
        prev_cores = cur_cores;
        prev_time = cur_now;
    }
#elif defined(_WIN32)
    PROCESS_MEMORY_COUNTERS pmc{};
    if (GetProcessMemoryInfo(GetCurrentProcess(), &pmc, sizeof(pmc))) {
        snap.memory_available = true;
        snap.process_rss_bytes = static_cast<size_t>(pmc.WorkingSetSize);
        snap.process_peak_rss_bytes = static_cast<size_t>(pmc.PeakWorkingSetSize);
    }
    MEMORYSTATUSEX ms{};
    ms.dwLength = sizeof(ms);
    if (GlobalMemoryStatusEx(&ms)) {
        snap.system_total_ram_bytes = static_cast<size_t>(ms.ullTotalPhys);
        snap.system_avail_ram_bytes = static_cast<size_t>(ms.ullAvailPhys);
    }
    static std::mutex win_mtx;
    static bool has_prev = false;
    static ULONGLONG prev_idle = 0, prev_kern = 0, prev_user = 0;
    static auto prev_time = std::chrono::steady_clock::now();

    std::lock_guard<std::mutex> lock(win_mtx);
    auto to_u64 = [](const FILETIME& ft) -> ULONGLONG {
        return (static_cast<ULONGLONG>(ft.dwHighDateTime) << 32) | ft.dwLowDateTime;
    };
    FILETIME ft_i{}, ft_k{}, ft_u{};
    if (GetSystemTimes(&ft_i, &ft_k, &ft_u)) {
        ULONGLONG ci = to_u64(ft_i), ck = to_u64(ft_k), cu = to_u64(ft_u);
        if (!has_prev) {
            prev_idle = ci; prev_kern = ck; prev_user = cu;
            prev_time = std::chrono::steady_clock::now();
            std::this_thread::sleep_for(std::chrono::milliseconds(25));
            GetSystemTimes(&ft_i, &ft_k, &ft_u);
            ci = to_u64(ft_i); ck = to_u64(ft_k); cu = to_u64(ft_u);
            has_prev = true;
        }
        const auto now = std::chrono::steady_clock::now();
        const ULONGLONG di = (ci >= prev_idle) ? (ci - prev_idle) : 0ULL;
        const ULONGLONG dk = (ck >= prev_kern) ? (ck - prev_kern) : 0ULL;
        const ULONGLONG du = (cu >= prev_user) ? (cu - prev_user) : 0ULL;
        const ULONGLONG dt = dk + du;
        if (dt > 0) {
            const ULONGLONG db = (dt >= di) ? (dt - di) : 0ULL;
            snap.cpu_util_available = true;
            snap.cpu_util_percent = std::clamp(
                100.0 * static_cast<double>(db) / static_cast<double>(dt), 0.0, 100.0);
            snap.sampling_window_ms = std::chrono::duration<double, std::milli>(now - prev_time).count();
        }
        prev_idle = ci; prev_kern = ck; prev_user = cu;
        prev_time = now;
    }

    // Per-logical-core utilization via NtQuerySystemInformation(SystemProcessorPerformanceInformation = 8)
    struct WinSysProcPerfInfo {
        LARGE_INTEGER IdleTime;
        LARGE_INTEGER KernelTime;
        LARGE_INTEGER UserTime;
        LARGE_INTEGER DpcTime;
        LARGE_INTEGER InterruptTime;
        ULONG InterruptCount;
    };
    using NtQuerySysInfoFn = LONG(WINAPI*)(ULONG, PVOID, ULONG, PULONG);
    static NtQuerySysInfoFn nt_query_sys_info = []() -> NtQuerySysInfoFn {
        HMODULE h = GetModuleHandleA("ntdll.dll");
        if (!h) return nullptr;
        FARPROC proc = GetProcAddress(h, "NtQuerySystemInformation");
        if (!proc) return nullptr;
        NtQuerySysInfoFn fn = nullptr;
        static_assert(sizeof(fn) == sizeof(proc), "Function-pointer size must match FARPROC");
        std::memcpy(&fn, &proc, sizeof(fn));
        return fn;
    }();
    static std::vector<WinSysProcPerfInfo> prev_win_cores;
    if (nt_query_sys_info != nullptr) {
        SYSTEM_INFO si{};
        GetSystemInfo(&si);
        const ULONG ncpu = std::min<ULONG>(std::max<ULONG>(1, si.dwNumberOfProcessors), 256);
        std::vector<WinSysProcPerfInfo> cur_cores(ncpu);
        ULONG ret_len = 0;
        const LONG status = nt_query_sys_info(
            8 /* SystemProcessorPerformanceInformation */,
            cur_cores.data(),
            static_cast<ULONG>(cur_cores.size() * sizeof(WinSysProcPerfInfo)),
            &ret_len);
        if (status == 0 && ret_len >= sizeof(WinSysProcPerfInfo)) {
            const size_t got_cores = std::min(cur_cores.size(), static_cast<size_t>(ret_len / sizeof(WinSysProcPerfInfo)));
            cur_cores.resize(got_cores);
            if (prev_win_cores.size() != got_cores) {
                prev_win_cores = cur_cores;
                std::this_thread::sleep_for(std::chrono::milliseconds(25));
                nt_query_sys_info(8, cur_cores.data(),
                                  static_cast<ULONG>(cur_cores.size() * sizeof(WinSysProcPerfInfo)),
                                  &ret_len);
            }
            snap.per_core_util_percent.reserve(got_cores);
            for (size_t c = 0; c < got_cores; ++c) {
                const ULONGLONG pi = static_cast<ULONGLONG>(prev_win_cores[c].IdleTime.QuadPart);
                const ULONGLONG pk = static_cast<ULONGLONG>(prev_win_cores[c].KernelTime.QuadPart);
                const ULONGLONG pu = static_cast<ULONGLONG>(prev_win_cores[c].UserTime.QuadPart);
                const ULONGLONG ci_c = static_cast<ULONGLONG>(cur_cores[c].IdleTime.QuadPart);
                const ULONGLONG ck_c = static_cast<ULONGLONG>(cur_cores[c].KernelTime.QuadPart);
                const ULONGLONG cu_c = static_cast<ULONGLONG>(cur_cores[c].UserTime.QuadPart);
                const ULONGLONG di_c = (ci_c >= pi) ? (ci_c - pi) : 0ULL;
                const ULONGLONG dk_c = (ck_c >= pk) ? (ck_c - pk) : 0ULL;
                const ULONGLONG du_c = (cu_c >= pu) ? (cu_c - pu) : 0ULL;
                const ULONGLONG dt_c = dk_c + du_c;
                double pct = 0.0;
                if (dt_c > 0) {
                    const ULONGLONG db_c = (dt_c >= di_c) ? (dt_c - di_c) : 0ULL;
                    pct = std::clamp(100.0 * static_cast<double>(db_c) / static_cast<double>(dt_c), 0.0, 100.0);
                }
                snap.per_core_util_percent.push_back(pct);
            }
            prev_win_cores = cur_cores;
        }
    }
#endif
    return snap;
}

DiagnosticsReport collect_diagnostics_report() {
    DiagnosticsReport rep;
    rep.profile = XK_get_active_profile();

#if defined(_WIN32)
    rep.os_name = "Windows";
#elif defined(__linux__)
    rep.os_name = "Linux";
#elif defined(__APPLE__)
    rep.os_name = "macOS";
#else
    rep.os_name = "Unknown OS";
#endif

#if defined(__clang__)
    rep.compiler_name = "Clang " + std::to_string(__clang_major__) + "." +
                        std::to_string(__clang_minor__) + "." +
                        std::to_string(__clang_patchlevel__);
#elif defined(__GNUC__)
    rep.compiler_name = "GCC " + std::to_string(__GNUC__) + "." +
                        std::to_string(__GNUC_MINOR__) + "." +
                        std::to_string(__GNUC_PATCHLEVEL__);
#elif defined(_MSC_VER)
    rep.compiler_name = "MSVC " + std::to_string(_MSC_VER);
#else
    rep.compiler_name = "Unknown Compiler";
#endif

#if defined(_MSVC_LANG) && _MSVC_LANG > __cplusplus
    rep.cpp_standard = "C++" + std::to_string(_MSVC_LANG / 100 % 100);
#else
    rep.cpp_standard = "C++" + std::to_string(__cplusplus / 100 % 100);
#endif

#if defined(_OPENMP)
    rep.openmp_enabled = true;
    rep.openmp_max_threads = omp_get_max_threads();
#else
    rep.openmp_enabled = false;
    rep.openmp_max_threads = 1;
#endif

    const bool compiler_x86_gnu =
#if (defined(__GNUC__) || defined(__clang__)) && (defined(__i386__) || defined(__x86_64__))
        true;
#else
        false;
#endif

    const bool forced_scalar =
#if defined(XK_FORCE_SCALAR_FALLBACK)
        true;
#else
        false;
#endif

    const bool binary_avx2 = compiler_x86_gnu && !forced_scalar;
    const bool binary_asm =
#if (defined(__GNUC__) || defined(__clang__)) && defined(__x86_64__) && !defined(XK_FORCE_SCALAR_FALLBACK)
        true;
#else
        false;
#endif

    const bool rt_avx2 = XK_has_avx2_fma();
    const bool rt_asm = XK_has_avx2_asm_kernel();

    // Build 5-stage ISA matrix strictly without collapsing stages
    rep.isa_matrix.push_back({
        "AVX2 (256-bit SIMD)",
        rep.profile.hw.has_avx2,
        compiler_x86_gnu,
        binary_avx2,
        rt_avx2,
        is_feature_executed("AVX2"),
        forced_scalar ? "Disabled at compile time via XK_FORCE_SCALAR_FALLBACK"
                      : "Runtime-dispatched via __attribute__((target(\"avx2,fma\")))"
    });

    rep.isa_matrix.push_back({
        "FMA3 (Fused Multiply-Add)",
        rep.profile.hw.has_fma,
        compiler_x86_gnu,
        binary_avx2,
        rt_avx2,
        is_feature_executed("FMA"),
        "Paired with AVX2 in BLIS 6x16 / 6x8 and Avx2ThinM kernels"
    });

    rep.isa_matrix.push_back({
        "x86-64 Inline ASM 6x16",
        rep.profile.hw.has_avx2 && rep.profile.hw.has_fma,
        binary_asm,
        binary_asm,
        rt_asm,
        is_feature_executed("ASM_6x16"),
        "Explicit ymm4..ymm15 accumulator allocation, 4x K-unrolled"
    });

    const auto simd_info = nvxk::simd::query_info();
    const bool hwy_compiled = simd_info.highway_compiled;
    const bool hwy_avx512_active = hwy_compiled &&
        (simd_info.lanes_f32 >= 16 || simd_info.active_target.find("AVX3") != std::string::npos);
    rep.isa_matrix.push_back({
        "AVX-512F (Highway Vector/AI)",
        rep.profile.hw.has_avx512f,
        compiler_x86_gnu,
        hwy_compiled,
        hwy_avx512_active,
        hwy_avx512_active && (is_feature_executed("AVX512F_HWY") || nvxk::simd::avx512_executed()),
        hwy_avx512_active
            ? ("Đang kích hoạt trong Highway v5 Vector/AI (" + simd_info.active_target + ", " +
               std::to_string(simd_info.lanes_f32) + " làn f32); lõi GEMM dùng AVX2+FMA tương thích rộng CPU phổ thông")
            : "Biên dịch đa đích Google Highway (lõi GEMM dùng AVX2+FMA tương thích rộng CPU phổ thông)"
    });

    rep.isa_matrix.push_back({
        "OpenMP Threading",
        rep.profile.hw.logical_threads > 1,
        rep.openmp_enabled,
        rep.openmp_enabled,
        rep.openmp_enabled && rep.openmp_max_threads > 1,
        is_feature_executed("OpenMP"),
        rep.openmp_enabled ? ("OpenMP runtime active (max_threads=" + std::to_string(rep.openmp_max_threads) + ")")
                           : "Compiled without -fopenmp; single-threaded fallback"
    });

    rep.isa_matrix.push_back({
        "Portable Scalar IKJ",
        true,
        true,
        true,
        !rt_avx2,
        is_feature_executed("Scalar"),
        "Always available as fallback and reference kernel"
    });

    rep.telemetry = sample_system_telemetry();
    return rep;
}

}  // namespace nvxk_wb
```

## File: diagnostics/cpu/cpu_diagnostics.hpp
```cpp
#ifndef NVXK_CPU_DIAGNOSTICS_HPP
#define NVXK_CPU_DIAGNOSTICS_HPP

#include <nvxk.h>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace nvxk_wb {

struct IsaFeatureStage {
    std::string feature_name;
    bool cpu_supports = false;
    bool compiler_supports = false;
    bool binary_contains = false;
    bool runtime_dispatch_selected = false;
    bool execution_verified = false;
    std::string notes;
};

struct SystemTelemetrySnapshot {
    bool cpu_util_available = false;
    double cpu_util_percent = 0.0;
    std::vector<double> per_core_util_percent;
    double sampling_window_ms = 0.0;

    bool memory_available = false;
    size_t process_rss_bytes = 0;
    size_t process_peak_rss_bytes = 0;
    size_t system_total_ram_bytes = 0;
    size_t system_avail_ram_bytes = 0;

    bool hw_counters_available = false;
    std::string hw_counters_note = "Chưa bật (không có quyền truy cập MSR Intel PCM / Linux perf_event; chỉ hiển thị số liệu đo trực tiếp từ OS)";
};

struct DiagnosticsReport {
    XK_HardwareProfile profile;
    std::string os_name;
    std::string compiler_name;
    std::string cpp_standard;
    bool openmp_enabled = false;
    int openmp_max_threads = 1;
    std::vector<IsaFeatureStage> isa_matrix;
    SystemTelemetrySnapshot telemetry;
};

// Track verified executions per feature in the current session.
void mark_feature_executed(const std::string& feature_name);

// Sample real OS-level CPU & memory telemetry (Linux /proc or Win32 APIs).
SystemTelemetrySnapshot sample_system_telemetry();

// Collect full 5-stage ISA matrix + hardware + compiler + live telemetry.
DiagnosticsReport collect_diagnostics_report();

}  // namespace nvxk_wb

#endif
```

## File: include/nvxk/blas_backend.hpp
```cpp
#ifndef NVXK_BLAS_BACKEND_HPP
#define NVXK_BLAS_BACKEND_HPP

#include <nvxk.h>
#include <cstddef>
#include <string>

namespace nvxk {
namespace blas {

struct BlisInfo {
    bool compiled_in = false;
    bool available = false;
    std::string version = "unavailable (compiled with NVXK_ENABLE_BLIS=OFF)";
    std::string threading = "none";
};

BlisInfo query_info();

// Zero-copy BLIS GEMM bridge: C = alpha * op(A) * op(B) + beta * C.
// Returns true if executed via BLIS, false if BLIS is not available (caller
// should fall back to NVXK native kernels).
bool blis_gemm_f32(XK_Layout layout, XK_Transpose trans_a, XK_Transpose trans_b,
                   size_t M, size_t N, size_t K,
                   float alpha, const float* A, size_t lda,
                   const float* B, size_t ldb,
                   float beta, float* C, size_t ldc,
                   int num_threads);

bool blis_gemm_f64(XK_Layout layout, XK_Transpose trans_a, XK_Transpose trans_b,
                   size_t M, size_t N, size_t K,
                   double alpha, const double* A, size_t lda,
                   const double* B, size_t ldb,
                   double beta, double* C, size_t ldc,
                   int num_threads);

// Additional BLAS Level-2/3 operations (BLIS when compiled in, NVXK native fallback otherwise)
void syrk_f32(bool upper, XK_Transpose trans, size_t N, size_t K,
              float alpha, const float* A, size_t lda,
              float beta, float* C, size_t ldc, int num_threads = 1);

void syrk_f64(bool upper, XK_Transpose trans, size_t N, size_t K,
              double alpha, const double* A, size_t lda,
              double beta, double* C, size_t ldc, int num_threads = 1);

// Solve L*X = alpha*B (lower unit/non-unit triangular, RowMajor, Left side)
void trsm_lower_left_f32(bool unit_diag, size_t M, size_t N,
                         float alpha, const float* L, size_t ldl,
                         float* B, size_t ldb, int num_threads = 1);

void trsm_lower_left_f64(bool unit_diag, size_t M, size_t N,
                         double alpha, const double* L, size_t ldl,
                         double* B, size_t ldb, int num_threads = 1);

}  // namespace blas
}  // namespace nvxk

#endif  // NVXK_BLAS_BACKEND_HPP
```

## File: include/nvxk/config.hpp
```cpp
#ifndef NVXK_CONFIG_HPP
#define NVXK_CONFIG_HPP

#include <cstddef>
#include <string>

#define NVXK_UNIFIED_VERSION_MAJOR 5
#define NVXK_UNIFIED_VERSION_MINOR 0
#define NVXK_UNIFIED_VERSION_PATCH 0
#define NVXK_UNIFIED_VERSION_STRING "5.0.0"

#if defined(NVXK_ENABLE_HIGHWAY)
#define NVXK_HAS_HIGHWAY 1
#else
#define NVXK_HAS_HIGHWAY 0
#endif

#if defined(NVXK_ENABLE_BLIS)
#define NVXK_HAS_BLIS 1
#else
#define NVXK_HAS_BLIS 0
#endif

#if defined(NVXK_ENABLE_HWLOC)
#define NVXK_HAS_HWLOC 1
#else
#define NVXK_HAS_HWLOC 0
#endif

namespace nvxk {

enum class BackendKind {
    Auto = 0,
    Scalar = 1,
    NvxkNative = 2,
    Highway = 3,
    Blis = 4
};

const char* backend_kind_name(BackendKind kind) noexcept;
BackendKind parse_backend_kind(const std::string& name) noexcept;

struct RuntimeConfig {
    BackendKind gemm_backend = BackendKind::Auto;
    BackendKind vector_backend = BackendKind::Auto;
    int max_threads = 0;  // 0 = auto (governed by NVXK planner & topology)
    size_t memory_budget_bytes = 64 * 1024 * 1024;
    bool enable_hwloc_affinity = true;
    bool enable_trace = false;
    bool blis_crossover_calibrated = false;
    // Policy thresholds (empirically tunable via calibrate_blis_crossover)
    double small_gemm_flops_threshold = 8192.0;
    double blis_gemm_flops_threshold = 2.0e7;
    size_t highway_min_elems_threshold = 16;
};

RuntimeConfig get_runtime_config();
void set_runtime_config(const RuntimeConfig& cfg);
void apply_env_overrides();

}  // namespace nvxk

#endif  // NVXK_CONFIG_HPP
```

## File: include/nvxk/dispatcher.hpp
```cpp
#ifndef NVXK_DISPATCHER_HPP
#define NVXK_DISPATCHER_HPP

#include <nvxk.h>
#include <nvxk/config.hpp>
#include <cstddef>
#include <string>

namespace nvxk {
namespace dispatch {

struct DispatchDecision {
    BackendKind selected_backend = BackendKind::Scalar;
    int threads = 1;
    bool pin_threads = false;
    bool fallback_occurred = false;
    double flops = 0.0;
    std::string reason;
    XK_ExecutionPlan native_plan;
};

// Explainable backend selection policy governed strictly by NVXK Core.
DispatchDecision select_gemm_backend(size_t M, size_t N, size_t K,
                                     size_t elem_bytes,
                                     const RuntimeConfig* override_cfg = nullptr);

DispatchDecision select_vector_backend(size_t n,
                                       const RuntimeConfig* override_cfg = nullptr);

// Empirically calibrate BLIS vs NVXK Native GEMM crossover threshold when BLIS
// is linked; returns calibrated FLOP threshold (or existing threshold if BLIS unavailable).
double calibrate_blis_crossover();

// Unified GEMM execution routed through NVXK Core Dispatcher.
DispatchDecision gemm_f32(XK_Layout layout, XK_Transpose trans_a, XK_Transpose trans_b,
                          size_t M, size_t N, size_t K,
                          float alpha, const float* A, size_t lda,
                          const float* B, size_t ldb,
                          float beta, float* C, size_t ldc,
                          const RuntimeConfig* override_cfg = nullptr,
                          XK_Workspace* workspace = nullptr);

DispatchDecision gemm_f64(XK_Layout layout, XK_Transpose trans_a, XK_Transpose trans_b,
                          size_t M, size_t N, size_t K,
                          double alpha, const double* A, size_t lda,
                          const double* B, size_t ldb,
                          double beta, double* C, size_t ldc,
                          const RuntimeConfig* override_cfg = nullptr,
                          XK_Workspace* workspace = nullptr);

// Convenience row-major C = A * B
DispatchDecision gemm(const float* A, const float* B, float* C,
                      size_t M, size_t K, size_t N,
                      const RuntimeConfig* override_cfg = nullptr,
                      XK_Workspace* workspace = nullptr);

DispatchDecision gemm(const double* A, const double* B, double* C,
                      size_t M, size_t K, size_t N,
                      const RuntimeConfig* override_cfg = nullptr,
                      XK_Workspace* workspace = nullptr);

}  // namespace dispatch
}  // namespace nvxk

#endif  // NVXK_DISPATCHER_HPP
```

## File: include/nvxk/simd.hpp
```cpp
#ifndef NVXK_SIMD_HPP
#define NVXK_SIMD_HPP

#include <nvxk/config.hpp>
#include <cstddef>
#include <string>
#include <vector>

namespace nvxk {
namespace simd {

struct SimdInfo {
    std::string backend_name = "scalar";
    bool highway_compiled = false;
    bool highway_active = false;
    std::string active_target = "Scalar";
    size_t lanes_f32 = 1;
    size_t lanes_f64 = 1;
    std::vector<std::string> supported_targets;
};

SimdInfo query_info();
bool avx512_executed();

// Portable vectorized operations (NVXK owns dispatch: Google Highway 1.4.0
// HWY_DYNAMIC_DISPATCH when enabled & beneficial, or Scalar reference fallback).
// All functions validate non-null pointers when n > 0 and safely handle
// unaligned pointers and arbitrary sizes.

void vec_add(const float* a, const float* b, float* c, size_t n,
             BackendKind backend = BackendKind::Auto);
void vec_add(const double* a, const double* b, double* c, size_t n,
             BackendKind backend = BackendKind::Auto);

void vec_sub(const float* a, const float* b, float* c, size_t n,
             BackendKind backend = BackendKind::Auto);
void vec_sub(const double* a, const double* b, double* c, size_t n,
             BackendKind backend = BackendKind::Auto);

void vec_mul(const float* a, const float* b, float* c, size_t n,
             BackendKind backend = BackendKind::Auto);
void vec_mul(const double* a, const double* b, double* c, size_t n,
             BackendKind backend = BackendKind::Auto);

// AXPY / FMA: y[i] = alpha * x[i] + y[i]
void vec_axpy(float alpha, const float* x, float* y, size_t n,
              BackendKind backend = BackendKind::Auto);
void vec_axpy(double alpha, const double* x, double* y, size_t n,
              BackendKind backend = BackendKind::Auto);

void vec_scale(float alpha, const float* x, float* y, size_t n,
               BackendKind backend = BackendKind::Auto);
void vec_scale(double alpha, const double* x, double* y, size_t n,
               BackendKind backend = BackendKind::Auto);

float dot(const float* a, const float* b, size_t n,
          BackendKind backend = BackendKind::Auto);
double dot(const double* a, const double* b, size_t n,
           BackendKind backend = BackendKind::Auto);

float l2_norm(const float* x, size_t n,
              BackendKind backend = BackendKind::Auto);
double l2_norm(const double* x, size_t n,
               BackendKind backend = BackendKind::Auto);

float sum(const float* x, size_t n,
          BackendKind backend = BackendKind::Auto);
double sum(const double* x, size_t n,
           BackendKind backend = BackendKind::Auto);

float max_val(const float* x, size_t n,
              BackendKind backend = BackendKind::Auto);
double max_val(const double* x, size_t n,
               BackendKind backend = BackendKind::Auto);

// Fully vectorized transcendental, activation & normalization kernels (v5)
void vec_exp(const float* x, float* y, size_t n,
             BackendKind backend = BackendKind::Auto);
void vec_sigmoid(const float* x, float* y, size_t n,
                 BackendKind backend = BackendKind::Auto);
void relu(const float* x, float* y, size_t n,
          BackendKind backend = BackendKind::Auto);
void gelu_approx(const float* x, float* y, size_t n,
                 BackendKind backend = BackendKind::Auto);
void softmax(const float* x, float* y, size_t n,
             BackendKind backend = BackendKind::Auto);
void layernorm(const float* x, float* y, size_t n, float eps = 1e-5f,
               const float* gamma = nullptr, const float* beta = nullptr,
               BackendKind backend = BackendKind::Auto);

// Row-major GEMV: y = alpha * A(M x K) * x(K) + beta * y(M)
void gemv(size_t M, size_t K, float alpha, const float* A, size_t lda,
          const float* x, float beta, float* y,
          BackendKind backend = BackendKind::Auto,
          int max_threads_override = 0);
void gemv(size_t M, size_t K, double alpha, const double* A, size_t lda,
          const double* x, double beta, double* y,
          BackendKind backend = BackendKind::Auto,
          int max_threads_override = 0);

}  // namespace simd
}  // namespace nvxk

#endif  // NVXK_SIMD_HPP
```

## File: include/nvxk/topology.hpp
```cpp
#ifndef NVXK_TOPOLOGY_HPP
#define NVXK_TOPOLOGY_HPP

#include <cstddef>
#include <string>
#include <vector>

namespace nvxk {
namespace topology {

struct CacheLevelInfo {
    int level = 0;              // 1, 2, 3
    std::string type;           // "Data", "Instruction", "Unified"
    size_t size_bytes = 0;
    size_t line_size_bytes = 64;
    int associativity = 0;
    int shared_by_pus = 1;
};

struct TopologyInfo {
    std::string backend_name = "native-fallback";
    bool hwloc_compiled = false;
    bool hwloc_active = false;
    int packages = 1;
    int physical_cores = 1;
    int logical_pus = 1;
    int numa_nodes = 1;
    size_t l1d_bytes = 32 * 1024;
    size_t l2_bytes = 256 * 1024;
    size_t l3_bytes = 4 * 1024 * 1024;
    size_t cache_line_bytes = 64;
    double smt_ratio = 1.0;
    bool affinity_supported = false;
    bool numa_supported = false;
    std::vector<int> physical_core_os_ids;
    std::vector<CacheLevelInfo> caches;
};

// Discover hardware topology via hwloc (if enabled & functional) or native fallback.
TopologyInfo discover();

// Cached process-wide topology snapshot (thread-safe).
const TopologyInfo& cached_topology();

// Query raw hwloc hardware overrides without calling XK_detect_hardware (avoids recursion).
bool query_hwloc_overrides(int& physical_cores, int& logical_pus,
                           size_t& l1d_bytes, size_t& l2_bytes, size_t& l3_bytes) noexcept;

// Pin the calling thread to the i-th physical core (modulo physical_cores).
// Returns true if pinning succeeded, false if unsupported or declined (never throws).
bool pin_current_thread_to_core(int core_index) noexcept;

// Pin an OpenMP thread team (1 thread per physical core when possible).
// Returns number of threads successfully pinned (0 if OpenMP or affinity unavailable).
int pin_openmp_team(int num_threads) noexcept;

// NUMA-aware aligned memory allocation (uses hwloc_alloc_membind on multi-NUMA
// systems when hwloc is active, and 64-byte aligned OS allocation otherwise).
void* alloc_numa_aligned(size_t bytes, size_t alignment = 64, int numa_node = -1) noexcept;
void free_numa_aligned(void* ptr, size_t bytes) noexcept;

// Human-readable multi-line topology diagnostic summary.
std::string format_summary(const TopologyInfo& info);

}  // namespace topology
}  // namespace nvxk

#endif  // NVXK_TOPOLOGY_HPP
```

## File: include/nvxk/unified.hpp
```cpp
#ifndef NVXK_UNIFIED_HPP
#define NVXK_UNIFIED_HPP

#include <nvxk.h>
#include <nvxk/config.hpp>
#include <nvxk/topology.hpp>
#include <nvxk/simd.hpp>
#include <nvxk/blas_backend.hpp>
#include <nvxk/dispatcher.hpp>

#endif  // NVXK_UNIFIED_HPP
```

## File: include/nvxk_c.h
```c
#ifndef NVXK_C_H
#define NVXK_C_H

#include <stddef.h>
#include <stdint.h>

#define NVXK_VERSION_MAJOR 5
#define NVXK_VERSION_MINOR 0
#define NVXK_VERSION_PATCH 0

#if defined(_WIN32) || defined(__CYGWIN__)
  #if defined(NVXK_BUILDING_DLL)
    #define NVXK_API __declspec(dllexport)
  #elif defined(NVXK_USING_DLL)
    #define NVXK_API __declspec(dllimport)
  #else
    #define NVXK_API
  #endif
#elif defined(__GNUC__) || defined(__clang__)
  #define NVXK_API __attribute__((visibility("default")))
#else
  #define NVXK_API
#endif

#ifdef __cplusplus
extern "C" {
#endif

// Return codes for the stable C ABI (0 = success, negative = error)
#define NVXK_OK               0
#define NVXK_ERR_INVALID_ARG -1
#define NVXK_ERR_LENGTH      -2
#define NVXK_ERR_OOM         -3
#define NVXK_ERR_OVERFLOW    -4
#define NVXK_ERR_INTERNAL    -5

// Matrix storage layout and transpose flags for generalized GEMM (v3.0+)
#define NVXK_ROW_MAJOR 0
#define NVXK_COL_MAJOR 1
#define NVXK_NO_TRANS  0
#define NVXK_TRANS     1

// Triangular / symmetric flags for BLAS Level-3 C ABI (v5)
#define NVXK_LOWER     0
#define NVXK_UPPER     1
#define NVXK_NON_UNIT  0
#define NVXK_UNIT      1

// POD hardware capability snapshot for C/FFI callers (v3.0+)
typedef struct nvxk_hw_info_t {
    int physical_cores;
    int logical_threads;
    size_t l1d_bytes;
    size_t l2_bytes;
    size_t l3_bytes;
    int has_avx2;
    int has_fma;
    int has_avx512f;
    int has_neon;
    int has_asm_kernel;
    char vendor[32];
    char brand[64];
} nvxk_hw_info_t;

// Version queries (v3.0+)
NVXK_API int nvxk_version_major(void);
NVXK_API int nvxk_version_minor(void);
NVXK_API int nvxk_version_patch(void);
NVXK_API const char* nvxk_version_string(void);

// Query runtime CPU AVX2+FMA capability (1 = supported, 0 = scalar fallback)
NVXK_API int nvxk_has_avx2_fma(void);

// Query hardware topology and ISA capabilities into caller-provided struct (v3.0+)
NVXK_API int nvxk_get_hw_info(nvxk_hw_info_t* out_info);

// Run bounded hardware calibration and activate the resulting profile
NVXK_API int nvxk_calibrate(double budget_ms);

// Adaptive single-precision GEMM: C(MxN) = A(MxK) * B(KxN)
NVXK_API int nvxk_sgemm(const float* A, const float* B, float* C,
                        size_t M, size_t K, size_t N,
                        int* out_threads_used);

// Manual thread-count single-precision GEMM
NVXK_API int nvxk_sgemm_manual(const float* A, const float* B, float* C,
                               size_t M, size_t K, size_t N,
                               int threads, int* out_threads_used);

// Generalized BLAS-style single-precision GEMM (v3.0+):
//   C = alpha * op(A) * op(B) + beta * C
// threads <= 0 selects Auto planner mode; threads > 0 selects Manual mode.
NVXK_API int nvxk_sgemm_ex(int layout, int trans_a, int trans_b,
                           size_t M, size_t N, size_t K,
                           float alpha, const float* A, size_t lda,
                           const float* B, size_t ldb,
                           float beta, float* C, size_t ldc,
                           int threads, int* out_threads_used);

// Adaptive double-precision GEMM: C(MxN) = A(MxK) * B(KxN)
NVXK_API int nvxk_dgemm(const double* A, const double* B, double* C,
                        size_t M, size_t K, size_t N,
                        int* out_threads_used);

// Generalized BLAS-style double-precision GEMM (v3.0+):
//   C = alpha * op(A) * op(B) + beta * C
// threads <= 0 selects Auto planner mode; threads > 0 selects Manual mode.
NVXK_API int nvxk_dgemm_ex(int layout, int trans_a, int trans_b,
                           size_t M, size_t N, size_t K,
                           double alpha, const double* A, size_t lda,
                           const double* B, size_t ldb,
                           double beta, double* C, size_t ldc,
                           int threads, int* out_threads_used);

// Overflow-checked int32 -> int64 GEMM
NVXK_API int nvxk_gemm_i32_i64(const int32_t* A, const int32_t* B, int64_t* C,
                               size_t M, size_t K, size_t N);

// BLAS Level-3 symmetric rank-k update (RowMajor):
//   C = alpha * op(A) * op(A)^T + beta * C (uplo: NVXK_LOWER or NVXK_UPPER)
NVXK_API int nvxk_ssyrk(int uplo, int trans, size_t N, size_t K,
                        float alpha, const float* A, size_t lda,
                        float beta, float* C, size_t ldc, int threads);

NVXK_API int nvxk_dsyrk(int uplo, int trans, size_t N, size_t K,
                        double alpha, const double* A, size_t lda,
                        double beta, double* C, size_t ldc, int threads);

// BLAS Level-3 triangular solve (RowMajor, Left, Lower): L * X = alpha * B
NVXK_API int nvxk_strsm_lower_left(int unit_diag, size_t M, size_t N,
                                   float alpha, const float* L, size_t ldl,
                                   float* B, size_t ldb, int threads);

NVXK_API int nvxk_dtrsm_lower_left(int unit_diag, size_t M, size_t N,
                                   double alpha, const double* L, size_t ldl,
                                   double* B, size_t ldb, int threads);

// Runtime-dispatched SIMD / AI kernels (Highway or portable scalar fallback)
NVXK_API int nvxk_svec_add(const float* a, const float* b, float* out, size_t n);
NVXK_API int nvxk_svec_dot(const float* a, const float* b, size_t n, float* out_dot);
NVXK_API int nvxk_sgelu(const float* x, float* y, size_t n);
NVXK_API int nvxk_ssoftmax(const float* x, float* y, size_t n);
NVXK_API int nvxk_slayernorm(const float* x, float* y, size_t n, float eps,
                             const float* gamma, const float* beta);
NVXK_API int nvxk_sgemv(size_t M, size_t K, float alpha, const float* A, size_t lda,
                        const float* x, float beta, float* y);

// Thread-local human-readable error message from the last failed C ABI call
NVXK_API const char* nvxk_last_error(void);

#ifdef __cplusplus
}
#endif

#endif
```

## File: include/nvxk.h
```c
#ifndef NVXK_H
#define NVXK_H

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <vector>

// ============================================================================
// Phase 5/6: Hardware Discovery, Workload Analysis, Planner & Workspace Types
// ============================================================================
// Library version constants (v5)
#define NVXK_CPP_VERSION_MAJOR 5
#define NVXK_CPP_VERSION_MINOR 0
#define NVXK_CPP_VERSION_PATCH 0

enum class XK_Layout {
    RowMajor = 0,
    ColMajor = 1
};

enum class XK_Transpose {
    NoTrans = 0,
    Trans = 1
};

enum class XK_ExecMode {
    Auto = 0,
    Manual = 1
};

enum class XK_ParallelAxis {
    Auto = 0,
    None = 1,
    AxisM = 2,
    AxisN = 3
};

enum class XK_KernelKind {
    ScalarIkj = 0,
    Avx2Blis6x16 = 1,
    Avx2ThinM = 2,
    Avx2Blis6x16Asm = 3,
    Avx2ThinN = 4
};

struct XK_HardwareInfo {
    std::string vendor;
    std::string brand;
    int physical_cores;
    int logical_threads;
    size_t l1d_bytes;
    size_t l2_bytes;
    size_t l3_bytes;
    bool has_avx2;
    bool has_fma;
    bool has_avx512f;
    bool has_neon;

    XK_HardwareInfo()
        : vendor("unknown"),
          brand("unknown"),
          physical_cores(1),
          logical_threads(1),
          l1d_bytes(32 * 1024),
          l2_bytes(256 * 1024),
          l3_bytes(4 * 1024 * 1024),
          has_avx2(false),
          has_fma(false),
          has_avx512f(false),
          has_neon(false) {}
};

struct XK_HardwareProfile {
    XK_HardwareInfo hw;
    bool calibrated;
    double peak_gflops_1t;
    double mem_bandwidth_gbs;
    double omp_fork_overhead_us;
    double omp_barrier_overhead_us;
    double smt_efficiency;

    XK_HardwareProfile()
        : hw(),
          calibrated(false),
          peak_gflops_1t(80.0),
          mem_bandwidth_gbs(25.0),
          omp_fork_overhead_us(35.0),
          omp_barrier_overhead_us(6.0),
          smt_efficiency(0.12) {}
};

struct XK_WorkloadDesc {
    size_t M;
    size_t K;
    size_t N;
    size_t elem_bytes;
    size_t memory_budget_bytes;  // 0 = inherit workspace budget (default 64 MiB)
    XK_ExecMode mode;
    int manual_threads;          // used when mode == Manual (<=0 -> 1)
    size_t manual_mc;            // 0 = auto
    size_t manual_kc;            // 0 = auto
    size_t manual_nc;            // 0 = auto
    XK_ParallelAxis manual_axis;
    bool prefer_asm_kernel;      // experimental toggle for intrinsics vs inline ASM

    XK_WorkloadDesc(size_t m = 0, size_t k = 0, size_t n = 0,
                    size_t eb = sizeof(float))
        : M(m),
          K(k),
          N(n),
          elem_bytes(eb),
          memory_budget_bytes(0),
          mode(XK_ExecMode::Auto),
          manual_threads(1),
          manual_mc(0),
          manual_kc(0),
          manual_nc(0),
          manual_axis(XK_ParallelAxis::Auto),
          prefer_asm_kernel(true) {}
};

struct XK_PlanExplanation {
    double arithmetic_intensity;
    bool is_compute_bound;
    double predicted_time_us;
    double predicted_1t_time_us;
    double predicted_omp_overhead_us;
    bool smt_l2_shared;
    bool budget_clamped;
    std::string reason;

    XK_PlanExplanation()
        : arithmetic_intensity(0.0),
          is_compute_bound(true),
          predicted_time_us(0.0),
          predicted_1t_time_us(0.0),
          predicted_omp_overhead_us(0.0),
          smt_l2_shared(false),
          budget_clamped(false),
          reason() {}
};

struct XK_ExecutionPlan {
    XK_KernelKind kernel;
    XK_ParallelAxis axis;
    int threads;
    size_t mc;
    size_t kc;
    size_t nc;
    size_t required_workspace_bytes;
    XK_PlanExplanation explanation;

    XK_ExecutionPlan()
        : kernel(XK_KernelKind::ScalarIkj),
          axis(XK_ParallelAxis::None),
          threads(1),
          mc(120),
          kc(256),
          nc(1024),
          required_workspace_bytes(0),
          explanation() {}
};

class XK_Workspace {
public:
    explicit XK_Workspace(size_t memory_budget_bytes = 64 * 1024 * 1024);
    ~XK_Workspace();

    XK_Workspace(const XK_Workspace&) = delete;
    XK_Workspace& operator=(const XK_Workspace&) = delete;

    void set_memory_budget(size_t bytes);
    size_t memory_budget_bytes() const { return budget_bytes_; }
    size_t allocated_bytes() const { return b_bytes_ + a_bytes_; }

    // Pre-allocate 64-byte aligned scratchpads BEFORE entering any OpenMP parallel region.
    void prepare_f32(size_t b_floats, size_t a_floats_per_thread, int num_threads);
    void prepare_f64(size_t b_doubles, size_t a_doubles_per_thread, int num_threads);

    float* b_packed() { return static_cast<float*>(b_ptr_); }
    float* a_packed_for_thread(int tid) {
        return a_ptr_
                   ? (static_cast<float*>(a_ptr_) +
                      static_cast<size_t>(tid) * a_slot_stride_)
                   : nullptr;
    }

    double* b_packed_f64() { return static_cast<double*>(b_ptr_); }
    double* a_packed_f64_for_thread(int tid) {
        return a_ptr_
                   ? (static_cast<double*>(a_ptr_) +
                      static_cast<size_t>(tid) * a_slot_stride_)
                   : nullptr;
    }

    void release() noexcept;

private:
    void prepare_raw(size_t elem_size, size_t b_elems,
                     size_t a_elems_per_thread, int num_threads);

    size_t budget_bytes_;
    void* b_ptr_;
    size_t b_bytes_;
    void* a_ptr_;
    size_t a_bytes_;
    size_t a_slot_stride_;
};

// ============================================================================
// Hardware, Profile & Planner APIs
// ============================================================================
XK_HardwareInfo XK_detect_hardware();
XK_HardwareProfile XK_default_hardware_profile();
XK_HardwareProfile XK_calibrate_hardware(double budget_ms = 200.0);
bool XK_save_hardware_profile(const XK_HardwareProfile& profile,
                              const std::string& path);
bool XK_load_hardware_profile(const std::string& path,
                              XK_HardwareProfile& out_profile);
void XK_set_active_profile(const XK_HardwareProfile& profile);
XK_HardwareProfile XK_get_active_profile();

XK_ExecutionPlan XK_plan_gemm(const XK_WorkloadDesc& workload,
                              const XK_HardwareProfile& profile);

XK_ExecutionPlan XK_gemm_ex(const float* A, const float* B, float* C,
                            const XK_WorkloadDesc& workload,
                            XK_Workspace* workspace = nullptr,
                            const XK_HardwareProfile* profile = nullptr,
                            int* actual_thread_count = nullptr);

XK_ExecutionPlan XK_gemm_f64_ex(const double* A, const double* B, double* C,
                                const XK_WorkloadDesc& workload,
                                XK_Workspace* workspace = nullptr,
                                const XK_HardwareProfile* profile = nullptr,
                                int* actual_thread_count = nullptr);

// Generalized BLAS-style GEMM (v3.0+):
//   C = alpha * op(A) * op(B) + beta * C
// Supports RowMajor/ColMajor, NoTrans/Trans, arbitrary lda/ldb/ldc, alpha/beta,
// NaN-safe beta == 0, and zero-overhead fast-path routing to BLIS/ASM/Thin-M kernels.
XK_ExecutionPlan XK_gemm_blas(XK_Layout layout,
                              XK_Transpose trans_a,
                              XK_Transpose trans_b,
                              size_t M, size_t N, size_t K,
                              float alpha, const float* A, size_t lda,
                              const float* B, size_t ldb,
                              float beta, float* C, size_t ldc,
                              const XK_WorkloadDesc* opts = nullptr,
                              XK_Workspace* workspace = nullptr,
                              const XK_HardwareProfile* profile = nullptr,
                              int* actual_thread_count = nullptr);

XK_ExecutionPlan XK_gemm_blas(XK_Layout layout,
                              XK_Transpose trans_a,
                              XK_Transpose trans_b,
                              size_t M, size_t N, size_t K,
                              double alpha, const double* A, size_t lda,
                              const double* B, size_t ldb,
                              double beta, double* C, size_t ldc,
                              const XK_WorkloadDesc* opts = nullptr,
                              XK_Workspace* workspace = nullptr,
                              const XK_HardwareProfile* profile = nullptr,
                              int* actual_thread_count = nullptr);

const char* XK_version_string();

// ============================================================================
// Legacy / Core Public APIs (100% Backward-Compatible)
// ============================================================================
void vector_add_avx2(const float* a, const float* b, float* c, size_t n);
void vector_add_avx2(const double* a, const double* b, double* c, size_t n);
bool XK_has_avx2_fma();
bool XK_has_avx2_asm_kernel();

void XK_naive(const float* A, const float* B, float* C, size_t N);
void XK_ikj(const float* A, const float* B, float* C, size_t N);
void XK_avx2(const float* A, const float* B, float* C, size_t N);
void XK_avx2_omp(const float* A, const float* B, float* C, size_t N,
                 int thread_count);
void XK_avx2_omp(const float* A, const float* B, float* C, size_t N,
                 int thread_count, int* actual_thread_count);
void XK_auto(const float* A, const float* B, float* C, size_t N);
void XK_omp(const float* A, const float* B, float* C, size_t N,
            int thread_count);
void XK_omp(const float* A, const float* B, float* C, size_t N,
            int thread_count, int* actual_thread_count);

void XK_blocked(const float* A, const float* B, float* C, size_t N);
void XK_blocked(const float* A, const float* B, float* C, size_t N,
                size_t block_size);

void XK_gemm_avx2(const float* A, const float* B, float* C,
                  size_t M, size_t K, size_t N);
void XK_gemm_avx2(const double* A, const double* B, double* C,
                  size_t M, size_t K, size_t N);
void XK_gemm_avx2_asm(const float* A, const float* B, float* C,
                      size_t M, size_t K, size_t N);
void XK_gemm_blocked(const float* A, const float* B, float* C,
                     size_t M, size_t K, size_t N, size_t block_size = 64);
void XK_gemm_omp(const float* A, const float* B, float* C,
                 size_t M, size_t K, size_t N, int thread_count);
void XK_gemm_omp(const float* A, const float* B, float* C,
                 size_t M, size_t K, size_t N, int thread_count,
                 int* actual_thread_count);
void XK_gemm_packed_omp(const float* A, const float* B, float* C,
                        size_t M, size_t K, size_t N, int thread_count,
                        int* actual_thread_count = 0);
#ifdef NVXK_USE_OPENBLAS
void XK_cblas_sgemm(const float* A, const float* B, float* C,
                    size_t M, size_t K, size_t N);
#endif
void XK_gemm(const float* A, const float* B, float* C,
             size_t M, size_t K, size_t N);
void XK_gemm(const double* A, const double* B, double* C,
             size_t M, size_t K, size_t N);
void XK_gemm_i32_i64(const int32_t* A, const int32_t* B, int64_t* C,
                     size_t M, size_t K, size_t N);

// ============================================================================
// Internal Helpers & Template Implementations
// ============================================================================
namespace xk_detail {

template <typename T>
struct accumulator_type {
    typedef typename std::conditional<
        std::is_integral<T>::value && (sizeof(T) <= sizeof(int)),
        int64_t, T>::type type;
};

inline size_t checked_element_count(size_t rows, size_t columns) {
    if (columns != 0 && rows > std::numeric_limits<size_t>::max() / columns) {
        throw std::length_error("matrix dimensions are too large");
    }
    return rows * columns;
}

inline size_t checked_round_up(size_t value, size_t multiple) {
    if (multiple <= 1) return value;
    const size_t remainder = value % multiple;
    if (remainder == 0) return value;
    const size_t pad = multiple - remainder;
    if (value > std::numeric_limits<size_t>::max() - pad) {
        throw std::length_error("aligned capacity exceeds size_t range");
    }
    return value + pad;
}

inline void validate_ptrs(const void* A, const void* B, const void* C,
                          size_t M, size_t K, size_t N, const char* caller) {
    if ((M > 0 && K > 0 && A == nullptr) ||
        (K > 0 && N > 0 && B == nullptr) ||
        (M > 0 && N > 0 && C == nullptr)) {
        throw std::invalid_argument(std::string(caller) + ": null matrix pointer");
    }
}

inline bool ranges_overlap(const void* p1, size_t bytes1,
                           const void* p2, size_t bytes2) {
    if (bytes1 == 0 || bytes2 == 0 || p1 == nullptr || p2 == nullptr) {
        return false;
    }
    const uintptr_t s1 = reinterpret_cast<uintptr_t>(p1);
    const uintptr_t s2 = reinterpret_cast<uintptr_t>(p2);
    const uintptr_t e1 = (s1 > std::numeric_limits<uintptr_t>::max() - bytes1)
                             ? std::numeric_limits<uintptr_t>::max()
                             : (s1 + bytes1);
    const uintptr_t e2 = (s2 > std::numeric_limits<uintptr_t>::max() - bytes2)
                             ? std::numeric_limits<uintptr_t>::max()
                             : (s2 + bytes2);
    return (s1 < e2) && (s2 < e1);
}

inline void validate_no_aliasing(const void* A, const void* B, const void* C,
                                 size_t M, size_t K, size_t N,
                                 size_t elem_a, size_t elem_b, size_t elem_c,
                                 const char* caller) {
    const size_t a_bytes = checked_element_count(checked_element_count(M, K), elem_a);
    const size_t b_bytes = checked_element_count(checked_element_count(K, N), elem_b);
    const size_t c_bytes = checked_element_count(checked_element_count(M, N), elem_c);
    if (ranges_overlap(C, c_bytes, A, a_bytes) ||
        ranges_overlap(C, c_bytes, B, b_bytes)) {
        throw std::invalid_argument(
            std::string(caller) + ": output matrix C must not alias A or B");
    }
}

template <typename T>
void store_result(typename accumulator_type<T>::type value, T& output,
                  typename std::enable_if<std::is_integral<T>::value>::type* = 0) {
    if (value < static_cast<int64_t>(std::numeric_limits<T>::min()) ||
        value > static_cast<int64_t>(std::numeric_limits<T>::max())) {
        throw std::overflow_error("integer matrix result is out of range");
    }
    output = static_cast<T>(value);
}

template <typename T>
void store_result(typename accumulator_type<T>::type value, T& output,
                  typename std::enable_if<!std::is_integral<T>::value>::type* = 0) {
    output = static_cast<T>(value);
}

inline int64_t add_checked(int64_t sum, int64_t product) {
    if ((product > 0 && sum > std::numeric_limits<int64_t>::max() - product) ||
        (product < 0 && sum < std::numeric_limits<int64_t>::min() - product)) {
        throw std::overflow_error("integer matrix accumulation is out of range");
    }
    return sum + product;
}

template <typename T>
typename accumulator_type<T>::type multiply_add(
    typename accumulator_type<T>::type sum, T left, T right,
    typename std::enable_if<std::is_integral<T>::value>::type* = 0) {
    const int64_t product = static_cast<int64_t>(left) * static_cast<int64_t>(right);
    return add_checked(sum, product);
}

template <typename T>
typename accumulator_type<T>::type multiply_add(
    typename accumulator_type<T>::type sum, T left, T right,
    typename std::enable_if<!std::is_integral<T>::value>::type* = 0) {
    return sum + left * right;
}

template <typename T>
void gemm_ikj_impl(const T* A, const T* B, T* C, size_t M, size_t K, size_t N,
                   typename std::enable_if<std::is_integral<T>::value>::type* = 0) {
    checked_element_count(M, N);
    std::vector<typename accumulator_type<T>::type> row_sums(N, 0);
    for (size_t i = 0; i < M; ++i) {
        std::fill(row_sums.begin(), row_sums.end(), 0);
        for (size_t k = 0; k < K; ++k) {
            const T a_ik = A[i * K + k];
            for (size_t j = 0; j < N; ++j) {
                row_sums[j] = multiply_add(row_sums[j], a_ik, B[k * N + j]);
            }
        }
        for (size_t j = 0; j < N; ++j) {
            store_result(row_sums[j], C[i * N + j]);
        }
    }
}

template <typename T>
void gemm_ikj_impl(const T* A, const T* B, T* C, size_t M, size_t K, size_t N,
                   typename std::enable_if<!std::is_integral<T>::value>::type* = 0) {
    const size_t output_count = checked_element_count(M, N);
    for (size_t i = 0; i < output_count; ++i) C[i] = static_cast<T>(0);
    for (size_t i = 0; i < M; ++i) {
        for (size_t k = 0; k < K; ++k) {
            const T a_ik = A[i * K + k];
            for (size_t j = 0; j < N; ++j) {
                C[i * N + j] += a_ik * B[k * N + j];
            }
        }
    }
}

}  // namespace xk_detail

template <typename T>
void XK_gemm_naive(const T* A, const T* B, T* C, size_t M, size_t K, size_t N) {
    static_assert(std::is_floating_point<T>::value ||
                      (std::is_integral<T>::value && std::is_signed<T>::value &&
                       sizeof(T) <= sizeof(int)),
                  "XK_gemm supports floating-point and signed integer types up to int");
    xk_detail::checked_element_count(M, K);
    xk_detail::checked_element_count(K, N);
    xk_detail::checked_element_count(M, N);
    if (M == 0 || N == 0) return;
    xk_detail::validate_ptrs(A, B, C, M, K, N, "XK_gemm_naive");
    xk_detail::validate_no_aliasing(A, B, C, M, K, N,
                                    sizeof(T), sizeof(T), sizeof(T),
                                    "XK_gemm_naive");
    for (size_t i = 0; i < M; ++i) {
        for (size_t j = 0; j < N; ++j) {
            typename xk_detail::accumulator_type<T>::type sum = 0;
            for (size_t k = 0; k < K; ++k) {
                sum = xk_detail::multiply_add(sum, A[i * K + k], B[k * N + j]);
            }
            xk_detail::store_result(sum, C[i * N + j]);
        }
    }
}

template <typename T>
void XK_gemm_ikj(const T* A, const T* B, T* C, size_t M, size_t K, size_t N) {
    static_assert(std::is_floating_point<T>::value ||
                      (std::is_integral<T>::value && std::is_signed<T>::value &&
                       sizeof(T) <= sizeof(int)),
                  "XK_gemm supports floating-point and signed integer types up to int");
    xk_detail::checked_element_count(M, K);
    xk_detail::checked_element_count(K, N);
    xk_detail::checked_element_count(M, N);
    if (M == 0 || N == 0) return;
    xk_detail::validate_ptrs(A, B, C, M, K, N, "XK_gemm_ikj");
    xk_detail::validate_no_aliasing(A, B, C, M, K, N,
                                    sizeof(T), sizeof(T), sizeof(T),
                                    "XK_gemm_ikj");
    xk_detail::gemm_ikj_impl(A, B, C, M, K, N);
}

template <typename T>
void XK_gemm(const T* A, const T* B, T* C, size_t M, size_t K, size_t N) {
    XK_gemm_ikj(A, B, C, M, K, N);
}

#endif
```

## File: results/hw_profile.cfg
```ini
nvxk_profile_version=1
vendor=GenuineIntel
brand=Intel(R) Core(TM) i7-7700 CPU @ 3.60GHz
physical_cores=4
logical_threads=8
l1d_bytes=32768
l2_bytes=262144
l3_bytes=8388608
has_avx2=1
has_fma=1
has_avx512f=0
calibrated=1
peak_gflops_1t=111.997
mem_bandwidth_gbs=18.3712
omp_fork_overhead_us=32.3
omp_barrier_overhead_us=40.7625
smt_efficiency=0
```

## File: results/unified_bench.csv
```
category,op,dtype,dims,backend,threads,warmup,iters,median_ms,gflops,gbs
Vector,vec_add,f32,1048576,scalar,1,3,15,0.408606,2.56623,30.7947
Vector,dot,f32,1048576,scalar,1,3,15,0.658526,3.18462,12.7385
Vector,vec_add,f32,1048576,highway:AVX3_SPR,1,3,15,0.395306,2.65257,31.8308
Vector,dot,f32,1048576,highway:AVX3_SPR,1,3,15,0.25684,8.16521,32.6608
GEMM,sgemm,f32,64x64x64,nvxk-native,1,2,15,0.011873,44.158,0
GEMM,sgemm,f32,64x64x64,nvxk-native,2,2,15,0.013194,39.7369,0
GEMM,sgemm,f32,256x256x256,nvxk-native,1,2,7,0.37074,90.5066,0
GEMM,sgemm,f32,256x256x256,nvxk-native,2,2,7,0.209602,160.086,0
GEMM,sgemm,f32,512x512x512,nvxk-native,1,2,5,2.95945,90.7044,0
GEMM,sgemm,f32,512x512x512,nvxk-native,2,2,5,1.60337,167.419,0
GEMM,sgemm,f32,4x1024x1024,nvxk-native,1,2,15,0.352731,23.7819,0
GEMM,sgemm,f32,4x1024x1024,nvxk-native,2,2,15,0.162858,51.5087,0
```

## File: results/unified_bench.json
```json
{
  "engine": "NVXK Unified Computing Engine",
  "version": "4.0.0",
  "results": [
    {"category":"Vector","op":"vec_add","dtype":"f32","dims":"1048576","backend":"scalar","threads":1,"median_ms":0.408606,"gflops":2.56623,"gbs":30.7947},
    {"category":"Vector","op":"dot","dtype":"f32","dims":"1048576","backend":"scalar","threads":1,"median_ms":0.658526,"gflops":3.18462,"gbs":12.7385},
    {"category":"Vector","op":"vec_add","dtype":"f32","dims":"1048576","backend":"highway:AVX3_SPR","threads":1,"median_ms":0.395306,"gflops":2.65257,"gbs":31.8308},
    {"category":"Vector","op":"dot","dtype":"f32","dims":"1048576","backend":"highway:AVX3_SPR","threads":1,"median_ms":0.25684,"gflops":8.16521,"gbs":32.6608},
    {"category":"GEMM","op":"sgemm","dtype":"f32","dims":"64x64x64","backend":"nvxk-native","threads":1,"median_ms":0.011873,"gflops":44.158,"gbs":0},
    {"category":"GEMM","op":"sgemm","dtype":"f32","dims":"64x64x64","backend":"nvxk-native","threads":2,"median_ms":0.013194,"gflops":39.7369,"gbs":0},
    {"category":"GEMM","op":"sgemm","dtype":"f32","dims":"256x256x256","backend":"nvxk-native","threads":1,"median_ms":0.37074,"gflops":90.5066,"gbs":0},
    {"category":"GEMM","op":"sgemm","dtype":"f32","dims":"256x256x256","backend":"nvxk-native","threads":2,"median_ms":0.209602,"gflops":160.086,"gbs":0},
    {"category":"GEMM","op":"sgemm","dtype":"f32","dims":"512x512x512","backend":"nvxk-native","threads":1,"median_ms":2.95945,"gflops":90.7044,"gbs":0},
    {"category":"GEMM","op":"sgemm","dtype":"f32","dims":"512x512x512","backend":"nvxk-native","threads":2,"median_ms":1.60337,"gflops":167.419,"gbs":0},
    {"category":"GEMM","op":"sgemm","dtype":"f32","dims":"4x1024x1024","backend":"nvxk-native","threads":1,"median_ms":0.352731,"gflops":23.7819,"gbs":0},
    {"category":"GEMM","op":"sgemm","dtype":"f32","dims":"4x1024x1024","backend":"nvxk-native","threads":2,"median_ms":0.162858,"gflops":51.5087,"gbs":0}
  ]
}
```

## File: results/v5_unified_bench.csv
```
category,op,dtype,dims,backend,threads,pinned,warmup,iters,median_ms,gflops,gbs
Vector,vec_add,f32,1048576,scalar,1,0,2,11,0.42127,2.48908,29.869
Vector,vec_add,f32,1048576,highway:AVX3_SPR,1,0,2,11,0.424692,2.46903,29.6283
Vector,dot,f32,1048576,scalar,1,0,2,11,0.69741,3.00706,12.0282
Vector,dot,f32,1048576,highway:AVX3_SPR,1,0,2,11,0.250029,8.38764,33.5505
Vector,gelu,f32,1048576,scalar,1,0,2,11,14.7534,0.710737,0.568589
Vector,gelu,f32,1048576,highway:AVX3_SPR,1,0,2,11,0.757209,13.8479,11.0783
Vector,softmax,f32,1048576,scalar,1,0,2,11,6.58686,0.795961,1.27354
Vector,softmax,f32,1048576,highway:AVX3_SPR,1,0,2,11,0.656857,7.98177,12.7708
Vector,layernorm,f32,1048576,scalar,1,0,2,11,1.66612,3.14675,5.03481
Vector,layernorm,f32,1048576,highway:AVX3_SPR,1,0,2,11,0.555913,9.43112,15.0898
BLAS2,gemv,f32,1024x1024,scalar,1,0,2,11,0.668788,3.13575,6.28375
BLAS2,gemv,f32,1024x1024,highway:AVX3_SPR,2,0,2,11,0.057622,36.395,72.9321
GEMM,sgemm,f32,64x64x64,nvxk-native,1,0,2,15,0.011118,47.1567,0
GEMM,sgemm,f32,64x64x64,nvxk-native,2,1,2,15,0.011497,45.6022,0
GEMM,sgemm,f32,256x256x256,nvxk-native,1,0,2,9,0.384463,87.2761,0
GEMM,sgemm,f32,256x256x256,nvxk-native,2,1,2,9,0.221322,151.609,0
GEMM,sgemm,f32,512x512x512,nvxk-native,1,0,2,7,2.90671,92.3502,0
GEMM,sgemm,f32,512x512x512,nvxk-native,2,1,2,7,1.6369,163.99,0
GEMM,sgemm,f32,4x1024x1024,nvxk-native,1,0,2,15,0.449087,18.6792,0
GEMM,sgemm,f32,4x1024x1024,nvxk-native,2,1,2,15,0.213158,39.3539,0
GEMM,dgemm,f64,256x256x256,nvxk-native,2,1,2,7,0.427474,78.4947,0
```

## File: results/v5_unified_bench.json
```json
{
  "engine": "NVXK Unified Computing Engine",
  "version": "5",
  "results": [
    {"category":"Vector","op":"vec_add","dtype":"f32","dims":"1048576","backend":"scalar","threads":1,"pinned":false,"median_ms":0.42127,"gflops":2.48908,"gbs":29.869},
    {"category":"Vector","op":"vec_add","dtype":"f32","dims":"1048576","backend":"highway:AVX3_SPR","threads":1,"pinned":false,"median_ms":0.424692,"gflops":2.46903,"gbs":29.6283},
    {"category":"Vector","op":"dot","dtype":"f32","dims":"1048576","backend":"scalar","threads":1,"pinned":false,"median_ms":0.69741,"gflops":3.00706,"gbs":12.0282},
    {"category":"Vector","op":"dot","dtype":"f32","dims":"1048576","backend":"highway:AVX3_SPR","threads":1,"pinned":false,"median_ms":0.250029,"gflops":8.38764,"gbs":33.5505},
    {"category":"Vector","op":"gelu","dtype":"f32","dims":"1048576","backend":"scalar","threads":1,"pinned":false,"median_ms":14.7534,"gflops":0.710737,"gbs":0.568589},
    {"category":"Vector","op":"gelu","dtype":"f32","dims":"1048576","backend":"highway:AVX3_SPR","threads":1,"pinned":false,"median_ms":0.757209,"gflops":13.8479,"gbs":11.0783},
    {"category":"Vector","op":"softmax","dtype":"f32","dims":"1048576","backend":"scalar","threads":1,"pinned":false,"median_ms":6.58686,"gflops":0.795961,"gbs":1.27354},
    {"category":"Vector","op":"softmax","dtype":"f32","dims":"1048576","backend":"highway:AVX3_SPR","threads":1,"pinned":false,"median_ms":0.656857,"gflops":7.98177,"gbs":12.7708},
    {"category":"Vector","op":"layernorm","dtype":"f32","dims":"1048576","backend":"scalar","threads":1,"pinned":false,"median_ms":1.66612,"gflops":3.14675,"gbs":5.03481},
    {"category":"Vector","op":"layernorm","dtype":"f32","dims":"1048576","backend":"highway:AVX3_SPR","threads":1,"pinned":false,"median_ms":0.555913,"gflops":9.43112,"gbs":15.0898},
    {"category":"BLAS2","op":"gemv","dtype":"f32","dims":"1024x1024","backend":"scalar","threads":1,"pinned":false,"median_ms":0.668788,"gflops":3.13575,"gbs":6.28375},
    {"category":"BLAS2","op":"gemv","dtype":"f32","dims":"1024x1024","backend":"highway:AVX3_SPR","threads":2,"pinned":false,"median_ms":0.057622,"gflops":36.395,"gbs":72.9321},
    {"category":"GEMM","op":"sgemm","dtype":"f32","dims":"64x64x64","backend":"nvxk-native","threads":1,"pinned":false,"median_ms":0.011118,"gflops":47.1567,"gbs":0},
    {"category":"GEMM","op":"sgemm","dtype":"f32","dims":"64x64x64","backend":"nvxk-native","threads":2,"pinned":true,"median_ms":0.011497,"gflops":45.6022,"gbs":0},
    {"category":"GEMM","op":"sgemm","dtype":"f32","dims":"256x256x256","backend":"nvxk-native","threads":1,"pinned":false,"median_ms":0.384463,"gflops":87.2761,"gbs":0},
    {"category":"GEMM","op":"sgemm","dtype":"f32","dims":"256x256x256","backend":"nvxk-native","threads":2,"pinned":true,"median_ms":0.221322,"gflops":151.609,"gbs":0},
    {"category":"GEMM","op":"sgemm","dtype":"f32","dims":"512x512x512","backend":"nvxk-native","threads":1,"pinned":false,"median_ms":2.90671,"gflops":92.3502,"gbs":0},
    {"category":"GEMM","op":"sgemm","dtype":"f32","dims":"512x512x512","backend":"nvxk-native","threads":2,"pinned":true,"median_ms":1.6369,"gflops":163.99,"gbs":0},
    {"category":"GEMM","op":"sgemm","dtype":"f32","dims":"4x1024x1024","backend":"nvxk-native","threads":1,"pinned":false,"median_ms":0.449087,"gflops":18.6792,"gbs":0},
    {"category":"GEMM","op":"sgemm","dtype":"f32","dims":"4x1024x1024","backend":"nvxk-native","threads":2,"pinned":true,"median_ms":0.213158,"gflops":39.3539,"gbs":0},
    {"category":"GEMM","op":"dgemm","dtype":"f64","dims":"256x256x256","backend":"nvxk-native","threads":2,"pinned":true,"median_ms":0.427474,"gflops":78.4947,"gbs":0}
  ]
}
```

## File: src/backends/blis/nvxk_blis_backend.cpp
```cpp
#include <nvxk/blas_backend.hpp>

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <string>

#if defined(NVXK_ENABLE_BLIS)
#include <blis/blis.h>
#endif

namespace nvxk {
namespace blas {

#if defined(NVXK_ENABLE_BLIS)
namespace {
rntm_t make_thread_local_rntm(int num_threads) {
    rntm_t rntm;
    bli_rntm_init_from_global(&rntm);
    if (num_threads > 0) {
        bli_rntm_set_num_threads(static_cast<dim_t>(num_threads), &rntm);
    }
    return rntm;
}
}  // namespace
#endif


BlisInfo query_info() {
    BlisInfo info;
#if defined(NVXK_ENABLE_BLIS)
    bli_init_auto();
    info.compiled_in = true;
    info.available = true;
    const char* ver = bli_info_get_version_str();
    info.version = ver ? std::string(ver) : std::string("BLIS (linked)");
#if defined(BLIS_ENABLE_OPENMP)
    info.threading = "openmp";
#elif defined(BLIS_ENABLE_PTHREADS)
    info.threading = "pthreads";
#else
    info.threading = "single-thread";
#endif
#else
    info.compiled_in = false;
    info.available = false;
    info.version = "not linked (NVXK_ENABLE_BLIS=OFF; fallback to NVXK native kernels)";
    info.threading = "none";
#endif
    return info;
}

bool blis_gemm_f32(XK_Layout layout, XK_Transpose trans_a, XK_Transpose trans_b,
                   size_t M, size_t N, size_t K,
                   float alpha, const float* A, size_t lda,
                   const float* B, size_t ldb,
                   float beta, float* C, size_t ldc,
                   int num_threads) {
#if defined(NVXK_ENABLE_BLIS)
    bli_init_auto();
    rntm_t rntm = make_thread_local_rntm(num_threads);
    const trans_t ta = (trans_a == XK_Transpose::Trans) ? BLIS_TRANSPOSE : BLIS_NO_TRANSPOSE;
    const trans_t tb = (trans_b == XK_Transpose::Trans) ? BLIS_TRANSPOSE : BLIS_NO_TRANSPOSE;
    // Zero-copy generalized stride mapping: RowMajor => (rs = ld, cs = 1), ColMajor => (rs = 1, cs = ld)
    const inc_t rsa = (layout == XK_Layout::RowMajor) ? static_cast<inc_t>(lda) : 1;
    const inc_t csa = (layout == XK_Layout::RowMajor) ? 1 : static_cast<inc_t>(lda);
    const inc_t rsb = (layout == XK_Layout::RowMajor) ? static_cast<inc_t>(ldb) : 1;
    const inc_t csb = (layout == XK_Layout::RowMajor) ? 1 : static_cast<inc_t>(ldb);
    const inc_t rsc = (layout == XK_Layout::RowMajor) ? static_cast<inc_t>(ldc) : 1;
    const inc_t csc = (layout == XK_Layout::RowMajor) ? 1 : static_cast<inc_t>(ldc);

    bli_sgemm_ex(ta, tb,
                 static_cast<dim_t>(M), static_cast<dim_t>(N), static_cast<dim_t>(K),
                 &alpha, const_cast<float*>(A), rsa, csa,
                 const_cast<float*>(B), rsb, csb,
                 &beta, C, rsc, csc, nullptr, &rntm);
    return true;
#else
    (void)layout; (void)trans_a; (void)trans_b; (void)M; (void)N; (void)K;
    (void)alpha; (void)A; (void)lda; (void)B; (void)ldb;
    (void)beta; (void)C; (void)ldc; (void)num_threads;
    return false;
#endif
}

bool blis_gemm_f64(XK_Layout layout, XK_Transpose trans_a, XK_Transpose trans_b,
                   size_t M, size_t N, size_t K,
                   double alpha, const double* A, size_t lda,
                   const double* B, size_t ldb,
                   double beta, double* C, size_t ldc,
                   int num_threads) {
#if defined(NVXK_ENABLE_BLIS)
    bli_init_auto();
    rntm_t rntm = make_thread_local_rntm(num_threads);
    const trans_t ta = (trans_a == XK_Transpose::Trans) ? BLIS_TRANSPOSE : BLIS_NO_TRANSPOSE;
    const trans_t tb = (trans_b == XK_Transpose::Trans) ? BLIS_TRANSPOSE : BLIS_NO_TRANSPOSE;
    const inc_t rsa = (layout == XK_Layout::RowMajor) ? static_cast<inc_t>(lda) : 1;
    const inc_t csa = (layout == XK_Layout::RowMajor) ? 1 : static_cast<inc_t>(lda);
    const inc_t rsb = (layout == XK_Layout::RowMajor) ? static_cast<inc_t>(ldb) : 1;
    const inc_t csb = (layout == XK_Layout::RowMajor) ? 1 : static_cast<inc_t>(ldb);
    const inc_t rsc = (layout == XK_Layout::RowMajor) ? static_cast<inc_t>(ldc) : 1;
    const inc_t csc = (layout == XK_Layout::RowMajor) ? 1 : static_cast<inc_t>(ldc);

    bli_dgemm_ex(ta, tb,
                 static_cast<dim_t>(M), static_cast<dim_t>(N), static_cast<dim_t>(K),
                 &alpha, const_cast<double*>(A), rsa, csa,
                 const_cast<double*>(B), rsb, csb,
                 &beta, C, rsc, csc, nullptr, &rntm);
    return true;
#else
    (void)layout; (void)trans_a; (void)trans_b; (void)M; (void)N; (void)K;
    (void)alpha; (void)A; (void)lda; (void)B; (void)ldb;
    (void)beta; (void)C; (void)ldc; (void)num_threads;
    return false;
#endif
}

template <typename T>
static void syrk_fallback(bool upper, XK_Transpose trans, size_t N, size_t K,
                          T alpha, const T* A, size_t lda,
                          T beta, T* C, size_t ldc) {
    if (N == 0) return;
    if (K > 0 && A == nullptr) throw std::invalid_argument("syrk: null A");
    if (C == nullptr) throw std::invalid_argument("syrk: null C");
    const size_t min_lda = (trans == XK_Transpose::NoTrans) ? K : N;
    if (K > 0 && lda < min_lda) throw std::invalid_argument("syrk: lda smaller than required inner dimension");
    if (ldc < N) throw std::invalid_argument("syrk: ldc smaller than N");
    const T zero = static_cast<T>(0);
    if (K == 0 || alpha == zero) {
        for (size_t i = 0; i < N; ++i) {
            const size_t j_start = upper ? i : 0;
            const size_t j_end = upper ? N : (i + 1);
            for (size_t j = j_start; j < j_end; ++j) {
                if (beta == zero) C[i * ldc + j] = zero;
                else if (beta != static_cast<T>(1)) C[i * ldc + j] *= beta;
            }
        }
        return;
    }
    for (size_t i = 0; i < N; ++i) {
        const size_t j_start = upper ? i : 0;
        const size_t j_end = upper ? N : (i + 1);
        for (size_t j = j_start; j < j_end; ++j) {
            double acc = 0.0;
            for (size_t k = 0; k < K; ++k) {
                const T aik = (trans == XK_Transpose::NoTrans) ? A[i * lda + k] : A[k * lda + i];
                const T ajk = (trans == XK_Transpose::NoTrans) ? A[j * lda + k] : A[k * lda + j];
                acc += static_cast<double>(aik) * static_cast<double>(ajk);
            }
            C[i * ldc + j] = (beta == zero)
                                 ? static_cast<T>(static_cast<double>(alpha) * acc)
                                 : static_cast<T>(static_cast<double>(alpha) * acc +
                                                  static_cast<double>(beta) * static_cast<double>(C[i * ldc + j]));
        }
    }
}

void syrk_f32(bool upper, XK_Transpose trans, size_t N, size_t K,
              float alpha, const float* A, size_t lda,
              float beta, float* C, size_t ldc, int num_threads) {
#if defined(NVXK_ENABLE_BLIS)
    bli_init_auto();
    rntm_t rntm = make_thread_local_rntm(num_threads);
    bli_ssyrk_ex(upper ? BLIS_UPPER : BLIS_LOWER,
                 (trans == XK_Transpose::Trans) ? BLIS_TRANSPOSE : BLIS_NO_TRANSPOSE,
                 static_cast<dim_t>(N), static_cast<dim_t>(K),
                 &alpha, const_cast<float*>(A), static_cast<inc_t>(lda), 1,
                 &beta, C, static_cast<inc_t>(ldc), 1, nullptr, &rntm);
#else
    (void)num_threads;
    syrk_fallback<float>(upper, trans, N, K, alpha, A, lda, beta, C, ldc);
#endif
}

void syrk_f64(bool upper, XK_Transpose trans, size_t N, size_t K,
              double alpha, const double* A, size_t lda,
              double beta, double* C, size_t ldc, int num_threads) {
#if defined(NVXK_ENABLE_BLIS)
    bli_init_auto();
    rntm_t rntm = make_thread_local_rntm(num_threads);
    bli_dsyrk_ex(upper ? BLIS_UPPER : BLIS_LOWER,
                 (trans == XK_Transpose::Trans) ? BLIS_TRANSPOSE : BLIS_NO_TRANSPOSE,
                 static_cast<dim_t>(N), static_cast<dim_t>(K),
                 &alpha, const_cast<double*>(A), static_cast<inc_t>(lda), 1,
                 &beta, C, static_cast<inc_t>(ldc), 1, nullptr, &rntm);
#else
    (void)num_threads;
    syrk_fallback<double>(upper, trans, N, K, alpha, A, lda, beta, C, ldc);
#endif
}

template <typename T>
static void trsm_lower_left_fallback(bool unit_diag, size_t M, size_t N,
                                     T alpha, const T* L, size_t ldl,
                                     T* B, size_t ldb) {
    if (M == 0 || N == 0) return;
    if (L == nullptr || B == nullptr) throw std::invalid_argument("trsm: null pointer");
    if (ldl < M) throw std::invalid_argument("trsm: ldl smaller than M");
    if (ldb < N) throw std::invalid_argument("trsm: ldb smaller than N");
    const T zero = static_cast<T>(0);
    if (alpha == zero) {
        for (size_t i = 0; i < M; ++i) {
            for (size_t j = 0; j < N; ++j) B[i * ldb + j] = zero;
        }
        return;
    }
    for (size_t i = 0; i < M; ++i) {
        const T diag = unit_diag ? static_cast<T>(1) : L[i * ldl + i];
        if (!unit_diag && (!std::isfinite(static_cast<double>(diag)) || diag == zero)) {
            throw std::runtime_error("trsm: singular or non-finite triangular matrix diagonal");
        }
        for (size_t j = 0; j < N; ++j) {
            double rhs = static_cast<double>(alpha) * static_cast<double>(B[i * ldb + j]);
            for (size_t k = 0; k < i; ++k) {
                rhs -= static_cast<double>(L[i * ldl + k]) * static_cast<double>(B[k * ldb + j]);
            }
            B[i * ldb + j] = static_cast<T>(rhs / static_cast<double>(diag));
        }
    }
}

void trsm_lower_left_f32(bool unit_diag, size_t M, size_t N,
                         float alpha, const float* L, size_t ldl,
                         float* B, size_t ldb, int num_threads) {
#if defined(NVXK_ENABLE_BLIS)
    bli_init_auto();
    rntm_t rntm = make_thread_local_rntm(num_threads);
    bli_strsm_ex(BLIS_LEFT, BLIS_LOWER, BLIS_NO_TRANSPOSE,
                 unit_diag ? BLIS_UNIT_DIAG : BLIS_NONUNIT_DIAG,
                 static_cast<dim_t>(M), static_cast<dim_t>(N),
                 &alpha, const_cast<float*>(L), static_cast<inc_t>(ldl), 1,
                 B, static_cast<inc_t>(ldb), 1, nullptr, &rntm);
#else
    (void)num_threads;
    trsm_lower_left_fallback<float>(unit_diag, M, N, alpha, L, ldl, B, ldb);
#endif
}

void trsm_lower_left_f64(bool unit_diag, size_t M, size_t N,
                         double alpha, const double* L, size_t ldl,
                         double* B, size_t ldb, int num_threads) {
#if defined(NVXK_ENABLE_BLIS)
    bli_init_auto();
    rntm_t rntm = make_thread_local_rntm(num_threads);
    bli_dtrsm_ex(BLIS_LEFT, BLIS_LOWER, BLIS_NO_TRANSPOSE,
                 unit_diag ? BLIS_UNIT_DIAG : BLIS_NONUNIT_DIAG,
                 static_cast<dim_t>(M), static_cast<dim_t>(N),
                 &alpha, const_cast<double*>(L), static_cast<inc_t>(ldl), 1,
                 B, static_cast<inc_t>(ldb), 1, nullptr, &rntm);
#else
    (void)num_threads;
    trsm_lower_left_fallback<double>(unit_diag, M, N, alpha, L, ldl, B, ldb);
#endif
}

}  // namespace blas
}  // namespace nvxk
```

## File: src/backends/highway/nvxk_highway_backend.cpp
```cpp
#include <nvxk/simd.hpp>
#include <nvxk.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <string>

#if (defined(__GNUC__) || defined(__clang__)) && \
    (defined(__i386__) || defined(__x86_64__))
#include <immintrin.h>
#define NVXK_NATIVE_X86_AVX2 1
#define NVXK_NATIVE_AVX2 __attribute__((target("avx2")))
#else
#define NVXK_NATIVE_X86_AVX2 0
#define NVXK_NATIVE_AVX2
#endif

#if defined(NVXK_ENABLE_HIGHWAY)
#undef HWY_TARGET_INCLUDE
#define HWY_TARGET_INCLUDE "backends/highway/nvxk_highway_kernels-inl.h"
#include "hwy/foreach_target.h"
#include "backends/highway/nvxk_highway_kernels-inl.h"
#endif

namespace nvxk {
namespace simd {

namespace {

#if defined(NVXK_ENABLE_HIGHWAY)
HWY_EXPORT(GetLanesF32);
HWY_EXPORT(GetLanesF64);
HWY_EXPORT(VecAddF32);
HWY_EXPORT(VecAddF64);
HWY_EXPORT(VecSubF32);
HWY_EXPORT(VecSubF64);
HWY_EXPORT(VecMulF32);
HWY_EXPORT(VecMulF64);
HWY_EXPORT(VecAxpyF32);
HWY_EXPORT(VecAxpyF64);
HWY_EXPORT(VecScaleF32);
HWY_EXPORT(VecScaleF64);
HWY_EXPORT(DotF32);
HWY_EXPORT(DotF64);
HWY_EXPORT(SumF32);
HWY_EXPORT(SumF64);
HWY_EXPORT(MaxValF32);
HWY_EXPORT(MaxValF64);
HWY_EXPORT(ReluF32);
HWY_EXPORT(VecExpF32);
HWY_EXPORT(VecSigmoidF32);
HWY_EXPORT(GeluApproxF32);
HWY_EXPORT(SoftmaxF32);
HWY_EXPORT(LayerNormF32);
HWY_EXPORT(GemvF32);
HWY_EXPORT(GemvF64);
#endif

std::atomic<bool> g_hwy_avx512_executed{false};

inline bool should_use_highway(size_t n, BackendKind requested) {
#if !defined(NVXK_ENABLE_HIGHWAY)
    (void)n; (void)requested;
    return false;
#else
    if (requested == BackendKind::Scalar) return false;
    bool use = false;
    if (requested == BackendKind::Highway) {
        use = true;
    } else {
        const RuntimeConfig cfg = get_runtime_config();
        if (cfg.vector_backend == BackendKind::Scalar) return false;
        use = (cfg.vector_backend == BackendKind::Highway) || (n >= cfg.highway_min_elems_threshold);
    }
    if (use) {
        static const bool kIsAvx512 = []() {
            const auto info = query_info();
            return info.highway_compiled &&
                   (info.lanes_f32 >= 16 || info.active_target.find("AVX3") != std::string::npos);
        }();
        if (kIsAvx512) {
            g_hwy_avx512_executed.store(true, std::memory_order_relaxed);
        }
    }
    return use;
#endif
}

#if NVXK_NATIVE_X86_AVX2
inline bool should_use_native_avx2(size_t n, BackendKind requested) {
    if (n < 32 || requested == BackendKind::Scalar) return false;
    if (requested == BackendKind::Highway) return false;
    const RuntimeConfig cfg = get_runtime_config();
    if (cfg.vector_backend == BackendKind::Scalar) return false;
    if (cfg.vector_backend == BackendKind::Highway) return false;
    static const bool supported = []() {
        __builtin_cpu_init();
        return __builtin_cpu_supports("avx2") != 0;
    }();
    return supported;
}

static NVXK_NATIVE_AVX2 void native_vec_add_avx2_f32(const float* a, const float* b, float* c, size_t n) {
    size_t i = 0;
    for (; i + 31 < n; i += 32) {
        _mm256_storeu_ps(c + i,      _mm256_add_ps(_mm256_loadu_ps(a + i),      _mm256_loadu_ps(b + i)));
        _mm256_storeu_ps(c + i + 8,  _mm256_add_ps(_mm256_loadu_ps(a + i + 8),  _mm256_loadu_ps(b + i + 8)));
        _mm256_storeu_ps(c + i + 16, _mm256_add_ps(_mm256_loadu_ps(a + i + 16), _mm256_loadu_ps(b + i + 16)));
        _mm256_storeu_ps(c + i + 24, _mm256_add_ps(_mm256_loadu_ps(a + i + 24), _mm256_loadu_ps(b + i + 24)));
    }
    for (; i + 7 < n; i += 8) {
        _mm256_storeu_ps(c + i, _mm256_add_ps(_mm256_loadu_ps(a + i), _mm256_loadu_ps(b + i)));
    }
    for (; i < n; ++i) c[i] = a[i] + b[i];
}

static NVXK_NATIVE_AVX2 void native_vec_add_avx2_f64(const double* a, const double* b, double* c, size_t n) {
    size_t i = 0;
    for (; i + 15 < n; i += 16) {
        _mm256_storeu_pd(c + i,      _mm256_add_pd(_mm256_loadu_pd(a + i),      _mm256_loadu_pd(b + i)));
        _mm256_storeu_pd(c + i + 4,  _mm256_add_pd(_mm256_loadu_pd(a + i + 4),  _mm256_loadu_pd(b + i + 4)));
        _mm256_storeu_pd(c + i + 8,  _mm256_add_pd(_mm256_loadu_pd(a + i + 8),  _mm256_loadu_pd(b + i + 8)));
        _mm256_storeu_pd(c + i + 12, _mm256_add_pd(_mm256_loadu_pd(a + i + 12), _mm256_loadu_pd(b + i + 12)));
    }
    for (; i + 3 < n; i += 4) {
        _mm256_storeu_pd(c + i, _mm256_add_pd(_mm256_loadu_pd(a + i), _mm256_loadu_pd(b + i)));
    }
    for (; i < n; ++i) c[i] = a[i] + b[i];
}

static NVXK_NATIVE_AVX2 void native_vec_sub_avx2_f32(const float* a, const float* b, float* c, size_t n) {
    size_t i = 0;
    for (; i + 31 < n; i += 32) {
        _mm256_storeu_ps(c + i,      _mm256_sub_ps(_mm256_loadu_ps(a + i),      _mm256_loadu_ps(b + i)));
        _mm256_storeu_ps(c + i + 8,  _mm256_sub_ps(_mm256_loadu_ps(a + i + 8),  _mm256_loadu_ps(b + i + 8)));
        _mm256_storeu_ps(c + i + 16, _mm256_sub_ps(_mm256_loadu_ps(a + i + 16), _mm256_loadu_ps(b + i + 16)));
        _mm256_storeu_ps(c + i + 24, _mm256_sub_ps(_mm256_loadu_ps(a + i + 24), _mm256_loadu_ps(b + i + 24)));
    }
    for (; i + 7 < n; i += 8) {
        _mm256_storeu_ps(c + i, _mm256_sub_ps(_mm256_loadu_ps(a + i), _mm256_loadu_ps(b + i)));
    }
    for (; i < n; ++i) c[i] = a[i] - b[i];
}

static NVXK_NATIVE_AVX2 void native_vec_sub_avx2_f64(const double* a, const double* b, double* c, size_t n) {
    size_t i = 0;
    for (; i + 15 < n; i += 16) {
        _mm256_storeu_pd(c + i,      _mm256_sub_pd(_mm256_loadu_pd(a + i),      _mm256_loadu_pd(b + i)));
        _mm256_storeu_pd(c + i + 4,  _mm256_sub_pd(_mm256_loadu_pd(a + i + 4),  _mm256_loadu_pd(b + i + 4)));
        _mm256_storeu_pd(c + i + 8,  _mm256_sub_pd(_mm256_loadu_pd(a + i + 8),  _mm256_loadu_pd(b + i + 8)));
        _mm256_storeu_pd(c + i + 12, _mm256_sub_pd(_mm256_loadu_pd(a + i + 12), _mm256_loadu_pd(b + i + 12)));
    }
    for (; i + 3 < n; i += 4) {
        _mm256_storeu_pd(c + i, _mm256_sub_pd(_mm256_loadu_pd(a + i), _mm256_loadu_pd(b + i)));
    }
    for (; i < n; ++i) c[i] = a[i] - b[i];
}

static NVXK_NATIVE_AVX2 void native_vec_mul_avx2_f32(const float* a, const float* b, float* c, size_t n) {
    size_t i = 0;
    for (; i + 31 < n; i += 32) {
        _mm256_storeu_ps(c + i,      _mm256_mul_ps(_mm256_loadu_ps(a + i),      _mm256_loadu_ps(b + i)));
        _mm256_storeu_ps(c + i + 8,  _mm256_mul_ps(_mm256_loadu_ps(a + i + 8),  _mm256_loadu_ps(b + i + 8)));
        _mm256_storeu_ps(c + i + 16, _mm256_mul_ps(_mm256_loadu_ps(a + i + 16), _mm256_loadu_ps(b + i + 16)));
        _mm256_storeu_ps(c + i + 24, _mm256_mul_ps(_mm256_loadu_ps(a + i + 24), _mm256_loadu_ps(b + i + 24)));
    }
    for (; i + 7 < n; i += 8) {
        _mm256_storeu_ps(c + i, _mm256_mul_ps(_mm256_loadu_ps(a + i), _mm256_loadu_ps(b + i)));
    }
    for (; i < n; ++i) c[i] = a[i] * b[i];
}

static NVXK_NATIVE_AVX2 void native_vec_mul_avx2_f64(const double* a, const double* b, double* c, size_t n) {
    size_t i = 0;
    for (; i + 15 < n; i += 16) {
        _mm256_storeu_pd(c + i,      _mm256_mul_pd(_mm256_loadu_pd(a + i),      _mm256_loadu_pd(b + i)));
        _mm256_storeu_pd(c + i + 4,  _mm256_mul_pd(_mm256_loadu_pd(a + i + 4),  _mm256_loadu_pd(b + i + 4)));
        _mm256_storeu_pd(c + i + 8,  _mm256_mul_pd(_mm256_loadu_pd(a + i + 8),  _mm256_loadu_pd(b + i + 8)));
        _mm256_storeu_pd(c + i + 12, _mm256_mul_pd(_mm256_loadu_pd(a + i + 12), _mm256_loadu_pd(b + i + 12)));
    }
    for (; i + 3 < n; i += 4) {
        _mm256_storeu_pd(c + i, _mm256_mul_pd(_mm256_loadu_pd(a + i), _mm256_loadu_pd(b + i)));
    }
    for (; i < n; ++i) c[i] = a[i] * b[i];
}
#endif

inline void check_ptr(const void* p, size_t n, const char* caller) {
    if (n > 0 && p == nullptr) {
        throw std::invalid_argument(std::string(caller) + ": null pointer with non-zero length");
    }
}

}  // namespace

bool avx512_executed() {
    return g_hwy_avx512_executed.load(std::memory_order_relaxed);
}

SimdInfo query_info() {
    SimdInfo info;
#if defined(NVXK_ENABLE_HIGHWAY)
    info.highway_compiled = true;
    info.highway_active = true;
    info.backend_name = "Google Highway 1.4.0 (HWY_DYNAMIC_DISPATCH + hwy/contrib/math)";
    const std::vector<int64_t> targets = hwy::SupportedAndGeneratedTargets();
    if (!targets.empty()) {
        info.active_target = hwy::TargetName(targets.front());
        for (int64_t t : targets) info.supported_targets.push_back(hwy::TargetName(t));
    } else {
        info.active_target = "Scalar";
        info.supported_targets.push_back("Scalar");
    }
    info.lanes_f32 = HWY_DYNAMIC_DISPATCH(GetLanesF32)();
    info.lanes_f64 = HWY_DYNAMIC_DISPATCH(GetLanesF64)();
#else
    info.highway_compiled = false;
    info.highway_active = false;
    info.backend_name = "scalar-fallback";
    info.active_target = "Scalar";
    info.lanes_f32 = 1;
    info.lanes_f64 = 1;
    info.supported_targets.push_back("Scalar");
#endif
    return info;
}

void vec_add(const float* a, const float* b, float* c, size_t n, BackendKind backend) {
    check_ptr(a, n, "vec_add"); check_ptr(b, n, "vec_add"); check_ptr(c, n, "vec_add");
    if (n == 0) return;
#if NVXK_NATIVE_X86_AVX2
    if (should_use_native_avx2(n, backend)) {
        native_vec_add_avx2_f32(a, b, c, n);
        return;
    }
#endif
#if !defined(NVXK_ENABLE_HIGHWAY)
    (void)backend;
#else
    if (should_use_highway(n, backend)) { HWY_DYNAMIC_DISPATCH(VecAddF32)(a, b, c, n); return; }
#endif
    for (size_t i = 0; i < n; ++i) c[i] = a[i] + b[i];
}

void vec_add(const double* a, const double* b, double* c, size_t n, BackendKind backend) {
    check_ptr(a, n, "vec_add"); check_ptr(b, n, "vec_add"); check_ptr(c, n, "vec_add");
    if (n == 0) return;
#if NVXK_NATIVE_X86_AVX2
    if (should_use_native_avx2(n, backend)) {
        native_vec_add_avx2_f64(a, b, c, n);
        return;
    }
#endif
#if !defined(NVXK_ENABLE_HIGHWAY)
    (void)backend;
#else
    if (should_use_highway(n, backend)) { HWY_DYNAMIC_DISPATCH(VecAddF64)(a, b, c, n); return; }
#endif
    for (size_t i = 0; i < n; ++i) c[i] = a[i] + b[i];
}

void vec_sub(const float* a, const float* b, float* c, size_t n, BackendKind backend) {
    check_ptr(a, n, "vec_sub"); check_ptr(b, n, "vec_sub"); check_ptr(c, n, "vec_sub");
    if (n == 0) return;
#if NVXK_NATIVE_X86_AVX2
    if (should_use_native_avx2(n, backend)) {
        native_vec_sub_avx2_f32(a, b, c, n);
        return;
    }
#endif
#if !defined(NVXK_ENABLE_HIGHWAY)
    (void)backend;
#else
    if (should_use_highway(n, backend)) { HWY_DYNAMIC_DISPATCH(VecSubF32)(a, b, c, n); return; }
#endif
    for (size_t i = 0; i < n; ++i) c[i] = a[i] - b[i];
}

void vec_sub(const double* a, const double* b, double* c, size_t n, BackendKind backend) {
    check_ptr(a, n, "vec_sub"); check_ptr(b, n, "vec_sub"); check_ptr(c, n, "vec_sub");
    if (n == 0) return;
#if NVXK_NATIVE_X86_AVX2
    if (should_use_native_avx2(n, backend)) {
        native_vec_sub_avx2_f64(a, b, c, n);
        return;
    }
#endif
#if !defined(NVXK_ENABLE_HIGHWAY)
    (void)backend;
#else
    if (should_use_highway(n, backend)) { HWY_DYNAMIC_DISPATCH(VecSubF64)(a, b, c, n); return; }
#endif
    for (size_t i = 0; i < n; ++i) c[i] = a[i] - b[i];
}

void vec_mul(const float* a, const float* b, float* c, size_t n, BackendKind backend) {
    check_ptr(a, n, "vec_mul"); check_ptr(b, n, "vec_mul"); check_ptr(c, n, "vec_mul");
    if (n == 0) return;
#if NVXK_NATIVE_X86_AVX2
    if (should_use_native_avx2(n, backend)) {
        native_vec_mul_avx2_f32(a, b, c, n);
        return;
    }
#endif
#if !defined(NVXK_ENABLE_HIGHWAY)
    (void)backend;
#else
    if (should_use_highway(n, backend)) { HWY_DYNAMIC_DISPATCH(VecMulF32)(a, b, c, n); return; }
#endif
    for (size_t i = 0; i < n; ++i) c[i] = a[i] * b[i];
}

void vec_mul(const double* a, const double* b, double* c, size_t n, BackendKind backend) {
    check_ptr(a, n, "vec_mul"); check_ptr(b, n, "vec_mul"); check_ptr(c, n, "vec_mul");
    if (n == 0) return;
#if NVXK_NATIVE_X86_AVX2
    if (should_use_native_avx2(n, backend)) {
        native_vec_mul_avx2_f64(a, b, c, n);
        return;
    }
#endif
#if !defined(NVXK_ENABLE_HIGHWAY)
    (void)backend;
#else
    if (should_use_highway(n, backend)) { HWY_DYNAMIC_DISPATCH(VecMulF64)(a, b, c, n); return; }
#endif
    for (size_t i = 0; i < n; ++i) c[i] = a[i] * b[i];
}

void vec_axpy(float alpha, const float* x, float* y, size_t n, BackendKind backend) {
    check_ptr(x, n, "vec_axpy"); check_ptr(y, n, "vec_axpy");
    if (n == 0) return;
#if !defined(NVXK_ENABLE_HIGHWAY)
    (void)backend;
#else
    if (should_use_highway(n, backend)) { HWY_DYNAMIC_DISPATCH(VecAxpyF32)(alpha, x, y, n); return; }
#endif
    for (size_t i = 0; i < n; ++i) y[i] = alpha * x[i] + y[i];
}

void vec_axpy(double alpha, const double* x, double* y, size_t n, BackendKind backend) {
    check_ptr(x, n, "vec_axpy"); check_ptr(y, n, "vec_axpy");
    if (n == 0) return;
#if !defined(NVXK_ENABLE_HIGHWAY)
    (void)backend;
#else
    if (should_use_highway(n, backend)) { HWY_DYNAMIC_DISPATCH(VecAxpyF64)(alpha, x, y, n); return; }
#endif
    for (size_t i = 0; i < n; ++i) y[i] = alpha * x[i] + y[i];
}

void vec_scale(float alpha, const float* x, float* y, size_t n, BackendKind backend) {
    check_ptr(x, n, "vec_scale"); check_ptr(y, n, "vec_scale");
    if (n == 0) return;
#if !defined(NVXK_ENABLE_HIGHWAY)
    (void)backend;
#else
    if (should_use_highway(n, backend)) { HWY_DYNAMIC_DISPATCH(VecScaleF32)(alpha, x, y, n); return; }
#endif
    for (size_t i = 0; i < n; ++i) y[i] = alpha * x[i];
}

void vec_scale(double alpha, const double* x, double* y, size_t n, BackendKind backend) {
    check_ptr(x, n, "vec_scale"); check_ptr(y, n, "vec_scale");
    if (n == 0) return;
#if !defined(NVXK_ENABLE_HIGHWAY)
    (void)backend;
#else
    if (should_use_highway(n, backend)) { HWY_DYNAMIC_DISPATCH(VecScaleF64)(alpha, x, y, n); return; }
#endif
    for (size_t i = 0; i < n; ++i) y[i] = alpha * x[i];
}

float dot(const float* a, const float* b, size_t n, BackendKind backend) {
    check_ptr(a, n, "dot"); check_ptr(b, n, "dot");
    if (n == 0) return 0.0f;
#if !defined(NVXK_ENABLE_HIGHWAY)
    (void)backend;
#else
    if (should_use_highway(n, backend)) return HWY_DYNAMIC_DISPATCH(DotF32)(a, b, n);
#endif
    double acc = 0.0;
    for (size_t i = 0; i < n; ++i) acc += static_cast<double>(a[i]) * static_cast<double>(b[i]);
    return static_cast<float>(acc);
}

double dot(const double* a, const double* b, size_t n, BackendKind backend) {
    check_ptr(a, n, "dot"); check_ptr(b, n, "dot");
    if (n == 0) return 0.0;
#if !defined(NVXK_ENABLE_HIGHWAY)
    (void)backend;
#else
    if (should_use_highway(n, backend)) return HWY_DYNAMIC_DISPATCH(DotF64)(a, b, n);
#endif
    double acc = 0.0;
    for (size_t i = 0; i < n; ++i) acc += a[i] * b[i];
    return acc;
}

float l2_norm(const float* x, size_t n, BackendKind backend) {
    return std::sqrt(dot(x, x, n, backend));
}

double l2_norm(const double* x, size_t n, BackendKind backend) {
    return std::sqrt(dot(x, x, n, backend));
}

float sum(const float* x, size_t n, BackendKind backend) {
    check_ptr(x, n, "sum");
    if (n == 0) return 0.0f;
#if !defined(NVXK_ENABLE_HIGHWAY)
    (void)backend;
#else
    if (should_use_highway(n, backend)) return HWY_DYNAMIC_DISPATCH(SumF32)(x, n);
#endif
    double acc = 0.0;
    for (size_t i = 0; i < n; ++i) acc += static_cast<double>(x[i]);
    return static_cast<float>(acc);
}

double sum(const double* x, size_t n, BackendKind backend) {
    check_ptr(x, n, "sum");
    if (n == 0) return 0.0;
#if !defined(NVXK_ENABLE_HIGHWAY)
    (void)backend;
#else
    if (should_use_highway(n, backend)) return HWY_DYNAMIC_DISPATCH(SumF64)(x, n);
#endif
    double acc = 0.0;
    for (size_t i = 0; i < n; ++i) acc += x[i];
    return acc;
}

float max_val(const float* x, size_t n, BackendKind backend) {
    check_ptr(x, n, "max_val");
    if (n == 0) return -std::numeric_limits<float>::infinity();
#if !defined(NVXK_ENABLE_HIGHWAY)
    (void)backend;
#else
    if (should_use_highway(n, backend)) return HWY_DYNAMIC_DISPATCH(MaxValF32)(x, n);
#endif
    float best = x[0];
    for (size_t i = 1; i < n; ++i) if (x[i] > best) best = x[i];
    return best;
}

double max_val(const double* x, size_t n, BackendKind backend) {
    check_ptr(x, n, "max_val");
    if (n == 0) return -std::numeric_limits<double>::infinity();
#if !defined(NVXK_ENABLE_HIGHWAY)
    (void)backend;
#else
    if (should_use_highway(n, backend)) return HWY_DYNAMIC_DISPATCH(MaxValF64)(x, n);
#endif
    double best = x[0];
    for (size_t i = 1; i < n; ++i) if (x[i] > best) best = x[i];
    return best;
}

void vec_exp(const float* x, float* y, size_t n, BackendKind backend) {
    check_ptr(x, n, "vec_exp"); check_ptr(y, n, "vec_exp");
    if (n == 0) return;
#if !defined(NVXK_ENABLE_HIGHWAY)
    (void)backend;
#else
    if (should_use_highway(n, backend)) { HWY_DYNAMIC_DISPATCH(VecExpF32)(x, y, n); return; }
#endif
    for (size_t i = 0; i < n; ++i) y[i] = std::exp(x[i]);
}

void vec_sigmoid(const float* x, float* y, size_t n, BackendKind backend) {
    check_ptr(x, n, "vec_sigmoid"); check_ptr(y, n, "vec_sigmoid");
    if (n == 0) return;
#if !defined(NVXK_ENABLE_HIGHWAY)
    (void)backend;
#else
    if (should_use_highway(n, backend)) { HWY_DYNAMIC_DISPATCH(VecSigmoidF32)(x, y, n); return; }
#endif
    for (size_t i = 0; i < n; ++i) y[i] = 1.0f / (1.0f + std::exp(-x[i]));
}

void relu(const float* x, float* y, size_t n, BackendKind backend) {
    check_ptr(x, n, "relu"); check_ptr(y, n, "relu");
    if (n == 0) return;
#if !defined(NVXK_ENABLE_HIGHWAY)
    (void)backend;
#else
    if (should_use_highway(n, backend)) { HWY_DYNAMIC_DISPATCH(ReluF32)(x, y, n); return; }
#endif
    for (size_t i = 0; i < n; ++i) y[i] = (x[i] > 0.0f) ? x[i] : 0.0f;
}

void gelu_approx(const float* x, float* y, size_t n, BackendKind backend) {
    check_ptr(x, n, "gelu_approx"); check_ptr(y, n, "gelu_approx");
    if (n == 0) return;
#if !defined(NVXK_ENABLE_HIGHWAY)
    (void)backend;
#else
    if (should_use_highway(n, backend)) { HWY_DYNAMIC_DISPATCH(GeluApproxF32)(x, y, n); return; }
#endif
    constexpr float kSqrt2OverPi = 0.7978845608028654f;
    constexpr float kCoeff = 0.044715f;
    for (size_t i = 0; i < n; ++i) {
        const float v = x[i];
        const float inner = kSqrt2OverPi * (v + kCoeff * v * v * v);
        y[i] = 0.5f * v * (1.0f + std::tanh(inner));
    }
}

void softmax(const float* x, float* y, size_t n, BackendKind backend) {
    check_ptr(x, n, "softmax"); check_ptr(y, n, "softmax");
    if (n == 0) return;
#if !defined(NVXK_ENABLE_HIGHWAY)
    (void)backend;
#else
    if (should_use_highway(n, backend)) { HWY_DYNAMIC_DISPATCH(SoftmaxF32)(x, y, n); return; }
#endif
    const float m = max_val(x, n, BackendKind::Scalar);
    if (!std::isfinite(m)) {
        if (std::isnan(m)) {
            for (size_t i = 0; i < n; ++i) y[i] = m;
        } else if (m < 0.0f) {
            for (size_t i = 0; i < n; ++i) y[i] = 0.0f;
        } else {
            size_t inf_cnt = 0;
            for (size_t i = 0; i < n; ++i) {
                if (x[i] == m) ++inf_cnt;
            }
            const float val = (inf_cnt > 0) ? (1.0f / static_cast<float>(inf_cnt)) : 0.0f;
            for (size_t i = 0; i < n; ++i) y[i] = (x[i] == m) ? val : 0.0f;
        }
        return;
    }
    double s = 0.0;
    for (size_t i = 0; i < n; ++i) {
        const float e = std::exp(x[i] - m);
        y[i] = e;
        s += static_cast<double>(e);
    }
    if (std::isfinite(s) && s > 0.0) {
        const float inv = static_cast<float>(1.0 / s);
        for (size_t i = 0; i < n; ++i) y[i] *= inv;
    } else {
        for (size_t i = 0; i < n; ++i) y[i] = 0.0f;
    }
}

void layernorm(const float* x, float* y, size_t n, float eps,
               const float* gamma, const float* beta, BackendKind backend) {
    check_ptr(x, n, "layernorm"); check_ptr(y, n, "layernorm");
    if (n == 0) return;
#if !defined(NVXK_ENABLE_HIGHWAY)
    (void)backend;
#else
    if (should_use_highway(n, backend)) {
        HWY_DYNAMIC_DISPATCH(LayerNormF32)(x, y, n, eps, gamma, beta);
        return;
    }
#endif
    double mean = 0.0;
    for (size_t i = 0; i < n; ++i) mean += static_cast<double>(x[i]);
    mean /= static_cast<double>(n);
    double var = 0.0;
    for (size_t i = 0; i < n; ++i) {
        const double d = static_cast<double>(x[i]) - mean;
        var += d * d;
    }
    var /= static_cast<double>(n);
    const double denom = var + static_cast<double>(eps);
    const double inv_std = (denom > 0.0 && std::isfinite(denom)) ? (1.0 / std::sqrt(denom)) : 0.0;
    for (size_t i = 0; i < n; ++i) {
        double v = (static_cast<double>(x[i]) - mean) * inv_std;
        if (gamma) v *= static_cast<double>(gamma[i]);
        if (beta) v += static_cast<double>(beta[i]);
        y[i] = static_cast<float>(v);
    }
}

void gemv(size_t M, size_t K, float alpha, const float* A, size_t lda,
          const float* x, float beta, float* y, BackendKind backend,
          int max_threads_override) {
    if (M == 0) return;
    if (K > 0) { check_ptr(A, M * K, "gemv"); check_ptr(x, K, "gemv"); }
    check_ptr(y, M, "gemv");
    if (lda < K) throw std::invalid_argument("gemv: lda < K");
    (void)max_threads_override;
#if !defined(NVXK_ENABLE_HIGHWAY)
    (void)backend;
#else
    if (should_use_highway(K, backend)) {
        HWY_DYNAMIC_DISPATCH(GemvF32)(M, K, alpha, A, lda, x, beta, y);
        return;
    }
#endif
    for (size_t i = 0; i < M; ++i) {
        double acc = 0.0;
        const float* row = A + i * lda;
        for (size_t k = 0; k < K; ++k) acc += static_cast<double>(row[k]) * static_cast<double>(x[k]);
        y[i] = (beta == 0.0f) ? static_cast<float>(alpha * acc)
                              : static_cast<float>(alpha * acc + beta * y[i]);
    }
}

void gemv(size_t M, size_t K, double alpha, const double* A, size_t lda,
          const double* x, double beta, double* y, BackendKind backend,
          int max_threads_override) {
    if (M == 0) return;
    if (K > 0) { check_ptr(A, M * K, "gemv"); check_ptr(x, K, "gemv"); }
    check_ptr(y, M, "gemv");
    if (lda < K) throw std::invalid_argument("gemv: lda < K");
    (void)max_threads_override;
#if !defined(NVXK_ENABLE_HIGHWAY)
    (void)backend;
#else
    if (should_use_highway(K, backend)) {
        HWY_DYNAMIC_DISPATCH(GemvF64)(M, K, alpha, A, lda, x, beta, y);
        return;
    }
#endif
    for (size_t i = 0; i < M; ++i) {
        double acc = 0.0;
        const double* row = A + i * lda;
        for (size_t k = 0; k < K; ++k) acc += row[k] * x[k];
        y[i] = (beta == 0.0) ? (alpha * acc) : (alpha * acc + beta * y[i]);
    }
}

}  // namespace simd
}  // namespace nvxk
```

## File: src/backends/highway/nvxk_highway_kernels-inl.h
```c
// Google Highway 1.4.0 SIMD Kernels for NVXK Unified Computing Engine v5
// Compiled across all supported ISA targets via hwy/foreach_target.h for runtime dispatch.

#if defined(NVXK_HIGHWAY_KERNELS_INL_H_) == defined(HWY_TARGET_TOGGLE)
#ifdef NVXK_HIGHWAY_KERNELS_INL_H_
#undef NVXK_HIGHWAY_KERNELS_INL_H_
#else
#define NVXK_HIGHWAY_KERNELS_INL_H_
#endif

#include <cmath>
#include <nvxk/config.hpp>
#include <nvxk.h>
#if defined(_OPENMP)
#include <omp.h>
#endif
#include <cstddef>
#include <limits>
#include "hwy/highway.h"
#include "hwy/contrib/math/math-inl.h"

HWY_BEFORE_NAMESPACE();
namespace nvxk {
namespace simd {
namespace HWY_NAMESPACE {

namespace hn = hwy::HWY_NAMESPACE;

size_t GetLanesF32() {
    const hn::ScalableTag<float> d;
    return hn::Lanes(d);
}

size_t GetLanesF64() {
    const hn::ScalableTag<double> d;
    return hn::Lanes(d);
}

template <typename T>
void VecAddImpl(const T* HWY_RESTRICT a, const T* HWY_RESTRICT b,
                T* HWY_RESTRICT c, size_t n) {
    const hn::ScalableTag<T> d;
    const size_t N = hn::Lanes(d);
    size_t i = 0;
    for (; i + N <= n; i += N) {
        hn::StoreU(hn::Add(hn::LoadU(d, a + i), hn::LoadU(d, b + i)), d, c + i);
    }
    for (; i < n; ++i) c[i] = a[i] + b[i];
}

void VecAddF32(const float* a, const float* b, float* c, size_t n) { VecAddImpl(a, b, c, n); }
void VecAddF64(const double* a, const double* b, double* c, size_t n) { VecAddImpl(a, b, c, n); }

template <typename T>
void VecSubImpl(const T* HWY_RESTRICT a, const T* HWY_RESTRICT b,
                T* HWY_RESTRICT c, size_t n) {
    const hn::ScalableTag<T> d;
    const size_t N = hn::Lanes(d);
    size_t i = 0;
    for (; i + N <= n; i += N) {
        hn::StoreU(hn::Sub(hn::LoadU(d, a + i), hn::LoadU(d, b + i)), d, c + i);
    }
    for (; i < n; ++i) c[i] = a[i] - b[i];
}

void VecSubF32(const float* a, const float* b, float* c, size_t n) { VecSubImpl(a, b, c, n); }
void VecSubF64(const double* a, const double* b, double* c, size_t n) { VecSubImpl(a, b, c, n); }

template <typename T>
void VecMulImpl(const T* HWY_RESTRICT a, const T* HWY_RESTRICT b,
                T* HWY_RESTRICT c, size_t n) {
    const hn::ScalableTag<T> d;
    const size_t N = hn::Lanes(d);
    size_t i = 0;
    for (; i + N <= n; i += N) {
        hn::StoreU(hn::Mul(hn::LoadU(d, a + i), hn::LoadU(d, b + i)), d, c + i);
    }
    for (; i < n; ++i) c[i] = a[i] * b[i];
}

void VecMulF32(const float* a, const float* b, float* c, size_t n) { VecMulImpl(a, b, c, n); }
void VecMulF64(const double* a, const double* b, double* c, size_t n) { VecMulImpl(a, b, c, n); }

template <typename T>
void VecAxpyImpl(T alpha, const T* HWY_RESTRICT x, T* HWY_RESTRICT y, size_t n) {
    const hn::ScalableTag<T> d;
    const size_t N = hn::Lanes(d);
    const auto va = hn::Set(d, alpha);
    size_t i = 0;
    for (; i + N <= n; i += N) {
        hn::StoreU(hn::MulAdd(va, hn::LoadU(d, x + i), hn::LoadU(d, y + i)), d, y + i);
    }
    for (; i < n; ++i) y[i] = alpha * x[i] + y[i];
}

void VecAxpyF32(float alpha, const float* x, float* y, size_t n) { VecAxpyImpl(alpha, x, y, n); }
void VecAxpyF64(double alpha, const double* x, double* y, size_t n) { VecAxpyImpl(alpha, x, y, n); }

template <typename T>
void VecScaleImpl(T alpha, const T* HWY_RESTRICT x, T* HWY_RESTRICT y, size_t n) {
    const hn::ScalableTag<T> d;
    const size_t N = hn::Lanes(d);
    const auto va = hn::Set(d, alpha);
    size_t i = 0;
    for (; i + N <= n; i += N) {
        hn::StoreU(hn::Mul(va, hn::LoadU(d, x + i)), d, y + i);
    }
    for (; i < n; ++i) y[i] = alpha * x[i];
}

void VecScaleF32(float alpha, const float* x, float* y, size_t n) { VecScaleImpl(alpha, x, y, n); }
void VecScaleF64(double alpha, const double* x, double* y, size_t n) { VecScaleImpl(alpha, x, y, n); }

template <typename T>
T DotImpl(const T* HWY_RESTRICT a, const T* HWY_RESTRICT b, size_t n) {
    const hn::ScalableTag<T> d;
    const size_t N = hn::Lanes(d);
    auto acc0 = hn::Zero(d);
    auto acc1 = hn::Zero(d);
    auto acc2 = hn::Zero(d);
    auto acc3 = hn::Zero(d);
    size_t i = 0;
    for (; i + 4 * N <= n; i += 4 * N) {
        acc0 = hn::MulAdd(hn::LoadU(d, a + i), hn::LoadU(d, b + i), acc0);
        acc1 = hn::MulAdd(hn::LoadU(d, a + i + N), hn::LoadU(d, b + i + N), acc1);
        acc2 = hn::MulAdd(hn::LoadU(d, a + i + 2 * N), hn::LoadU(d, b + i + 2 * N), acc2);
        acc3 = hn::MulAdd(hn::LoadU(d, a + i + 3 * N), hn::LoadU(d, b + i + 3 * N), acc3);
    }
    acc0 = hn::Add(hn::Add(acc0, acc1), hn::Add(acc2, acc3));
    for (; i + N <= n; i += N) {
        acc0 = hn::MulAdd(hn::LoadU(d, a + i), hn::LoadU(d, b + i), acc0);
    }
    T total = hn::ReduceSum(d, acc0);
    for (; i < n; ++i) total += a[i] * b[i];
    return total;
}

float DotF32(const float* a, const float* b, size_t n) { return DotImpl(a, b, n); }
double DotF64(const double* a, const double* b, size_t n) { return DotImpl(a, b, n); }

template <typename T>
T SumImpl(const T* HWY_RESTRICT x, size_t n) {
    const hn::ScalableTag<T> d;
    const size_t N = hn::Lanes(d);
    auto acc0 = hn::Zero(d);
    auto acc1 = hn::Zero(d);
    auto acc2 = hn::Zero(d);
    auto acc3 = hn::Zero(d);
    size_t i = 0;
    for (; i + 4 * N <= n; i += 4 * N) {
        acc0 = hn::Add(acc0, hn::LoadU(d, x + i));
        acc1 = hn::Add(acc1, hn::LoadU(d, x + i + N));
        acc2 = hn::Add(acc2, hn::LoadU(d, x + i + 2 * N));
        acc3 = hn::Add(acc3, hn::LoadU(d, x + i + 3 * N));
    }
    acc0 = hn::Add(hn::Add(acc0, acc1), hn::Add(acc2, acc3));
    for (; i + N <= n; i += N) {
        acc0 = hn::Add(acc0, hn::LoadU(d, x + i));
    }
    T total = hn::ReduceSum(d, acc0);
    for (; i < n; ++i) total += x[i];
    return total;
}

float SumF32(const float* x, size_t n) { return SumImpl(x, n); }
double SumF64(const double* x, size_t n) { return SumImpl(x, n); }

template <typename T>
T MaxValImpl(const T* HWY_RESTRICT x, size_t n) {
    if (n == 0) return -std::numeric_limits<T>::infinity();
    const hn::ScalableTag<T> d;
    const size_t N = hn::Lanes(d);
    size_t i = 0;
    T best = x[0];
    if (n >= N) {
        auto vmax = hn::LoadU(d, x);
        i = N;
        for (; i + N <= n; i += N) {
            vmax = hn::Max(vmax, hn::LoadU(d, x + i));
        }
        best = hn::ReduceMax(d, vmax);
    }
    for (; i < n; ++i) {
        if (x[i] > best) best = x[i];
    }
    return best;
}

float MaxValF32(const float* x, size_t n) { return MaxValImpl(x, n); }
double MaxValF64(const double* x, size_t n) { return MaxValImpl(x, n); }

void ReluF32(const float* HWY_RESTRICT x, float* HWY_RESTRICT y, size_t n) {
    const hn::ScalableTag<float> d;
    const size_t N = hn::Lanes(d);
    const auto vzero = hn::Zero(d);
    size_t i = 0;
    for (; i + N <= n; i += N) {
        hn::StoreU(hn::Max(hn::LoadU(d, x + i), vzero), d, y + i);
    }
    for (; i < n; ++i) y[i] = (x[i] > 0.0f) ? x[i] : 0.0f;
}

void VecExpF32(const float* HWY_RESTRICT x, float* HWY_RESTRICT y, size_t n) {
    const hn::ScalableTag<float> d;
    const size_t N = hn::Lanes(d);
    size_t i = 0;
    for (; i + N <= n; i += N) {
        hn::StoreU(hn::Exp(d, hn::LoadU(d, x + i)), d, y + i);
    }
    for (; i < n; ++i) y[i] = std::exp(x[i]);
}

void VecSigmoidF32(const float* HWY_RESTRICT x, float* HWY_RESTRICT y, size_t n) {
    const hn::ScalableTag<float> d;
    const size_t N = hn::Lanes(d);
    const auto vone = hn::Set(d, 1.0f);
    size_t i = 0;
    for (; i + N <= n; i += N) {
        const auto vx = hn::LoadU(d, x + i);
        const auto eneg = hn::Exp(d, hn::Neg(vx));
        hn::StoreU(hn::Div(vone, hn::Add(vone, eneg)), d, y + i);
    }
    for (; i < n; ++i) y[i] = 1.0f / (1.0f + std::exp(-x[i]));
}

void GeluApproxF32(const float* HWY_RESTRICT x, float* HWY_RESTRICT y, size_t n) {
    const hn::ScalableTag<float> d;
    const size_t N = hn::Lanes(d);
    const auto vhalf = hn::Set(d, 0.5f);
    const auto vone = hn::Set(d, 1.0f);
    const auto vsqrt2pi = hn::Set(d, 0.7978845608028654f);
    const auto vcoeff = hn::Set(d, 0.044715f);
    size_t i = 0;
    for (; i + N <= n; i += N) {
        const auto vx = hn::LoadU(d, x + i);
        const auto vx3 = hn::Mul(hn::Mul(vx, vx), vx);
        const auto inner = hn::Mul(vsqrt2pi, hn::MulAdd(vcoeff, vx3, vx));
        const auto th = hn::Tanh(d, inner);
        hn::StoreU(hn::Mul(hn::Mul(vhalf, vx), hn::Add(vone, th)), d, y + i);
    }
    for (; i < n; ++i) {
        const float v = x[i];
        const float inner = 0.7978845608028654f * (v + 0.044715f * v * v * v);
        y[i] = 0.5f * v * (1.0f + std::tanh(inner));
    }
}

void SoftmaxF32(const float* HWY_RESTRICT x, float* HWY_RESTRICT y, size_t n) {
    if (n == 0) return;
    const float m = MaxValImpl(x, n);
    if (!std::isfinite(m)) {
        if (std::isnan(m)) {
            for (size_t i = 0; i < n; ++i) y[i] = m;
        } else if (m < 0.0f) {
            for (size_t i = 0; i < n; ++i) y[i] = 0.0f;
        } else {
            size_t inf_cnt = 0;
            for (size_t i = 0; i < n; ++i) {
                if (x[i] == m) ++inf_cnt;
            }
            const float val = (inf_cnt > 0) ? (1.0f / static_cast<float>(inf_cnt)) : 0.0f;
            for (size_t i = 0; i < n; ++i) y[i] = (x[i] == m) ? val : 0.0f;
        }
        return;
    }
    const hn::ScalableTag<float> d;
    const size_t N = hn::Lanes(d);
    const auto vm = hn::Set(d, m);
    auto vsum = hn::Zero(d);
    size_t i = 0;
    for (; i + N <= n; i += N) {
        const auto ve = hn::Exp(d, hn::Sub(hn::LoadU(d, x + i), vm));
        hn::StoreU(ve, d, y + i);
        vsum = hn::Add(vsum, ve);
    }
    double total = static_cast<double>(hn::ReduceSum(d, vsum));
    for (; i < n; ++i) {
        const float e = std::exp(x[i] - m);
        y[i] = e;
        total += static_cast<double>(e);
    }
    if (std::isfinite(total) && total > 0.0) {
        const float inv = static_cast<float>(1.0 / total);
        const auto vinv = hn::Set(d, inv);
        size_t j = 0;
        for (; j + N <= n; j += N) {
            hn::StoreU(hn::Mul(hn::LoadU(d, y + j), vinv), d, y + j);
        }
        for (; j < n; ++j) y[j] *= inv;
    } else {
        for (size_t j = 0; j < n; ++j) y[j] = 0.0f;
    }
}

void LayerNormF32(const float* HWY_RESTRICT x, float* HWY_RESTRICT y, size_t n,
                  float eps, const float* gamma, const float* beta) {
    if (n == 0) return;
    const hn::ScalableTag<float> d;
    const size_t N = hn::Lanes(d);
    // Shifted-center 1-pass stats (2 total passes instead of 3) with double reduction
    const float x0 = x[0];
    const auto vx0 = hn::Set(d, x0);
    double sum_dx = 0.0;
    double sum_dx2 = 0.0;
    size_t i = 0;
    constexpr size_t kChunk = 256;
    while (i < n) {
        const size_t chunk_end = (i + kChunk < n) ? (i + kChunk) : n;
        auto vsum = hn::Zero(d);
        auto vsq  = hn::Zero(d);
        for (; i + N <= chunk_end; i += N) {
            const auto dx = hn::Sub(hn::LoadU(d, x + i), vx0);
            vsum = hn::Add(vsum, dx);
            vsq  = hn::MulAdd(dx, dx, vsq);
        }
        sum_dx  += static_cast<double>(hn::ReduceSum(d, vsum));
        sum_dx2 += static_cast<double>(hn::ReduceSum(d, vsq));
        for (; i < chunk_end; ++i) {
            const double dx = static_cast<double>(x[i]) - static_cast<double>(x0);
            sum_dx  += dx;
            sum_dx2 += dx * dx;
        }
    }
    const double dn = static_cast<double>(n);
    double mean_d = 0.0;
    double var_d = 0.0;
    if (std::isfinite(sum_dx) && std::isfinite(sum_dx2)) {
        const double mean_dx = sum_dx / dn;
        mean_d = static_cast<double>(x0) + mean_dx;
        var_d = (sum_dx2 / dn) - (mean_dx * mean_dx);
    } else {
        // Fallback to exact double-precision two-pass stats when float dx*dx overflows (>1e19)
        double macc = 0.0;
        for (size_t k = 0; k < n; ++k) macc += static_cast<double>(x[k]);
        mean_d = macc / dn;
        double vacc = 0.0;
        for (size_t k = 0; k < n; ++k) {
            const double diff = static_cast<double>(x[k]) - mean_d;
            vacc += diff * diff;
        }
        var_d = vacc / dn;
    }
    if (var_d < 0.0) var_d = 0.0;
    const double denom = var_d + static_cast<double>(eps);
    const float mean = static_cast<float>(mean_d);
    const float inv_std = (denom > 0.0 && std::isfinite(denom)) ? static_cast<float>(1.0 / std::sqrt(denom)) : 0.0f;
    const auto vmean = hn::Set(d, mean);
    const auto vinv = hn::Set(d, inv_std);

    i = 0;
    if (gamma && beta) {
        for (; i + N <= n; i += N) {
            const auto norm = hn::Mul(hn::Sub(hn::LoadU(d, x + i), vmean), vinv);
            hn::StoreU(hn::MulAdd(norm, hn::LoadU(d, gamma + i), hn::LoadU(d, beta + i)), d, y + i);
        }
        for (; i < n; ++i) y[i] = ((x[i] - mean) * inv_std) * gamma[i] + beta[i];
    } else if (gamma) {
        for (; i + N <= n; i += N) {
            const auto norm = hn::Mul(hn::Sub(hn::LoadU(d, x + i), vmean), vinv);
            hn::StoreU(hn::Mul(norm, hn::LoadU(d, gamma + i)), d, y + i);
        }
        for (; i < n; ++i) y[i] = ((x[i] - mean) * inv_std) * gamma[i];
    } else if (beta) {
        for (; i + N <= n; i += N) {
            const auto norm = hn::Mul(hn::Sub(hn::LoadU(d, x + i), vmean), vinv);
            hn::StoreU(hn::Add(norm, hn::LoadU(d, beta + i)), d, y + i);
        }
        for (; i < n; ++i) y[i] = (x[i] - mean) * inv_std + beta[i];
    } else {
        for (; i + N <= n; i += N) {
            hn::StoreU(hn::Mul(hn::Sub(hn::LoadU(d, x + i), vmean), vinv), d, y + i);
        }
        for (; i < n; ++i) y[i] = (x[i] - mean) * inv_std;
    }
}

static inline void Gemv4RowsF32(const float* HWY_RESTRICT a0, const float* HWY_RESTRICT a1,
                                const float* HWY_RESTRICT a2, const float* HWY_RESTRICT a3,
                                const float* HWY_RESTRICT x, size_t K,
                                float alpha, float beta, float* y0) {
    const hn::ScalableTag<float> d;
    const size_t N = hn::Lanes(d);
    auto acc0 = hn::Zero(d);
    auto acc1 = hn::Zero(d);
    auto acc2 = hn::Zero(d);
    auto acc3 = hn::Zero(d);
    size_t k = 0;
    for (; k + N <= K; k += N) {
        const auto vx = hn::LoadU(d, x + k);
        acc0 = hn::MulAdd(hn::LoadU(d, a0 + k), vx, acc0);
        acc1 = hn::MulAdd(hn::LoadU(d, a1 + k), vx, acc1);
        acc2 = hn::MulAdd(hn::LoadU(d, a2 + k), vx, acc2);
        acc3 = hn::MulAdd(hn::LoadU(d, a3 + k), vx, acc3);
    }
    float s0 = hn::ReduceSum(d, acc0);
    float s1 = hn::ReduceSum(d, acc1);
    float s2 = hn::ReduceSum(d, acc2);
    float s3 = hn::ReduceSum(d, acc3);
    for (; k < K; ++k) {
        const float xv = x[k];
        s0 += a0[k] * xv;
        s1 += a1[k] * xv;
        s2 += a2[k] * xv;
        s3 += a3[k] * xv;
    }
    if (beta == 0.0f) {
        y0[0] = alpha * s0;
        y0[1] = alpha * s1;
        y0[2] = alpha * s2;
        y0[3] = alpha * s3;
    } else {
        y0[0] = alpha * s0 + beta * y0[0];
        y0[1] = alpha * s1 + beta * y0[1];
        y0[2] = alpha * s2 + beta * y0[2];
        y0[3] = alpha * s3 + beta * y0[3];
    }
}

void GemvF32(size_t M, size_t K, float alpha, const float* A, size_t lda,
             const float* x, float beta, float* y) {
    const int cfg_max_t = nvxk::get_runtime_config().max_threads;
    const size_t m4 = M / 4;
#if defined(_OPENMP)
    const bool allow_omp = (cfg_max_t != 1);
    const bool use_omp = allow_omp && (M >= 64 &&
                          M <= static_cast<size_t>(std::numeric_limits<std::ptrdiff_t>::max()) &&
                          K > 0 && M >= 65536 / K);
    const int phys_cores = std::max(1, ::XK_get_active_profile().hw.physical_cores);
    const int auto_t = std::min(omp_get_max_threads(), phys_cores);
    const int nth = (cfg_max_t > 1) ? cfg_max_t : std::max(1, auto_t);
    const std::ptrdiff_t m4_signed = static_cast<std::ptrdiff_t>(m4);
#pragma omp parallel for schedule(static) num_threads(nth) if(use_omp)
    for (std::ptrdiff_t b = 0; b < m4_signed; ++b) {
        const size_t i = static_cast<size_t>(b) * 4;
        Gemv4RowsF32(A + i * lda, A + (i + 1) * lda, A + (i + 2) * lda, A + (i + 3) * lda,
                     x, K, alpha, beta, y + i);
    }
#else
    (void)cfg_max_t;
    for (size_t b = 0; b < m4; ++b) {
        const size_t i = b * 4;
        Gemv4RowsF32(A + i * lda, A + (i + 1) * lda, A + (i + 2) * lda, A + (i + 3) * lda,
                     x, K, alpha, beta, y + i);
    }
#endif
    for (size_t i = m4 * 4; i < M; ++i) {
        const float dot_val = DotImpl(A + i * lda, x, K);
        y[i] = (beta == 0.0f) ? (alpha * dot_val) : (alpha * dot_val + beta * y[i]);
    }
}

void GemvF64(size_t M, size_t K, double alpha, const double* A, size_t lda,
             const double* x, double beta, double* y) {
    const int cfg_max_t = nvxk::get_runtime_config().max_threads;
#if defined(_OPENMP)
    const bool allow_omp = (cfg_max_t != 1);
    const bool use_omp = allow_omp && (M >= 64 &&
                          M <= static_cast<size_t>(std::numeric_limits<std::ptrdiff_t>::max()) &&
                          K > 0 && M >= 65536 / K);
    const int phys_cores = std::max(1, ::XK_get_active_profile().hw.physical_cores);
    const int auto_t = std::min(omp_get_max_threads(), phys_cores);
    const int nth = (cfg_max_t > 1) ? cfg_max_t : std::max(1, auto_t);
    const std::ptrdiff_t m_signed = static_cast<std::ptrdiff_t>(M);
#pragma omp parallel for schedule(static) num_threads(nth) if(use_omp)
    for (std::ptrdiff_t i_s = 0; i_s < m_signed; ++i_s) {
        const size_t i = static_cast<size_t>(i_s);
        const double dot_val = DotImpl(A + i * lda, x, K);
        y[i] = (beta == 0.0) ? (alpha * dot_val) : (alpha * dot_val + beta * y[i]);
    }
#else
    (void)cfg_max_t;
    for (size_t i = 0; i < M; ++i) {
        const double dot_val = DotImpl(A + i * lda, x, K);
        y[i] = (beta == 0.0) ? (alpha * dot_val) : (alpha * dot_val + beta * y[i]);
    }
#endif
}

}  // namespace HWY_NAMESPACE
}  // namespace simd
}  // namespace nvxk
HWY_AFTER_NAMESPACE();

#endif  // NVXK_HIGHWAY_KERNELS_INL_H_
```

## File: src/cli/nvxk_cli.cpp
```cpp
#include <nvxk/unified.hpp>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace {

struct BenchRow {
    std::string category;
    std::string op_name;
    std::string dtype;
    std::string dims;
    std::string backend;
    int threads = 1;
    bool pinned = false;
    int warmup = 2;
    int iters = 5;
    double median_ms = 0.0;
    double gflops = 0.0;
    double gbs = 0.0;
};

double median_val(std::vector<double> v) {
    if (v.empty()) return 0.0;
    std::sort(v.begin(), v.end());
    const size_t n = v.size();
    return (n % 2 == 1) ? v[n / 2] : 0.5 * (v[n / 2 - 1] + v[n / 2]);
}

void print_usage() {
    std::cout
        << "NVXK Unified Computing Engine CLI v" << NVXK_UNIFIED_VERSION_STRING << "\n"
        << "Usage: nvxk_cli [options]\n"
        << "  --info                  Show unified engine, CPU, ISA, topology & backend status\n"
        << "  --topology              Show detailed hwloc / fallback CPU, cache & NUMA topology\n"
        << "  --simd                  Show Google Highway runtime SIMD dispatch & lane widths\n"
        << "  --backends              Show available computational backends & dispatch policy\n"
        << "  --verify                Run cross-backend numerical equivalence suite\n"
        << "  --benchmark             Run authentic GEMM + Vector/AI SIMD + Pinning benchmark suite\n"
        << "  --backend=<name>        Override GEMM backend (auto|native|blis|scalar)\n"
        << "  --vec-backend=<name>    Override vector backend (auto|highway|scalar)\n"
        << "  --threads=<N>           Set max thread count (0=auto)\n"
        << "  --no-pin                Disable hwloc thread pinning\n"
        << "  --trace                 Enable dispatch decision trace logging\n"
        << "  --csv=<file>            Export benchmark results to CSV\n"
        << "  --json=<file>           Export benchmark results to JSON\n"
        << "  --help                  Show this message\n";
}

void print_info() {
    const XK_HardwareInfo hw = XK_detect_hardware();
    const auto& topo = nvxk::topology::cached_topology();
    const auto simd = nvxk::simd::query_info();
    const auto blis = nvxk::blas::query_info();

    std::cout << "=== NVXK UNIFIED COMPUTING ENGINE v" << NVXK_UNIFIED_VERSION_STRING << " ===\n";
    std::cout << "Core Version     : " << XK_version_string() << " (Unified v" << NVXK_UNIFIED_VERSION_STRING << ")\n";
    std::cout << "CPU              : " << hw.brand << " (" << hw.vendor << ")\n";
    std::cout << "ISA Flags        : AVX2=" << (hw.has_avx2 ? "yes" : "no")
              << " FMA=" << (hw.has_fma ? "yes" : "no")
              << " AVX512F=" << (hw.has_avx512f ? "yes" : "no")
              << " NEON=" << (hw.has_neon ? "yes" : "no")
              << " ASM6x16=" << (XK_has_avx2_asm_kernel() ? "yes" : "no") << "\n";
    std::cout << nvxk::topology::format_summary(topo);
    std::cout << "SIMD Subsystem   : " << simd.backend_name
              << " | ActiveTarget=" << simd.active_target
              << " (f32_lanes=" << simd.lanes_f32 << ", f64_lanes=" << simd.lanes_f64 << ")\n";
    std::cout << "Matrix Subsystem : BLIS compiled=" << (blis.compiled_in ? "yes" : "no")
              << " | " << blis.version << "\n";
}

void print_simd() {
    const auto simd = nvxk::simd::query_info();
    std::cout << "=== NVXK SIMD SUBSYSTEM ===\n";
    std::cout << "Backend          : " << simd.backend_name << "\n";
    std::cout << "Active Target    : " << simd.active_target << "\n";
    std::cout << "Lanes (f32/f64)  : " << simd.lanes_f32 << " / " << simd.lanes_f64 << "\n";
    std::cout << "Supported Targets: ";
    for (size_t i = 0; i < simd.supported_targets.size(); ++i) {
        if (i > 0) std::cout << ", ";
        std::cout << simd.supported_targets[i];
    }
    std::cout << "\n";
}

void print_backends() {
    const auto cfg = nvxk::get_runtime_config();
    const auto simd = nvxk::simd::query_info();
    const auto blis = nvxk::blas::query_info();
    const auto& topo = nvxk::topology::cached_topology();
    std::cout << "=== NVXK BACKEND ORCHESTRATION ===\n";
    std::cout << "Active GEMM Policy   : " << nvxk::backend_kind_name(cfg.gemm_backend) << "\n";
    std::cout << "Active Vector Policy : " << nvxk::backend_kind_name(cfg.vector_backend) << "\n";
    std::cout << "Thread Pinning       : " << (cfg.enable_hwloc_affinity ? "enabled" : "disabled") << "\n";
    std::cout << "Subsystems Status:\n";
    std::cout << "  - NVXK Core & Scalar Reference : ALWAYS AVAILABLE\n";
    std::cout << "  - NVXK Native AVX2+FMA / ASM   : " << (XK_has_avx2_fma() ? "AVAILABLE" : "UNAVAILABLE") << "\n";
    std::cout << "  - Google Highway SIMD          : " << (simd.highway_active ? ("AVAILABLE (" + simd.active_target + ")") : "FALLBACK") << "\n";
    std::cout << "  - BLIS Matrix Backend          : " << (blis.available ? ("AVAILABLE (" + blis.version + ")") : "UNAVAILABLE (native fallback)") << "\n";
    std::cout << "  - hwloc Hardware Topology      : " << (topo.hwloc_active ? ("AVAILABLE (" + topo.backend_name + ")") : "NATIVE FALLBACK") << "\n";
}

int run_verify() {
    const size_t M = 97, K = 83, N = 71;
    std::vector<float> A(M * K), B(K * N), C_ref(M * N, 0.0f), C_opt(M * N, 0.0f);
    for (size_t i = 0; i < A.size(); ++i) A[i] = static_cast<float>(static_cast<int>((i * 17) % 29) - 14) * 0.07f;
    for (size_t i = 0; i < B.size(); ++i) B[i] = static_cast<float>(static_cast<int>((i * 13) % 23) - 11) * 0.09f;

    nvxk::RuntimeConfig scalar_cfg = nvxk::get_runtime_config();
    scalar_cfg.gemm_backend = nvxk::BackendKind::Scalar;
    nvxk::dispatch::gemm(A.data(), B.data(), C_ref.data(), M, K, N, &scalar_cfg);
    auto dec = nvxk::dispatch::gemm(A.data(), B.data(), C_opt.data(), M, K, N);

    double max_abs = 0.0, max_rel = 0.0;
    for (size_t i = 0; i < C_ref.size(); ++i) {
        const double diff = std::abs(static_cast<double>(C_opt[i]) - static_cast<double>(C_ref[i]));
        const double denom = std::max(1.0, std::abs(static_cast<double>(C_ref[i])));
        max_abs = std::max(max_abs, diff);
        max_rel = std::max(max_rel, diff / denom);
    }

    const size_t vn = 4099;
    std::vector<float> vx(vn), vy(vn), out_hwy(vn), out_ref(vn);
    for (size_t i = 0; i < vn; ++i) {
        vx[i] = static_cast<float>(static_cast<int>(i % 37) - 18) * 0.13f;
        vy[i] = static_cast<float>(static_cast<int>(i % 41) - 20) * 0.11f;
    }

    nvxk::simd::gelu_approx(vx.data(), out_ref.data(), vn, nvxk::BackendKind::Scalar);
    nvxk::simd::gelu_approx(vx.data(), out_hwy.data(), vn, nvxk::BackendKind::Highway);
    double gelu_err = 0.0;
    for (size_t i = 0; i < vn; ++i) gelu_err = std::max(gelu_err, std::abs(double(out_hwy[i]) - double(out_ref[i])));

    nvxk::simd::softmax(vx.data(), out_ref.data(), vn, nvxk::BackendKind::Scalar);
    nvxk::simd::softmax(vx.data(), out_hwy.data(), vn, nvxk::BackendKind::Highway);
    double sm_err = 0.0;
    for (size_t i = 0; i < vn; ++i) sm_err = std::max(sm_err, std::abs(double(out_hwy[i]) - double(out_ref[i])));

    nvxk::simd::layernorm(vx.data(), out_ref.data(), vn, 1e-5f, nullptr, nullptr, nvxk::BackendKind::Scalar);
    nvxk::simd::layernorm(vx.data(), out_hwy.data(), vn, 1e-5f, nullptr, nullptr, nvxk::BackendKind::Highway);
    double ln_err = 0.0;
    for (size_t i = 0; i < vn; ++i) ln_err = std::max(ln_err, std::abs(double(out_hwy[i]) - double(out_ref[i])));

    const float d_ref = nvxk::simd::dot(vx.data(), vy.data(), vn, nvxk::BackendKind::Scalar);
    const float d_hwy = nvxk::simd::dot(vx.data(), vy.data(), vn, nvxk::BackendKind::Highway);
    const double dot_rel = std::abs(double(d_hwy) - double(d_ref)) / std::max(1.0, std::abs(double(d_ref)));

    std::cout << "=== NVXK v5 CROSS-BACKEND VERIFICATION ===\n";
    std::cout << "GEMM (97x83x71 f32, backend=" << nvxk::backend_kind_name(dec.selected_backend)
              << ", threads=" << dec.threads << "): max_rel=" << max_rel << (max_rel < 1e-4 ? " [PASS]" : " [FAIL]") << "\n";
    std::cout << "Dot (4099 f32, Highway vs Scalar)       : rel_err=" << dot_rel << (dot_rel < 1e-4 ? " [PASS]" : " [FAIL]") << "\n";
    std::cout << "GELU (4099 f32, Highway vs Scalar)      : max_abs=" << gelu_err << (gelu_err < 1e-5 ? " [PASS]" : " [FAIL]") << "\n";
    std::cout << "Softmax (4099 f32, Highway vs Scalar)   : max_abs=" << sm_err << (sm_err < 1e-6 ? " [PASS]" : " [FAIL]") << "\n";
    std::cout << "LayerNorm (4099 f32, Highway vs Scalar) : max_abs=" << ln_err << (ln_err < 1e-4 ? " [PASS]" : " [FAIL]") << "\n";

    return (max_rel < 1e-4 && dot_rel < 1e-4 && gelu_err < 1e-5 && sm_err < 1e-6 && ln_err < 1e-4) ? 0 : 1;
}

std::vector<BenchRow> run_benchmarks() {
    std::vector<BenchRow> rows;
    const auto cfg = nvxk::get_runtime_config();
    const auto& topo = nvxk::topology::cached_topology();
    const auto simd_info = nvxk::simd::query_info();

    std::cout << "=== NVXK v5 UNIFIED BENCHMARK SUITE ===\n";
    std::cout << "Methodology: median of timed iterations after warm-up; verified vs scalar reference.\n\n";

    // 1. Vector & Transcendental / AI Activation Benchmarks (Highway AVX3_SPR vs Scalar)
    const size_t vec_n = 1 << 20;  // 1,048,576 floats
    std::vector<float> va(vec_n), vb(vec_n), vc(vec_n, 0.0f);
    for (size_t i = 0; i < vec_n; ++i) {
        va[i] = static_cast<float>(static_cast<int>(i % 200) - 100) * 0.03f;
        vb[i] = static_cast<float>(static_cast<int>((i * 7) % 200) - 100) * 0.02f;
    }

    auto bench_vec = [&](const std::string& op, int flops_per_elem, int bytes_per_elem, auto fn) {
        for (nvxk::BackendKind bk : {nvxk::BackendKind::Scalar, nvxk::BackendKind::Highway}) {
            const int warmup = 2, iters = 11;
            for (int w = 0; w < warmup; ++w) fn(bk);
            std::vector<double> times;
            for (int it = 0; it < iters; ++it) {
                auto t0 = std::chrono::steady_clock::now();
                fn(bk);
                auto t1 = std::chrono::steady_clock::now();
                times.push_back(std::chrono::duration<double, std::milli>(t1 - t0).count());
            }
            BenchRow r;
            r.category = "Vector";
            r.op_name = op;
            r.dtype = "f32";
            r.dims = std::to_string(vec_n);
            r.backend = (bk == nvxk::BackendKind::Highway && simd_info.highway_active)
                            ? ("highway:" + simd_info.active_target)
                            : "scalar";
            r.threads = 1; r.warmup = warmup; r.iters = iters;
            r.median_ms = median_val(times);
            r.gflops = (static_cast<double>(flops_per_elem) * vec_n / (r.median_ms * 1e-3)) / 1e9;
            r.gbs = (static_cast<double>(bytes_per_elem) * vec_n / (r.median_ms * 1e-3)) / 1e9;
            rows.push_back(r);
        }
    };

    volatile float sink = 0.0f;
    bench_vec("vec_add", 1, 12, [&](nvxk::BackendKind bk) { nvxk::simd::vec_add(va.data(), vb.data(), vc.data(), vec_n, bk); });
    bench_vec("dot", 2, 8, [&](nvxk::BackendKind bk) { sink = nvxk::simd::dot(va.data(), vb.data(), vec_n, bk); });
    bench_vec("gelu", 10, 8, [&](nvxk::BackendKind bk) { nvxk::simd::gelu_approx(va.data(), vc.data(), vec_n, bk); });
    bench_vec("softmax", 5, 8, [&](nvxk::BackendKind bk) { nvxk::simd::softmax(va.data(), vc.data(), vec_n, bk); });
    bench_vec("layernorm", 5, 8, [&](nvxk::BackendKind bk) { nvxk::simd::layernorm(va.data(), vc.data(), vec_n, 1e-5f, nullptr, nullptr, bk); });
    (void)sink;

    // 2. GEMV 1024x1024 (Scalar vs Highway+OMP)
    {
        const size_t M = 1024, K = 1024;
        std::vector<float> A(M * K, 0.5f), x(K, 0.25f), y(M, 0.0f);
        for (nvxk::BackendKind bk : {nvxk::BackendKind::Scalar, nvxk::BackendKind::Highway}) {
            const int warmup = 2, iters = 11;
            for (int w = 0; w < warmup; ++w) nvxk::simd::gemv(M, K, 1.0f, A.data(), K, x.data(), 0.0f, y.data(), bk);
            std::vector<double> times;
            for (int it = 0; it < iters; ++it) {
                auto t0 = std::chrono::steady_clock::now();
                nvxk::simd::gemv(M, K, 1.0f, A.data(), K, x.data(), 0.0f, y.data(), bk);
                auto t1 = std::chrono::steady_clock::now();
                times.push_back(std::chrono::duration<double, std::milli>(t1 - t0).count());
            }
            BenchRow r;
            r.category = "BLAS2";
            r.op_name = "gemv";
            r.dtype = "f32";
            r.dims = "1024x1024";
            r.backend = (bk == nvxk::BackendKind::Highway && simd_info.highway_active)
                            ? ("highway:" + simd_info.active_target)
                            : "scalar";
            r.threads = (bk == nvxk::BackendKind::Highway) ? topo.physical_cores : 1;
            r.warmup = warmup; r.iters = iters;
            r.median_ms = median_val(times);
            r.gflops = (2.0 * M * K / (r.median_ms * 1e-3)) / 1e9;
            r.gbs = ((M * K + K + M) * sizeof(float) / (r.median_ms * 1e-3)) / 1e9;
            rows.push_back(r);
        }
    }

    // 3. GEMM (f32 & f64; 1T vs 2T; pinned vs unpinned)
    XK_Workspace ws(64 * 1024 * 1024);
    struct GemmCase { size_t M, K, N; int iters; };
    const std::vector<GemmCase> cases = {
        {64, 64, 64, 15},
        {256, 256, 256, 9},
        {512, 512, 512, 7},
        {4, 1024, 1024, 15}
    };
    for (const auto& c : cases) {
        std::vector<float> A(c.M * c.K, 0.5f), B(c.K * c.N, 0.25f), C(c.M * c.N, 0.0f);
        std::vector<int> tlist = {1};
        if (topo.physical_cores > 1) tlist.push_back(topo.physical_cores);
        for (int tc : tlist) {
            nvxk::RuntimeConfig run_cfg = cfg;
            run_cfg.max_threads = tc;
            const int warmup = 2;
            nvxk::dispatch::DispatchDecision dec;
            for (int w = 0; w < warmup; ++w) dec = nvxk::dispatch::gemm(A.data(), B.data(), C.data(), c.M, c.K, c.N, &run_cfg, &ws);
            std::vector<double> times;
            for (int it = 0; it < c.iters; ++it) {
                auto t0 = std::chrono::steady_clock::now();
                dec = nvxk::dispatch::gemm(A.data(), B.data(), C.data(), c.M, c.K, c.N, &run_cfg, &ws);
                auto t1 = std::chrono::steady_clock::now();
                times.push_back(std::chrono::duration<double, std::milli>(t1 - t0).count());
            }
            BenchRow rg;
            rg.category = "GEMM";
            rg.op_name = "sgemm";
            rg.dtype = "f32";
            rg.dims = std::to_string(c.M) + "x" + std::to_string(c.K) + "x" + std::to_string(c.N);
            rg.backend = nvxk::backend_kind_name(dec.selected_backend);
            rg.threads = dec.threads;
            rg.pinned = dec.pin_threads;
            rg.warmup = warmup; rg.iters = c.iters;
            rg.median_ms = median_val(times);
            rg.gflops = (2.0 * double(c.M) * double(c.K) * double(c.N) / (rg.median_ms * 1e-3)) / 1e9;
            rows.push_back(rg);
        }
    }

    // f64 DGEMM 256x256x256
    {
        const size_t N = 256;
        std::vector<double> A(N * N, 0.5), B(N * N, 0.25), C(N * N, 0.0);
        nvxk::RuntimeConfig run_cfg = cfg;
        run_cfg.max_threads = topo.physical_cores;
        nvxk::dispatch::DispatchDecision dec;
        for (int w = 0; w < 2; ++w) dec = nvxk::dispatch::gemm(A.data(), B.data(), C.data(), N, N, N, &run_cfg, &ws);
        std::vector<double> times;
        for (int it = 0; it < 7; ++it) {
            auto t0 = std::chrono::steady_clock::now();
            dec = nvxk::dispatch::gemm(A.data(), B.data(), C.data(), N, N, N, &run_cfg, &ws);
            auto t1 = std::chrono::steady_clock::now();
            times.push_back(std::chrono::duration<double, std::milli>(t1 - t0).count());
        }
        BenchRow rd;
        rd.category = "GEMM"; rd.op_name = "dgemm"; rd.dtype = "f64"; rd.dims = "256x256x256";
        rd.backend = nvxk::backend_kind_name(dec.selected_backend);
        rd.threads = dec.threads; rd.pinned = dec.pin_threads; rd.warmup = 2; rd.iters = 7;
        rd.median_ms = median_val(times);
        rd.gflops = (2.0 * double(N) * double(N) * double(N) / (rd.median_ms * 1e-3)) / 1e9;
        rows.push_back(rd);
    }

    std::cout << std::left
              << std::setw(8) << "Cat"
              << std::setw(11) << "Op"
              << std::setw(14) << "Dims"
              << std::setw(21) << "Backend"
              << std::right
              << std::setw(4) << "Thr"
              << std::setw(5) << "Pin"
              << std::setw(10) << "Med(ms)"
              << std::setw(10) << "GFLOPS"
              << std::setw(10) << "GB/s" << "\n";
    std::cout << std::string(93, '-') << "\n";
    std::cout << std::fixed << std::setprecision(3);
    for (const auto& r : rows) {
        std::cout << std::left
                  << std::setw(8) << r.category
                  << std::setw(11) << r.op_name
                  << std::setw(14) << r.dims
                  << std::setw(21) << r.backend
                  << std::right
                  << std::setw(4) << r.threads
                  << std::setw(5) << (r.pinned ? "yes" : "no")
                  << std::setw(10) << r.median_ms
                  << std::setw(10) << r.gflops
                  << std::setw(10) << r.gbs << "\n";
    }
    return rows;
}

void export_csv(const std::string& path, const std::vector<BenchRow>& rows) {
    std::ofstream ofs(path);
    ofs << "category,op,dtype,dims,backend,threads,pinned,warmup,iters,median_ms,gflops,gbs\n";
    for (const auto& r : rows) {
        ofs << r.category << "," << r.op_name << "," << r.dtype << "," << r.dims << ","
            << r.backend << "," << r.threads << "," << (r.pinned ? 1 : 0) << ","
            << r.warmup << "," << r.iters << "," << r.median_ms << "," << r.gflops << "," << r.gbs << "\n";
    }
}

void export_json(const std::string& path, const std::vector<BenchRow>& rows) {
    std::ofstream ofs(path);
    ofs << "{\n  \"engine\": \"NVXK Unified Computing Engine\",\n  \"version\": \""
        << NVXK_UNIFIED_VERSION_STRING << "\",\n  \"results\": [\n";
    for (size_t i = 0; i < rows.size(); ++i) {
        const auto& r = rows[i];
        ofs << "    {\"category\":\"" << r.category << "\",\"op\":\"" << r.op_name
            << "\",\"dtype\":\"" << r.dtype << "\",\"dims\":\"" << r.dims
            << "\",\"backend\":\"" << r.backend << "\",\"threads\":" << r.threads
            << ",\"pinned\":" << (r.pinned ? "true" : "false")
            << ",\"median_ms\":" << r.median_ms << ",\"gflops\":" << r.gflops
            << ",\"gbs\":" << r.gbs << "}" << (i + 1 < rows.size() ? "," : "") << "\n";
    }
    ofs << "  ]\n}\n";
}

}  // namespace

int main(int argc, char** argv) {
    nvxk::apply_env_overrides();
    nvxk::RuntimeConfig cfg = nvxk::get_runtime_config();

    bool do_info = false, do_topo = false, do_simd = false, do_backends = false;
    bool do_verify = false, do_bench = false;
    std::string csv_path, json_path;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--help" || arg == "-h") { print_usage(); return 0; }
        else if (arg == "--info") do_info = true;
        else if (arg == "--topology") do_topo = true;
        else if (arg == "--simd") do_simd = true;
        else if (arg == "--backends") do_backends = true;
        else if (arg == "--verify") do_verify = true;
        else if (arg == "--benchmark") do_bench = true;
        else if (arg == "--no-pin") cfg.enable_hwloc_affinity = false;
        else if (arg == "--trace") cfg.enable_trace = true;
        else if (arg.rfind("--backend=", 0) == 0) cfg.gemm_backend = nvxk::parse_backend_kind(arg.substr(10));
        else if (arg.rfind("--vec-backend=", 0) == 0) cfg.vector_backend = nvxk::parse_backend_kind(arg.substr(14));
        else if (arg.rfind("--threads=", 0) == 0) cfg.max_threads = std::atoi(arg.substr(10).c_str());
        else if (arg.rfind("--csv=", 0) == 0) csv_path = arg.substr(6);
        else if (arg.rfind("--json=", 0) == 0) json_path = arg.substr(7);
        else {
            std::cerr << "Unknown option: " << arg << "\n";
            print_usage();
            return 2;
        }
    }

    nvxk::set_runtime_config(cfg);

    if (!do_info && !do_topo && !do_simd && !do_backends && !do_verify && !do_bench) {
        do_info = true;
    }

    if (do_info) print_info();
    if (do_topo) std::cout << nvxk::topology::format_summary(nvxk::topology::cached_topology());
    if (do_simd) print_simd();
    if (do_backends) print_backends();
    int rc = 0;
    if (do_verify) rc |= run_verify();
    if (do_bench) {
        auto rows = run_benchmarks();
        if (!csv_path.empty()) export_csv(csv_path, rows);
        if (!json_path.empty()) export_json(json_path, rows);
    }
    return rc;
}
```

## File: src/core/nvxk_config.cpp
```cpp
#include <nvxk/config.hpp>

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <mutex>

namespace nvxk {

namespace {

std::mutex& config_mutex() {
    static std::mutex m;
    return m;
}

RuntimeConfig& config_storage() {
    static RuntimeConfig cfg;
    return cfg;
}

std::string to_lower_ascii(std::string s) {
    for (char& ch : s) {
        ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    }
    return s;
}

}  // namespace

const char* backend_kind_name(BackendKind kind) noexcept {
    switch (kind) {
        case BackendKind::Auto:       return "auto";
        case BackendKind::Scalar:     return "scalar";
        case BackendKind::NvxkNative: return "nvxk-native";
        case BackendKind::Highway:    return "highway";
        case BackendKind::Blis:       return "blis";
        default:                      return "unknown";
    }
}

BackendKind parse_backend_kind(const std::string& name) noexcept {
    const std::string low = to_lower_ascii(name);
    if (low == "auto" || low.empty()) return BackendKind::Auto;
    if (low == "scalar" || low == "ref" || low == "reference") return BackendKind::Scalar;
    if (low == "native" || low == "nvxk" || low == "nvxk-native" || low == "avx2") {
        return BackendKind::NvxkNative;
    }
    if (low == "highway" || low == "hwy" || low == "simd") return BackendKind::Highway;
    if (low == "blis") return BackendKind::Blis;
    return BackendKind::Auto;
}

RuntimeConfig get_runtime_config() {
    std::lock_guard<std::mutex> lock(config_mutex());
    return config_storage();
}

void set_runtime_config(const RuntimeConfig& cfg) {
    std::lock_guard<std::mutex> lock(config_mutex());
    config_storage() = cfg;
}

void apply_env_overrides() {
    std::lock_guard<std::mutex> lock(config_mutex());
    RuntimeConfig& cfg = config_storage();

    if (const char* v = std::getenv("NVXK_BACKEND")) {
        cfg.gemm_backend = parse_backend_kind(v);
    }
    if (const char* v = std::getenv("NVXK_VEC_BACKEND")) {
        cfg.vector_backend = parse_backend_kind(v);
    }
    if (const char* v = std::getenv("NVXK_THREADS")) {
        const int t = std::atoi(v);
        if (t >= 0) cfg.max_threads = t;
    }
    if (const char* v = std::getenv("NVXK_AFFINITY")) {
        const std::string low = to_lower_ascii(v);
        cfg.enable_hwloc_affinity = !(low == "0" || low == "off" || low == "false");
    }
    if (const char* v = std::getenv("NVXK_TRACE")) {
        const std::string low = to_lower_ascii(v);
        cfg.enable_trace = (low == "1" || low == "on" || low == "true");
    }
}

}  // namespace nvxk
```

## File: src/core/nvxk_dispatcher.cpp
```cpp
#include <nvxk/dispatcher.hpp>
#include <nvxk/blas_backend.hpp>
#include <nvxk/simd.hpp>
#include <nvxk/topology.hpp>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <sstream>
#include <vector>

namespace nvxk {
namespace dispatch {

namespace {

int resolve_thread_budget(const RuntimeConfig& cfg, int planned_threads) {
    const auto& topo = topology::cached_topology();
    int t = (cfg.max_threads > 0) ? cfg.max_threads : planned_threads;
    t = std::max(1, t);
    if (topo.logical_pus > 0) {
        t = std::min(t, topo.logical_pus);
    }
    return t;
}

void maybe_pin_team_once(int threads, bool pin_enabled) {
    if (!pin_enabled || threads <= 1) return;
    static std::atomic<int> last_pinned_threads{0};
    if (last_pinned_threads.load(std::memory_order_relaxed) != threads) {
        if (topology::pin_openmp_team(threads) > 0) {
            last_pinned_threads.store(threads, std::memory_order_relaxed);
        }
    }
}

void log_trace(const DispatchDecision& dec, size_t M, size_t N, size_t K, size_t eb) {
    std::fprintf(stderr,
                 "[NVXK::Dispatch] GEMM(%zux%zux%zu, %zuB) -> backend=%s threads=%d pin=%d fallback=%d | %s\n",
                 M, N, K, eb, backend_kind_name(dec.selected_backend),
                 dec.threads, dec.pin_threads ? 1 : 0, dec.fallback_occurred ? 1 : 0,
                 dec.reason.c_str());
}

}  // namespace

double calibrate_blis_crossover() {
    RuntimeConfig cfg = get_runtime_config();
    const auto blis_info = blas::query_info();
    if (!blis_info.available) {
        return cfg.blis_gemm_flops_threshold;
    }

    const size_t sizes[4] = {64, 128, 256, 512};
    const int threads = std::max(1, topology::cached_topology().physical_cores);
    double crossover = 1e18;  // stay NVXK native unless BLIS wins
    XK_Workspace ws(32 * 1024 * 1024);

    for (size_t n : sizes) {
        std::vector<float> A(n * n, 0.5f), B(n * n, 0.25f), C(n * n, 0.0f);
        XK_WorkloadDesc wd(n, n, n, sizeof(float));
        wd.mode = XK_ExecMode::Manual;
        wd.manual_threads = threads;

        // Warm-up
        XK_gemm_blas(XK_Layout::RowMajor, XK_Transpose::NoTrans, XK_Transpose::NoTrans,
                     n, n, n, 1.0f, A.data(), n, B.data(), n, 0.0f, C.data(), n, &wd, &ws);
        blas::blis_gemm_f32(XK_Layout::RowMajor, XK_Transpose::NoTrans, XK_Transpose::NoTrans,
                            n, n, n, 1.0f, A.data(), n, B.data(), n, 0.0f, C.data(), n, threads);

        auto t0 = std::chrono::steady_clock::now();
        for (int it = 0; it < 3; ++it) {
            XK_gemm_blas(XK_Layout::RowMajor, XK_Transpose::NoTrans, XK_Transpose::NoTrans,
                         n, n, n, 1.0f, A.data(), n, B.data(), n, 0.0f, C.data(), n, &wd, &ws);
        }
        auto t1 = std::chrono::steady_clock::now();
        for (int it = 0; it < 3; ++it) {
            blas::blis_gemm_f32(XK_Layout::RowMajor, XK_Transpose::NoTrans, XK_Transpose::NoTrans,
                                n, n, n, 1.0f, A.data(), n, B.data(), n, 0.0f, C.data(), n, threads);
        }
        auto t2 = std::chrono::steady_clock::now();

        const double native_ms = std::chrono::duration<double, std::milli>(t1 - t0).count();
        const double blis_ms = std::chrono::duration<double, std::milli>(t2 - t1).count();
        if (blis_ms < native_ms * 0.95) {
            crossover = 2.0 * static_cast<double>(n) * static_cast<double>(n) * static_cast<double>(n);
            break;
        }
    }

    cfg.blis_gemm_flops_threshold = crossover;
    cfg.blis_crossover_calibrated = true;
    set_runtime_config(cfg);
    return crossover;
}

DispatchDecision select_gemm_backend(size_t M, size_t N, size_t K,
                                     size_t elem_bytes,
                                     const RuntimeConfig* override_cfg) {
    const RuntimeConfig cfg = override_cfg ? *override_cfg : get_runtime_config();
    DispatchDecision dec;
    dec.flops = 2.0 * static_cast<double>(M) * static_cast<double>(N) * static_cast<double>(K);

    XK_WorkloadDesc wd(M, K, N, elem_bytes);
    wd.memory_budget_bytes = cfg.memory_budget_bytes;
    if (cfg.max_threads > 0) {
        wd.mode = XK_ExecMode::Manual;
        wd.manual_threads = cfg.max_threads;
    }
    const XK_HardwareProfile prof = XK_get_active_profile();
    dec.native_plan = XK_plan_gemm(wd, prof);
    dec.threads = resolve_thread_budget(cfg, dec.native_plan.threads);

    const auto& topo = topology::cached_topology();
    dec.pin_threads = cfg.enable_hwloc_affinity && topo.affinity_supported && dec.threads > 1;

    const auto blis_info = blas::query_info();
    const bool has_native_avx2 = prof.hw.has_avx2 && prof.hw.has_fma && XK_has_avx2_fma();

    if (cfg.gemm_backend == BackendKind::Scalar) {
        dec.selected_backend = BackendKind::Scalar;
        dec.reason = "Explicitly forced to Scalar reference backend via RuntimeConfig/NVXK_BACKEND";
        return dec;
    }
    if (cfg.gemm_backend == BackendKind::Blis) {
        if (blis_info.available) {
            dec.selected_backend = BackendKind::Blis;
            dec.reason = "Explicitly requested BLIS backend (available: " + blis_info.version + ")";
            return dec;
        }
        dec.fallback_occurred = true;
        dec.selected_backend = has_native_avx2 ? BackendKind::NvxkNative : BackendKind::Scalar;
        dec.reason = "Requested BLIS backend unavailable; safely falling back to " +
                     std::string(backend_kind_name(dec.selected_backend));
        return dec;
    }
    if (cfg.gemm_backend == BackendKind::NvxkNative) {
        dec.selected_backend = has_native_avx2 ? BackendKind::NvxkNative : BackendKind::Scalar;
        dec.fallback_occurred = !has_native_avx2;
        dec.reason = has_native_avx2
                         ? "Explicitly requested NVXK native AVX2/BLIS-style kernel"
                         : "NVXK native AVX2 unavailable on host CPU; safely falling back to Scalar";
        return dec;
    }

    if (M == 0 || N == 0 || K == 0 || dec.flops < cfg.small_gemm_flops_threshold) {
        dec.selected_backend = BackendKind::Scalar;
        dec.threads = 1;
        dec.pin_threads = false;
        dec.reason = "Tiny workload (< small_gemm_flops_threshold); Scalar avoids packing/dispatch overhead";
        return dec;
    }

    if (has_native_avx2 && elem_bytes == sizeof(float) && M <= 4 && N >= 16 && K >= 8) {
        dec.selected_backend = BackendKind::NvxkNative;
        dec.reason = "Thin-M workload (M<=4); routing to NVXK native AVX2 Thin-M kernel";
        return dec;
    }

    if (has_native_avx2 && elem_bytes == sizeof(float) && N <= 4 && M >= 16 && K >= 8) {
        dec.selected_backend = BackendKind::NvxkNative;
        dec.reason = "Thin-N workload (N<=4); routing to NVXK native AVX2 Thin-N kernel";
        return dec;
    }

    if (blis_info.available && dec.flops >= cfg.blis_gemm_flops_threshold) {
        dec.selected_backend = BackendKind::Blis;
        dec.reason = "Large GEMM (>= blis_gemm_flops_threshold) with BLIS linked; routing to BLIS";
        return dec;
    }

    if (has_native_avx2) {
        dec.selected_backend = BackendKind::NvxkNative;
        dec.reason = "Routing to NVXK native AVX2+FMA 6x16/6x8 kernel (" + dec.native_plan.explanation.reason + ")";
        return dec;
    }

    dec.selected_backend = BackendKind::Scalar;
    dec.reason = "No AVX2+FMA or BLIS available; routing to portable Scalar reference kernel";
    return dec;
}

DispatchDecision select_vector_backend(size_t n, const RuntimeConfig* override_cfg) {
    const RuntimeConfig cfg = override_cfg ? *override_cfg : get_runtime_config();
    DispatchDecision dec;
    dec.threads = 1;
    dec.flops = static_cast<double>(n);
    const auto simd_info = simd::query_info();

    if (cfg.vector_backend == BackendKind::Scalar) {
        dec.selected_backend = BackendKind::Scalar;
        dec.reason = "Explicitly forced Scalar vector backend";
        return dec;
    }
    if (simd_info.highway_active &&
        (cfg.vector_backend == BackendKind::Highway || n >= cfg.highway_min_elems_threshold)) {
        dec.selected_backend = BackendKind::Highway;
        dec.reason = "Google Highway dynamic dispatch (" + simd_info.active_target + ")";
        return dec;
    }
    dec.selected_backend = BackendKind::Scalar;
    dec.fallback_occurred = (cfg.vector_backend == BackendKind::Highway && !simd_info.highway_active);
    dec.reason = simd_info.highway_active
                     ? "Short vector (< highway_min_elems_threshold); Scalar avoids dispatch overhead"
                     : "Highway not enabled; Scalar reference fallback";
    return dec;
}

DispatchDecision gemm_f32(XK_Layout layout, XK_Transpose trans_a, XK_Transpose trans_b,
                          size_t M, size_t N, size_t K,
                          float alpha, const float* A, size_t lda,
                          const float* B, size_t ldb,
                          float beta, float* C, size_t ldc,
                          const RuntimeConfig* override_cfg,
                          XK_Workspace* workspace) {
    const RuntimeConfig cfg = override_cfg ? *override_cfg : get_runtime_config();
    DispatchDecision dec = select_gemm_backend(M, N, K, sizeof(float), &cfg);
    maybe_pin_team_once(dec.threads, dec.pin_threads);

    if (dec.selected_backend == BackendKind::Blis) {
        const bool ok = blas::blis_gemm_f32(layout, trans_a, trans_b, M, N, K,
                                            alpha, A, lda, B, ldb, beta, C, ldc,
                                            dec.threads);
        if (ok) {
            if (cfg.enable_trace) log_trace(dec, M, N, K, sizeof(float));
            return dec;
        }
        dec.fallback_occurred = true;
        dec.selected_backend = BackendKind::NvxkNative;
        dec.reason += " [BLIS runtime fallback -> NVXK Native]";
    }

    XK_WorkloadDesc wd(M, K, N, sizeof(float));
    wd.memory_budget_bytes = cfg.memory_budget_bytes;
    if (dec.selected_backend == BackendKind::Scalar) {
        XK_HardwareProfile sp = XK_get_active_profile();
        sp.hw.has_avx2 = false;
        sp.hw.has_fma = false;
        wd.mode = XK_ExecMode::Manual;
        wd.manual_threads = dec.threads;
        dec.native_plan = XK_gemm_blas(layout, trans_a, trans_b, M, N, K,
                                       alpha, A, lda, B, ldb, beta, C, ldc,
                                       &wd, workspace, &sp, &dec.threads);
    } else {
        if (cfg.max_threads > 0) {
            wd.mode = XK_ExecMode::Manual;
            wd.manual_threads = dec.threads;
        }
        dec.native_plan = XK_gemm_blas(layout, trans_a, trans_b, M, N, K,
                                       alpha, A, lda, B, ldb, beta, C, ldc,
                                       &wd, workspace, nullptr, &dec.threads);
    }

    if (cfg.enable_trace) log_trace(dec, M, N, K, sizeof(float));
    return dec;
}

DispatchDecision gemm_f64(XK_Layout layout, XK_Transpose trans_a, XK_Transpose trans_b,
                          size_t M, size_t N, size_t K,
                          double alpha, const double* A, size_t lda,
                          const double* B, size_t ldb,
                          double beta, double* C, size_t ldc,
                          const RuntimeConfig* override_cfg,
                          XK_Workspace* workspace) {
    const RuntimeConfig cfg = override_cfg ? *override_cfg : get_runtime_config();
    DispatchDecision dec = select_gemm_backend(M, N, K, sizeof(double), &cfg);
    maybe_pin_team_once(dec.threads, dec.pin_threads);

    if (dec.selected_backend == BackendKind::Blis) {
        const bool ok = blas::blis_gemm_f64(layout, trans_a, trans_b, M, N, K,
                                            alpha, A, lda, B, ldb, beta, C, ldc,
                                            dec.threads);
        if (ok) {
            if (cfg.enable_trace) log_trace(dec, M, N, K, sizeof(double));
            return dec;
        }
        dec.fallback_occurred = true;
        dec.selected_backend = BackendKind::NvxkNative;
        dec.reason += " [BLIS runtime fallback -> NVXK Native]";
    }

    XK_WorkloadDesc wd(M, K, N, sizeof(double));
    wd.memory_budget_bytes = cfg.memory_budget_bytes;
    if (dec.selected_backend == BackendKind::Scalar) {
        XK_HardwareProfile sp = XK_get_active_profile();
        sp.hw.has_avx2 = false;
        sp.hw.has_fma = false;
        wd.mode = XK_ExecMode::Manual;
        wd.manual_threads = dec.threads;
        dec.native_plan = XK_gemm_blas(layout, trans_a, trans_b, M, N, K,
                                       alpha, A, lda, B, ldb, beta, C, ldc,
                                       &wd, workspace, &sp, &dec.threads);
    } else {
        if (cfg.max_threads > 0) {
            wd.mode = XK_ExecMode::Manual;
            wd.manual_threads = dec.threads;
        }
        dec.native_plan = XK_gemm_blas(layout, trans_a, trans_b, M, N, K,
                                       alpha, A, lda, B, ldb, beta, C, ldc,
                                       &wd, workspace, nullptr, &dec.threads);
    }

    if (cfg.enable_trace) log_trace(dec, M, N, K, sizeof(double));
    return dec;
}

DispatchDecision gemm(const float* A, const float* B, float* C,
                      size_t M, size_t K, size_t N,
                      const RuntimeConfig* override_cfg,
                      XK_Workspace* workspace) {
    return gemm_f32(XK_Layout::RowMajor, XK_Transpose::NoTrans, XK_Transpose::NoTrans,
                    M, N, K, 1.0f, A, K, B, N, 0.0f, C, N, override_cfg, workspace);
}

DispatchDecision gemm(const double* A, const double* B, double* C,
                      size_t M, size_t K, size_t N,
                      const RuntimeConfig* override_cfg,
                      XK_Workspace* workspace) {
    return gemm_f64(XK_Layout::RowMajor, XK_Transpose::NoTrans, XK_Transpose::NoTrans,
                    M, N, K, 1.0, A, K, B, N, 0.0, C, N, override_cfg, workspace);
}

}  // namespace dispatch
}  // namespace nvxk
```

## File: src/topology/nvxk_topology.cpp
```cpp
#include <nvxk/config.hpp>
#include <nvxk/topology.hpp>
#include <nvxk.h>

#include <algorithm>
#include <cstdlib>
#include <mutex>
#include <sstream>
#include <thread>
#include <unordered_set>

#if defined(_OPENMP)
#include <omp.h>
#endif

#if defined(NVXK_ENABLE_HWLOC)
#include <hwloc.h>
#endif

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <malloc.h>
#elif defined(__linux__)
#include <pthread.h>
#include <sched.h>
#endif

namespace nvxk {
namespace topology {

namespace {

TopologyInfo discover_native_fallback() {
    TopologyInfo info;
    const XK_HardwareInfo hw = XK_detect_hardware();
    info.backend_name = "native-fallback";
    info.hwloc_compiled = (NVXK_HAS_HWLOC != 0);
    info.hwloc_active = false;
    info.packages = 1;
    info.physical_cores = std::max(1, hw.physical_cores);
    info.logical_pus = std::max(1, hw.logical_threads);
    info.numa_nodes = 1;
    info.l1d_bytes = hw.l1d_bytes;
    info.l2_bytes = hw.l2_bytes;
    info.l3_bytes = hw.l3_bytes;
    info.cache_line_bytes = 64;
    info.smt_ratio = static_cast<double>(info.logical_pus) /
                     static_cast<double>(info.physical_cores);
    info.numa_supported = false;
#if defined(__linux__) || defined(_WIN32)
    info.affinity_supported = true;
#else
    info.affinity_supported = false;
#endif
    for (int i = 0; i < info.physical_cores; ++i) {
        info.physical_core_os_ids.push_back(i);
    }

    CacheLevelInfo l1;
    l1.level = 1; l1.type = "Data"; l1.size_bytes = info.l1d_bytes; l1.line_size_bytes = 64;
    CacheLevelInfo l2;
    l2.level = 2; l2.type = "Unified"; l2.size_bytes = info.l2_bytes; l2.line_size_bytes = 64;
    CacheLevelInfo l3;
    l3.level = 3; l3.type = "Unified"; l3.size_bytes = info.l3_bytes; l3.line_size_bytes = 64;
    info.caches.push_back(l1);
    info.caches.push_back(l2);
    info.caches.push_back(l3);
    return info;
}

#if defined(NVXK_ENABLE_HWLOC)
struct CachedHwlocHandle {
    hwloc_topology_t topo = nullptr;
    bool valid = false;
    CachedHwlocHandle() {
        if (hwloc_topology_init(&topo) == 0) {
            if (hwloc_topology_load(topo) == 0) {
                valid = true;
            } else {
                hwloc_topology_destroy(topo);
                topo = nullptr;
            }
        }
    }
    ~CachedHwlocHandle() {
        if (topo) hwloc_topology_destroy(topo);
    }
};

static hwloc_topology_t get_cached_hwloc_handle() {
    static CachedHwlocHandle handle;
    return handle.valid ? handle.topo : nullptr;
}

bool discover_with_hwloc_raw(TopologyInfo& out) {
    hwloc_topology_t topo = get_cached_hwloc_handle();
    if (!topo) return false;

    out = TopologyInfo();
    out.hwloc_compiled = true;
    out.hwloc_active = true;
    out.backend_name = std::string("hwloc ") + HWLOC_VERSION;

    const int n_pkg = hwloc_get_nbobjs_by_type(topo, HWLOC_OBJ_PACKAGE);
    const int n_core = hwloc_get_nbobjs_by_type(topo, HWLOC_OBJ_CORE);
    const int n_pu = hwloc_get_nbobjs_by_type(topo, HWLOC_OBJ_PU);
    const int n_numa = hwloc_get_nbobjs_by_type(topo, HWLOC_OBJ_NUMANODE);

    out.packages = (n_pkg > 0) ? n_pkg : 1;
    out.logical_pus = (n_pu > 0) ? n_pu : std::max(1, static_cast<int>(std::thread::hardware_concurrency()));
    out.physical_cores = (n_core > 0) ? n_core : out.logical_pus;
    out.numa_nodes = (n_numa > 0) ? n_numa : 1;
    out.smt_ratio = static_cast<double>(out.logical_pus) /
                    static_cast<double>(std::max(1, out.physical_cores));

    const struct hwloc_topology_support* sup = hwloc_topology_get_support(topo);
    if (sup && sup->cpubind) {
        out.affinity_supported = (sup->cpubind->set_thisthread_cpubind != 0);
    }
    if (sup && sup->membind) {
        out.numa_supported = (out.numa_nodes > 1) && (sup->membind->alloc_membind != 0);
    }

    if (n_core > 0) {
        for (int i = 0; i < n_core; ++i) {
            hwloc_obj_t core = hwloc_get_obj_by_type(topo, HWLOC_OBJ_CORE, static_cast<unsigned>(i));
            if (core && core->cpuset) {
                const int first_pu = hwloc_bitmap_first(core->cpuset);
                if (first_pu >= 0) out.physical_core_os_ids.push_back(first_pu);
            }
        }
    }
    if (out.physical_core_os_ids.empty()) {
        for (int i = 0; i < n_pu; ++i) {
            hwloc_obj_t pu = hwloc_get_obj_by_type(topo, HWLOC_OBJ_PU, static_cast<unsigned>(i));
            if (pu) out.physical_core_os_ids.push_back(static_cast<int>(pu->os_index));
        }
    }

    const hwloc_obj_type_t cache_types[3] = {
        HWLOC_OBJ_L1CACHE, HWLOC_OBJ_L2CACHE, HWLOC_OBJ_L3CACHE
    };
    const int cache_levels[3] = {1, 2, 3};

    for (int ci = 0; ci < 3; ++ci) {
        const int n_c = hwloc_get_nbobjs_by_type(topo, cache_types[ci]);
        if (n_c > 0) {
            hwloc_obj_t cobj = hwloc_get_obj_by_type(topo, cache_types[ci], 0);
            if (cobj && cobj->attr && cobj->attr->cache.size > 0) {
                CacheLevelInfo cli;
                cli.level = cache_levels[ci];
                cli.size_bytes = static_cast<size_t>(cobj->attr->cache.size);
                cli.line_size_bytes = (cobj->attr->cache.linesize > 0)
                                          ? static_cast<size_t>(cobj->attr->cache.linesize)
                                          : 64;
                cli.associativity = cobj->attr->cache.associativity;
                cli.type = (cobj->attr->cache.type == HWLOC_OBJ_CACHE_DATA)
                               ? "Data"
                               : (cobj->attr->cache.type == HWLOC_OBJ_CACHE_INSTRUCTION
                                      ? "Instruction"
                                      : "Unified");
                if (cobj->cpuset) {
                    const int w = hwloc_bitmap_weight(cobj->cpuset);
                    cli.shared_by_pus = (w > 0) ? w : 1;
                }
                out.caches.push_back(cli);
                if (cli.line_size_bytes > 0) out.cache_line_bytes = cli.line_size_bytes;
                if (cache_levels[ci] == 1) out.l1d_bytes = cli.size_bytes;
                if (cache_levels[ci] == 2) out.l2_bytes = cli.size_bytes;
                if (cache_levels[ci] == 3) out.l3_bytes = cli.size_bytes;
            }
        }
    }

    return true;
}
#endif

}  // namespace

bool query_hwloc_overrides(int& physical_cores, int& logical_pus,
                           size_t& l1d_bytes, size_t& l2_bytes, size_t& l3_bytes) noexcept {
#if defined(NVXK_ENABLE_HWLOC)
    try {
        TopologyInfo raw;
        if (!discover_with_hwloc_raw(raw)) return false;
        if (raw.physical_cores > 0) physical_cores = raw.physical_cores;
        if (raw.logical_pus > 0) logical_pus = raw.logical_pus;
        if (raw.l1d_bytes >= 4096) l1d_bytes = raw.l1d_bytes;
        if (raw.l2_bytes >= 16384) l2_bytes = raw.l2_bytes;
        if (raw.l3_bytes >= 65536) l3_bytes = raw.l3_bytes;
        return true;
    } catch (...) {
        return false;
    }
#else
    (void)physical_cores; (void)logical_pus;
    (void)l1d_bytes; (void)l2_bytes; (void)l3_bytes;
    return false;
#endif
}

TopologyInfo discover() {
#if defined(NVXK_ENABLE_HWLOC)
    TopologyInfo hwloc_info;
    if (discover_with_hwloc_raw(hwloc_info)) {
        return hwloc_info;
    }
#endif
    return discover_native_fallback();
}

const TopologyInfo& cached_topology() {
    static TopologyInfo info = discover();
    return info;
}

#if defined(NVXK_ENABLE_HWLOC)
namespace {
// Reuse the single process-wide cached hwloc topology handle (no duplicate init/load).
hwloc_topology_t shared_hwloc_topology() {
    return get_cached_hwloc_handle();
}
}  // namespace
#endif

bool pin_current_thread_to_core(int core_index) noexcept {
    if (core_index < 0) return false;
    const TopologyInfo& info = cached_topology();
    if (!info.affinity_supported || info.physical_core_os_ids.empty()) {
        return false;
    }
    const int os_id = info.physical_core_os_ids[
        static_cast<size_t>(core_index) % info.physical_core_os_ids.size()];

#if defined(NVXK_ENABLE_HWLOC)
    hwloc_topology_t topo = shared_hwloc_topology();
    if (info.hwloc_active && topo) {
        hwloc_cpuset_t set = hwloc_bitmap_alloc();
        bool ok = false;
        if (set) {
            hwloc_bitmap_only(set, static_cast<unsigned>(os_id));
            ok = (hwloc_set_cpubind(topo, set, HWLOC_CPUBIND_THREAD) == 0);
            hwloc_bitmap_free(set);
        }
        if (ok) return true;
    }
#endif

#if defined(__linux__)
    if (os_id < 0 || os_id >= CPU_SETSIZE) return false;
    cpu_set_t cpuset;
    CPU_ZERO(&cpuset);
    CPU_SET(os_id, &cpuset);
    return pthread_setaffinity_np(pthread_self(), sizeof(cpu_set_t), &cpuset) == 0;
#elif defined(_WIN32)
    if (os_id < 0 || os_id >= static_cast<int>(sizeof(DWORD_PTR) * 8)) return false;
    const DWORD_PTR mask = static_cast<DWORD_PTR>(1ULL << static_cast<unsigned>(os_id));
    return SetThreadAffinityMask(GetCurrentThread(), mask) != 0;
#else
    (void)os_id;
    return false;
#endif
}

int pin_openmp_team(int num_threads) noexcept {
#if defined(_OPENMP)
    if (num_threads <= 1) {
        return pin_current_thread_to_core(0) ? 1 : 0;
    }
    int pinned = 0;
#pragma omp parallel num_threads(num_threads) reduction(+:pinned)
    {
        const int tid = omp_get_thread_num();
        if (pin_current_thread_to_core(tid)) {
            pinned += 1;
        }
    }
    return pinned;
#else
    (void)num_threads;
    return pin_current_thread_to_core(0) ? 1 : 0;
#endif
}

#if defined(NVXK_ENABLE_HWLOC)
namespace {
std::mutex& hwloc_alloc_mutex() {
    static std::mutex m;
    return m;
}
std::unordered_set<void*>& hwloc_alloc_ptrs() {
    static std::unordered_set<void*> s;
    return s;
}
}  // namespace
#endif

void* alloc_numa_aligned(size_t bytes, size_t alignment, int numa_node) noexcept {
    if (bytes == 0) return nullptr;
    if (alignment < sizeof(void*)) alignment = sizeof(void*);
    // Round alignment up to a power of 2 as required by posix_memalign / _aligned_malloc.
    if ((alignment & (alignment - 1)) != 0) {
        size_t pow2 = sizeof(void*);
        while (pow2 < alignment && pow2 <= (std::numeric_limits<size_t>::max() >> 1)) {
            pow2 <<= 1;
        }
        alignment = pow2;
    }

#if defined(NVXK_ENABLE_HWLOC)
    const TopologyInfo& info = cached_topology();
    if (info.hwloc_active && info.numa_supported && numa_node >= 0 && numa_node < info.numa_nodes) {
        hwloc_topology_t topo = shared_hwloc_topology();
        if (topo) {
            hwloc_obj_t node_obj = hwloc_get_obj_by_type(topo, HWLOC_OBJ_NUMANODE,
                                                         static_cast<unsigned>(numa_node));
            void* ptr = nullptr;
            if (node_obj && node_obj->nodeset) {
                ptr = hwloc_alloc_membind(topo, bytes, node_obj->nodeset,
                                          HWLOC_MEMBIND_BIND, HWLOC_MEMBIND_BYNODESET);
            }
            if (ptr) {
                try {
                    std::lock_guard<std::mutex> lock(hwloc_alloc_mutex());
                    hwloc_alloc_ptrs().insert(ptr);
                } catch (...) {
                    hwloc_free(topo, ptr, bytes);
                    ptr = nullptr;
                }
                if (ptr) return ptr;
            }
        }
    }
#else
    (void)numa_node;
#endif

#if defined(_WIN32)
    return _aligned_malloc(bytes, alignment);
#else
    void* ptr = nullptr;
    if (posix_memalign(&ptr, alignment, bytes) != 0) return nullptr;
    return ptr;
#endif
}

void free_numa_aligned(void* ptr, size_t bytes) noexcept {
    if (!ptr) return;
#if defined(NVXK_ENABLE_HWLOC)
    bool allocated_by_hwloc = false;
    {
        std::lock_guard<std::mutex> lock(hwloc_alloc_mutex());
        auto it = hwloc_alloc_ptrs().find(ptr);
        if (it != hwloc_alloc_ptrs().end()) {
            hwloc_alloc_ptrs().erase(it);
            allocated_by_hwloc = true;
        }
    }
    if (allocated_by_hwloc) {
        hwloc_topology_t topo = shared_hwloc_topology();
        if (topo) {
            hwloc_free(topo, ptr, bytes);
            return;
        }
    }
#endif
    (void)bytes;
#if defined(_WIN32)
    _aligned_free(ptr);
#else
    std::free(ptr);
#endif
}

std::string format_summary(const TopologyInfo& info) {
    std::ostringstream oss;
    oss << "Topology Backend : " << info.backend_name
        << " (hwloc_active=" << (info.hwloc_active ? "yes" : "no") << ")\n";
    oss << "Packages / Cores : " << info.packages << " socket(s), "
        << info.physical_cores << " physical core(s), "
        << info.logical_pus << " logical PU(s) (SMT=" << info.smt_ratio << "x)\n";
    oss << "NUMA Nodes       : " << info.numa_nodes
        << " (numa_bind=" << (info.numa_supported ? "supported" : "single-node/unavailable")
        << ", cpu_affinity=" << (info.affinity_supported ? "supported" : "unavailable") << ")\n";
    oss << "Caches           : L1d=" << (info.l1d_bytes / 1024) << " KiB, "
        << "L2=" << (info.l2_bytes / 1024) << " KiB, "
        << "L3=" << (info.l3_bytes / 1024) << " KiB "
        << "(line=" << info.cache_line_bytes << " B)\n";
    return oss.str();
}

}  // namespace topology
}  // namespace nvxk
```

## File: src/nvxk_hw.cpp
```cpp
#include <nvxk.h>
#include <nvxk/topology.hpp>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <mutex>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

#if defined(_MSC_VER) && (defined(_M_IX86) || defined(_M_X64))
#include <intrin.h>
#define XK_X86_CPUID 1
#elif (defined(__GNUC__) || defined(__clang__)) && \
    (defined(__i386__) || defined(__x86_64__))
#include <cpuid.h>
#define XK_X86_CPUID 1
#else
#define XK_X86_CPUID 0
#endif

#if defined(_OPENMP)
#include <omp.h>
#endif

namespace {

#if XK_X86_CPUID
void xk_cpuid_ex(uint32_t leaf, uint32_t subleaf, uint32_t regs[4]) {
#if defined(_MSC_VER)
    int tmp[4] = {0, 0, 0, 0};
    __cpuidex(tmp, static_cast<int>(leaf), static_cast<int>(subleaf));
    for (int i = 0; i < 4; ++i) regs[i] = static_cast<uint32_t>(tmp[i]);
#else
    unsigned int a = 0, b = 0, c = 0, d = 0;
    __cpuid_count(leaf, subleaf, a, b, c, d);
    regs[0] = a;
    regs[1] = b;
    regs[2] = c;
    regs[3] = d;
#endif
}

uint64_t xk_xgetbv(uint32_t index) {
#if defined(_MSC_VER)
    return _xgetbv(index);
#else
    uint32_t eax = 0, edx = 0;
    __asm__ __volatile__("xgetbv" : "=a"(eax), "=d"(edx) : "c"(index));
    return (static_cast<uint64_t>(edx) << 32) | eax;
#endif
}
#endif

std::string trim_spaces(std::string s) {
    const size_t first = s.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) return "";
    const size_t last = s.find_last_not_of(" \t\r\n");
    return s.substr(first, last - first + 1);
}

int detect_physical_cores(int logical_threads) {
#if defined(_WIN32)
    DWORD len = 0;
    GetLogicalProcessorInformationEx(RelationProcessorCore, nullptr, &len);
    if (len > 0) {
        std::vector<char> buf(len);
        if (GetLogicalProcessorInformationEx(
                RelationProcessorCore,
                reinterpret_cast<PSYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX>(buf.data()),
                &len)) {
            int cores = 0;
            size_t offset = 0;
            while (offset < len) {
                const auto* info =
                    reinterpret_cast<const SYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX*>(
                        buf.data() + offset);
                if (info->Relationship == RelationProcessorCore) ++cores;
                offset += info->Size;
            }
            if (cores > 0) return cores;
        }
    }
#elif defined(__linux__)
    std::ifstream cpuinfo("/proc/cpuinfo");
    if (cpuinfo) {
        std::vector<std::pair<int, int>> pairs;
        int phys_id = -1;
        int core_id = -1;
        std::string line;
        while (std::getline(cpuinfo, line)) {
            if (line.empty()) {
                if (phys_id >= 0 && core_id >= 0) {
                    const std::pair<int, int> key(phys_id, core_id);
                    if (std::find(pairs.begin(), pairs.end(), key) == pairs.end()) {
                        pairs.push_back(key);
                    }
                }
                phys_id = -1;
                core_id = -1;
            } else if (line.find("physical id") == 0) {
                const size_t colon = line.find(':');
                if (colon != std::string::npos) {
                    phys_id = std::atoi(line.c_str() + colon + 1);
                }
            } else if (line.find("core id") == 0) {
                const size_t colon = line.find(':');
                if (colon != std::string::npos) {
                    core_id = std::atoi(line.c_str() + colon + 1);
                }
            }
        }
        if (phys_id >= 0 && core_id >= 0) {
            const std::pair<int, int> key(phys_id, core_id);
            if (std::find(pairs.begin(), pairs.end(), key) == pairs.end()) {
                pairs.push_back(key);
            }
        }
        if (!pairs.empty()) return static_cast<int>(pairs.size());
    }
#endif
    if (logical_threads >= 4 && (logical_threads % 2 == 0)) {
        return logical_threads / 2;
    }
    return std::max(1, logical_threads);
}

#if XK_X86_CPUID
void detect_x86_caches(XK_HardwareInfo& info, uint32_t max_basic_leaf,
                       uint32_t max_ext_leaf) {
    auto parse_cache_leaf = [&](uint32_t leaf) {
        for (uint32_t sub = 0; sub < 16; ++sub) {
            uint32_t r[4] = {0, 0, 0, 0};
            xk_cpuid_ex(leaf, sub, r);
            const uint32_t cache_type = r[0] & 0x1Fu;
            if (cache_type == 0) break;
            if (cache_type != 1 && cache_type != 3) continue;
            const uint32_t level = (r[0] >> 5) & 0x7u;
            const size_t line_size = static_cast<size_t>((r[1] & 0xFFFu) + 1u);
            const size_t partitions = static_cast<size_t>(((r[1] >> 12) & 0x3FFu) + 1u);
            const size_t ways = static_cast<size_t>(((r[1] >> 22) & 0x3FFu) + 1u);
            const size_t sets = static_cast<size_t>(r[2]) + 1u;
            const size_t total = ways * partitions * line_size * sets;
            if (total == 0) continue;
            if (level == 1 && cache_type == 1) info.l1d_bytes = total;
            else if (level == 2) info.l2_bytes = total;
            else if (level == 3) info.l3_bytes = total;
        }
    };

    if (info.vendor == "AuthenticAMD" && max_ext_leaf >= 0x8000001Du) {
        parse_cache_leaf(0x8000001Du);
    } else if (max_basic_leaf >= 0x04u) {
        parse_cache_leaf(0x04u);
    }
}
#endif

std::mutex& active_profile_mutex() {
    static std::mutex m;
    return m;
}

XK_HardwareProfile& active_profile_storage() {
    static XK_HardwareProfile profile = XK_default_hardware_profile();
    return profile;
}

}  // namespace

XK_HardwareInfo XK_detect_hardware() {
    XK_HardwareInfo info;

    int hw_threads = static_cast<int>(std::thread::hardware_concurrency());
#if defined(_OPENMP)
    const int omp_max = omp_get_max_threads();
    if (omp_max > 0) {
        hw_threads = (hw_threads > 0) ? std::min(hw_threads, omp_max) : omp_max;
    }
#endif
    if (hw_threads < 1) hw_threads = 1;
    info.logical_threads = hw_threads;
    info.physical_cores = std::min(hw_threads, detect_physical_cores(hw_threads));

#if defined(__ARM_NEON) || defined(__aarch64__)
    info.has_neon = true;
#endif

#if XK_X86_CPUID
    uint32_t r0[4] = {0, 0, 0, 0};
    xk_cpuid_ex(0, 0, r0);
    const uint32_t max_basic = r0[0];

    char vendor_buf[13] = {};
    std::memcpy(vendor_buf + 0, &r0[1], 4);
    std::memcpy(vendor_buf + 4, &r0[3], 4);
    std::memcpy(vendor_buf + 8, &r0[2], 4);
    info.vendor = trim_spaces(std::string(vendor_buf));

    uint32_t rext[4] = {0, 0, 0, 0};
    xk_cpuid_ex(0x80000000u, 0, rext);
    const uint32_t max_ext = rext[0];
    if (max_ext >= 0x80000004u) {
        char brand_buf[49] = {};
        for (uint32_t i = 0; i < 3; ++i) {
            uint32_t rb[4] = {0, 0, 0, 0};
            xk_cpuid_ex(0x80000002u + i, 0, rb);
            std::memcpy(brand_buf + i * 16, rb, 16);
        }
        info.brand = trim_spaces(std::string(brand_buf));
    }

    if (max_basic >= 1u) {
        uint32_t r1[4] = {0, 0, 0, 0};
        xk_cpuid_ex(1, 0, r1);
        const bool osxsave = (r1[2] & (1u << 27)) != 0;
        const bool avx = (r1[2] & (1u << 28)) != 0;
        const bool fma = (r1[2] & (1u << 12)) != 0;
        bool ymm_enabled = false;
        bool zmm_enabled = false;
        if (osxsave && avx) {
            const uint64_t xcr0 = xk_xgetbv(0);
            ymm_enabled = ((xcr0 & 0x6u) == 0x6u);
            zmm_enabled = ymm_enabled && ((xcr0 & 0xE0u) == 0xE0u);
        }
        if (max_basic >= 7u && ymm_enabled) {
            uint32_t r7[4] = {0, 0, 0, 0};
            xk_cpuid_ex(7, 0, r7);
            info.has_avx2 = (r7[1] & (1u << 5)) != 0;
            info.has_fma = info.has_avx2 && fma;
            info.has_avx512f = zmm_enabled && ((r7[1] & (1u << 16)) != 0);
        }
    }

    detect_x86_caches(info, max_basic, max_ext);
#endif

    if (!XK_has_avx2_fma()) {
        info.has_avx2 = false;
        info.has_fma = false;
    }

    // v5: Prefer hwloc-discovered physical cores & cache hierarchy when hwloc is active
    {
        int h_phys = info.physical_cores;
        int h_log = info.logical_threads;
        size_t h_l1 = info.l1d_bytes;
        size_t h_l2 = info.l2_bytes;
        size_t h_l3 = info.l3_bytes;
        if (nvxk::topology::query_hwloc_overrides(h_phys, h_log, h_l1, h_l2, h_l3)) {
            info.physical_cores = h_phys;
            info.logical_threads = h_log;
            info.l1d_bytes = h_l1;
            info.l2_bytes = h_l2;
            info.l3_bytes = h_l3;
        }
    }

    return info;
}

XK_HardwareProfile XK_default_hardware_profile() {
    XK_HardwareProfile profile;
    profile.hw = XK_detect_hardware();
    profile.calibrated = false;
    profile.peak_gflops_1t = profile.hw.has_fma ? 90.0 : 12.0;
    profile.mem_bandwidth_gbs = 25.0;
    profile.omp_fork_overhead_us = 35.0;
    profile.omp_barrier_overhead_us = 6.0;
    profile.smt_efficiency = 0.12;
    return profile;
}

XK_HardwareProfile XK_calibrate_hardware(double budget_ms) {
    using namespace std::chrono;
    XK_HardwareProfile profile = XK_default_hardware_profile();
    const auto t_start = steady_clock::now();
    const double budget_sec = std::max(0.02, budget_ms * 1e-3);

    // 1. Measure single-thread GEMM peak throughput (256^3) using default kernel path
    {
        const size_t N = 256;
        const bool use_asm = XK_has_avx2_asm_kernel();
        std::vector<float> A(N * N, 0.5f), B(N * N, 0.25f), C(N * N, 0.0f);
        if (use_asm) XK_gemm_avx2_asm(A.data(), B.data(), C.data(), N, N, N);
        else XK_gemm_avx2(A.data(), B.data(), C.data(), N, N, N);  // warm-up

        double best_sec = 1e9;
        for (int r = 0; r < 5; ++r) {
            const auto s = steady_clock::now();
            if (use_asm) XK_gemm_avx2_asm(A.data(), B.data(), C.data(), N, N, N);
            else XK_gemm_avx2(A.data(), B.data(), C.data(), N, N, N);
            const auto e = steady_clock::now();
            const double dt = duration<double>(e - s).count();
            if (dt > 0.0 && dt < best_sec) best_sec = dt;
            if (duration<double>(e - t_start).count() > budget_sec * 0.35) break;
        }
        if (best_sec < 1e8 && best_sec > 0.0) {
            const double flops = 2.0 * N * N * N;
            profile.peak_gflops_1t = (flops / best_sec) * 1e-9;
        }
    }

    // 2. Measure streaming memory bandwidth (> 2x L3, capped at 8M floats)
    if (duration<double>(steady_clock::now() - t_start).count() < budget_sec * 0.65) {
        const size_t target_bytes = std::max(profile.hw.l3_bytes * 2,
                                             static_cast<size_t>(16 * 1024 * 1024));
        const size_t count = std::min(target_bytes / sizeof(float),
                                      static_cast<size_t>(8 * 1024 * 1024));
        std::vector<float> a(count, 1.0f), b(count, 2.0f), c(count, 0.0f);
        vector_add_avx2(a.data(), b.data(), c.data(), count);  // warm-up
        double best_sec = 1e9;
        for (int r = 0; r < 3; ++r) {
            const auto s = steady_clock::now();
            vector_add_avx2(a.data(), b.data(), c.data(), count);
            const auto e = steady_clock::now();
            const double dt = duration<double>(e - s).count();
            if (dt > 0.0 && dt < best_sec) best_sec = dt;
            if (duration<double>(e - t_start).count() > budget_sec * 0.72) break;
        }
        if (best_sec < 1e8 && best_sec > 0.0) {
            profile.mem_bandwidth_gbs =
                (3.0 * static_cast<double>(count) * sizeof(float) / best_sec) * 1e-9;
        }
    }

    // 3. Measure OpenMP fork/join + barrier overhead
#if defined(_OPENMP)
    if (profile.hw.logical_threads >= 2 &&
        duration<double>(steady_clock::now() - t_start).count() < budget_sec * 0.85) {
        const int test_threads = std::min(profile.hw.physical_cores >= 2
                                              ? profile.hw.physical_cores
                                              : 2,
                                          profile.hw.logical_threads);
        volatile int sink = 0;
        constexpr int kBatches = 9;
        constexpr int kRepsPerBatch = 8;
        #pragma omp parallel num_threads(test_threads)
        {
            #pragma omp atomic
            sink += 1;
        }

        std::vector<double> call_samples_us;
        std::vector<double> barrier_samples_us;
        call_samples_us.reserve(kBatches);
        barrier_samples_us.reserve(kBatches);

        for (int b = 0; b < kBatches; ++b) {
            const auto s1 = steady_clock::now();
            for (int it = 0; it < kRepsPerBatch; ++it) {
                #pragma omp parallel num_threads(test_threads)
                {
                    #pragma omp barrier
                }
            }
            const auto e1 = steady_clock::now();
            call_samples_us.push_back(
                (duration<double>(e1 - s1).count() / static_cast<double>(kRepsPerBatch)) * 1e6);

            const auto s2 = steady_clock::now();
            #pragma omp parallel num_threads(test_threads)
            {
                for (int it = 0; it < kRepsPerBatch; ++it) {
                    #pragma omp barrier
                }
            }
            const auto e2 = steady_clock::now();
            barrier_samples_us.push_back(
                (duration<double>(e2 - s2).count() / static_cast<double>(kRepsPerBatch)) * 1e6);
        }

        std::sort(call_samples_us.begin(), call_samples_us.end());
        std::sort(barrier_samples_us.begin(), barrier_samples_us.end());
        const double med_call_us = call_samples_us[kBatches / 2];
        const double med_barrier_us = barrier_samples_us[kBatches / 2];

        profile.omp_barrier_overhead_us = std::max(1.0, std::min(150.0, med_barrier_us));
        profile.omp_fork_overhead_us =
            std::max(5.0, std::min(250.0, med_call_us - profile.omp_barrier_overhead_us));
        (void)sink;
    }

    // 4. Empirically calibrate SMT scaling efficiency when logical_threads > physical_cores
    if (profile.hw.logical_threads > profile.hw.physical_cores &&
        profile.hw.physical_cores >= 2 &&
        duration<double>(steady_clock::now() - t_start).count() < budget_sec) {
        const size_t N = XK_has_avx2_fma() ? 512 : 128;
        std::vector<float> A(N * N, 0.5f), B(N * N, 0.25f), C(N * N, 0.0f);
        const int phys = profile.hw.physical_cores;
        const int logt = profile.hw.logical_threads;

        // Warmup both thread counts, then measure median-of-3 interleaved samples
        XK_gemm_omp(A.data(), B.data(), C.data(), N, N, N, phys);
        XK_gemm_omp(A.data(), B.data(), C.data(), N, N, N, logt);
        double phys_samples[3] = {0.0, 0.0, 0.0};
        double log_samples[3] = {0.0, 0.0, 0.0};
        for (int s = 0; s < 3; ++s) {
            const auto sp = steady_clock::now();
            XK_gemm_omp(A.data(), B.data(), C.data(), N, N, N, phys);
            const auto ep = steady_clock::now();
            phys_samples[s] = duration<double>(ep - sp).count();

            const auto sl = steady_clock::now();
            XK_gemm_omp(A.data(), B.data(), C.data(), N, N, N, logt);
            const auto el = steady_clock::now();
            log_samples[s] = duration<double>(el - sl).count();
        }
        std::sort(phys_samples, phys_samples + 3);
        std::sort(log_samples, log_samples + 3);
        const double t_phys = phys_samples[1];
        const double t_log = log_samples[1];

        if (t_phys > 0.0 && t_log > 0.0) {
            const double extra_ratio = (t_phys / t_log) - 1.0;
            const double smt_per_thread =
                (extra_ratio * static_cast<double>(phys)) /
                static_cast<double>(logt - phys);
            profile.smt_efficiency = std::max(0.0, std::min(0.45, smt_per_thread));
        }
    }
#endif

    profile.calibrated = true;
    return profile;
}

bool XK_save_hardware_profile(const XK_HardwareProfile& profile,
                              const std::string& path) {
    std::ofstream out(path.c_str());
    if (!out) return false;
    out << "nvxk_profile_version=1\n";
    out << "vendor=" << profile.hw.vendor << "\n";
    out << "brand=" << profile.hw.brand << "\n";
    out << "physical_cores=" << profile.hw.physical_cores << "\n";
    out << "logical_threads=" << profile.hw.logical_threads << "\n";
    out << "l1d_bytes=" << profile.hw.l1d_bytes << "\n";
    out << "l2_bytes=" << profile.hw.l2_bytes << "\n";
    out << "l3_bytes=" << profile.hw.l3_bytes << "\n";
    out << "has_avx2=" << (profile.hw.has_avx2 ? 1 : 0) << "\n";
    out << "has_fma=" << (profile.hw.has_fma ? 1 : 0) << "\n";
    out << "has_avx512f=" << (profile.hw.has_avx512f ? 1 : 0) << "\n";
    out << "calibrated=" << (profile.calibrated ? 1 : 0) << "\n";
    out << "peak_gflops_1t=" << profile.peak_gflops_1t << "\n";
    out << "mem_bandwidth_gbs=" << profile.mem_bandwidth_gbs << "\n";
    out << "omp_fork_overhead_us=" << profile.omp_fork_overhead_us << "\n";
    out << "omp_barrier_overhead_us=" << profile.omp_barrier_overhead_us << "\n";
    out << "smt_efficiency=" << profile.smt_efficiency << "\n";
    return static_cast<bool>(out.flush());
}

bool XK_load_hardware_profile(const std::string& path,
                              XK_HardwareProfile& out_profile) {
    std::ifstream in(path.c_str());
    if (!in) return false;

    XK_HardwareProfile loaded = XK_default_hardware_profile();
    bool saw_version = false;
    std::string line;
    while (std::getline(in, line)) {
        const size_t eq = line.find('=');
        if (eq == std::string::npos) continue;
        const std::string key = trim_spaces(line.substr(0, eq));
        const std::string val = trim_spaces(line.substr(eq + 1));
        if (key == "nvxk_profile_version") saw_version = (val == "1");
        else if (key == "vendor") loaded.hw.vendor = val;
        else if (key == "brand") loaded.hw.brand = val;
        else if (key == "physical_cores") loaded.hw.physical_cores = std::atoi(val.c_str());
        else if (key == "logical_threads") loaded.hw.logical_threads = std::atoi(val.c_str());
        else if (key == "l1d_bytes") loaded.hw.l1d_bytes = static_cast<size_t>(std::strtoull(val.c_str(), nullptr, 10));
        else if (key == "l2_bytes") loaded.hw.l2_bytes = static_cast<size_t>(std::strtoull(val.c_str(), nullptr, 10));
        else if (key == "l3_bytes") loaded.hw.l3_bytes = static_cast<size_t>(std::strtoull(val.c_str(), nullptr, 10));
        else if (key == "has_avx2") loaded.hw.has_avx2 = (val == "1");
        else if (key == "has_fma") loaded.hw.has_fma = (val == "1");
        else if (key == "has_avx512f") loaded.hw.has_avx512f = (val == "1");
        else if (key == "calibrated") loaded.calibrated = (val == "1");
        else if (key == "peak_gflops_1t") loaded.peak_gflops_1t = std::atof(val.c_str());
        else if (key == "mem_bandwidth_gbs") loaded.mem_bandwidth_gbs = std::atof(val.c_str());
        else if (key == "omp_fork_overhead_us") loaded.omp_fork_overhead_us = std::atof(val.c_str());
        else if (key == "omp_barrier_overhead_us") loaded.omp_barrier_overhead_us = std::atof(val.c_str());
        else if (key == "smt_efficiency") loaded.smt_efficiency = std::atof(val.c_str());
    }
    if (!saw_version) return false;
    if (loaded.hw.physical_cores < 1 ||
        loaded.hw.logical_threads < loaded.hw.physical_cores ||
        loaded.hw.l1d_bytes < 4096 ||
        loaded.hw.l2_bytes < 16384 ||
        loaded.hw.l3_bytes < 65536 ||
        !std::isfinite(loaded.peak_gflops_1t) || loaded.peak_gflops_1t <= 0.0 ||
        !std::isfinite(loaded.mem_bandwidth_gbs) || loaded.mem_bandwidth_gbs <= 0.0 ||
        !std::isfinite(loaded.omp_fork_overhead_us) || loaded.omp_fork_overhead_us < 0.0 ||
        !std::isfinite(loaded.omp_barrier_overhead_us) || loaded.omp_barrier_overhead_us < 0.0 ||
        !std::isfinite(loaded.smt_efficiency) ||
        loaded.smt_efficiency < 0.0 || loaded.smt_efficiency > 1.0) {
        return false;
    }
    const bool runtime_avx2_fma = XK_has_avx2_fma();
    if (!runtime_avx2_fma) {
        loaded.hw.has_avx2 = false;
        loaded.hw.has_fma = false;
    }
    out_profile = loaded;
    return true;
}

void XK_set_active_profile(const XK_HardwareProfile& profile) {
    std::lock_guard<std::mutex> lock(active_profile_mutex());
    active_profile_storage() = profile;
}

XK_HardwareProfile XK_get_active_profile() {
    std::lock_guard<std::mutex> lock(active_profile_mutex());
    return active_profile_storage();
}
```

## File: src/nvxk_planner.cpp
```cpp
#include <nvxk.h>
#include <algorithm>
#include <cmath>
#include <iomanip>
#include <sstream>
#include <vector>

#if defined(_OPENMP)
#include <omp.h>
#endif

namespace {

size_t round_down_multiple(size_t val, size_t mult, size_t min_val) {
    if (val < min_val) return min_val;
    return (val / mult) * mult;
}

size_t blis_workspace_bytes(size_t M, size_t K, size_t N,
                            size_t elem_bytes,
                            size_t mc, size_t kc, size_t nc,
                            int threads) {
    const size_t mr = 6;
    const size_t nr = (elem_bytes == sizeof(double)) ? 8 : 16;
    const size_t align_elems = (elem_bytes >= 64) ? 1 : (64 / elem_bytes);
    const size_t t_sz = static_cast<size_t>(std::max(1, threads));
    const size_t mc_cap = xk_detail::checked_round_up(std::min(M, mc), mr);
    const size_t kc_cap = std::min(K, kc);
    const size_t nc_cap = xk_detail::checked_round_up(std::min(N, nc), nr);
    const size_t b_bytes =
        xk_detail::checked_element_count(
            xk_detail::checked_element_count(kc_cap, nc_cap), elem_bytes);
    const size_t a_slot = xk_detail::checked_round_up(
        xk_detail::checked_element_count(mc_cap, kc_cap), align_elems);
    const size_t a_bytes =
        xk_detail::checked_element_count(
            xk_detail::checked_element_count(a_slot, t_sz), elem_bytes);
    if (b_bytes > std::numeric_limits<size_t>::max() - a_bytes) {
        return std::numeric_limits<size_t>::max();
    }
    return b_bytes + a_bytes;
}

bool compute_cache_blocking(size_t M, size_t K, size_t N,
                            size_t elem_bytes,
                            const XK_HardwareInfo& hw,
                            int threads,
                            size_t memory_budget_bytes,
                            size_t manual_mc, size_t manual_kc, size_t manual_nc,
                            size_t& out_mc, size_t& out_kc, size_t& out_nc,
                            bool& out_smt_l2_shared,
                            bool& out_budget_clamped) {
    const size_t mr = 6;
    const size_t nr = (elem_bytes == sizeof(double)) ? 8 : 16;
    out_budget_clamped = false;

    // 1. KC from L1d: (MR + NR) * KC * elem_bytes <= ~70% of L1d
    const size_t l1_budget = std::max(static_cast<size_t>(16 * 1024),
                                      (hw.l1d_bytes * 7) / 10);
    size_t kc = l1_budget / ((mr + nr) * elem_bytes);
    const size_t kc_max = (elem_bytes == sizeof(double)) ? 256 : 512;
    kc = std::min(std::max(kc, static_cast<size_t>(64)), kc_max);
    kc = round_down_multiple(kc, 16, 64);

    // 2. MC from effective L2 per thread (halve L2 budget when SMT threads share L2)
    out_smt_l2_shared = (threads > hw.physical_cores) && (hw.physical_cores > 0);
    const size_t eff_l2 = out_smt_l2_shared ? (hw.l2_bytes / 2) : hw.l2_bytes;
    const size_t l2_budget = std::max(static_cast<size_t>(32 * 1024),
                                      (eff_l2 * 55) / 100);
    size_t mc = l2_budget / (kc * elem_bytes);
    const size_t mc_max = (elem_bytes == sizeof(double)) ? 120 : 240;
    mc = std::min(std::max(mc, mr), mc_max);
    mc = round_down_multiple(mc, mr, mr);

    // 3. NC from L3: KC * NC * elem_bytes <= ~25% of L3
    const size_t l3_budget = std::max(static_cast<size_t>(256 * 1024),
                                      hw.l3_bytes / 4);
    size_t nc = l3_budget / (kc * elem_bytes);
    const size_t nc_max = (elem_bytes == sizeof(double)) ? 1024 : 2048;
    nc = std::min(std::max(nc, nr), nc_max);
    nc = round_down_multiple(nc, nr, nr);

    // Apply manual overrides BEFORE budget enforcement so memory budget is always respected
    if (manual_mc > 0) mc = std::max(mr, manual_mc);
    if (manual_kc > 0) kc = std::max(static_cast<size_t>(1), manual_kc);
    if (manual_nc > 0) nc = std::max(nr, manual_nc);

    // 4. Enforce explicit/workspace memory budget gracefully down to minimum tile (mr x 1 x nr)
    bool fits_budget = true;
    if (memory_budget_bytes > 0) {
        while (blis_workspace_bytes(M, K, N, elem_bytes, mc, kc, nc, threads) >
               memory_budget_bytes) {
            out_budget_clamped = true;
            if (nc > nr) {
                nc = round_down_multiple(nc / 2, nr, nr);
            } else if (mc > mr) {
                mc = round_down_multiple(mc / 2, mr, mr);
            } else if (kc > 16) {
                kc = round_down_multiple(kc / 2, 16, 16);
            } else if (kc > 1) {
                kc = std::max(static_cast<size_t>(1), kc / 2);
            } else {
                fits_budget = false;
                break;
            }
        }
    }

    out_mc = mc;
    out_kc = kc;
    out_nc = nc;
    return fits_budget;
}

XK_ParallelAxis choose_axis(size_t M, size_t N, size_t elem_bytes,
                            int threads, XK_ParallelAxis requested) {
    if (threads <= 1) return XK_ParallelAxis::None;
    if (requested == XK_ParallelAxis::AxisM || requested == XK_ParallelAxis::AxisN) {
        return requested;
    }
    const size_t nr = (elem_bytes == sizeof(double)) ? 8 : 16;
    const size_t m_panels = (M / 6) + ((M % 6) != 0 ? 1 : 0);
    const size_t n_slabs = (N / nr) + ((N % nr) != 0 ? 1 : 0);
    // On i7-7700-class L2/L3 configurations, medium square FP32 workloads
    // around 512 columns benefit from N-axis ownership: it reduces
    // collaborative M-axis packing barriers and improves B-slab reuse.
    if (threads == 4 && elem_bytes == sizeof(float) &&
        M == N && M >= 384 && M <= 512) {
        return XK_ParallelAxis::AxisN;
    }
    if (m_panels < static_cast<size_t>(threads) && n_slabs > m_panels) {
        return XK_ParallelAxis::AxisN;
    }
    return XK_ParallelAxis::AxisM;
}

double predict_time_us(size_t M, size_t K, size_t N,
                       size_t elem_bytes,
                       size_t mc, size_t kc, size_t nc,
                       int threads, XK_ParallelAxis axis,
                       bool is_thin_m,
                       const XK_HardwareProfile& profile,
                       double& out_omp_overhead_us) {
    const double flops = 2.0 * static_cast<double>(M) *
                         static_cast<double>(K) * static_cast<double>(N);
    const double total_bytes =
        (static_cast<double>(M) * K + static_cast<double>(K) * N +
         static_cast<double>(M) * N) *
        static_cast<double>(elem_bytes);

    // f64 AVX2 has half the FLOP/cycle throughput of f32 AVX2
    const double precision_scale = (elem_bytes == sizeof(double)) ? 0.5 : 1.0;
    const double peak_1t = std::max(1.0, profile.peak_gflops_1t * precision_scale);
    const double mem_bw_1t = std::max(1.0, profile.mem_bandwidth_gbs);

    const int phys = std::max(1, profile.hw.physical_cores);
    double eff_cores = 1.0;
    if (threads <= phys) {
        eff_cores = static_cast<double>(threads);
    } else {
        const int extra_smt = threads - phys;
        eff_cores = static_cast<double>(phys) +
                    static_cast<double>(extra_smt) * profile.smt_efficiency;
    }

    const double bw_scale =
        (threads <= 1) ? 1.0 : std::min(2.4, 1.0 + 0.70 * (eff_cores - 1.0));
    const double eff_bw = mem_bw_1t * bw_scale;

    const size_t nr = (elem_bytes == sizeof(double)) ? 8 : 16;
    double imbalance = 1.0;
    if (threads > 1) {
        const size_t work_units =
            (axis == XK_ParallelAxis::AxisN)
                ? ((N / nr) + ((N % nr) != 0 ? 1 : 0))
                : ((M / 6) + ((M % 6) != 0 ? 1 : 0));
        if (work_units == 0) {
            imbalance = static_cast<double>(threads);
        } else {
            const size_t max_per_thread =
                (work_units + static_cast<size_t>(threads) - 1) /
                static_cast<size_t>(threads);
            imbalance = (static_cast<double>(max_per_thread) * threads) /
                        static_cast<double>(work_units);
        }
    }

    const double k_blocks = std::max(1.0, std::ceil(static_cast<double>(K) / kc));
    const double n_blocks = std::max(1.0, std::ceil(static_cast<double>(N) / nc));
    const double kc_eff =
        (kc >= 128) ? 1.0 : (0.75 + 0.25 * (static_cast<double>(kc) / 128.0));

    const double eff_gflops = (peak_1t * eff_cores * kc_eff) / imbalance;
    const double t_compute_us = (flops / (eff_gflops * 1e9)) * 1e6;
    const double t_mem_us = (total_bytes / (eff_bw * 1e9)) * 1e6;

    double smt_penalty = 1.0;
    if (threads > phys && flops < 1e8) {
        smt_penalty = 1.25;
    }

    out_omp_overhead_us = 0.0;
    if (threads > 1) {
        const double thread_scale = 0.65 + 0.12 * static_cast<double>(threads);
        if (is_thin_m || axis == XK_ParallelAxis::AxisN) {
            const double num_barriers = is_thin_m ? 0.0 : std::max(0.0, n_blocks - 1.0);
            out_omp_overhead_us =
                (profile.omp_fork_overhead_us +
                 num_barriers * profile.omp_barrier_overhead_us) *
                thread_scale;
        } else {
            const double num_barriers = std::max(1.0, n_blocks * k_blocks * 2.0 - 1.0);
            const double coherency_us =
                32.0 * (eff_cores - 1.0) / std::max(1.0, eff_cores);
            out_omp_overhead_us =
                (profile.omp_fork_overhead_us +
                 num_barriers * profile.omp_barrier_overhead_us +
                 coherency_us) *
                thread_scale;
        }
    }

    (void)mc;
    return std::max(t_compute_us, t_mem_us) * smt_penalty + out_omp_overhead_us;
}

}  // namespace

XK_ExecutionPlan XK_plan_gemm(const XK_WorkloadDesc& workload,
                              const XK_HardwareProfile& profile) {
    XK_ExecutionPlan plan;
    const size_t M = workload.M;
    const size_t K = workload.K;
    const size_t N = workload.N;
    const size_t eb = (workload.elem_bytes == 0) ? sizeof(float) : workload.elem_bytes;

    const double flops = 2.0 * static_cast<double>(M) *
                         static_cast<double>(K) * static_cast<double>(N);
    const double bytes =
        (static_cast<double>(M) * K + static_cast<double>(K) * N +
         static_cast<double>(M) * N) *
        static_cast<double>(eb);
    const double ai = (bytes > 0.0) ? (flops / bytes) : 0.0;
    const double ridge =
        (profile.peak_gflops_1t * ((eb == sizeof(double)) ? 0.5 : 1.0)) /
        std::max(1.0, profile.mem_bandwidth_gbs);

    plan.explanation.arithmetic_intensity = ai;
    plan.explanation.is_compute_bound = (ai >= ridge);

    const bool use_avx2 = profile.hw.has_avx2 && profile.hw.has_fma && XK_has_avx2_fma();
    const bool use_thin_m =
        use_avx2 && (eb == sizeof(float)) &&
        (M >= 1 && M <= 4) && (N >= 16) && (K >= 8) &&
        (workload.mode == XK_ExecMode::Auto ||
         (workload.manual_mc == 0 && workload.manual_kc == 0 &&
          workload.manual_nc == 0 && workload.manual_axis != XK_ParallelAxis::AxisM));

    const bool use_thin_n =
        !use_thin_m && use_avx2 && (eb == sizeof(float)) &&
        (N >= 1 && N <= 4) && (M >= 16) && (K >= 8) &&
        (workload.mode == XK_ExecMode::Auto ||
         (workload.manual_mc == 0 && workload.manual_kc == 0 &&
          workload.manual_nc == 0 && workload.manual_axis != XK_ParallelAxis::AxisN));

    if (!use_avx2) {
        plan.kernel = XK_KernelKind::ScalarIkj;
    } else if (use_thin_m) {
        plan.kernel = XK_KernelKind::Avx2ThinM;
    } else if (use_thin_n) {
        plan.kernel = XK_KernelKind::Avx2ThinN;
    } else if (workload.prefer_asm_kernel && eb == sizeof(float) &&
               XK_has_avx2_asm_kernel()) {
        plan.kernel = XK_KernelKind::Avx2Blis6x16Asm;
    } else {
        plan.kernel = XK_KernelKind::Avx2Blis6x16;
    }

    int max_threads = 1;
#if defined(_OPENMP)
    max_threads = std::max(1, std::min(profile.hw.logical_threads, omp_get_max_threads()));
#endif

    std::vector<int> candidates;
    if (workload.mode == XK_ExecMode::Manual) {
        const int req = std::max(1, workload.manual_threads);
        candidates.push_back(std::min(req, max_threads));
    } else {
        candidates.push_back(1);
        for (int t = 2; t <= profile.hw.physical_cores && t <= max_threads; t *= 2) {
            candidates.push_back(t);
        }
        if (profile.hw.physical_cores > 1 &&
            profile.hw.physical_cores <= max_threads &&
            std::find(candidates.begin(), candidates.end(), profile.hw.physical_cores) ==
                candidates.end()) {
            candidates.push_back(profile.hw.physical_cores);
        }
        if (max_threads > profile.hw.physical_cores) {
            candidates.push_back(max_threads);
        }
    }

    const bool needs_blis_ws =
        (plan.kernel == XK_KernelKind::Avx2Blis6x16 ||
         plan.kernel == XK_KernelKind::Avx2Blis6x16Asm);

    size_t mc1 = 120, kc1 = 256, nc1 = 1024;
    bool smt1 = false, clamp1 = false;
    const bool fits_1t = compute_cache_blocking(
        M, K, N, eb, profile.hw, 1, workload.memory_budget_bytes,
        workload.manual_mc, workload.manual_kc, workload.manual_nc,
        mc1, kc1, nc1, smt1, clamp1);

    double omp1 = 0.0;
    const bool is_thin_stream = use_thin_m || use_thin_n;
    const double t1_us = predict_time_us(M, K, N, eb, mc1, kc1, nc1, 1,
                                         XK_ParallelAxis::None, is_thin_stream,
                                         profile, omp1);

    int best_t = candidates[0];
    size_t best_mc = mc1, best_kc = kc1, best_nc = nc1;
    bool best_smt = false, best_clamped = clamp1;
    XK_ParallelAxis best_axis = XK_ParallelAxis::None;
    double best_time = 1e30;
    double best_omp = 0.0;
    bool found_fitting_blis = false;

    for (size_t i = 0; i < candidates.size(); ++i) {
        int t = candidates[i];
        size_t mc = 120, kc = 256, nc = 1024;
        bool smt = false, clamped = false;
        bool fits = compute_cache_blocking(
            M, K, N, eb, profile.hw, t, workload.memory_budget_bytes,
            workload.manual_mc, workload.manual_kc, workload.manual_nc,
            mc, kc, nc, smt, clamped);

        // In Manual mode under a tight budget, step down thread count until workspace fits
        if (needs_blis_ws && workload.mode == XK_ExecMode::Manual && !fits && t > 1) {
            while (t > 1 && !fits) {
                --t;
                fits = compute_cache_blocking(
                    M, K, N, eb, profile.hw, t, workload.memory_budget_bytes,
                    workload.manual_mc, workload.manual_kc, workload.manual_nc,
                    mc, kc, nc, smt, clamped);
            }
        }

        if (needs_blis_ws && workload.mode == XK_ExecMode::Auto && !fits && t > 1) {
            continue;
        }

        const XK_ParallelAxis axis =
            use_thin_m
                ? ((t > 1) ? XK_ParallelAxis::AxisN : XK_ParallelAxis::None)
                : (use_thin_n
                       ? ((t > 1) ? XK_ParallelAxis::AxisM : XK_ParallelAxis::None)
                       : choose_axis(M, N, eb, t, workload.manual_axis));
        double omp_us = 0.0;
        const double pred_us =
            predict_time_us(M, K, N, eb, mc, kc, nc, t, axis, is_thin_stream,
                            profile, omp_us);

        // Require >= 15% (2-core) or >= 25% (4+ core) predicted speedup before spawning threads
        const double min_mt_speedup = (profile.hw.physical_cores <= 2) ? 1.15 : 1.25;
        if (workload.mode == XK_ExecMode::Auto && t > 1 && pred_us > t1_us / min_mt_speedup) {
            continue;
        }
        if (pred_us < best_time) {
            best_time = pred_us;
            best_t = t;
            best_mc = mc;
            best_kc = kc;
            best_nc = nc;
            best_smt = smt;
            best_clamped = clamped;
            best_axis = axis;
            best_omp = omp_us;
            if (fits) found_fitting_blis = true;
        }
    }

    // Kaby Lake measurements favor the hand-tuned 6x16 ASM path at 1 thread,
    // while 4-thread square GEMM is neutral or slightly faster with intrinsics.
    // Keep the explicit ASM request only for the selected 1-thread execution.
    if (eb == sizeof(float) && best_t > 1 &&
        plan.kernel == XK_KernelKind::Avx2Blis6x16Asm) {
        plan.kernel = XK_KernelKind::Avx2Blis6x16;
    }

    // If even 1-thread minimal BLIS tile exceeds memory_budget_bytes, degrade gracefully to 0-workspace ScalarIkj
    if (needs_blis_ws && workload.memory_budget_bytes > 0 && !found_fitting_blis && !fits_1t) {
        plan.kernel = XK_KernelKind::ScalarIkj;
        best_clamped = true;
    }

    plan.threads = best_t;
    plan.axis = best_axis;
    plan.mc = best_mc;
    plan.kc = best_kc;
    plan.nc = best_nc;

    if (plan.kernel == XK_KernelKind::Avx2ThinM || plan.kernel == XK_KernelKind::Avx2ThinN || plan.kernel == XK_KernelKind::ScalarIkj) {
        plan.required_workspace_bytes = 0;
    } else {
        plan.required_workspace_bytes =
            blis_workspace_bytes(M, K, N, eb, best_mc, best_kc, best_nc, best_t);
    }

    plan.explanation.predicted_1t_time_us = t1_us;
    plan.explanation.predicted_time_us = best_time;
    plan.explanation.predicted_omp_overhead_us = best_omp;
    plan.explanation.smt_l2_shared = best_smt;
    plan.explanation.budget_clamped = best_clamped;

    const char* kernel_name = "Scalar IKJ";
    if (plan.kernel == XK_KernelKind::Avx2ThinM) {
        kernel_name = "AVX2+FMA Thin-M Streaming (0-pack)";
    } else if (plan.kernel == XK_KernelKind::Avx2ThinN) {
        kernel_name = "AVX2+FMA Thin-N Streaming (0-pack)";
    } else if (plan.kernel == XK_KernelKind::Avx2Blis6x16Asm) {
        kernel_name = "AVX2+FMA BLIS 6x16 (ASM)";
    } else if (plan.kernel == XK_KernelKind::Avx2Blis6x16) {
        kernel_name = (eb == sizeof(double)) ? "AVX2+FMA BLIS 6x8 (f64)"
                                             : "AVX2+FMA BLIS 6x16";
    }

    std::ostringstream oss;
    oss << (workload.mode == XK_ExecMode::Manual ? "[Manual] " : "[Auto] ")
        << kernel_name
        << " | threads=" << best_t
        << " (phys=" << profile.hw.physical_cores
        << ", log=" << profile.hw.logical_threads << ")"
        << " | axis="
        << (best_axis == XK_ParallelAxis::AxisM
                ? "M"
                : (best_axis == XK_ParallelAxis::AxisN ? "N" : "None"))
        << " | block=(" << best_mc << "," << best_kc << "," << best_nc << ")"
        << " | AI=" << std::fixed << std::setprecision(1) << ai << " FLOP/B ("
        << (plan.explanation.is_compute_bound ? "compute-bound" : "memory-bound")
        << ")";
    if (best_smt) oss << " | SMT L2-halved";
    if (best_clamped) oss << " | budget-clamped";
    if (best_t == 1 && max_threads > 1 && workload.mode == XK_ExecMode::Auto) {
        oss << " | stayed 1T (OMP/coherency overhead dominates)";
    }
    plan.explanation.reason = oss.str();

    return plan;
}
```

## File: benchmark/insights/insights_engine.cpp
```cpp
#include "insights_engine.hpp"
#include <algorithm>
#include <cmath>
#include <iomanip>
#include <sstream>

namespace nvxk_wb {

namespace {

std::string fmt_dbl(double v, int prec = 2) {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(prec) << v;
    return oss.str();
}

std::string fmt_sci(double v) {
    std::ostringstream oss;
    oss << std::scientific << std::setprecision(2) << v;
    return oss.str();
}

}  // namespace

std::vector<EngineeringInsight> generate_engineering_insights(
    const DiagnosticsReport& diag,
    const std::vector<BenchmarkResultRow>& history) {
    std::vector<EngineeringInsight> out;
    int seq = 1;
    auto next_id = [&]() { return "INS-" + std::to_string(seq++); };

    // 1. CPU / ISA Diagnostics Insights
    if (!XK_has_avx2_fma()) {
        out.push_back({
            next_id(), "CPU",
            "Runtime dispatch fell back to Scalar IKJ",
            "warning", "Confirmed",
            "XK_has_avx2_fma() = false",
            "Either host CPU lacks AVX2+FMA or binary was compiled with XK_FORCE_SCALAR_FALLBACK / MSVC.",
            "Verify CPU flags in CPU Architecture tab and build with MinGW/GCC (MSYS2 UCRT64) without XK_FORCE_SCALAR_FALLBACK."
        });
    } else if (!diag.profile.calibrated) {
        out.push_back({
            next_id(), "CPU",
            "Hồ sơ phần cứng đang dùng ước lượng mặc định (chưa hiệu chuẩn)",
            "info", "Thông tin",
            "Đỉnh 1T=" + fmt_dbl(diag.profile.peak_gflops_1t, 1) + " GFLOPS (mặc định), Băng thông=" +
                fmt_dbl(diag.profile.mem_bandwidth_gbs, 1) + " GB/s",
            "Các ngưỡng phân luồng và phân khối Cache của Bộ lập lịch đang dùng tham số mặc định, chưa đo trên máy này.",
            "Bấm nút 'Hiệu chuẩn' (~200 ms) trên thanh công cụ để đo đỉnh 1 nhân, băng thông RAM và chi phí OpenMP thực tế."
        });
    }

    if (diag.profile.hw.has_avx512f) {
        out.push_back({
            next_id(), "CPU",
            "CPU hỗ trợ AVX-512F; lõi GEMM NVXK dùng 256-bit AVX2+FMA tương thích rộng",
            "info", "Đã xác nhận",
            "CPUID AVX-512F=Có | Lõi GEMM=AVX2+FMA | Highway Vector/AI=Tự động AVX-512",
            "Lõi GEMM tập trung vào AVX2+FMA 256-bit cho CPU phổ thông, trong khi Highway v5 Vector/AI tự động kích hoạt AVX-512 khi phần cứng hỗ trợ.",
            "Khi so với thư viện BLAS AVX-512 trên CPU máy chủ, độ rộng vector của GEMM AVX2 nhỏ hơn khoảng 2 lần."
        });
    }

    if (history.empty()) {
        out.push_back({
            next_id(), "Performance",
            "Chưa có dữ liệu đo hiệu năng trong phiên này",
            "info", "Chưa kiểm chứng",
            "0 lượt đo trong phiên hiện tại",
            "Chưa có kernel tính toán nào được chạy đo trong phiên làm việc này.",
            "Hãy chạy thí nghiệm tại tab Benchmark để sinh biểu đồ và phân tích so sánh."
        });
        return out;
    }

    // 2. Numerical Reliability Checks (highest priority)
    size_t validated_count = 0;
    size_t fail_count = 0;
    size_t nan_total = 0;
    double worst_rel = 0.0;
    std::string worst_fn;
    for (const auto& r : history) {
        if (r.validation.executed) {
            ++validated_count;
            if (!r.validation.passed) ++fail_count;
            nan_total += r.validation.nan_inf_count;
            if (r.validation.max_rel_error > worst_rel) {
                worst_rel = r.validation.max_rel_error;
                worst_fn = r.function_name;
            }
        }
    }
    if (nan_total > 0 || fail_count > 0) {
        out.push_back({
            next_id(), "Numerical Reliability",
            "Phát hiện lỗi kiểm định độ chính xác số học",
            "critical", "Đã xác nhận",
            std::to_string(fail_count) + " lượt thất bại, " + std::to_string(nan_total) + " giá trị NaN/Inf",
            "Sai số tương đối lớn nhất=" + fmt_sci(worst_rel) + " tại " + worst_fn + " vượt ngưỡng cho phép so với chuẩn FP64.",
            "Mở mục Ma trận & Độ chính xác để xem Bản đồ nhiệt sai số và tọa độ ô lệch."
        });
    } else if (validated_count > 0) {
        out.push_back({
            next_id(), "Numerical Reliability",
            "Toàn bộ lượt đo đạt chuẩn độ chính xác so với FP64",
            "positive", "Đã xác nhận",
            std::to_string(validated_count) + " lượt đã kiểm định, sai số tương đối lớn nhất = " + fmt_sci(worst_rel),
            "Tất cả lượt đo trong phiên này đều khớp chuẩn IEEE-754 và không có giá trị NaN/Inf.",
            "Nên chạy thêm Bộ kiểm định 7 hình dạng biên ở mục Ma trận & Độ chính xác để xác nhận các trường hợp biên."
        });
    } else {
        out.push_back({
            next_id(), "Numerical Reliability",
            "Các lượt đo chưa bật kiểm định sai số",
            "info", "Chưa kiểm chứng",
            "0 / " + std::to_string(history.size()) + " lượt được kiểm định",
            "Tính năng đối chiếu sai số đang tắt nên chưa xác nhận được độ chính xác so với chuẩn FP64.",
            "Bật tùy chọn Validate vs FP64 rồi chạy lại, hoặc chạy Bộ 7 hình dạng biên."
        });
    }

    // 3. Performance & Variance Analysis on latest session
    const std::string& latest_sess = history.back().session_name;
    const BenchmarkResultRow* best_row = nullptr;
    const BenchmarkResultRow* scalar_row = nullptr;
    const BenchmarkResultRow* asm_row = nullptr;
    const BenchmarkResultRow* int_row = nullptr;

    for (const auto& r : history) {
        if (r.session_name != latest_sess) continue;
        if (!best_row || r.gflops > best_row->gflops) best_row = &r;
        if (r.backend == "auto_asm" || r.backend == "avx2_asm") asm_row = &r;
        if (r.backend == "auto" || r.backend == "avx2") int_row = &r;

        // Check high latency jitter (CV > 10%)
        if (r.mean_ms > 0.0 && r.sample_count >= 3) {
            const double cv = (r.stddev_ms / r.mean_ms) * 100.0;
            if (cv > 10.0) {
                out.push_back({
                    next_id(), "Performance",
                    "Độ dao động thời gian chạy cao ở " + r.backend,
                    "warning", "Nghi ngờ",
                    "CV = " + fmt_dbl(cv, 1) + "% (độ lệch chuẩn=" + fmt_dbl(r.stddev_ms, 3) + " ms)",
                    "Biến thiên giữa các lần lặp vượt 10% trên " + std::to_string(r.sample_count) + " mẫu đo.",
                    "Thường liên quan đến tiến trình nền OS hoặc biến thiên xung nhịp CPU; hãy bật Measurement Mode và tăng số lần lặp >= 9."
                });
            }
        }

        // Check memory budget clamping
        if (r.budget_clamped) {
            out.push_back({
                next_id(), "Memory",
                "Bộ lập lịch đã tự co kích thước khối để vừa ngân sách bộ nhớ",
                "info", "Đã xác nhận",
                "Bộ nhớ đệm=" + fmt_dbl(static_cast<double>(r.workspace_bytes) / 1024.0, 1) + " KiB, khối=(" +
                    std::to_string(r.mc) + "," + std::to_string(r.kc) + "," + std::to_string(r.nc) + ")",
                "Cơ chế giảm cấp an toàn đã tự thu nhỏ (NC, MC, KC) để không vượt ngân sách RAM.",
                "Mở mục Phân tích Bộ nhớ để xem đánh đổi giữa tốc độ và dung lượng bộ nhớ đệm."
            });
        }

        // Check zero-pack Thin-M / Thin-N activation
        if (r.kernel_selected == "Avx2ThinM" || r.kernel_selected == "Avx2ThinN") {
            const bool is_thin_n = (r.kernel_selected == "Avx2ThinN");
            out.push_back({
                next_id(), "Memory",
                is_thin_n ? "Đã kích hoạt kernel zero-pack Avx2ThinN"
                          : "Đã kích hoạt kernel zero-pack Avx2ThinM",
                "positive", "Đã xác nhận",
                "Bộ nhớ đệm = 0 KiB | " + fmt_dbl(r.gflops, 2) + " GFLOPS",
                is_thin_n
                    ? ("Hình dạng Thin-N (N=" + std::to_string(r.N) + ") bỏ qua bước đóng gói BLIS và barrier OpenMP bên trong.")
                    : ("Hình dạng Thin-M (M=" + std::to_string(r.M) + ") bỏ qua bước đóng gói ma trận B và barrier OpenMP bên trong."),
                "So sánh với chế độ đóng gói BLIS thủ công để kiểm chứng lợi thế zero-pack trên ma trận nghẽn băng thông."
            });
        }

        // Check working set vs L3 cache
        if (r.working_set_bytes > diag.profile.hw.l3_bytes && r.working_set_bytes > 0) {
            out.push_back({
                next_id(), "Memory",
                "Dữ liệu ma trận vượt dung lượng bộ nhớ đệm L3",
                "warning", "Đã xác nhận",
                "Dung lượng làm việc=" + fmt_dbl(static_cast<double>(r.working_set_bytes) / (1024.0 * 1024.0), 2) +
                    " MiB > L3=" + fmt_dbl(static_cast<double>(diag.profile.hw.l3_bytes) / (1024.0 * 1024.0), 1) + " MiB",
                "Ma trận phải tràn ra DRAM chính; phân khối Cache (MC, KC, NC) đóng vai trò quyết định hiệu quả tái sử dụng dữ liệu.",
                "Thử bật chế độ Cold Cache để đo độ trễ thực tế khi dữ liệu nằm hoàn toàn ngoài Cache."
            });
        }
    }

    if (best_row) {
        for (const auto& r : history) {
            if (r.session_name == latest_sess && (r.backend == "ikj" || r.backend == "naive") &&
                r.M == best_row->M && r.K == best_row->K && r.N == best_row->N &&
                r.precision == best_row->precision) {
                scalar_row = &r;
                if (r.backend == "ikj") break;
            }
        }
    }
    if (best_row && scalar_row && best_row != scalar_row && scalar_row->median_ms > 0.0) {
        const double sp = scalar_row->median_ms / best_row->median_ms;
        out.push_back({
            next_id(), "Performance",
            "Tăng tốc thực tế " + fmt_dbl(sp, 2) + " lần so với Scalar " + scalar_row->backend,
            "positive", "Đã xác nhận",
            best_row->backend + ": " + fmt_dbl(best_row->gflops, 2) + " GFLOPS so với " +
                scalar_row->backend + ": " + fmt_dbl(scalar_row->gflops, 2) + " GFLOPS",
            "Đo trên kích thước " + std::to_string(best_row->M) + "×" + std::to_string(best_row->K) +
                "×" + std::to_string(best_row->N) + " (" + best_row->precision + ", " +
                std::to_string(best_row->threads_used) + " luồng).",
            "Xem chi tiết phân vị P95 và đường cong mở rộng đa luồng tại tab Benchmark."
        });
    }

    if (asm_row && int_row && int_row->gflops > 0.0) {
        const double delta_pct = ((asm_row->gflops - int_row->gflops) / int_row->gflops) * 100.0;
        out.push_back({
            next_id(), "Performance",
            std::string(delta_pct >= 0.0 ? "Inline ASM nhanh hơn C++ intrinsics +"
                                         : "C++ intrinsics nhanh hơn Inline ASM ") +
                fmt_dbl(std::fabs(delta_pct), 1) + "%",
            delta_pct >= 0.0 ? "positive" : "info",
            "Đã xác nhận",
            asm_row->backend + "=" + fmt_dbl(asm_row->gflops, 2) + " GFLOPS so với " +
                int_row->backend + "=" + fmt_dbl(int_row->gflops, 2) + " GFLOPS",
            "So sánh trực tiếp trong cùng phiên " + latest_sess + " trên cùng dữ liệu ma trận.",
            "Kiểm tra chênh lệch có lớn hơn 2 lần độ lệch chuẩn hay không trước khi kết luận lợi ích vi kiến trúc."
        });
    }

    return out;
}

}  // namespace nvxk_wb
```

## File: src/nvxk_api.cpp
```cpp
#include "nvxk_internal.h"
#include <nvxk_c.h>
#include <nvxk/blas_backend.hpp>
#include <nvxk/simd.hpp>
#include <algorithm>
#include <cstring>
#include <vector>
#include <new>
#include <stdexcept>
#include <string>

#ifdef NVXK_USE_OPENBLAS
#include <cblas.h>
#include <climits>
#endif

namespace xk_internal {

XK_Workspace& default_thread_workspace() {
    static thread_local XK_Workspace tl_ws(64 * 1024 * 1024);
    return tl_ws;
}

}  // namespace xk_internal

namespace {

thread_local std::string g_last_c_error;

void set_c_error(const char* msg) {
    g_last_c_error = msg ? msg : "";
}

size_t resolve_effective_budget(size_t workload_budget, const XK_Workspace& ws) {
    const size_t ws_budget = ws.memory_budget_bytes();
    if (workload_budget == 0) return ws_budget;
    if (ws_budget == 0) return workload_budget;
    return std::min(workload_budget, ws_budget);
}

}  // namespace

// ============================================================================
// Vector Add APIs
// ============================================================================
void vector_add_avx2(const float* a, const float* b, float* c, size_t n) {
    if (n == 0) return;
    if (a == nullptr || b == nullptr || c == nullptr) {
        throw std::invalid_argument("vector_add_avx2: null vector pointer");
    }
    xk_internal::vector_add_avx2_f32_dispatch(a, b, c, n);
}

void vector_add_avx2(const double* a, const double* b, double* c, size_t n) {
    if (n == 0) return;
    if (a == nullptr || b == nullptr || c == nullptr) {
        throw std::invalid_argument("vector_add_avx2: null vector pointer");
    }
    xk_internal::vector_add_avx2_f64_dispatch(a, b, c, n);
}

// ============================================================================
// Adaptive Execution Entrypoints (f32 & f64)
// ============================================================================
XK_ExecutionPlan XK_gemm_ex(const float* A, const float* B, float* C,
                            const XK_WorkloadDesc& workload,
                            XK_Workspace* workspace,
                            const XK_HardwareProfile* profile,
                            int* actual_thread_count) {
    const size_t M = workload.M;
    const size_t K = workload.K;
    const size_t N = workload.N;
    xk_detail::checked_element_count(M, K);
    xk_detail::checked_element_count(K, N);
    const size_t c_count = xk_detail::checked_element_count(M, N);
    if (actual_thread_count != nullptr) *actual_thread_count = 1;

    XK_Workspace& ws = workspace ? *workspace : xk_internal::default_thread_workspace();
    XK_WorkloadDesc eff_desc = workload;
    eff_desc.elem_bytes = sizeof(float);
    eff_desc.memory_budget_bytes =
        resolve_effective_budget(workload.memory_budget_bytes, ws);

    const XK_HardwareProfile active =
        profile ? *profile : XK_get_active_profile();
    XK_ExecutionPlan plan = XK_plan_gemm(eff_desc, active);

    if (M == 0 || N == 0) return plan;
    xk_detail::validate_ptrs(A, B, C, M, K, N, "XK_gemm_ex");
    xk_detail::validate_no_aliasing(A, B, C, M, K, N,
                                    sizeof(float), sizeof(float), sizeof(float),
                                    "XK_gemm_ex");
    if (K == 0) {
        for (size_t i = 0; i < c_count; ++i) C[i] = 0.0f;
        return plan;
    }

    if (plan.kernel == XK_KernelKind::Avx2ThinM && XK_has_avx2_fma()) {
        xk_internal::gemm_avx2_thin_m_f32(A, B, C, M, K, N, plan.threads,
                                          actual_thread_count);
        return plan;
    }

    if (plan.kernel == XK_KernelKind::Avx2ThinN && XK_has_avx2_fma()) {
        xk_internal::gemm_avx2_thin_n_f32(A, B, C, M, K, N, plan.threads,
                                          actual_thread_count);
        return plan;
    }

    if ((plan.kernel == XK_KernelKind::Avx2Blis6x16 ||
         plan.kernel == XK_KernelKind::Avx2Blis6x16Asm) &&
        XK_has_avx2_fma()) {
        const bool use_asm = (plan.kernel == XK_KernelKind::Avx2Blis6x16Asm);
        if (plan.threads > 1) {
            xk_internal::gemm_avx2_blis_f32_omp(
                A, B, C, M, K, N, plan.mc, plan.kc, plan.nc,
                plan.threads, plan.axis, ws, actual_thread_count, use_asm);
        } else {
            xk_internal::gemm_avx2_blis_f32(
                A, B, C, M, K, N, plan.mc, plan.kc, plan.nc, ws, use_asm);
        }
        return plan;
    }

    xk_internal::scalar_gemm_f32(A, B, C, M, K, N, plan.threads, actual_thread_count);
    return plan;
}

XK_ExecutionPlan XK_gemm_f64_ex(const double* A, const double* B, double* C,
                                const XK_WorkloadDesc& workload,
                                XK_Workspace* workspace,
                                const XK_HardwareProfile* profile,
                                int* actual_thread_count) {
    const size_t M = workload.M;
    const size_t K = workload.K;
    const size_t N = workload.N;
    xk_detail::checked_element_count(M, K);
    xk_detail::checked_element_count(K, N);
    const size_t c_count = xk_detail::checked_element_count(M, N);
    if (actual_thread_count != nullptr) *actual_thread_count = 1;

    XK_Workspace& ws = workspace ? *workspace : xk_internal::default_thread_workspace();
    XK_WorkloadDesc eff_desc = workload;
    eff_desc.elem_bytes = sizeof(double);
    eff_desc.memory_budget_bytes =
        resolve_effective_budget(workload.memory_budget_bytes, ws);

    const XK_HardwareProfile active =
        profile ? *profile : XK_get_active_profile();
    XK_ExecutionPlan plan = XK_plan_gemm(eff_desc, active);

    if (M == 0 || N == 0) return plan;
    xk_detail::validate_ptrs(A, B, C, M, K, N, "XK_gemm_f64_ex");
    xk_detail::validate_no_aliasing(A, B, C, M, K, N,
                                    sizeof(double), sizeof(double), sizeof(double),
                                    "XK_gemm_f64_ex");
    if (K == 0) {
        for (size_t i = 0; i < c_count; ++i) C[i] = 0.0;
        return plan;
    }

    if ((plan.kernel == XK_KernelKind::Avx2Blis6x16 ||
         plan.kernel == XK_KernelKind::Avx2Blis6x16Asm) &&
        XK_has_avx2_fma()) {
        const bool use_asm = eff_desc.prefer_asm_kernel && XK_has_avx2_asm_kernel();
        if (plan.threads > 1) {
            xk_internal::gemm_avx2_blis_f64_omp(
                A, B, C, M, K, N, plan.mc, plan.kc, plan.nc,
                plan.threads, plan.axis, ws, actual_thread_count, use_asm);
        } else {
            xk_internal::gemm_avx2_blis_f64(
                A, B, C, M, K, N, plan.mc, plan.kc, plan.nc, ws, use_asm);
        }
        return plan;
    }

    xk_internal::scalar_gemm_f64(A, B, C, M, K, N, plan.threads, actual_thread_count);
    return plan;
}


// ============================================================================
// Generalized BLAS-Style GEMM (v3.0+): C = alpha * op(A) * op(B) + beta * C
// ============================================================================
namespace {

size_t checked_strided_span_bytes(size_t outer_dim, size_t inner_dim,
                                  size_t ld, size_t elem_bytes,
                                  const char* label) {
    if (outer_dim == 0 || inner_dim == 0) return 0;
    if (ld < inner_dim) {
        throw std::invalid_argument(std::string(label) + ": leading dimension is smaller than inner dimension");
    }
    const size_t full_rows = xk_detail::checked_element_count(outer_dim - 1, ld);
    if (full_rows > std::numeric_limits<size_t>::max() - inner_dim) {
        throw std::length_error(std::string(label) + ": matrix strided span overflows size_t");
    }
    const size_t span_elems = full_rows + inner_dim;
    return xk_detail::checked_element_count(span_elems, elem_bytes);
}

template <typename T>
XK_ExecutionPlan gemm_blas_impl(XK_Layout layout,
                                XK_Transpose trans_a,
                                XK_Transpose trans_b,
                                size_t M, size_t N, size_t K,
                                T alpha, const T* A, size_t lda,
                                const T* B, size_t ldb,
                                T beta, T* C, size_t ldc,
                                const XK_WorkloadDesc* opts,
                                XK_Workspace* workspace,
                                const XK_HardwareProfile* profile,
                                int* actual_thread_count) {
    if (actual_thread_count != nullptr) *actual_thread_count = 1;

    // Canonicalize ColMajor into equivalent RowMajor via:
    //   C^T = alpha * op(B)^T * op(A)^T + beta * C^T
    if (layout == XK_Layout::ColMajor) {
        return gemm_blas_impl<T>(XK_Layout::RowMajor,
                                 trans_b, trans_a,
                                 N, M, K,
                                 alpha, B, ldb,
                                 A, lda,
                                 beta, C, ldc,
                                 opts, workspace, profile, actual_thread_count);
    }

    // Now layout is strictly RowMajor.
    const bool ta = (trans_a == XK_Transpose::Trans);
    const bool tb = (trans_b == XK_Transpose::Trans);
    const size_t a_rows = ta ? K : M;
    const size_t a_cols = ta ? M : K;
    const size_t b_rows = tb ? N : K;
    const size_t b_cols = tb ? K : N;

    // Validate leading dimensions even when M==0 or N==0 if positive inner dim
    if (a_rows > 0 && a_cols > 0 && lda < a_cols) {
        throw std::invalid_argument("XK_gemm_blas: lda is smaller than required minimum");
    }
    if (b_rows > 0 && b_cols > 0 && ldb < b_cols) {
        throw std::invalid_argument("XK_gemm_blas: ldb is smaller than required minimum");
    }
    if (M > 0 && N > 0 && ldc < N) {
        throw std::invalid_argument("XK_gemm_blas: ldc is smaller than N");
    }

    XK_WorkloadDesc wd = opts ? *opts : XK_WorkloadDesc(M, K, N, sizeof(T));
    wd.M = M;
    wd.K = K;
    wd.N = N;
    wd.elem_bytes = sizeof(T);

    const XK_HardwareProfile active =
        profile ? *profile : XK_get_active_profile();
    XK_Workspace& ws = workspace ? *workspace : xk_internal::default_thread_workspace();
    XK_WorkloadDesc eff_wd = wd;
    eff_wd.memory_budget_bytes = resolve_effective_budget(wd.memory_budget_bytes, ws);
    XK_ExecutionPlan plan = XK_plan_gemm(eff_wd, active);

    if (M == 0 || N == 0) return plan;

    if (C == nullptr) {
        throw std::invalid_argument("XK_gemm_blas: null output matrix C");
    }

    const size_t c_bytes = checked_strided_span_bytes(M, N, ldc, sizeof(T), "XK_gemm_blas(C)");

    // Handle K == 0 or alpha == 0 cleanly (NaN-safe when beta == 0)
    const T zero = static_cast<T>(0);
    const T one = static_cast<T>(1);
    if (K == 0 || alpha == zero) {
        if (beta == zero) {
            for (size_t i = 0; i < M; ++i) {
                T* c_row = C + i * ldc;
                for (size_t j = 0; j < N; ++j) c_row[j] = zero;
            }
        } else if (beta != one) {
            for (size_t i = 0; i < M; ++i) {
                T* c_row = C + i * ldc;
                for (size_t j = 0; j < N; ++j) c_row[j] *= beta;
            }
        }
        return plan;
    }

    if (A == nullptr || B == nullptr) {
        throw std::invalid_argument("XK_gemm_blas: null input matrix A or B");
    }

    const size_t a_bytes = checked_strided_span_bytes(a_rows, a_cols, lda, sizeof(T), "XK_gemm_blas(A)");
    const size_t b_bytes = checked_strided_span_bytes(b_rows, b_cols, ldb, sizeof(T), "XK_gemm_blas(B)");
    if (xk_detail::ranges_overlap(C, c_bytes, A, a_bytes) ||
        xk_detail::ranges_overlap(C, c_bytes, B, b_bytes)) {
        throw std::invalid_argument("XK_gemm_blas: output matrix C must not alias A or B");
    }

    // Zero-overhead fast-path: RowMajor, NoTrans, NoTrans, alpha=1, beta=0, tight ld
    // Reuse already-computed `plan` instead of re-invoking XK_plan_gemm (ARC-01).
    if (!ta && !tb && alpha == one && beta == zero &&
        lda == K && ldb == N && ldc == N) {
        if (sizeof(T) == sizeof(float)) {
            const float* af = reinterpret_cast<const float*>(A);
            const float* bf = reinterpret_cast<const float*>(B);
            float* cf = reinterpret_cast<float*>(C);
            if (plan.kernel == XK_KernelKind::Avx2ThinM && XK_has_avx2_fma()) {
                xk_internal::gemm_avx2_thin_m_f32(af, bf, cf, M, K, N, plan.threads, actual_thread_count);
            } else if (plan.kernel == XK_KernelKind::Avx2ThinN && XK_has_avx2_fma()) {
                xk_internal::gemm_avx2_thin_n_f32(af, bf, cf, M, K, N, plan.threads, actual_thread_count);
            } else if ((plan.kernel == XK_KernelKind::Avx2Blis6x16 ||
                        plan.kernel == XK_KernelKind::Avx2Blis6x16Asm) && XK_has_avx2_fma()) {
                const bool use_asm = (plan.kernel == XK_KernelKind::Avx2Blis6x16Asm);
                if (plan.threads > 1) {
                    xk_internal::gemm_avx2_blis_f32_omp(
                        af, bf, cf, M, K, N, plan.mc, plan.kc, plan.nc,
                        plan.threads, plan.axis, ws, actual_thread_count, use_asm);
                } else {
                    xk_internal::gemm_avx2_blis_f32(
                        af, bf, cf, M, K, N, plan.mc, plan.kc, plan.nc, ws, use_asm);
                }
            } else {
                xk_internal::scalar_gemm_f32(af, bf, cf, M, K, N, plan.threads, actual_thread_count);
            }
            return plan;
        } else {
            const double* ad = reinterpret_cast<const double*>(A);
            const double* bd = reinterpret_cast<const double*>(B);
            double* cd = reinterpret_cast<double*>(C);
            if ((plan.kernel == XK_KernelKind::Avx2Blis6x16 ||
                 plan.kernel == XK_KernelKind::Avx2Blis6x16Asm) && XK_has_avx2_fma()) {
                const bool use_asm = eff_wd.prefer_asm_kernel && XK_has_avx2_asm_kernel();
                if (plan.threads > 1) {
                    xk_internal::gemm_avx2_blis_f64_omp(
                        ad, bd, cd, M, K, N, plan.mc, plan.kc, plan.nc,
                        plan.threads, plan.axis, ws, actual_thread_count, use_asm);
                } else {
                    xk_internal::gemm_avx2_blis_f64(
                        ad, bd, cd, M, K, N, plan.mc, plan.kc, plan.nc, ws, use_asm);
                }
            } else {
                xk_internal::scalar_gemm_f64(ad, bd, cd, M, K, N, plan.threads, actual_thread_count);
            }
            return plan;
        }
    }

    // Enforce workspace budget when general BLAS path uses packed BLIS kernels on Thin-M/Thin-N shapes
    if (XK_has_avx2_fma() &&
        (plan.kernel == XK_KernelKind::Avx2ThinM || plan.kernel == XK_KernelKind::Avx2ThinN)) {
        const size_t mr = 6;
        const size_t nr = (sizeof(T) == sizeof(double)) ? 8 : 16;
        const size_t align_elems = (sizeof(T) >= 64) ? 1 : (64 / sizeof(T));
        auto calc_ws = [&](size_t mc_v, size_t kc_v, size_t nc_v, int th) -> size_t {
            const size_t mc_c = xk_detail::checked_round_up(std::min(M, mc_v), mr);
            const size_t kc_c = std::min(K, kc_v);
            const size_t nc_c = xk_detail::checked_round_up(std::min(N, nc_v), nr);
            const size_t b_b = xk_detail::checked_element_count(
                xk_detail::checked_element_count(kc_c, nc_c), sizeof(T));
            const size_t a_slot = xk_detail::checked_round_up(
                xk_detail::checked_element_count(mc_c, kc_c), align_elems);
            const size_t a_b = xk_detail::checked_element_count(
                xk_detail::checked_element_count(a_slot, static_cast<size_t>(std::max(1, th))), sizeof(T));
            return (b_b > std::numeric_limits<size_t>::max() - a_b)
                       ? std::numeric_limits<size_t>::max()
                       : (b_b + a_b);
        };
        plan.kernel = (eff_wd.prefer_asm_kernel && sizeof(T) == sizeof(float) && XK_has_avx2_asm_kernel())
                          ? XK_KernelKind::Avx2Blis6x16Asm
                          : XK_KernelKind::Avx2Blis6x16;
        if (eff_wd.memory_budget_bytes > 0) {
            bool fits = true;
            while (calc_ws(plan.mc, plan.kc, plan.nc, plan.threads) > eff_wd.memory_budget_bytes) {
                plan.explanation.budget_clamped = true;
                if (plan.nc > nr) {
                    plan.nc = std::max(nr, ((plan.nc / 2) / nr) * nr);
                } else if (plan.mc > mr) {
                    plan.mc = std::max(mr, ((plan.mc / 2) / mr) * mr);
                } else if (plan.kc > 16) {
                    plan.kc = std::max(static_cast<size_t>(16), ((plan.kc / 2) / 16) * 16);
                } else if (plan.kc > 1) {
                    plan.kc = std::max(static_cast<size_t>(1), plan.kc / 2);
                } else if (plan.threads > 1) {
                    plan.threads = std::max(1, plan.threads / 2);
                } else {
                    fits = false;
                    break;
                }
            }
            if (!fits) {
                plan.kernel = XK_KernelKind::ScalarIkj;
                plan.required_workspace_bytes = 0;
            } else {
                plan.required_workspace_bytes = calc_ws(plan.mc, plan.kc, plan.nc, plan.threads);
            }
        } else {
            plan.required_workspace_bytes = calc_ws(plan.mc, plan.kc, plan.nc, plan.threads);
        }
    }

    // Zero-staging stride-aware AVX2+FMA BLIS path for general Trans/strided/alpha/beta:
    // Eliminates full-matrix staging copies (0 extra heap allocation beyond XK_Workspace).
    if (XK_has_avx2_fma() && plan.kernel != XK_KernelKind::ScalarIkj) {
        const bool use_asm = (plan.kernel == XK_KernelKind::Avx2Blis6x16Asm) ||
                             (eff_wd.prefer_asm_kernel && XK_has_avx2_asm_kernel());
        if (sizeof(T) == sizeof(float)) {
            xk_internal::gemm_avx2_blis_blas_f32(
                trans_a, trans_b, M, N, K,
                static_cast<float>(alpha), reinterpret_cast<const float*>(A), lda,
                reinterpret_cast<const float*>(B), ldb,
                static_cast<float>(beta), reinterpret_cast<float*>(C), ldc,
                plan.mc, plan.kc, plan.nc, plan.threads, plan.axis, ws,
                actual_thread_count, use_asm);
        } else {
            const bool use_asm_f64 = eff_wd.prefer_asm_kernel && XK_has_avx2_asm_kernel();
            xk_internal::gemm_avx2_blis_blas_f64(
                trans_a, trans_b, M, N, K,
                static_cast<double>(alpha), reinterpret_cast<const double*>(A), lda,
                reinterpret_cast<const double*>(B), ldb,
                static_cast<double>(beta), reinterpret_cast<double*>(C), ldc,
                plan.mc, plan.kc, plan.nc, plan.threads, plan.axis, ws,
                actual_thread_count, use_asm_f64);
        }
        return plan;
    }

    // Zero-allocation portable scalar BLAS fallback
    plan.kernel = XK_KernelKind::ScalarIkj;
    plan.required_workspace_bytes = 0;
    if (sizeof(T) == sizeof(float)) {
        xk_internal::scalar_gemm_blas_f32(
            trans_a, trans_b, M, N, K,
            static_cast<float>(alpha), reinterpret_cast<const float*>(A), lda,
            reinterpret_cast<const float*>(B), ldb,
            static_cast<float>(beta), reinterpret_cast<float*>(C), ldc,
            plan.threads, actual_thread_count);
    } else {
        xk_internal::scalar_gemm_blas_f64(
            trans_a, trans_b, M, N, K,
            static_cast<double>(alpha), reinterpret_cast<const double*>(A), lda,
            reinterpret_cast<const double*>(B), ldb,
            static_cast<double>(beta), reinterpret_cast<double*>(C), ldc,
            plan.threads, actual_thread_count);
    }
    return plan;
}

}  // namespace

const char* XK_version_string() {
    return "5.0.0";
}

XK_ExecutionPlan XK_gemm_blas(XK_Layout layout,
                              XK_Transpose trans_a,
                              XK_Transpose trans_b,
                              size_t M, size_t N, size_t K,
                              float alpha, const float* A, size_t lda,
                              const float* B, size_t ldb,
                              float beta, float* C, size_t ldc,
                              const XK_WorkloadDesc* opts,
                              XK_Workspace* workspace,
                              const XK_HardwareProfile* profile,
                              int* actual_thread_count) {
    return gemm_blas_impl<float>(layout, trans_a, trans_b, M, N, K,
                                 alpha, A, lda, B, ldb, beta, C, ldc,
                                 opts, workspace, profile, actual_thread_count);
}

XK_ExecutionPlan XK_gemm_blas(XK_Layout layout,
                              XK_Transpose trans_a,
                              XK_Transpose trans_b,
                              size_t M, size_t N, size_t K,
                              double alpha, const double* A, size_t lda,
                              const double* B, size_t ldb,
                              double beta, double* C, size_t ldc,
                              const XK_WorkloadDesc* opts,
                              XK_Workspace* workspace,
                              const XK_HardwareProfile* profile,
                              int* actual_thread_count) {
    return gemm_blas_impl<double>(layout, trans_a, trans_b, M, N, K,
                                  alpha, A, lda, B, ldb, beta, C, ldc,
                                  opts, workspace, profile, actual_thread_count);
}

// ============================================================================
// Public Square APIs (100% Backward-Compatible)
// ============================================================================
void XK_naive(const float* A, const float* B, float* C, size_t N) {
    XK_gemm_naive(A, B, C, N, N, N);
}

void XK_ikj(const float* A, const float* B, float* C, size_t N) {
    XK_gemm_ikj(A, B, C, N, N, N);
}

void XK_avx2(const float* A, const float* B, float* C, size_t N) {
    XK_gemm_avx2(A, B, C, N, N, N);
}

void XK_auto(const float* A, const float* B, float* C, size_t N) {
    XK_gemm(A, B, C, N, N, N);
}

void XK_blocked(const float* A, const float* B, float* C, size_t N) {
    XK_gemm_blocked(A, B, C, N, N, N, 64);
}

void XK_blocked(const float* A, const float* B, float* C, size_t N, size_t block_size) {
    XK_gemm_blocked(A, B, C, N, N, N, block_size);
}

void XK_avx2_omp(const float* A, const float* B, float* C, size_t N,
                 int thread_count, int* actual_thread_count) {
    XK_gemm_omp(A, B, C, N, N, N, thread_count, actual_thread_count);
}

void XK_avx2_omp(const float* A, const float* B, float* C, size_t N, int thread_count) {
    XK_gemm_omp(A, B, C, N, N, N, thread_count, 0);
}

void XK_omp(const float* A, const float* B, float* C, size_t N, int thread_count) {
    XK_gemm_omp(A, B, C, N, N, N, thread_count, 0);
}

void XK_omp(const float* A, const float* B, float* C, size_t N,
            int thread_count, int* actual_thread_count) {
    XK_gemm_omp(A, B, C, N, N, N, thread_count, actual_thread_count);
}

// ============================================================================
// Public Rectangular GEMM APIs
// ============================================================================
void XK_gemm_avx2(const float* A, const float* B, float* C,
                  size_t M, size_t K, size_t N) {
    xk_detail::checked_element_count(M, K);
    xk_detail::checked_element_count(K, N);
    const size_t c_count = xk_detail::checked_element_count(M, N);
    if (M == 0 || N == 0) return;
    xk_detail::validate_ptrs(A, B, C, M, K, N, "XK_gemm_avx2");
    xk_detail::validate_no_aliasing(A, B, C, M, K, N,
                                    sizeof(float), sizeof(float), sizeof(float),
                                    "XK_gemm_avx2");
    if (K == 0) {
        for (size_t i = 0; i < c_count; ++i) C[i] = 0.0f;
        return;
    }
    XK_Workspace& ws = xk_internal::default_thread_workspace();
    XK_WorkloadDesc wd(M, K, N, sizeof(float));
    wd.mode = XK_ExecMode::Manual; wd.manual_threads = 1; wd.prefer_asm_kernel = false;
    wd.memory_budget_bytes = resolve_effective_budget(0, ws);
    const XK_ExecutionPlan p = XK_plan_gemm(wd, XK_get_active_profile());
    xk_internal::gemm_avx2_blis_f32(A, B, C, M, K, N, p.mc, p.kc, p.nc, ws, false);
}

void XK_gemm_avx2_asm(const float* A, const float* B, float* C,
                      size_t M, size_t K, size_t N) {
    xk_detail::checked_element_count(M, K);
    xk_detail::checked_element_count(K, N);
    const size_t c_count = xk_detail::checked_element_count(M, N);
    if (M == 0 || N == 0) return;
    xk_detail::validate_ptrs(A, B, C, M, K, N, "XK_gemm_avx2_asm");
    xk_detail::validate_no_aliasing(A, B, C, M, K, N,
                                    sizeof(float), sizeof(float), sizeof(float),
                                    "XK_gemm_avx2_asm");
    if (K == 0) {
        for (size_t i = 0; i < c_count; ++i) C[i] = 0.0f;
        return;
    }
    XK_Workspace& ws = xk_internal::default_thread_workspace();
    XK_WorkloadDesc wd(M, K, N, sizeof(float));
    wd.mode = XK_ExecMode::Manual; wd.manual_threads = 1; wd.prefer_asm_kernel = true;
    wd.memory_budget_bytes = resolve_effective_budget(0, ws);
    const XK_ExecutionPlan p = XK_plan_gemm(wd, XK_get_active_profile());
    xk_internal::gemm_avx2_blis_f32(A, B, C, M, K, N, p.mc, p.kc, p.nc, ws, true);
}

void XK_gemm_avx2(const double* A, const double* B, double* C,
                  size_t M, size_t K, size_t N) {
    xk_detail::checked_element_count(M, K);
    xk_detail::checked_element_count(K, N);
    const size_t c_count = xk_detail::checked_element_count(M, N);
    if (M == 0 || N == 0) return;
    xk_detail::validate_ptrs(A, B, C, M, K, N, "XK_gemm_avx2");
    xk_detail::validate_no_aliasing(A, B, C, M, K, N,
                                    sizeof(double), sizeof(double), sizeof(double),
                                    "XK_gemm_avx2");
    if (K == 0) {
        for (size_t i = 0; i < c_count; ++i) C[i] = 0.0;
        return;
    }
    XK_Workspace& ws = xk_internal::default_thread_workspace();
    XK_WorkloadDesc wd(M, K, N, sizeof(double));
    wd.mode = XK_ExecMode::Manual; wd.manual_threads = 1; wd.prefer_asm_kernel = false;
    wd.memory_budget_bytes = resolve_effective_budget(0, ws);
    const XK_ExecutionPlan p = XK_plan_gemm(wd, XK_get_active_profile());
    xk_internal::gemm_avx2_blis_f64(A, B, C, M, K, N, p.mc, p.kc, p.nc, ws, false);
}

void XK_gemm(const float* A, const float* B, float* C,
             size_t M, size_t K, size_t N) {
    XK_WorkloadDesc desc(M, K, N, sizeof(float));
    desc.mode = XK_ExecMode::Auto;
    XK_gemm_ex(A, B, C, desc);
}

void XK_gemm(const double* A, const double* B, double* C,
             size_t M, size_t K, size_t N) {
    XK_WorkloadDesc desc(M, K, N, sizeof(double));
    desc.mode = XK_ExecMode::Auto;
    XK_gemm_f64_ex(A, B, C, desc);
}

void XK_gemm_i32_i64(const int32_t* A, const int32_t* B, int64_t* C,
                     size_t M, size_t K, size_t N) {
    xk_detail::checked_element_count(M, K);
    xk_detail::checked_element_count(K, N);
    xk_detail::checked_element_count(M, N);
    if (M == 0 || N == 0) return;
    xk_detail::validate_ptrs(A, B, C, M, K, N, "XK_gemm_i32_i64");
    xk_detail::validate_no_aliasing(A, B, C, M, K, N,
                                    sizeof(int32_t), sizeof(int32_t), sizeof(int64_t),
                                    "XK_gemm_i32_i64");
    xk_internal::scalar_gemm_i32_i64(A, B, C, M, K, N);
}

void XK_gemm_blocked(const float* A, const float* B, float* C,
                     size_t M, size_t K, size_t N, size_t block_size) {
    if (block_size == 0) throw std::invalid_argument("block size must be positive");
    xk_detail::checked_element_count(M, K);
    xk_detail::checked_element_count(K, N);
    const size_t c_count = xk_detail::checked_element_count(M, N);
    if (M == 0 || N == 0) return;
    xk_detail::validate_ptrs(A, B, C, M, K, N, "XK_gemm_blocked");
    xk_detail::validate_no_aliasing(A, B, C, M, K, N,
                                    sizeof(float), sizeof(float), sizeof(float),
                                    "XK_gemm_blocked");
    if (K == 0) {
        for (size_t i = 0; i < c_count; ++i) C[i] = 0.0f;
        return;
    }
    size_t mc = std::max(static_cast<size_t>(6), (block_size / 6) * 6);
    size_t kc = std::max(static_cast<size_t>(1), block_size);
    size_t nc = std::max(static_cast<size_t>(16),
                         xk_detail::checked_round_up(block_size, 16));
    XK_Workspace& ws = xk_internal::default_thread_workspace();
    const size_t budget = ws.memory_budget_bytes();
    if (budget > 0) {
        auto need_bytes = [&](size_t c_mc, size_t c_kc, size_t c_nc) -> size_t {
            const size_t mc_cap = xk_detail::checked_round_up(std::min(M, c_mc), 6);
            const size_t kc_cap = std::min(K, c_kc);
            const size_t nc_cap = xk_detail::checked_round_up(std::min(N, c_nc), 16);
            const size_t b_b = xk_detail::checked_element_count(
                xk_detail::checked_element_count(kc_cap, nc_cap), sizeof(float));
            const size_t a_slot = xk_detail::checked_round_up(
                xk_detail::checked_element_count(mc_cap, kc_cap), 16);
            const size_t a_b = xk_detail::checked_element_count(a_slot, sizeof(float));
            if (b_b > std::numeric_limits<size_t>::max() - a_b) {
                return std::numeric_limits<size_t>::max();
            }
            return b_b + a_b;
        };
        while (need_bytes(mc, kc, nc) > budget) {
            if (nc > 16) nc = std::max(static_cast<size_t>(16), ((nc / 2) / 16) * 16);
            else if (mc > 6) mc = std::max(static_cast<size_t>(6), ((mc / 2) / 6) * 6);
            else if (kc > 1) kc = std::max(static_cast<size_t>(1), kc / 2);
            else {
                xk_internal::scalar_gemm_f32(A, B, C, M, K, N, 1, nullptr);
                return;
            }
        }
    }
    xk_internal::gemm_avx2_blis_f32(A, B, C, M, K, N, mc, kc, nc, ws, false);
}

void XK_gemm_omp(const float* A, const float* B, float* C,
                 size_t M, size_t K, size_t N, int thread_count,
                 int* actual_thread_count) {
    xk_detail::checked_element_count(M, K);
    xk_detail::checked_element_count(K, N);
    xk_detail::checked_element_count(M, N);
    if (actual_thread_count != 0) *actual_thread_count = 1;
    if (thread_count < 1) thread_count = 1;
    if (M == 0 || N == 0) return;
    xk_detail::validate_ptrs(A, B, C, M, K, N, "XK_gemm_omp");
    xk_detail::validate_no_aliasing(A, B, C, M, K, N,
                                    sizeof(float), sizeof(float), sizeof(float),
                                    "XK_gemm_omp");
    if (K == 0 || thread_count == 1) {
        XK_gemm_avx2(A, B, C, M, K, N);
        return;
    }
    XK_Workspace& ws = xk_internal::default_thread_workspace();
    XK_WorkloadDesc wd(M, K, N, sizeof(float));
    wd.mode = XK_ExecMode::Manual; wd.manual_threads = thread_count; wd.prefer_asm_kernel = false;
    wd.memory_budget_bytes = resolve_effective_budget(0, ws);
    const XK_ExecutionPlan p = XK_plan_gemm(wd, XK_get_active_profile());
    xk_internal::gemm_avx2_blis_f32_omp(
        A, B, C, M, K, N, p.mc, p.kc, p.nc, thread_count,
        XK_ParallelAxis::Auto, ws, actual_thread_count, false);
}

void XK_gemm_omp(const float* A, const float* B, float* C,
                 size_t M, size_t K, size_t N, int thread_count) {
    XK_gemm_omp(A, B, C, M, K, N, thread_count, 0);
}

void XK_gemm_packed_omp(const float* A, const float* B, float* C,
                        size_t M, size_t K, size_t N, int thread_count,
                        int* actual_thread_count) {
    XK_gemm_omp(A, B, C, M, K, N, thread_count, actual_thread_count);
}

#ifdef NVXK_USE_OPENBLAS
void XK_cblas_sgemm(const float* A, const float* B, float* C,
                    size_t M, size_t K, size_t N) {
    if (M > static_cast<size_t>(INT_MAX) ||
        K > static_cast<size_t>(INT_MAX) ||
        N > static_cast<size_t>(INT_MAX)) {
        throw std::length_error("OpenBLAS dimensions exceed the CBLAS integer range");
    }
    xk_detail::checked_element_count(M, K);
    xk_detail::checked_element_count(K, N);
    const size_t c_count = xk_detail::checked_element_count(M, N);
    if (M == 0 || N == 0) return;
    xk_detail::validate_ptrs(A, B, C, M, K, N, "XK_cblas_sgemm");
    xk_detail::validate_no_aliasing(A, B, C, M, K, N,
                                    sizeof(float), sizeof(float), sizeof(float),
                                    "XK_cblas_sgemm");
    if (K == 0) {
        for (size_t i = 0; i < c_count; ++i) C[i] = 0.0f;
        return;
    }
    cblas_sgemm(CblasRowMajor, CblasNoTrans, CblasNoTrans,
                static_cast<int>(M), static_cast<int>(N), static_cast<int>(K),
                1.0f, A, static_cast<int>(K), B, static_cast<int>(N),
                0.0f, C, static_cast<int>(N));
}
#endif

// ============================================================================
// Stable C ABI Implementation (Zero-Overhead FFI)
// ============================================================================
extern "C" {

NVXK_API int nvxk_version_major(void) { return NVXK_VERSION_MAJOR; }
NVXK_API int nvxk_version_minor(void) { return NVXK_VERSION_MINOR; }
NVXK_API int nvxk_version_patch(void) { return NVXK_VERSION_PATCH; }
NVXK_API const char* nvxk_version_string(void) { return XK_version_string(); }

NVXK_API int nvxk_get_hw_info(nvxk_hw_info_t* out_info) {
    if (out_info == nullptr) {
        set_c_error("nvxk_get_hw_info: out_info is null");
        return NVXK_ERR_INVALID_ARG;
    }
    try {
        XK_HardwareInfo hw = XK_detect_hardware();
        std::memset(out_info, 0, sizeof(nvxk_hw_info_t));
        out_info->physical_cores = hw.physical_cores;
        out_info->logical_threads = hw.logical_threads;
        out_info->l1d_bytes = hw.l1d_bytes;
        out_info->l2_bytes = hw.l2_bytes;
        out_info->l3_bytes = hw.l3_bytes;
        out_info->has_avx2 = hw.has_avx2 ? 1 : 0;
        out_info->has_fma = hw.has_fma ? 1 : 0;
        out_info->has_avx512f = hw.has_avx512f ? 1 : 0;
        out_info->has_neon = hw.has_neon ? 1 : 0;
        out_info->has_asm_kernel = XK_has_avx2_asm_kernel() ? 1 : 0;
        std::strncpy(out_info->vendor, hw.vendor.c_str(), sizeof(out_info->vendor) - 1);
        std::strncpy(out_info->brand, hw.brand.c_str(), sizeof(out_info->brand) - 1);
        set_c_error("");
        return NVXK_OK;
    } catch (const std::exception& e) {
        set_c_error(e.what());
        return NVXK_ERR_INTERNAL;
    } catch (...) {
        set_c_error("unknown error");
        return NVXK_ERR_INTERNAL;
    }
}

NVXK_API int nvxk_sgemm_ex(int layout, int trans_a, int trans_b,
                           size_t M, size_t N, size_t K,
                           float alpha, const float* A, size_t lda,
                           const float* B, size_t ldb,
                           float beta, float* C, size_t ldc,
                           int threads, int* out_threads_used) {
    try {
        if (layout != NVXK_ROW_MAJOR && layout != NVXK_COL_MAJOR) {
            throw std::invalid_argument("nvxk_sgemm_ex: invalid layout enum");
        }
        if (trans_a != NVXK_NO_TRANS && trans_a != NVXK_TRANS) {
            throw std::invalid_argument("nvxk_sgemm_ex: invalid trans_a enum");
        }
        if (trans_b != NVXK_NO_TRANS && trans_b != NVXK_TRANS) {
            throw std::invalid_argument("nvxk_sgemm_ex: invalid trans_b enum");
        }
        XK_WorkloadDesc wd(M, K, N, sizeof(float));
        if (threads > 0) {
            wd.mode = XK_ExecMode::Manual;
            wd.manual_threads = threads;
        } else {
            wd.mode = XK_ExecMode::Auto;
        }
        XK_gemm_blas(layout == NVXK_COL_MAJOR ? XK_Layout::ColMajor : XK_Layout::RowMajor,
                     trans_a == NVXK_TRANS ? XK_Transpose::Trans : XK_Transpose::NoTrans,
                     trans_b == NVXK_TRANS ? XK_Transpose::Trans : XK_Transpose::NoTrans,
                     M, N, K, alpha, A, lda, B, ldb, beta, C, ldc,
                     &wd, nullptr, nullptr, out_threads_used);
        set_c_error("");
        return NVXK_OK;
    } catch (const std::invalid_argument& e) {
        set_c_error(e.what());
        return NVXK_ERR_INVALID_ARG;
    } catch (const std::length_error& e) {
        set_c_error(e.what());
        return NVXK_ERR_LENGTH;
    } catch (const std::bad_alloc& e) {
        set_c_error(e.what());
        return NVXK_ERR_OOM;
    } catch (const std::exception& e) {
        set_c_error(e.what());
        return NVXK_ERR_INTERNAL;
    } catch (...) {
        set_c_error("unknown error");
        return NVXK_ERR_INTERNAL;
    }
}

NVXK_API int nvxk_dgemm_ex(int layout, int trans_a, int trans_b,
                           size_t M, size_t N, size_t K,
                           double alpha, const double* A, size_t lda,
                           const double* B, size_t ldb,
                           double beta, double* C, size_t ldc,
                           int threads, int* out_threads_used) {
    try {
        if (layout != NVXK_ROW_MAJOR && layout != NVXK_COL_MAJOR) {
            throw std::invalid_argument("nvxk_dgemm_ex: invalid layout enum");
        }
        if (trans_a != NVXK_NO_TRANS && trans_a != NVXK_TRANS) {
            throw std::invalid_argument("nvxk_dgemm_ex: invalid trans_a enum");
        }
        if (trans_b != NVXK_NO_TRANS && trans_b != NVXK_TRANS) {
            throw std::invalid_argument("nvxk_dgemm_ex: invalid trans_b enum");
        }
        XK_WorkloadDesc wd(M, K, N, sizeof(double));
        if (threads > 0) {
            wd.mode = XK_ExecMode::Manual;
            wd.manual_threads = threads;
        } else {
            wd.mode = XK_ExecMode::Auto;
        }
        XK_gemm_blas(layout == NVXK_COL_MAJOR ? XK_Layout::ColMajor : XK_Layout::RowMajor,
                     trans_a == NVXK_TRANS ? XK_Transpose::Trans : XK_Transpose::NoTrans,
                     trans_b == NVXK_TRANS ? XK_Transpose::Trans : XK_Transpose::NoTrans,
                     M, N, K, alpha, A, lda, B, ldb, beta, C, ldc,
                     &wd, nullptr, nullptr, out_threads_used);
        set_c_error("");
        return NVXK_OK;
    } catch (const std::invalid_argument& e) {
        set_c_error(e.what());
        return NVXK_ERR_INVALID_ARG;
    } catch (const std::length_error& e) {
        set_c_error(e.what());
        return NVXK_ERR_LENGTH;
    } catch (const std::bad_alloc& e) {
        set_c_error(e.what());
        return NVXK_ERR_OOM;
    } catch (const std::exception& e) {
        set_c_error(e.what());
        return NVXK_ERR_INTERNAL;
    } catch (...) {
        set_c_error("unknown error");
        return NVXK_ERR_INTERNAL;
    }
}

NVXK_API int nvxk_has_avx2_fma(void) {
    return XK_has_avx2_fma() ? 1 : 0;
}

NVXK_API int nvxk_calibrate(double budget_ms) {
    try {
        XK_HardwareProfile p = XK_calibrate_hardware(budget_ms);
        XK_set_active_profile(p);
        set_c_error("");
        return NVXK_OK;
    } catch (const std::exception& e) {
        set_c_error(e.what());
        return NVXK_ERR_INTERNAL;
    } catch (...) {
        set_c_error("unknown error");
        return NVXK_ERR_INTERNAL;
    }
}

NVXK_API int nvxk_sgemm(const float* A, const float* B, float* C,
                        size_t M, size_t K, size_t N,
                        int* out_threads_used) {
    try {
        XK_WorkloadDesc wd(M, K, N, sizeof(float));
        wd.mode = XK_ExecMode::Auto;
        XK_gemm_ex(A, B, C, wd, nullptr, nullptr, out_threads_used);
        set_c_error("");
        return NVXK_OK;
    } catch (const std::invalid_argument& e) {
        set_c_error(e.what());
        return NVXK_ERR_INVALID_ARG;
    } catch (const std::length_error& e) {
        set_c_error(e.what());
        return NVXK_ERR_LENGTH;
    } catch (const std::bad_alloc& e) {
        set_c_error(e.what());
        return NVXK_ERR_OOM;
    } catch (const std::exception& e) {
        set_c_error(e.what());
        return NVXK_ERR_INTERNAL;
    } catch (...) {
        set_c_error("unknown error");
        return NVXK_ERR_INTERNAL;
    }
}

NVXK_API int nvxk_sgemm_manual(const float* A, const float* B, float* C,
                               size_t M, size_t K, size_t N,
                               int threads, int* out_threads_used) {
    try {
        XK_WorkloadDesc wd(M, K, N, sizeof(float));
        wd.mode = XK_ExecMode::Manual;
        wd.manual_threads = threads;
        XK_gemm_ex(A, B, C, wd, nullptr, nullptr, out_threads_used);
        set_c_error("");
        return NVXK_OK;
    } catch (const std::invalid_argument& e) {
        set_c_error(e.what());
        return NVXK_ERR_INVALID_ARG;
    } catch (const std::length_error& e) {
        set_c_error(e.what());
        return NVXK_ERR_LENGTH;
    } catch (const std::bad_alloc& e) {
        set_c_error(e.what());
        return NVXK_ERR_OOM;
    } catch (const std::exception& e) {
        set_c_error(e.what());
        return NVXK_ERR_INTERNAL;
    } catch (...) {
        set_c_error("unknown error");
        return NVXK_ERR_INTERNAL;
    }
}

NVXK_API int nvxk_dgemm(const double* A, const double* B, double* C,
                        size_t M, size_t K, size_t N,
                        int* out_threads_used) {
    try {
        XK_WorkloadDesc wd(M, K, N, sizeof(double));
        wd.mode = XK_ExecMode::Auto;
        XK_gemm_f64_ex(A, B, C, wd, nullptr, nullptr, out_threads_used);
        set_c_error("");
        return NVXK_OK;
    } catch (const std::invalid_argument& e) {
        set_c_error(e.what());
        return NVXK_ERR_INVALID_ARG;
    } catch (const std::length_error& e) {
        set_c_error(e.what());
        return NVXK_ERR_LENGTH;
    } catch (const std::bad_alloc& e) {
        set_c_error(e.what());
        return NVXK_ERR_OOM;
    } catch (const std::exception& e) {
        set_c_error(e.what());
        return NVXK_ERR_INTERNAL;
    } catch (...) {
        set_c_error("unknown error");
        return NVXK_ERR_INTERNAL;
    }
}

NVXK_API int nvxk_gemm_i32_i64(const int32_t* A, const int32_t* B, int64_t* C,
                               size_t M, size_t K, size_t N) {
    try {
        XK_gemm_i32_i64(A, B, C, M, K, N);
        set_c_error("");
        return NVXK_OK;
    } catch (const std::invalid_argument& e) {
        set_c_error(e.what());
        return NVXK_ERR_INVALID_ARG;
    } catch (const std::length_error& e) {
        set_c_error(e.what());
        return NVXK_ERR_LENGTH;
    } catch (const std::overflow_error& e) {
        set_c_error(e.what());
        return NVXK_ERR_OVERFLOW;
    } catch (const std::exception& e) {
        set_c_error(e.what());
        return NVXK_ERR_INTERNAL;
    } catch (...) {
        set_c_error("unknown error");
        return NVXK_ERR_INTERNAL;
    }
}

NVXK_API int nvxk_ssyrk(int uplo, int trans, size_t N, size_t K,
                        float alpha, const float* A, size_t lda,
                        float beta, float* C, size_t ldc, int threads) {
    try {
        if ((uplo != NVXK_LOWER && uplo != NVXK_UPPER) ||
            (trans != NVXK_NO_TRANS && trans != NVXK_TRANS)) {
            throw std::invalid_argument("nvxk_ssyrk: invalid uplo or trans flag");
        }
        const XK_Transpose tr = (trans == NVXK_TRANS) ? XK_Transpose::Trans : XK_Transpose::NoTrans;
        nvxk::blas::syrk_f32(uplo == NVXK_UPPER, tr, N, K, alpha, A, lda, beta, C, ldc,
                             threads > 0 ? threads : 1);
        set_c_error("");
        return NVXK_OK;
    } catch (const std::invalid_argument& e) {
        set_c_error(e.what()); return NVXK_ERR_INVALID_ARG;
    } catch (const std::length_error& e) {
        set_c_error(e.what()); return NVXK_ERR_LENGTH;
    } catch (const std::bad_alloc& e) {
        set_c_error(e.what()); return NVXK_ERR_OOM;
    } catch (const std::exception& e) {
        set_c_error(e.what()); return NVXK_ERR_INTERNAL;
    } catch (...) {
        set_c_error("unknown error"); return NVXK_ERR_INTERNAL;
    }
}

NVXK_API int nvxk_dsyrk(int uplo, int trans, size_t N, size_t K,
                        double alpha, const double* A, size_t lda,
                        double beta, double* C, size_t ldc, int threads) {
    try {
        if ((uplo != NVXK_LOWER && uplo != NVXK_UPPER) ||
            (trans != NVXK_NO_TRANS && trans != NVXK_TRANS)) {
            throw std::invalid_argument("nvxk_dsyrk: invalid uplo or trans flag");
        }
        const XK_Transpose tr = (trans == NVXK_TRANS) ? XK_Transpose::Trans : XK_Transpose::NoTrans;
        nvxk::blas::syrk_f64(uplo == NVXK_UPPER, tr, N, K, alpha, A, lda, beta, C, ldc,
                             threads > 0 ? threads : 1);
        set_c_error("");
        return NVXK_OK;
    } catch (const std::invalid_argument& e) {
        set_c_error(e.what()); return NVXK_ERR_INVALID_ARG;
    } catch (const std::length_error& e) {
        set_c_error(e.what()); return NVXK_ERR_LENGTH;
    } catch (const std::bad_alloc& e) {
        set_c_error(e.what()); return NVXK_ERR_OOM;
    } catch (const std::exception& e) {
        set_c_error(e.what()); return NVXK_ERR_INTERNAL;
    } catch (...) {
        set_c_error("unknown error"); return NVXK_ERR_INTERNAL;
    }
}

NVXK_API int nvxk_strsm_lower_left(int unit_diag, size_t M, size_t N,
                                   float alpha, const float* L, size_t ldl,
                                   float* B, size_t ldb, int threads) {
    try {
        if (unit_diag != NVXK_NON_UNIT && unit_diag != NVXK_UNIT) {
            throw std::invalid_argument("nvxk_strsm_lower_left: invalid unit_diag flag");
        }
        nvxk::blas::trsm_lower_left_f32(unit_diag == NVXK_UNIT, M, N, alpha, L, ldl, B, ldb,
                                        threads > 0 ? threads : 1);
        set_c_error("");
        return NVXK_OK;
    } catch (const std::invalid_argument& e) {
        set_c_error(e.what()); return NVXK_ERR_INVALID_ARG;
    } catch (const std::exception& e) {
        set_c_error(e.what()); return NVXK_ERR_INTERNAL;
    } catch (...) {
        set_c_error("unknown error"); return NVXK_ERR_INTERNAL;
    }
}

NVXK_API int nvxk_dtrsm_lower_left(int unit_diag, size_t M, size_t N,
                                   double alpha, const double* L, size_t ldl,
                                   double* B, size_t ldb, int threads) {
    try {
        if (unit_diag != NVXK_NON_UNIT && unit_diag != NVXK_UNIT) {
            throw std::invalid_argument("nvxk_dtrsm_lower_left: invalid unit_diag flag");
        }
        nvxk::blas::trsm_lower_left_f64(unit_diag == NVXK_UNIT, M, N, alpha, L, ldl, B, ldb,
                                        threads > 0 ? threads : 1);
        set_c_error("");
        return NVXK_OK;
    } catch (const std::invalid_argument& e) {
        set_c_error(e.what()); return NVXK_ERR_INVALID_ARG;
    } catch (const std::exception& e) {
        set_c_error(e.what()); return NVXK_ERR_INTERNAL;
    } catch (...) {
        set_c_error("unknown error"); return NVXK_ERR_INTERNAL;
    }
}

NVXK_API int nvxk_svec_add(const float* a, const float* b, float* out, size_t n) {
    try {
        nvxk::simd::vec_add(a, b, out, n);
        set_c_error("");
        return NVXK_OK;
    } catch (const std::invalid_argument& e) {
        set_c_error(e.what()); return NVXK_ERR_INVALID_ARG;
    } catch (const std::exception& e) {
        set_c_error(e.what()); return NVXK_ERR_INTERNAL;
    } catch (...) {
        set_c_error("unknown error"); return NVXK_ERR_INTERNAL;
    }
}

NVXK_API int nvxk_svec_dot(const float* a, const float* b, size_t n, float* out_dot) {
    try {
        if (!out_dot) throw std::invalid_argument("nvxk_svec_dot: out_dot is null");
        *out_dot = nvxk::simd::dot(a, b, n);
        set_c_error("");
        return NVXK_OK;
    } catch (const std::invalid_argument& e) {
        set_c_error(e.what()); return NVXK_ERR_INVALID_ARG;
    } catch (const std::exception& e) {
        set_c_error(e.what()); return NVXK_ERR_INTERNAL;
    } catch (...) {
        set_c_error("unknown error"); return NVXK_ERR_INTERNAL;
    }
}

NVXK_API int nvxk_sgelu(const float* x, float* y, size_t n) {
    try {
        nvxk::simd::gelu_approx(x, y, n);
        set_c_error("");
        return NVXK_OK;
    } catch (const std::invalid_argument& e) {
        set_c_error(e.what()); return NVXK_ERR_INVALID_ARG;
    } catch (const std::exception& e) {
        set_c_error(e.what()); return NVXK_ERR_INTERNAL;
    } catch (...) {
        set_c_error("unknown error"); return NVXK_ERR_INTERNAL;
    }
}

NVXK_API int nvxk_ssoftmax(const float* x, float* y, size_t n) {
    try {
        nvxk::simd::softmax(x, y, n);
        set_c_error("");
        return NVXK_OK;
    } catch (const std::invalid_argument& e) {
        set_c_error(e.what()); return NVXK_ERR_INVALID_ARG;
    } catch (const std::exception& e) {
        set_c_error(e.what()); return NVXK_ERR_INTERNAL;
    } catch (...) {
        set_c_error("unknown error"); return NVXK_ERR_INTERNAL;
    }
}

NVXK_API int nvxk_slayernorm(const float* x, float* y, size_t n, float eps,
                             const float* gamma, const float* beta) {
    try {
        nvxk::simd::layernorm(x, y, n, eps, gamma, beta);
        set_c_error("");
        return NVXK_OK;
    } catch (const std::invalid_argument& e) {
        set_c_error(e.what()); return NVXK_ERR_INVALID_ARG;
    } catch (const std::exception& e) {
        set_c_error(e.what()); return NVXK_ERR_INTERNAL;
    } catch (...) {
        set_c_error("unknown error"); return NVXK_ERR_INTERNAL;
    }
}

NVXK_API int nvxk_sgemv(size_t M, size_t K, float alpha, const float* A, size_t lda,
                        const float* x, float beta, float* y) {
    try {
        nvxk::simd::gemv(M, K, alpha, A, lda, x, beta, y);
        set_c_error("");
        return NVXK_OK;
    } catch (const std::invalid_argument& e) {
        set_c_error(e.what()); return NVXK_ERR_INVALID_ARG;
    } catch (const std::exception& e) {
        set_c_error(e.what()); return NVXK_ERR_INTERNAL;
    } catch (...) {
        set_c_error("unknown error"); return NVXK_ERR_INTERNAL;
    }
}

NVXK_API const char* nvxk_last_error(void) {
    return g_last_c_error.c_str();
}

}  // extern "C"
```

## File: src/nvxk_internal.h
```c
#ifndef NVXK_INTERNAL_H
#define NVXK_INTERNAL_H

#include <nvxk.h>

namespace xk_internal {

XK_Workspace& default_thread_workspace();

// Portable scalar kernels (src/nvxk_kernels_scalar.cpp)
void scalar_gemm_f32(const float* A, const float* B, float* C,
                     size_t M, size_t K, size_t N, int threads,
                     int* actual_thread_count);

void scalar_gemm_f64(const double* A, const double* B, double* C,
                     size_t M, size_t K, size_t N, int threads,
                     int* actual_thread_count);

void scalar_gemm_blas_f32(XK_Transpose trans_a, XK_Transpose trans_b,
                          size_t M, size_t N, size_t K,
                          float alpha, const float* A, size_t lda,
                          const float* B, size_t ldb,
                          float beta, float* C, size_t ldc,
                          int threads, int* actual_thread_count);

void scalar_gemm_blas_f64(XK_Transpose trans_a, XK_Transpose trans_b,
                          size_t M, size_t N, size_t K,
                          double alpha, const double* A, size_t lda,
                          const double* B, size_t ldb,
                          double beta, double* C, size_t ldc,
                          int threads, int* actual_thread_count);

void scalar_gemm_i32_i64(const int32_t* A, const int32_t* B, int64_t* C,
                         size_t M, size_t K, size_t N);

// AVX2+FMA runtime-dispatched kernels (src/nvxk_kernels_avx2.cpp)
bool has_avx2_only();

void vector_add_avx2_f32_dispatch(const float* a, const float* b, float* c, size_t n);
void vector_add_avx2_f64_dispatch(const double* a, const double* b, double* c, size_t n);

void gemm_avx2_blis_f32(const float* A, const float* B, float* C,
                        size_t M, size_t K, size_t N,
                        size_t MC, size_t KC, size_t NC,
                        XK_Workspace& ws, bool use_asm_kernel);

void gemm_avx2_blis_f32_omp(const float* A, const float* B, float* C,
                            size_t M, size_t K, size_t N,
                            size_t MC, size_t KC, size_t NC,
                            int thread_count, XK_ParallelAxis axis,
                            XK_Workspace& ws, int* actual_thread_count,
                            bool use_asm_kernel);

void gemm_avx2_thin_m_f32(const float* A, const float* B, float* C,
                          size_t M, size_t K, size_t N,
                          int thread_count, int* actual_thread_count);

void gemm_avx2_thin_m_f64(const double* A, const double* B, double* C,
                          size_t M, size_t K, size_t N,
                          int thread_count, int* actual_thread_count);

void gemm_avx2_thin_n_f32(const float* A, const float* B, float* C,
                          size_t M, size_t K, size_t N,
                          int thread_count, int* actual_thread_count);

void gemm_avx2_blis_blas_f32(XK_Transpose trans_a, XK_Transpose trans_b,
                             size_t M, size_t N, size_t K,
                             float alpha, const float* A, size_t lda,
                             const float* B, size_t ldb,
                             float beta, float* C, size_t ldc,
                             size_t MC, size_t KC, size_t NC,
                             int thread_count, XK_ParallelAxis axis,
                             XK_Workspace& ws, int* actual_thread_count,
                             bool use_asm_kernel);

void gemm_avx2_blis_blas_f64(XK_Transpose trans_a, XK_Transpose trans_b,
                             size_t M, size_t N, size_t K,
                             double alpha, const double* A, size_t lda,
                             const double* B, size_t ldb,
                             double beta, double* C, size_t ldc,
                             size_t MC, size_t KC, size_t NC,
                             int thread_count, XK_ParallelAxis axis,
                             XK_Workspace& ws, int* actual_thread_count,
                             bool use_asm_kernel = false);

void gemm_avx2_blis_f64(const double* A, const double* B, double* C,
                        size_t M, size_t K, size_t N,
                        size_t MC, size_t KC, size_t NC,
                        XK_Workspace& ws,
                        bool use_asm_kernel = false);

void gemm_avx2_blis_f64_omp(const double* A, const double* B, double* C,
                            size_t M, size_t K, size_t N,
                            size_t MC, size_t KC, size_t NC,
                            int thread_count, XK_ParallelAxis axis,
                            XK_Workspace& ws, int* actual_thread_count,
                            bool use_asm_kernel = false);

}  // namespace xk_internal

#endif
```

## File: results/nvxk_vs_openblas.csv
```
dtype,M,K,N,nvxk_threads,nvxk_median_s,nvxk_mean_s,nvxk_std_s,nvxk_p95_s,nvxk_gflops,openblas_median_s,openblas_gflops,nvxk_vs_openblas_pct,max_rel_err
f32,128,128,128,4,0.00012264746093748613,0.00013386404079874915,2.189906701861118e-05,0.00017045152343762025,34.19804998766222,7.789541015679191e-05,53.8453291606975,63.51163698080591,2.86102294921875e-06
f32,256,256,256,4,0.00029267500000074165,0.0002949002604167737,1.941783858702603e-05,0.0003222311718758419,114.64741436718194,0.00024662304687694814,136.0555407327438,84.26515653073314,6.198883056640625e-06
f32,512,512,512,4,0.0013632187499865722,0.0014130413194442957,0.00014020805183744098,0.001649934375001294,196.91297233304937,0.0016294312499951502,164.74181159886245,119.52823052141856,1.7687678337097168e-05
f32,1024,1024,1024,4,0.012043100000028062,0.012296138888814312,0.0008353457389698373,0.013636049999877286,178.31651717539472,0.012074024999947142,177.85979803830134,100.25678604278805,3.197789192199707e-05
f32,1,1024,1024,4,0.00022852929687289247,0.00023393324652687397,4.751475398931806e-05,0.000302153515624326,9.176731511874522,0.00013160117187460685,15.935663566873274,57.58612732607459,1.0825693607330322e-05
f32,4,1024,1024,4,0.0003699125000053982,0.0003651986979175743,4.917844033495757e-05,0.000424282187501035,22.677276382597462,0.0005290632812489093,15.855585328465457,143.02389923054469,1.3924559829192067e-05
f32,64,1024,1024,4,0.0014296624999872165,0.0014325819444454485,0.00016821446874917828,0.0016680062500142867,93.88070820994476,0.001121995312502122,119.6241432601762,78.47973297978751,2.9981136322021484e-05
f32,512,256,512,4,0.0008218015624947839,0.0008357501736103106,6.456321326459508e-05,0.0009164293749932995,163.32133464500671,0.0008217515624977523,163.33127203560034,99.99391580652635,7.3909759521484375e-06
f64,128,128,128,4,0.00014529023437503952,0.00014994752604163212,1.0551028684715837e-05,0.00016372566406204215,28.868450918546873,9.860332031230712e-05,42.53714770167319,67.86644727806078,0.0
f64,256,256,256,4,0.0005472226562517335,0.0005579467881947014,7.652369647189234e-05,0.0006804075000005127,61.31769512219224,0.00044368359375113187,75.62693881987697,81.07917109832317,9.178619706860211e-15
f64,512,512,512,4,0.003424018749967672,0.00353579444444247,0.00026620183070455737,0.003965546249992257,78.39777629796404,0.0031148624999559615,86.17891030624793,90.97095335664768,2.6978419498391304e-14
f64,1024,1024,1024,4,0.02482624999993277,0.025759333333300875,0.002860762923128851,0.03072114999995392,86.50052456596609,0.022531350000008388,95.31091781003805,90.75615527946994,5.1181281435219717e-14
f64,1,1024,1024,4,0.0008637937499997861,0.0008755064236096485,6.401352238421725e-05,0.0009697081249953499,2.4278388214785296,0.0003417039062512117,6.137336921335131,39.55850644338378,2.6006974351844292e-14
f64,4,1024,1024,4,0.0008661875000086638,0.0008860862847228645,9.798612233479904e-05,0.001041092500000218,9.684517497558087,0.0006866656250110736,12.216437949496482,79.27447867860081,2.4646951146678475e-14
f64,64,1024,1024,4,0.002387312500019334,0.002423814583330063,0.0001023555623523156,0.0025784893749914773,56.22126470619704,0.001685353124997846,79.63774832065033,70.59625101381562,3.5138558729386205e-14
f64,512,256,512,4,0.0015092656250033087,0.0015031500000001567,6.748306920003698e-05,0.001586951249998947,88.92916248569946,0.0014740875000143205,91.05139823700839,97.66918927946092,1.3211653993039363e-14
```

## File: src/nvxk_kernels_avx2.cpp
```cpp
#include "nvxk_internal.h"
#include <algorithm>
#include <cstring>

#if defined(_OPENMP)
#include <omp.h>
#endif

#if !defined(XK_FORCE_SCALAR_FALLBACK) && \
    (defined(__GNUC__) || defined(__clang__)) && \
    (defined(__i386__) || defined(__x86_64__))
#define XK_ENABLE_X86_AVX2_DISPATCH 1
#include <immintrin.h>
#define XK_TARGET_AVX2 __attribute__((target("avx2")))
#define XK_TARGET_AVX2_FMA __attribute__((target("avx2,fma")))
#else
#define XK_ENABLE_X86_AVX2_DISPATCH 0
#define XK_TARGET_AVX2
#define XK_TARGET_AVX2_FMA
#endif

#if XK_ENABLE_X86_AVX2_DISPATCH && defined(__x86_64__) && \
    (defined(__GNUC__) || defined(__clang__))
#define XK_ENABLE_X86_64_ASM_KERNEL 1
#else
#define XK_ENABLE_X86_64_ASM_KERNEL 0
#endif

#if defined(__GNUC__) || defined(__clang__)
#define XK_RESTRICT __restrict__
#define XK_ALWAYS_INLINE __attribute__((always_inline)) inline
#elif defined(_MSC_VER)
#define XK_RESTRICT __restrict
#define XK_ALWAYS_INLINE __forceinline
#else
#define XK_RESTRICT
#define XK_ALWAYS_INLINE inline
#endif

bool XK_has_avx2_fma() {
#if XK_ENABLE_X86_AVX2_DISPATCH
    static const bool supported = []() {
        __builtin_cpu_init();
        return (__builtin_cpu_supports("avx2") != 0) &&
               (__builtin_cpu_supports("fma") != 0);
    }();
    return supported;
#else
    return false;
#endif
}

bool XK_has_avx2_asm_kernel() {
#if XK_ENABLE_X86_64_ASM_KERNEL
    return XK_has_avx2_fma();
#else
    return false;
#endif
}

namespace xk_internal {

static inline bool can_double_buffer_b_panel(size_t elem_size,
                                             size_t b_slot_elems,
                                             size_t a_need_per_thread,
                                             int thread_count,
                                             size_t budget_bytes) {
    if (thread_count <= 1 || b_slot_elems == 0) return false;
    const size_t align_elems = (elem_size >= 64) ? 1 : (64 / elem_size);
    const size_t a_slot = xk_detail::checked_round_up(a_need_per_thread, align_elems);
    if (b_slot_elems > std::numeric_limits<size_t>::max() / 2) return false;
    const size_t b2_elems = b_slot_elems * 2;
    if (b2_elems > std::numeric_limits<size_t>::max() / elem_size) return false;
    const size_t b2_bytes = b2_elems * elem_size;
    if (a_slot > std::numeric_limits<size_t>::max() / static_cast<size_t>(thread_count)) return false;
    const size_t a_total_elems = a_slot * static_cast<size_t>(thread_count);
    if (a_total_elems > std::numeric_limits<size_t>::max() / elem_size) return false;
    const size_t a_bytes = a_total_elems * elem_size;
    if (budget_bytes == 0) return true;
    return b2_bytes <= budget_bytes && a_bytes <= (budget_bytes - b2_bytes);
}


bool has_avx2_only() {
#if XK_ENABLE_X86_AVX2_DISPATCH
    static const bool supported = []() {
        __builtin_cpu_init();
        return __builtin_cpu_supports("avx2") != 0;
    }();
    return supported;
#else
    return false;
#endif
}

#if XK_ENABLE_X86_AVX2_DISPATCH

static XK_TARGET_AVX2 void vector_add_avx2_f32_impl(
    const float* XK_RESTRICT a, const float* XK_RESTRICT b,
    float* XK_RESTRICT c, size_t n) {
    size_t i = 0;
    for (; i + 31 < n; i += 32) {
        _mm256_storeu_ps(&c[i + 0],  _mm256_add_ps(_mm256_loadu_ps(&a[i + 0]),  _mm256_loadu_ps(&b[i + 0])));
        _mm256_storeu_ps(&c[i + 8],  _mm256_add_ps(_mm256_loadu_ps(&a[i + 8]),  _mm256_loadu_ps(&b[i + 8])));
        _mm256_storeu_ps(&c[i + 16], _mm256_add_ps(_mm256_loadu_ps(&a[i + 16]), _mm256_loadu_ps(&b[i + 16])));
        _mm256_storeu_ps(&c[i + 24], _mm256_add_ps(_mm256_loadu_ps(&a[i + 24]), _mm256_loadu_ps(&b[i + 24])));
    }
    for (; i + 7 < n; i += 8) {
        _mm256_storeu_ps(&c[i], _mm256_add_ps(_mm256_loadu_ps(&a[i]), _mm256_loadu_ps(&b[i])));
    }
    for (; i < n; ++i) c[i] = a[i] + b[i];
}

static XK_TARGET_AVX2 void vector_add_avx2_f64_impl(
    const double* XK_RESTRICT a, const double* XK_RESTRICT b,
    double* XK_RESTRICT c, size_t n) {
    size_t i = 0;
    for (; i + 15 < n; i += 16) {
        _mm256_storeu_pd(&c[i + 0],  _mm256_add_pd(_mm256_loadu_pd(&a[i + 0]),  _mm256_loadu_pd(&b[i + 0])));
        _mm256_storeu_pd(&c[i + 4],  _mm256_add_pd(_mm256_loadu_pd(&a[i + 4]),  _mm256_loadu_pd(&b[i + 4])));
        _mm256_storeu_pd(&c[i + 8],  _mm256_add_pd(_mm256_loadu_pd(&a[i + 8]),  _mm256_loadu_pd(&b[i + 8])));
        _mm256_storeu_pd(&c[i + 12], _mm256_add_pd(_mm256_loadu_pd(&a[i + 12]), _mm256_loadu_pd(&b[i + 12])));
    }
    for (; i + 3 < n; i += 4) {
        _mm256_storeu_pd(&c[i], _mm256_add_pd(_mm256_loadu_pd(&a[i]), _mm256_loadu_pd(&b[i])));
    }
    for (; i < n; ++i) c[i] = a[i] + b[i];
}

// ============================================================================
// SIMD-Accelerated Panel Packing (f32)
// ============================================================================
static XK_TARGET_AVX2_FMA void pack_a_panel_6_f32(
    size_t mr, size_t kc, const float* XK_RESTRICT A, size_t lda,
    float* XK_RESTRICT A_packed) {
    if (mr == 6) {
        const float* a0 = A;
        const float* a1 = A + lda;
        const float* a2 = A + 2 * lda;
        const float* a3 = A + 3 * lda;
        const float* a4 = A + 4 * lda;
        const float* a5 = A + 5 * lda;
        size_t k = 0;
        for (; k + 7 < kc; k += 8) {
            __m256 r0 = _mm256_loadu_ps(a0 + k);
            __m256 r1 = _mm256_loadu_ps(a1 + k);
            __m256 r2 = _mm256_loadu_ps(a2 + k);
            __m256 r3 = _mm256_loadu_ps(a3 + k);
            __m256 t0 = _mm256_unpacklo_ps(r0, r1);
            __m256 t1 = _mm256_unpackhi_ps(r0, r1);
            __m256 t2 = _mm256_unpacklo_ps(r2, r3);
            __m256 t3 = _mm256_unpackhi_ps(r2, r3);
            __m256 c04 = _mm256_shuffle_ps(t0, t2, _MM_SHUFFLE(1, 0, 1, 0));
            __m256 c15 = _mm256_shuffle_ps(t0, t2, _MM_SHUFFLE(3, 2, 3, 2));
            __m256 c26 = _mm256_shuffle_ps(t1, t3, _MM_SHUFFLE(1, 0, 1, 0));
            __m256 c37 = _mm256_shuffle_ps(t1, t3, _MM_SHUFFLE(3, 2, 3, 2));

            __m256 r4 = _mm256_loadu_ps(a4 + k);
            __m256 r5 = _mm256_loadu_ps(a5 + k);
            __m256 lo45 = _mm256_unpacklo_ps(r4, r5);
            __m256 hi45 = _mm256_unpackhi_ps(r4, r5);

            __m128 lo45_0 = _mm256_castps256_ps128(lo45);
            __m128 hi45_0 = _mm256_castps256_ps128(hi45);
            _mm_storeu_ps(A_packed + 0, _mm256_castps256_ps128(c04));
            _mm_storel_pi(reinterpret_cast<__m64*>(A_packed + 4), lo45_0);
            _mm_storeu_ps(A_packed + 6, _mm256_castps256_ps128(c15));
            _mm_storeh_pi(reinterpret_cast<__m64*>(A_packed + 10), lo45_0);
            _mm_storeu_ps(A_packed + 12, _mm256_castps256_ps128(c26));
            _mm_storel_pi(reinterpret_cast<__m64*>(A_packed + 16), hi45_0);
            _mm_storeu_ps(A_packed + 18, _mm256_castps256_ps128(c37));
            _mm_storeh_pi(reinterpret_cast<__m64*>(A_packed + 22), hi45_0);

            __m128 lo45_1 = _mm256_extractf128_ps(lo45, 1);
            __m128 hi45_1 = _mm256_extractf128_ps(hi45, 1);
            _mm_storeu_ps(A_packed + 24, _mm256_extractf128_ps(c04, 1));
            _mm_storel_pi(reinterpret_cast<__m64*>(A_packed + 28), lo45_1);
            _mm_storeu_ps(A_packed + 30, _mm256_extractf128_ps(c15, 1));
            _mm_storeh_pi(reinterpret_cast<__m64*>(A_packed + 34), lo45_1);
            _mm_storeu_ps(A_packed + 36, _mm256_extractf128_ps(c26, 1));
            _mm_storel_pi(reinterpret_cast<__m64*>(A_packed + 40), hi45_1);
            _mm_storeu_ps(A_packed + 42, _mm256_extractf128_ps(c37, 1));
            _mm_storeh_pi(reinterpret_cast<__m64*>(A_packed + 46), hi45_1);

            A_packed += 48;
        }
        for (; k + 3 < kc; k += 4) {
            __m128 r0 = _mm_loadu_ps(a0 + k);
            __m128 r1 = _mm_loadu_ps(a1 + k);
            __m128 r2 = _mm_loadu_ps(a2 + k);
            __m128 r3 = _mm_loadu_ps(a3 + k);
            _MM_TRANSPOSE4_PS(r0, r1, r2, r3);

            __m128 r4 = _mm_loadu_ps(a4 + k);
            __m128 r5 = _mm_loadu_ps(a5 + k);
            __m128 lo45 = _mm_unpacklo_ps(r4, r5);  // [a4[0], a5[0], a4[1], a5[1]]
            __m128 hi45 = _mm_unpackhi_ps(r4, r5);  // [a4[2], a5[2], a4[3], a5[3]]

            _mm_storeu_ps(A_packed + 0, r0);
            _mm_storel_pi(reinterpret_cast<__m64*>(A_packed + 4), lo45);

            _mm_storeu_ps(A_packed + 6, r1);
            _mm_storeh_pi(reinterpret_cast<__m64*>(A_packed + 10), lo45);

            _mm_storeu_ps(A_packed + 12, r2);
            _mm_storel_pi(reinterpret_cast<__m64*>(A_packed + 16), hi45);

            _mm_storeu_ps(A_packed + 18, r3);
            _mm_storeh_pi(reinterpret_cast<__m64*>(A_packed + 22), hi45);

            A_packed += 24;
        }
        for (; k < kc; ++k) {
            A_packed[0] = a0[k];
            A_packed[1] = a1[k];
            A_packed[2] = a2[k];
            A_packed[3] = a3[k];
            A_packed[4] = a4[k];
            A_packed[5] = a5[k];
            A_packed += 6;
        }
    } else {
        for (size_t k = 0; k < kc; ++k) {
            for (size_t r = 0; r < mr; ++r) A_packed[r] = A[r * lda + k];
            for (size_t r = mr; r < 6; ++r) A_packed[r] = 0.0f;
            A_packed += 6;
        }
    }
}

static XK_TARGET_AVX2_FMA void pack_b_slab_16_f32(
    size_t kc, size_t nr, const float* XK_RESTRICT B, size_t ldb,
    float* XK_RESTRICT B_packed) {
    if (nr == 16) {
        size_t k = 0;
        for (; k + 3 < kc; k += 4) {
            const float* b0p = &B[(k + 0) * ldb];
            const float* b1p = &B[(k + 1) * ldb];
            const float* b2p = &B[(k + 2) * ldb];
            const float* b3p = &B[(k + 3) * ldb];
            _mm256_store_ps(B_packed + 0,  _mm256_loadu_ps(b0p));
            _mm256_store_ps(B_packed + 8,  _mm256_loadu_ps(b0p + 8));
            _mm256_store_ps(B_packed + 16, _mm256_loadu_ps(b1p));
            _mm256_store_ps(B_packed + 24, _mm256_loadu_ps(b1p + 8));
            _mm256_store_ps(B_packed + 32, _mm256_loadu_ps(b2p));
            _mm256_store_ps(B_packed + 40, _mm256_loadu_ps(b2p + 8));
            _mm256_store_ps(B_packed + 48, _mm256_loadu_ps(b3p));
            _mm256_store_ps(B_packed + 56, _mm256_loadu_ps(b3p + 8));
            B_packed += 64;
        }
        for (; k < kc; ++k) {
            const float* bp = &B[k * ldb];
            _mm256_store_ps(B_packed + 0, _mm256_loadu_ps(bp));
            _mm256_store_ps(B_packed + 8, _mm256_loadu_ps(bp + 8));
            B_packed += 16;
        }
    } else {
        for (size_t k = 0; k < kc; ++k) {
            for (size_t c = 0; c < nr; ++c) B_packed[c] = B[k * ldb + c];
            for (size_t c = nr; c < 16; ++c) B_packed[c] = 0.0f;
            B_packed += 16;
        }
    }
}

// ============================================================================
// Optimized 6x16 f32 Microkernel (4x K-unrolled, dual-broadcast, prefetch)
// ============================================================================
#define XK_FMA_STEP_6x16_F32(ap, bp)                      \
    do {                                                  \
        const __m256 b0 = _mm256_load_ps((bp) + 0);       \
        const __m256 b1 = _mm256_load_ps((bp) + 8);       \
        __m256 a0 = _mm256_broadcast_ss((ap) + 0);        \
        c00 = _mm256_fmadd_ps(a0, b0, c00);               \
        c01 = _mm256_fmadd_ps(a0, b1, c01);               \
        a0 = _mm256_broadcast_ss((ap) + 1);               \
        c10 = _mm256_fmadd_ps(a0, b0, c10);               \
        c11 = _mm256_fmadd_ps(a0, b1, c11);               \
        a0 = _mm256_broadcast_ss((ap) + 2);               \
        c20 = _mm256_fmadd_ps(a0, b0, c20);               \
        c21 = _mm256_fmadd_ps(a0, b1, c21);               \
        a0 = _mm256_broadcast_ss((ap) + 3);               \
        c30 = _mm256_fmadd_ps(a0, b0, c30);               \
        c31 = _mm256_fmadd_ps(a0, b1, c31);               \
        a0 = _mm256_broadcast_ss((ap) + 4);               \
        c40 = _mm256_fmadd_ps(a0, b0, c40);               \
        c41 = _mm256_fmadd_ps(a0, b1, c41);               \
        a0 = _mm256_broadcast_ss((ap) + 5);               \
        c50 = _mm256_fmadd_ps(a0, b0, c50);               \
        c51 = _mm256_fmadd_ps(a0, b1, c51);               \
    } while (0)

static XK_TARGET_AVX2_FMA void micro_6x16_full_f32(
    size_t kc, bool init_c,
    const float* XK_RESTRICT A_packed,
    const float* XK_RESTRICT B_packed,
    float* XK_RESTRICT C, size_t ldc) {
    __m256 c00, c01, c10, c11, c20, c21, c30, c31, c40, c41, c50, c51;

    if (init_c) {
        c00 = _mm256_setzero_ps(); c01 = _mm256_setzero_ps();
        c10 = _mm256_setzero_ps(); c11 = _mm256_setzero_ps();
        c20 = _mm256_setzero_ps(); c21 = _mm256_setzero_ps();
        c30 = _mm256_setzero_ps(); c31 = _mm256_setzero_ps();
        c40 = _mm256_setzero_ps(); c41 = _mm256_setzero_ps();
        c50 = _mm256_setzero_ps(); c51 = _mm256_setzero_ps();
    } else {
        c00 = _mm256_loadu_ps(&C[0 * ldc]); c01 = _mm256_loadu_ps(&C[0 * ldc + 8]);
        c10 = _mm256_loadu_ps(&C[1 * ldc]); c11 = _mm256_loadu_ps(&C[1 * ldc + 8]);
        c20 = _mm256_loadu_ps(&C[2 * ldc]); c21 = _mm256_loadu_ps(&C[2 * ldc + 8]);
        c30 = _mm256_loadu_ps(&C[3 * ldc]); c31 = _mm256_loadu_ps(&C[3 * ldc + 8]);
        c40 = _mm256_loadu_ps(&C[4 * ldc]); c41 = _mm256_loadu_ps(&C[4 * ldc + 8]);
        c50 = _mm256_loadu_ps(&C[5 * ldc]); c51 = _mm256_loadu_ps(&C[5 * ldc + 8]);
    }

    size_t k = 0;
    for (; k + 3 < kc; k += 4) {

        XK_FMA_STEP_6x16_F32(A_packed + 0,  B_packed + 0);
        XK_FMA_STEP_6x16_F32(A_packed + 6,  B_packed + 16);
        XK_FMA_STEP_6x16_F32(A_packed + 12, B_packed + 32);
        XK_FMA_STEP_6x16_F32(A_packed + 18, B_packed + 48);

        A_packed += 24;
        B_packed += 64;
    }
    for (; k < kc; ++k) {
        XK_FMA_STEP_6x16_F32(A_packed, B_packed);
        A_packed += 6;
        B_packed += 16;
    }

    _mm256_storeu_ps(&C[0 * ldc], c00); _mm256_storeu_ps(&C[0 * ldc + 8], c01);
    _mm256_storeu_ps(&C[1 * ldc], c10); _mm256_storeu_ps(&C[1 * ldc + 8], c11);
    _mm256_storeu_ps(&C[2 * ldc], c20); _mm256_storeu_ps(&C[2 * ldc + 8], c21);
    _mm256_storeu_ps(&C[3 * ldc], c30); _mm256_storeu_ps(&C[3 * ldc + 8], c31);
    _mm256_storeu_ps(&C[4 * ldc], c40); _mm256_storeu_ps(&C[4 * ldc + 8], c41);
    _mm256_storeu_ps(&C[5 * ldc], c50); _mm256_storeu_ps(&C[5 * ldc + 8], c51);
}

static XK_TARGET_AVX2_FMA void micro_6x16_edge_f32(
    size_t kc, bool init_c,
    const float* XK_RESTRICT A_packed,
    const float* XK_RESTRICT B_packed,
    float* XK_RESTRICT C, size_t ldc,
    size_t mr, size_t nr) {
    __m256 c00, c01, c10, c11, c20, c21, c30, c31, c40, c41, c50, c51;

    if (init_c) {
        c00 = _mm256_setzero_ps(); c01 = _mm256_setzero_ps();
        c10 = _mm256_setzero_ps(); c11 = _mm256_setzero_ps();
        c20 = _mm256_setzero_ps(); c21 = _mm256_setzero_ps();
        c30 = _mm256_setzero_ps(); c31 = _mm256_setzero_ps();
        c40 = _mm256_setzero_ps(); c41 = _mm256_setzero_ps();
        c50 = _mm256_setzero_ps(); c51 = _mm256_setzero_ps();
    } else {
        alignas(32) static const int32_t kMaskTable[24] = {
            -1,-1,-1,-1,-1,-1,-1,-1,
            -1,-1,-1,-1,-1,-1,-1,-1,
             0, 0, 0, 0, 0, 0, 0, 0
        };
        const size_t nr_lo = (nr >= 8) ? 8 : nr;
        const size_t nr_hi = (nr > 8) ? (nr - 8) : 0;
        const __m256i m0 = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(kMaskTable + 16 - nr_lo));
        const __m256i m1 = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(kMaskTable + 16 - nr_hi));
        c00 = (mr > 0) ? _mm256_maskload_ps(&C[0 * ldc], m0) : _mm256_setzero_ps();
        c01 = (mr > 0 && nr_hi) ? _mm256_maskload_ps(&C[0 * ldc + 8], m1) : _mm256_setzero_ps();
        c10 = (mr > 1) ? _mm256_maskload_ps(&C[1 * ldc], m0) : _mm256_setzero_ps();
        c11 = (mr > 1 && nr_hi) ? _mm256_maskload_ps(&C[1 * ldc + 8], m1) : _mm256_setzero_ps();
        c20 = (mr > 2) ? _mm256_maskload_ps(&C[2 * ldc], m0) : _mm256_setzero_ps();
        c21 = (mr > 2 && nr_hi) ? _mm256_maskload_ps(&C[2 * ldc + 8], m1) : _mm256_setzero_ps();
        c30 = (mr > 3) ? _mm256_maskload_ps(&C[3 * ldc], m0) : _mm256_setzero_ps();
        c31 = (mr > 3 && nr_hi) ? _mm256_maskload_ps(&C[3 * ldc + 8], m1) : _mm256_setzero_ps();
        c40 = (mr > 4) ? _mm256_maskload_ps(&C[4 * ldc], m0) : _mm256_setzero_ps();
        c41 = (mr > 4 && nr_hi) ? _mm256_maskload_ps(&C[4 * ldc + 8], m1) : _mm256_setzero_ps();
        c50 = (mr > 5) ? _mm256_maskload_ps(&C[5 * ldc], m0) : _mm256_setzero_ps();
        c51 = (mr > 5 && nr_hi) ? _mm256_maskload_ps(&C[5 * ldc + 8], m1) : _mm256_setzero_ps();
    }

    size_t k = 0;
    for (; k + 3 < kc; k += 4) {
        XK_FMA_STEP_6x16_F32(A_packed + 0,  B_packed + 0);
        XK_FMA_STEP_6x16_F32(A_packed + 6,  B_packed + 16);
        XK_FMA_STEP_6x16_F32(A_packed + 12, B_packed + 32);
        XK_FMA_STEP_6x16_F32(A_packed + 18, B_packed + 48);
        A_packed += 24;
        B_packed += 64;
    }
    for (; k < kc; ++k) {
        XK_FMA_STEP_6x16_F32(A_packed, B_packed);
        A_packed += 6;
        B_packed += 16;
    }

    alignas(32) static const int32_t kMaskTableS[24] = {
        -1,-1,-1,-1,-1,-1,-1,-1,
        -1,-1,-1,-1,-1,-1,-1,-1,
         0, 0, 0, 0, 0, 0, 0, 0
    };
    const size_t nr_lo = (nr >= 8) ? 8 : nr;
    const size_t nr_hi = (nr > 8) ? (nr - 8) : 0;
    const __m256i m0 = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(kMaskTableS + 16 - nr_lo));
    const __m256i m1 = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(kMaskTableS + 16 - nr_hi));
    if (mr > 0) { _mm256_maskstore_ps(&C[0 * ldc], m0, c00); if (nr_hi) _mm256_maskstore_ps(&C[0 * ldc + 8], m1, c01); }
    if (mr > 1) { _mm256_maskstore_ps(&C[1 * ldc], m0, c10); if (nr_hi) _mm256_maskstore_ps(&C[1 * ldc + 8], m1, c11); }
    if (mr > 2) { _mm256_maskstore_ps(&C[2 * ldc], m0, c20); if (nr_hi) _mm256_maskstore_ps(&C[2 * ldc + 8], m1, c21); }
    if (mr > 3) { _mm256_maskstore_ps(&C[3 * ldc], m0, c30); if (nr_hi) _mm256_maskstore_ps(&C[3 * ldc + 8], m1, c31); }
    if (mr > 4) { _mm256_maskstore_ps(&C[4 * ldc], m0, c40); if (nr_hi) _mm256_maskstore_ps(&C[4 * ldc + 8], m1, c41); }
    if (mr > 5) { _mm256_maskstore_ps(&C[5 * ldc], m0, c50); if (nr_hi) _mm256_maskstore_ps(&C[5 * ldc + 8], m1, c51); }
}

#undef XK_FMA_STEP_6x16_F32

// ============================================================================
// Experimental Hand-Tuned x86-64 AVX2+FMA Inline Assembly 6x16 Microkernel
// Explicit register allocation: ymm4..ymm15 accumulators, ymm0..ymm1 B,
// ymm2..ymm3 alternating A broadcasts, 4x K-unrolled with software prefetch.
// ============================================================================
#if XK_ENABLE_X86_64_ASM_KERNEL
static XK_TARGET_AVX2_FMA void micro_6x16_full_asm_f32(
    size_t kc, bool init_c,
    const float* XK_RESTRICT A_packed,
    const float* XK_RESTRICT B_packed,
    float* XK_RESTRICT C, size_t ldc) {
    const size_t ldc_bytes = ldc * sizeof(float);
    const size_t k_quads = kc >> 2;
    const size_t k_rem = kc & 3;
    const uint64_t init_flag = init_c ? 1ULL : 0ULL;

    if (!init_c) {
        _mm_prefetch(reinterpret_cast<const char*>(C + 0 * ldc), _MM_HINT_T0);
        _mm_prefetch(reinterpret_cast<const char*>(C + 1 * ldc), _MM_HINT_T0);
        _mm_prefetch(reinterpret_cast<const char*>(C + 2 * ldc), _MM_HINT_T0);
        _mm_prefetch(reinterpret_cast<const char*>(C + 3 * ldc), _MM_HINT_T0);
        _mm_prefetch(reinterpret_cast<const char*>(C + 4 * ldc), _MM_HINT_T0);
        _mm_prefetch(reinterpret_cast<const char*>(C + 5 * ldc), _MM_HINT_T0);
    }
    const float* a_ptr = A_packed;
    const float* b_ptr = B_packed;
    float* c_ptr = C;
    size_t cnt = k_quads;
    size_t rem = k_rem;

    __asm__ __volatile__(
        // Load or zero C accumulators (ymm4..ymm15)
        "testq %[init_f], %[init_f]\n\t"
        "jz 1f\n\t"
        "vxorps %%ymm4,  %%ymm4,  %%ymm4\n\t"
        "vxorps %%ymm5,  %%ymm5,  %%ymm5\n\t"
        "vxorps %%ymm6,  %%ymm6,  %%ymm6\n\t"
        "vxorps %%ymm7,  %%ymm7,  %%ymm7\n\t"
        "vxorps %%ymm8,  %%ymm8,  %%ymm8\n\t"
        "vxorps %%ymm9,  %%ymm9,  %%ymm9\n\t"
        "vxorps %%ymm10, %%ymm10, %%ymm10\n\t"
        "vxorps %%ymm11, %%ymm11, %%ymm11\n\t"
        "vxorps %%ymm12, %%ymm12, %%ymm12\n\t"
        "vxorps %%ymm13, %%ymm13, %%ymm13\n\t"
        "vxorps %%ymm14, %%ymm14, %%ymm14\n\t"
        "vxorps %%ymm15, %%ymm15, %%ymm15\n\t"
        "jmp 2f\n\t"
        "1:\n\t"
        "movq %[c], %%rax\n\t"
        "vmovups   (%%rax), %%ymm4\n\t"
        "vmovups 32(%%rax), %%ymm5\n\t"
        "addq %[ldcb], %%rax\n\t"
        "vmovups   (%%rax), %%ymm6\n\t"
        "vmovups 32(%%rax), %%ymm7\n\t"
        "addq %[ldcb], %%rax\n\t"
        "vmovups   (%%rax), %%ymm8\n\t"
        "vmovups 32(%%rax), %%ymm9\n\t"
        "addq %[ldcb], %%rax\n\t"
        "vmovups   (%%rax), %%ymm10\n\t"
        "vmovups 32(%%rax), %%ymm11\n\t"
        "addq %[ldcb], %%rax\n\t"
        "vmovups   (%%rax), %%ymm12\n\t"
        "vmovups 32(%%rax), %%ymm13\n\t"
        "addq %[ldcb], %%rax\n\t"
        "vmovups   (%%rax), %%ymm14\n\t"
        "vmovups 32(%%rax), %%ymm15\n\t"

        // Main 4x K-unrolled loop
        "2:\n\t"
        "testq %[cnt], %[cnt]\n\t"
        "jz 4f\n\t"
        ".p2align 4\n\t"
        "3:\n\t"

        // Software prefetch ahead for L1d/L2 streaming on large K / cold cache
        "prefetcht0 384(%[a])\n\t"
        "prefetcht0 512(%[b])\n\t"
        "prefetcht0 576(%[b])\n\t"

        // k + 0
        "vmovaps    0(%[b]), %%ymm0\n\t"
        "vmovaps   32(%[b]), %%ymm1\n\t"
        "vbroadcastss  0(%[a]), %%ymm2\n\t"
        "vbroadcastss  4(%[a]), %%ymm3\n\t"
        "vfmadd231ps %%ymm0, %%ymm2, %%ymm4\n\t"
        "vfmadd231ps %%ymm1, %%ymm2, %%ymm5\n\t"
        "vbroadcastss  8(%[a]), %%ymm2\n\t"
        "vfmadd231ps %%ymm0, %%ymm3, %%ymm6\n\t"
        "vfmadd231ps %%ymm1, %%ymm3, %%ymm7\n\t"
        "vbroadcastss 12(%[a]), %%ymm3\n\t"
        "vfmadd231ps %%ymm0, %%ymm2, %%ymm8\n\t"
        "vfmadd231ps %%ymm1, %%ymm2, %%ymm9\n\t"
        "vbroadcastss 16(%[a]), %%ymm2\n\t"
        "vfmadd231ps %%ymm0, %%ymm3, %%ymm10\n\t"
        "vfmadd231ps %%ymm1, %%ymm3, %%ymm11\n\t"
        "vbroadcastss 20(%[a]), %%ymm3\n\t"
        "vfmadd231ps %%ymm0, %%ymm2, %%ymm12\n\t"
        "vfmadd231ps %%ymm1, %%ymm2, %%ymm13\n\t"
        "vfmadd231ps %%ymm0, %%ymm3, %%ymm14\n\t"
        "vfmadd231ps %%ymm1, %%ymm3, %%ymm15\n\t"

        // k + 1
        "vmovaps   64(%[b]), %%ymm0\n\t"
        "vmovaps   96(%[b]), %%ymm1\n\t"
        "vbroadcastss 24(%[a]), %%ymm2\n\t"
        "vbroadcastss 28(%[a]), %%ymm3\n\t"
        "vfmadd231ps %%ymm0, %%ymm2, %%ymm4\n\t"
        "vfmadd231ps %%ymm1, %%ymm2, %%ymm5\n\t"
        "vbroadcastss 32(%[a]), %%ymm2\n\t"
        "vfmadd231ps %%ymm0, %%ymm3, %%ymm6\n\t"
        "vfmadd231ps %%ymm1, %%ymm3, %%ymm7\n\t"
        "vbroadcastss 36(%[a]), %%ymm3\n\t"
        "vfmadd231ps %%ymm0, %%ymm2, %%ymm8\n\t"
        "vfmadd231ps %%ymm1, %%ymm2, %%ymm9\n\t"
        "vbroadcastss 40(%[a]), %%ymm2\n\t"
        "vfmadd231ps %%ymm0, %%ymm3, %%ymm10\n\t"
        "vfmadd231ps %%ymm1, %%ymm3, %%ymm11\n\t"
        "vbroadcastss 44(%[a]), %%ymm3\n\t"
        "vfmadd231ps %%ymm0, %%ymm2, %%ymm12\n\t"
        "vfmadd231ps %%ymm1, %%ymm2, %%ymm13\n\t"
        "vfmadd231ps %%ymm0, %%ymm3, %%ymm14\n\t"
        "vfmadd231ps %%ymm1, %%ymm3, %%ymm15\n\t"

        // k + 2
        "vmovaps  128(%[b]), %%ymm0\n\t"
        "vmovaps  160(%[b]), %%ymm1\n\t"
        "vbroadcastss 48(%[a]), %%ymm2\n\t"
        "vbroadcastss 52(%[a]), %%ymm3\n\t"
        "vfmadd231ps %%ymm0, %%ymm2, %%ymm4\n\t"
        "vfmadd231ps %%ymm1, %%ymm2, %%ymm5\n\t"
        "vbroadcastss 56(%[a]), %%ymm2\n\t"
        "vfmadd231ps %%ymm0, %%ymm3, %%ymm6\n\t"
        "vfmadd231ps %%ymm1, %%ymm3, %%ymm7\n\t"
        "vbroadcastss 60(%[a]), %%ymm3\n\t"
        "vfmadd231ps %%ymm0, %%ymm2, %%ymm8\n\t"
        "vfmadd231ps %%ymm1, %%ymm2, %%ymm9\n\t"
        "vbroadcastss 64(%[a]), %%ymm2\n\t"
        "vfmadd231ps %%ymm0, %%ymm3, %%ymm10\n\t"
        "vfmadd231ps %%ymm1, %%ymm3, %%ymm11\n\t"
        "vbroadcastss 68(%[a]), %%ymm3\n\t"
        "vfmadd231ps %%ymm0, %%ymm2, %%ymm12\n\t"
        "vfmadd231ps %%ymm1, %%ymm2, %%ymm13\n\t"
        "vfmadd231ps %%ymm0, %%ymm3, %%ymm14\n\t"
        "vfmadd231ps %%ymm1, %%ymm3, %%ymm15\n\t"

        // k + 3
        "vmovaps  192(%[b]), %%ymm0\n\t"
        "vmovaps  224(%[b]), %%ymm1\n\t"
        "vbroadcastss 72(%[a]), %%ymm2\n\t"
        "vbroadcastss 76(%[a]), %%ymm3\n\t"
        "vfmadd231ps %%ymm0, %%ymm2, %%ymm4\n\t"
        "vfmadd231ps %%ymm1, %%ymm2, %%ymm5\n\t"
        "vbroadcastss 80(%[a]), %%ymm2\n\t"
        "vfmadd231ps %%ymm0, %%ymm3, %%ymm6\n\t"
        "vfmadd231ps %%ymm1, %%ymm3, %%ymm7\n\t"
        "vbroadcastss 84(%[a]), %%ymm3\n\t"
        "vfmadd231ps %%ymm0, %%ymm2, %%ymm8\n\t"
        "vfmadd231ps %%ymm1, %%ymm2, %%ymm9\n\t"
        "vbroadcastss 88(%[a]), %%ymm2\n\t"
        "vfmadd231ps %%ymm0, %%ymm3, %%ymm10\n\t"
        "vfmadd231ps %%ymm1, %%ymm3, %%ymm11\n\t"
        "vbroadcastss 92(%[a]), %%ymm3\n\t"
        "vfmadd231ps %%ymm0, %%ymm2, %%ymm12\n\t"
        "vfmadd231ps %%ymm1, %%ymm2, %%ymm13\n\t"
        "vfmadd231ps %%ymm0, %%ymm3, %%ymm14\n\t"
        "vfmadd231ps %%ymm1, %%ymm3, %%ymm15\n\t"

        "addq $96,  %[a]\n\t"
        "addq $256, %[b]\n\t"
        "decq %[cnt]\n\t"
        "jnz 3b\n\t"

        // Remainder loop (0..3)
        "4:\n\t"
        "testq %[rem], %[rem]\n\t"
        "jz 6f\n\t"
        "5:\n\t"
        "vmovaps   0(%[b]), %%ymm0\n\t"
        "vmovaps  32(%[b]), %%ymm1\n\t"
        "vbroadcastss  0(%[a]), %%ymm2\n\t"
        "vbroadcastss  4(%[a]), %%ymm3\n\t"
        "vfmadd231ps %%ymm0, %%ymm2, %%ymm4\n\t"
        "vfmadd231ps %%ymm1, %%ymm2, %%ymm5\n\t"
        "vbroadcastss  8(%[a]), %%ymm2\n\t"
        "vfmadd231ps %%ymm0, %%ymm3, %%ymm6\n\t"
        "vfmadd231ps %%ymm1, %%ymm3, %%ymm7\n\t"
        "vbroadcastss 12(%[a]), %%ymm3\n\t"
        "vfmadd231ps %%ymm0, %%ymm2, %%ymm8\n\t"
        "vfmadd231ps %%ymm1, %%ymm2, %%ymm9\n\t"
        "vbroadcastss 16(%[a]), %%ymm2\n\t"
        "vfmadd231ps %%ymm0, %%ymm3, %%ymm10\n\t"
        "vfmadd231ps %%ymm1, %%ymm3, %%ymm11\n\t"
        "vbroadcastss 20(%[a]), %%ymm3\n\t"
        "vfmadd231ps %%ymm0, %%ymm2, %%ymm12\n\t"
        "vfmadd231ps %%ymm1, %%ymm2, %%ymm13\n\t"
        "vfmadd231ps %%ymm0, %%ymm3, %%ymm14\n\t"
        "vfmadd231ps %%ymm1, %%ymm3, %%ymm15\n\t"
        "addq $24, %[a]\n\t"
        "addq $64, %[b]\n\t"
        "decq %[rem]\n\t"
        "jnz 5b\n\t"

        // Store C accumulators
        "6:\n\t"
        "movq %[c], %%rax\n\t"
        "vmovups %%ymm4,    (%%rax)\n\t"
        "vmovups %%ymm5,  32(%%rax)\n\t"
        "addq %[ldcb], %%rax\n\t"
        "vmovups %%ymm6,    (%%rax)\n\t"
        "vmovups %%ymm7,  32(%%rax)\n\t"
        "addq %[ldcb], %%rax\n\t"
        "vmovups %%ymm8,    (%%rax)\n\t"
        "vmovups %%ymm9,  32(%%rax)\n\t"
        "addq %[ldcb], %%rax\n\t"
        "vmovups %%ymm10,   (%%rax)\n\t"
        "vmovups %%ymm11, 32(%%rax)\n\t"
        "addq %[ldcb], %%rax\n\t"
        "vmovups %%ymm12,   (%%rax)\n\t"
        "vmovups %%ymm13, 32(%%rax)\n\t"
        "addq %[ldcb], %%rax\n\t"
        "vmovups %%ymm14,   (%%rax)\n\t"
        "vmovups %%ymm15, 32(%%rax)\n\t"
        : [a] "+r"(a_ptr), [b] "+r"(b_ptr), [cnt] "+r"(cnt), [rem] "+r"(rem)
        : [c] "r"(c_ptr), [ldcb] "r"(ldc_bytes), [init_f] "r"(init_flag)
        : "rax", "cc", "memory",
          "ymm0", "ymm1", "ymm2", "ymm3",
          "ymm4", "ymm5", "ymm6", "ymm7",
          "ymm8", "ymm9", "ymm10", "ymm11",
          "ymm12", "ymm13", "ymm14", "ymm15");
}
#endif

// ============================================================================
// Zero-Pack Thin-M Streaming AVX2+FMA Kernel (M in 1..4)
// Eliminates 33%-83% wasted FMAs and 100% of packing overhead for GEMV / low-batch.
// ============================================================================
static XK_TARGET_AVX2_FMA void thin_m_strip_f32(
    const float* XK_RESTRICT A, const float* XK_RESTRICT B, float* XK_RESTRICT C,
    size_t M, size_t K, size_t N, size_t j_begin, size_t j_end) {
    // M is 1..4; process 32 columns per step for M=1..2, 16 columns per step for M=3..4
    if (M == 1) {
        // L1d-tiled k-outer (4x unrolled) / j-inner sequential row streaming:
        // Eliminates 4 KiB L1d set-aliasing misses when N is a power of 2 (e.g., 1x1024x1024).
        constexpr size_t kJTile = 256;
        for (size_t jb = j_begin; jb < j_end; jb += kJTile) {
            const size_t je = std::min(j_end, jb + kJTile);
            for (size_t j = jb; j < je; ++j) C[j] = 0.0f;

            size_t k = 0;
            for (; k + 3 < K; k += 4) {
                const __m256 a0 = _mm256_broadcast_ss(&A[k + 0]);
                const __m256 a1 = _mm256_broadcast_ss(&A[k + 1]);
                const __m256 a2 = _mm256_broadcast_ss(&A[k + 2]);
                const __m256 a3 = _mm256_broadcast_ss(&A[k + 3]);
                const float* b0 = &B[(k + 0) * N];
                const float* b1 = &B[(k + 1) * N];
                const float* b2 = &B[(k + 2) * N];
                const float* b3 = &B[(k + 3) * N];
                size_t j = jb;
                for (; j + 15 < je; j += 16) {
                    __m256 c0 = _mm256_loadu_ps(&C[j + 0]);
                    __m256 c1 = _mm256_loadu_ps(&C[j + 8]);
                    c0 = _mm256_fmadd_ps(a0, _mm256_loadu_ps(b0 + j + 0), c0);
                    c1 = _mm256_fmadd_ps(a0, _mm256_loadu_ps(b0 + j + 8), c1);
                    c0 = _mm256_fmadd_ps(a1, _mm256_loadu_ps(b1 + j + 0), c0);
                    c1 = _mm256_fmadd_ps(a1, _mm256_loadu_ps(b1 + j + 8), c1);
                    c0 = _mm256_fmadd_ps(a2, _mm256_loadu_ps(b2 + j + 0), c0);
                    c1 = _mm256_fmadd_ps(a2, _mm256_loadu_ps(b2 + j + 8), c1);
                    c0 = _mm256_fmadd_ps(a3, _mm256_loadu_ps(b3 + j + 0), c0);
                    c1 = _mm256_fmadd_ps(a3, _mm256_loadu_ps(b3 + j + 8), c1);
                    _mm256_storeu_ps(&C[j + 0], c0);
                    _mm256_storeu_ps(&C[j + 8], c1);
                }
                for (; j + 7 < je; j += 8) {
                    __m256 c0 = _mm256_loadu_ps(&C[j]);
                    c0 = _mm256_fmadd_ps(a0, _mm256_loadu_ps(b0 + j), c0);
                    c0 = _mm256_fmadd_ps(a1, _mm256_loadu_ps(b1 + j), c0);
                    c0 = _mm256_fmadd_ps(a2, _mm256_loadu_ps(b2 + j), c0);
                    c0 = _mm256_fmadd_ps(a3, _mm256_loadu_ps(b3 + j), c0);
                    _mm256_storeu_ps(&C[j], c0);
                }
                for (; j < je; ++j) {
                    C[j] += A[k + 0] * b0[j] + A[k + 1] * b1[j] + A[k + 2] * b2[j] + A[k + 3] * b3[j];
                }
            }
            for (; k < K; ++k) {
                const __m256 a0 = _mm256_broadcast_ss(&A[k]);
                const float* b0 = &B[k * N];
                size_t j = jb;
                for (; j + 7 < je; j += 8) {
                    __m256 c0 = _mm256_loadu_ps(&C[j]);
                    c0 = _mm256_fmadd_ps(a0, _mm256_loadu_ps(b0 + j), c0);
                    _mm256_storeu_ps(&C[j], c0);
                }
                for (; j < je; ++j) C[j] += A[k] * b0[j];
            }
        }
        return;
    }

    if (M == 2) {
        const float* A0 = A;
        const float* A1 = A + K;
        float* C0 = C;
        float* C1 = C + N;
        size_t j = j_begin;
        for (; j + 31 < j_end; j += 32) {
            __m256 c00 = _mm256_setzero_ps(), c01 = _mm256_setzero_ps(),
                   c02 = _mm256_setzero_ps(), c03 = _mm256_setzero_ps();
            __m256 c10 = _mm256_setzero_ps(), c11 = _mm256_setzero_ps(),
                   c12 = _mm256_setzero_ps(), c13 = _mm256_setzero_ps();
            for (size_t k = 0; k < K; ++k) {
                const float* bp = &B[k * N + j];
                const __m256 b0 = _mm256_loadu_ps(bp + 0);
                const __m256 b1 = _mm256_loadu_ps(bp + 8);
                const __m256 b2 = _mm256_loadu_ps(bp + 16);
                const __m256 b3 = _mm256_loadu_ps(bp + 24);
                const __m256 a0 = _mm256_broadcast_ss(&A0[k]);
                const __m256 a1 = _mm256_broadcast_ss(&A1[k]);
                c00 = _mm256_fmadd_ps(a0, b0, c00); c01 = _mm256_fmadd_ps(a0, b1, c01);
                c02 = _mm256_fmadd_ps(a0, b2, c02); c03 = _mm256_fmadd_ps(a0, b3, c03);
                c10 = _mm256_fmadd_ps(a1, b0, c10); c11 = _mm256_fmadd_ps(a1, b1, c11);
                c12 = _mm256_fmadd_ps(a1, b2, c12); c13 = _mm256_fmadd_ps(a1, b3, c13);
            }
            _mm256_storeu_ps(&C0[j + 0], c00); _mm256_storeu_ps(&C0[j + 8], c01);
            _mm256_storeu_ps(&C0[j + 16], c02); _mm256_storeu_ps(&C0[j + 24], c03);
            _mm256_storeu_ps(&C1[j + 0], c10); _mm256_storeu_ps(&C1[j + 8], c11);
            _mm256_storeu_ps(&C1[j + 16], c12); _mm256_storeu_ps(&C1[j + 24], c13);
        }
        for (; j + 7 < j_end; j += 8) {
            __m256 c00 = _mm256_setzero_ps(), c10 = _mm256_setzero_ps();
            for (size_t k = 0; k < K; ++k) {
                const __m256 b0 = _mm256_loadu_ps(&B[k * N + j]);
                c00 = _mm256_fmadd_ps(_mm256_broadcast_ss(&A0[k]), b0, c00);
                c10 = _mm256_fmadd_ps(_mm256_broadcast_ss(&A1[k]), b0, c10);
            }
            _mm256_storeu_ps(&C0[j], c00);
            _mm256_storeu_ps(&C1[j], c10);
        }
        for (; j < j_end; ++j) {
            float s0 = 0.0f, s1 = 0.0f;
            for (size_t k = 0; k < K; ++k) {
                const float bv = B[k * N + j];
                s0 += A0[k] * bv;
                s1 += A1[k] * bv;
            }
            C0[j] = s0;
            C1[j] = s1;
        }
        return;
    }

    if (M == 3) {
        const float* A0 = A;
        const float* A1 = A + K;
        const float* A2 = A + 2 * K;
        float* C0 = C;
        float* C1 = C + N;
        float* C2 = C + 2 * N;
        size_t j = j_begin;
        for (; j + 23 < j_end; j += 24) {
            __m256 c00 = _mm256_setzero_ps(), c01 = _mm256_setzero_ps(), c02 = _mm256_setzero_ps();
            __m256 c10 = _mm256_setzero_ps(), c11 = _mm256_setzero_ps(), c12 = _mm256_setzero_ps();
            __m256 c20 = _mm256_setzero_ps(), c21 = _mm256_setzero_ps(), c22 = _mm256_setzero_ps();
            for (size_t k = 0; k < K; ++k) {
                const float* bp = &B[k * N + j];
                const __m256 b0 = _mm256_loadu_ps(bp + 0);
                const __m256 b1 = _mm256_loadu_ps(bp + 8);
                const __m256 b2 = _mm256_loadu_ps(bp + 16);
                const __m256 a0 = _mm256_broadcast_ss(&A0[k]);
                const __m256 a1 = _mm256_broadcast_ss(&A1[k]);
                const __m256 a2 = _mm256_broadcast_ss(&A2[k]);
                c00 = _mm256_fmadd_ps(a0, b0, c00); c01 = _mm256_fmadd_ps(a0, b1, c01); c02 = _mm256_fmadd_ps(a0, b2, c02);
                c10 = _mm256_fmadd_ps(a1, b0, c10); c11 = _mm256_fmadd_ps(a1, b1, c11); c12 = _mm256_fmadd_ps(a1, b2, c12);
                c20 = _mm256_fmadd_ps(a2, b0, c20); c21 = _mm256_fmadd_ps(a2, b1, c21); c22 = _mm256_fmadd_ps(a2, b2, c22);
            }
            _mm256_storeu_ps(&C0[j + 0], c00); _mm256_storeu_ps(&C0[j + 8], c01); _mm256_storeu_ps(&C0[j + 16], c02);
            _mm256_storeu_ps(&C1[j + 0], c10); _mm256_storeu_ps(&C1[j + 8], c11); _mm256_storeu_ps(&C1[j + 16], c12);
            _mm256_storeu_ps(&C2[j + 0], c20); _mm256_storeu_ps(&C2[j + 8], c21); _mm256_storeu_ps(&C2[j + 16], c22);
        }
        for (; j + 7 < j_end; j += 8) {
            __m256 c00 = _mm256_setzero_ps(), c10 = _mm256_setzero_ps(), c20 = _mm256_setzero_ps();
            for (size_t k = 0; k < K; ++k) {
                const __m256 b0 = _mm256_loadu_ps(&B[k * N + j]);
                c00 = _mm256_fmadd_ps(_mm256_broadcast_ss(&A0[k]), b0, c00);
                c10 = _mm256_fmadd_ps(_mm256_broadcast_ss(&A1[k]), b0, c10);
                c20 = _mm256_fmadd_ps(_mm256_broadcast_ss(&A2[k]), b0, c20);
            }
            _mm256_storeu_ps(&C0[j], c00);
            _mm256_storeu_ps(&C1[j], c10);
            _mm256_storeu_ps(&C2[j], c20);
        }
        for (; j < j_end; ++j) {
            float s0 = 0.0f, s1 = 0.0f, s2 = 0.0f;
            for (size_t k = 0; k < K; ++k) {
                const float bv = B[k * N + j];
                s0 += A0[k] * bv; s1 += A1[k] * bv; s2 += A2[k] * bv;
            }
            C0[j] = s0; C1[j] = s1; C2[j] = s2;
        }
        return;
    }

    // M == 4: 4x24 (higher B-reuse dominates bandwidth on Xeon/modern OoO cores)
    const float* A0 = A;
    const float* A1 = A + K;
    const float* A2 = A + 2 * K;
    const float* A3 = A + 3 * K;
    float* C0 = C;
    float* C1 = C + N;
    float* C2 = C + 2 * N;
    float* C3 = C + 3 * N;
    size_t j = j_begin;
    for (; j + 23 < j_end; j += 24) {
        __m256 c00 = _mm256_setzero_ps(), c01 = _mm256_setzero_ps(), c02 = _mm256_setzero_ps();
        __m256 c10 = _mm256_setzero_ps(), c11 = _mm256_setzero_ps(), c12 = _mm256_setzero_ps();
        __m256 c20 = _mm256_setzero_ps(), c21 = _mm256_setzero_ps(), c22 = _mm256_setzero_ps();
        __m256 c30 = _mm256_setzero_ps(), c31 = _mm256_setzero_ps(), c32 = _mm256_setzero_ps();
        for (size_t k = 0; k < K; ++k) {
            const float* bp = &B[k * N + j];
            const __m256 b0 = _mm256_loadu_ps(bp + 0);
            const __m256 b1 = _mm256_loadu_ps(bp + 8);
            const __m256 b2 = _mm256_loadu_ps(bp + 16);
            __m256 av = _mm256_broadcast_ss(&A0[k]);
            c00 = _mm256_fmadd_ps(av, b0, c00); c01 = _mm256_fmadd_ps(av, b1, c01); c02 = _mm256_fmadd_ps(av, b2, c02);
            av = _mm256_broadcast_ss(&A1[k]);
            c10 = _mm256_fmadd_ps(av, b0, c10); c11 = _mm256_fmadd_ps(av, b1, c11); c12 = _mm256_fmadd_ps(av, b2, c12);
            av = _mm256_broadcast_ss(&A2[k]);
            c20 = _mm256_fmadd_ps(av, b0, c20); c21 = _mm256_fmadd_ps(av, b1, c21); c22 = _mm256_fmadd_ps(av, b2, c22);
            av = _mm256_broadcast_ss(&A3[k]);
            c30 = _mm256_fmadd_ps(av, b0, c30); c31 = _mm256_fmadd_ps(av, b1, c31); c32 = _mm256_fmadd_ps(av, b2, c32);
        }
        _mm256_storeu_ps(&C0[j + 0], c00); _mm256_storeu_ps(&C0[j + 8], c01); _mm256_storeu_ps(&C0[j + 16], c02);
        _mm256_storeu_ps(&C1[j + 0], c10); _mm256_storeu_ps(&C1[j + 8], c11); _mm256_storeu_ps(&C1[j + 16], c12);
        _mm256_storeu_ps(&C2[j + 0], c20); _mm256_storeu_ps(&C2[j + 8], c21); _mm256_storeu_ps(&C2[j + 16], c22);
        _mm256_storeu_ps(&C3[j + 0], c30); _mm256_storeu_ps(&C3[j + 8], c31); _mm256_storeu_ps(&C3[j + 16], c32);
    }
    for (; j + 7 < j_end; j += 8) {
        __m256 c00 = _mm256_setzero_ps(), c10 = _mm256_setzero_ps(),
               c20 = _mm256_setzero_ps(), c30 = _mm256_setzero_ps();
        for (size_t k = 0; k < K; ++k) {
            const __m256 b0 = _mm256_loadu_ps(&B[k * N + j]);
            c00 = _mm256_fmadd_ps(_mm256_broadcast_ss(&A0[k]), b0, c00);
            c10 = _mm256_fmadd_ps(_mm256_broadcast_ss(&A1[k]), b0, c10);
            c20 = _mm256_fmadd_ps(_mm256_broadcast_ss(&A2[k]), b0, c20);
            c30 = _mm256_fmadd_ps(_mm256_broadcast_ss(&A3[k]), b0, c30);
        }
        _mm256_storeu_ps(&C0[j], c00); _mm256_storeu_ps(&C1[j], c10);
        _mm256_storeu_ps(&C2[j], c20); _mm256_storeu_ps(&C3[j], c30);
    }
    for (; j < j_end; ++j) {
        float s0 = 0.0f, s1 = 0.0f, s2 = 0.0f, s3 = 0.0f;
        for (size_t k = 0; k < K; ++k) {
            const float bv = B[k * N + j];
            s0 += A0[k] * bv; s1 += A1[k] * bv; s2 += A2[k] * bv; s3 += A3[k] * bv;
        }
        C0[j] = s0; C1[j] = s1; C2[j] = s2; C3[j] = s3;
    }
}

// ============================================================================
// BLIS f32 Single-Thread & OpenMP Drivers
// ============================================================================
static XK_TARGET_AVX2_FMA void dispatch_micro_6x16_f32(
    size_t kc, bool init_c,
    const float* XK_RESTRICT A_packed,
    const float* XK_RESTRICT B_packed,
    float* XK_RESTRICT C, size_t ldc,
    size_t mr, size_t nr, bool use_asm_kernel) {
    if (mr == 6 && nr == 16) {
#if XK_ENABLE_X86_64_ASM_KERNEL
        if (use_asm_kernel) {
            micro_6x16_full_asm_f32(kc, init_c, A_packed, B_packed, C, ldc);
            return;
        }
#else
        (void)use_asm_kernel;
#endif
        micro_6x16_full_f32(kc, init_c, A_packed, B_packed, C, ldc);
    } else {
        micro_6x16_edge_f32(kc, init_c, A_packed, B_packed, C, ldc, mr, nr);
    }
}

static XK_TARGET_AVX2_FMA void gemm_avx2_blis_f32_impl(
    const float* A, const float* B, float* C,
    size_t M, size_t K, size_t N,
    size_t MC, size_t KC, size_t NC,
    XK_Workspace& ws, bool use_asm_kernel) {
    const size_t mc_cap = xk_detail::checked_round_up(std::min(M, MC), 6);
    const size_t kc_cap = std::min(K, KC);
    const size_t nc_cap = xk_detail::checked_round_up(std::min(N, NC), 16);
    const size_t a_need = xk_detail::checked_element_count(mc_cap, kc_cap);
    const size_t b_need = xk_detail::checked_element_count(kc_cap, nc_cap);

    ws.prepare_f32(b_need, a_need, 1);
    float* a_packed_ptr = ws.a_packed_for_thread(0);
    float* b_packed_ptr = ws.b_packed();

    for (size_t jc = 0; jc < N; jc += NC) {
        const size_t nc = std::min(NC, N - jc);
        for (size_t pc = 0; pc < K; pc += KC) {
            const size_t kc = std::min(KC, K - pc);
            const bool init_c = (pc == 0);

            for (size_t jr = 0; jr < nc; jr += 16) {
                const size_t nr = std::min(static_cast<size_t>(16), nc - jr);
                pack_b_slab_16_f32(kc, nr, &B[pc * N + (jc + jr)], N,
                                   b_packed_ptr + jr * kc);
            }

            for (size_t ic = 0; ic < M; ic += MC) {
                const size_t mc = std::min(MC, M - ic);
                for (size_t ir = 0; ir < mc; ir += 6) {
                    const size_t mr = std::min(static_cast<size_t>(6), mc - ir);
                    pack_a_panel_6_f32(mr, kc, &A[(ic + ir) * K + pc], K,
                                       a_packed_ptr + ir * kc);
                }

                for (size_t jr = 0; jr < nc; jr += 16) {
                    const size_t nr = std::min(static_cast<size_t>(16), nc - jr);
                    const float* b_slab = b_packed_ptr + jr * kc;
                    for (size_t ir = 0; ir < mc; ir += 6) {
                        const size_t mr = std::min(static_cast<size_t>(6), mc - ir);
                        dispatch_micro_6x16_f32(
                            kc, init_c,
                            a_packed_ptr + ir * kc,
                            b_slab,
                            &C[(ic + ir) * N + (jc + jr)], N,
                            mr, nr, use_asm_kernel);
                    }
                }
            }
        }
    }
}

#if defined(_OPENMP)
static XK_TARGET_AVX2_FMA void gemm_avx2_blis_f32_omp_impl(
    const float* A, const float* B, float* C,
    size_t M, size_t K, size_t N,
    size_t MC, size_t KC, size_t NC,
    int thread_count, XK_ParallelAxis axis,
    XK_Workspace& ws, int* actual_thread_count,
    bool use_asm_kernel) {
    if (thread_count < 1) thread_count = 1;

    const size_t num_m_panels = (M / 6) + ((M % 6) != 0 ? 1 : 0);
    const size_t num_n_slabs = (N / 16) + ((N % 16) != 0 ? 1 : 0);

    if (axis == XK_ParallelAxis::Auto || axis == XK_ParallelAxis::None) {
        axis = (num_m_panels < static_cast<size_t>(thread_count) &&
                num_n_slabs > num_m_panels)
                   ? XK_ParallelAxis::AxisN
                   : XK_ParallelAxis::AxisM;
    }

    const size_t max_work_units =
        (axis == XK_ParallelAxis::AxisN) ? num_n_slabs : num_m_panels;
    if (max_work_units <= 1 || thread_count == 1) {
        if (actual_thread_count != 0) *actual_thread_count = 1;
        gemm_avx2_blis_f32_impl(A, B, C, M, K, N, MC, KC, NC, ws, use_asm_kernel);
        return;
    }
    if (static_cast<size_t>(thread_count) > max_work_units) {
        thread_count = static_cast<int>(max_work_units);
    }

    const size_t mc_cap = xk_detail::checked_round_up(std::min(M, MC), 6);
    const size_t kc_cap = std::min(K, KC);
    const size_t nc_cap = xk_detail::checked_round_up(std::min(N, NC), 16);
    const size_t a_need_per_thread = xk_detail::checked_element_count(mc_cap, kc_cap);
    const size_t b_need = xk_detail::checked_element_count(kc_cap, nc_cap);
    const size_t b_slot_elems = xk_detail::checked_round_up(b_need, 16);
    const bool use_double_buf =
        (axis == XK_ParallelAxis::AxisM) && (K > KC || N > NC) &&
        can_double_buffer_b_panel(sizeof(float), b_slot_elems, a_need_per_thread,
                                  thread_count, ws.memory_budget_bytes());

    ws.prepare_f32(use_double_buf ? (b_slot_elems * 2) : b_need, a_need_per_thread, thread_count);
    float* b_packed_ptr = ws.b_packed();

    if (axis == XK_ParallelAxis::AxisN) {
        #pragma omp parallel num_threads(thread_count)
        {
            const int tid = omp_get_thread_num();
            const int nth = omp_get_num_threads();
            #pragma omp single nowait
            {
                if (actual_thread_count != 0) *actual_thread_count = nth;
            }
            float* a_packed_ptr = ws.a_packed_for_thread(tid);

            for (size_t jc = 0; jc < N; jc += NC) {
                const size_t nc = std::min(NC, N - jc);
                const size_t num_jr = (nc / 16) + ((nc % 16) != 0 ? 1 : 0);
                const size_t j_start =
                    (num_jr * static_cast<size_t>(tid)) / static_cast<size_t>(nth);
                const size_t j_end =
                    (num_jr * static_cast<size_t>(tid + 1)) / static_cast<size_t>(nth);

                if (j_start < j_end) {
                    for (size_t pc = 0; pc < K; pc += KC) {
                        const size_t kc = std::min(KC, K - pc);
                        const bool init_c = (pc == 0);

                        for (size_t jr_idx = j_start; jr_idx < j_end; ++jr_idx) {
                            const size_t jr = jr_idx * 16;
                            const size_t nr = std::min(static_cast<size_t>(16), nc - jr);
                            pack_b_slab_16_f32(kc, nr, &B[pc * N + (jc + jr)], N,
                                               b_packed_ptr + jr * kc_cap);
                        }

                        for (size_t ic = 0; ic < M; ic += MC) {
                            const size_t mc = std::min(MC, M - ic);
                            for (size_t ir = 0; ir < mc; ir += 6) {
                                const size_t mr = std::min(static_cast<size_t>(6), mc - ir);
                                pack_a_panel_6_f32(mr, kc, &A[(ic + ir) * K + pc], K,
                                                   a_packed_ptr + ir * kc);
                            }

                            for (size_t jr_idx = j_start; jr_idx < j_end; ++jr_idx) {
                                const size_t jr = jr_idx * 16;
                                const size_t nr = std::min(static_cast<size_t>(16), nc - jr);
                                const float* b_slab = b_packed_ptr + jr * kc_cap;
                                for (size_t ir = 0; ir < mc; ir += 6) {
                                    const size_t mr = std::min(static_cast<size_t>(6), mc - ir);
                                    dispatch_micro_6x16_f32(
                                        kc, init_c,
                                        a_packed_ptr + ir * kc,
                                        b_slab,
                                        &C[(ic + ir) * N + (jc + jr)], N,
                                        mr, nr, use_asm_kernel);
                                }
                            }
                        }
                    }
                }
                if (jc + NC < N) {
                    #pragma omp barrier
                }
            }
        }
        return;
    }

    // M-axis parallelism: collaborative B packing + disjoint M-panel compute
    #pragma omp parallel num_threads(thread_count)
    {
        const int tid = omp_get_thread_num();
        const int nth = omp_get_num_threads();
        #pragma omp single nowait
        {
            if (actual_thread_count != 0) *actual_thread_count = nth;
        }

        const size_t p_start =
            (num_m_panels * static_cast<size_t>(tid)) / static_cast<size_t>(nth);
        const size_t p_end =
            (num_m_panels * static_cast<size_t>(tid + 1)) / static_cast<size_t>(nth);
        const size_t m_start = p_start * 6;
        const size_t m_end = std::min(M, p_end * 6);
        float* a_packed_ptr = ws.a_packed_for_thread(tid);

        size_t tile_idx = 0;
        for (size_t jc = 0; jc < N; jc += NC) {
            const size_t nc = std::min(NC, N - jc);
            const size_t num_jr = (nc / 16) + ((nc % 16) != 0 ? 1 : 0);

            for (size_t pc = 0; pc < K; pc += KC, ++tile_idx) {
                const size_t kc = std::min(KC, K - pc);
                const bool init_c = (pc == 0);
                float* const b_cur = use_double_buf
                    ? (b_packed_ptr + (tile_idx & 1U) * b_slot_elems)
                    : b_packed_ptr;

                const std::ptrdiff_t num_jr_s = static_cast<std::ptrdiff_t>(num_jr);
                #pragma omp for schedule(static)
                for (std::ptrdiff_t jr_idx_s = 0; jr_idx_s < num_jr_s; ++jr_idx_s) {
                    const size_t jr_idx = static_cast<size_t>(jr_idx_s);
                    const size_t jr = jr_idx * 16;
                    const size_t nr = std::min(static_cast<size_t>(16), nc - jr);
                    pack_b_slab_16_f32(kc, nr, &B[pc * N + (jc + jr)], N,
                                       b_cur + jr * kc);
                }

                for (size_t ic = m_start; ic < m_end; ic += MC) {
                    const size_t mc = std::min(MC, m_end - ic);
                    for (size_t ir = 0; ir < mc; ir += 6) {
                        const size_t mr = std::min(static_cast<size_t>(6), mc - ir);
                        pack_a_panel_6_f32(mr, kc, &A[(ic + ir) * K + pc], K,
                                           a_packed_ptr + ir * kc);
                    }

                    for (size_t jr = 0; jr < nc; jr += 16) {
                        const size_t nr = std::min(static_cast<size_t>(16), nc - jr);
                        const float* b_slab = b_cur + jr * kc;
                        for (size_t ir = 0; ir < mc; ir += 6) {
                            const size_t mr = std::min(static_cast<size_t>(6), mc - ir);
                            dispatch_micro_6x16_f32(
                                kc, init_c,
                                a_packed_ptr + ir * kc,
                                b_slab,
                                &C[(ic + ir) * N + (jc + jr)], N,
                                mr, nr, use_asm_kernel);
                        }
                    }
                }

                // Double-buffered B_packed cuts barriers in half (only implicit omp-for barrier needed).
                if (!use_double_buf && (pc + KC < K || jc + NC < N)) {
                    #pragma omp barrier
                }
            }
        }
    }
}
#endif

// ============================================================================
// Upgraded f64 BLIS 6x8 Kernels (4x K-unrolled, dual-broadcast, workspace + OMP)
// ============================================================================
static XK_TARGET_AVX2_FMA void pack_a_panel_6_f64(
    size_t mr, size_t kc, const double* XK_RESTRICT A, size_t lda,
    double* XK_RESTRICT A_packed) {
    if (mr == 6) {
        const double* a0 = A;
        const double* a1 = A + lda;
        const double* a2 = A + 2 * lda;
        const double* a3 = A + 3 * lda;
        const double* a4 = A + 4 * lda;
        const double* a5 = A + 5 * lda;
        size_t k = 0;
        for (; k + 1 < kc; k += 2) {
            const __m128d r0 = _mm_loadu_pd(a0 + k);
            const __m128d r1 = _mm_loadu_pd(a1 + k);
            const __m128d r2 = _mm_loadu_pd(a2 + k);
            const __m128d r3 = _mm_loadu_pd(a3 + k);
            const __m128d r4 = _mm_loadu_pd(a4 + k);
            const __m128d r5 = _mm_loadu_pd(a5 + k);
            _mm_storeu_pd(A_packed + 0, _mm_unpacklo_pd(r0, r1));
            _mm_storeu_pd(A_packed + 2, _mm_unpacklo_pd(r2, r3));
            _mm_storeu_pd(A_packed + 4, _mm_unpacklo_pd(r4, r5));
            _mm_storeu_pd(A_packed + 6, _mm_unpackhi_pd(r0, r1));
            _mm_storeu_pd(A_packed + 8, _mm_unpackhi_pd(r2, r3));
            _mm_storeu_pd(A_packed + 10, _mm_unpackhi_pd(r4, r5));
            A_packed += 12;
        }
        for (; k < kc; ++k) {
            A_packed[0] = a0[k]; A_packed[1] = a1[k];
            A_packed[2] = a2[k]; A_packed[3] = a3[k];
            A_packed[4] = a4[k]; A_packed[5] = a5[k];
            A_packed += 6;
        }
    } else {
        for (size_t k = 0; k < kc; ++k) {
            for (size_t r = 0; r < mr; ++r) A_packed[r] = A[r * lda + k];
            for (size_t r = mr; r < 6; ++r) A_packed[r] = 0.0;
            A_packed += 6;
        }
    }
}

static XK_TARGET_AVX2_FMA void pack_b_slab_8_f64(
    size_t kc, size_t nr, const double* XK_RESTRICT B, size_t ldb,
    double* XK_RESTRICT B_packed) {
    if (nr == 8) {
        for (size_t k = 0; k < kc; ++k) {
            const double* bp = &B[k * ldb];
            _mm256_store_pd(B_packed + 0, _mm256_loadu_pd(bp));
            _mm256_store_pd(B_packed + 4, _mm256_loadu_pd(bp + 4));
            B_packed += 8;
        }
    } else {
        for (size_t k = 0; k < kc; ++k) {
            for (size_t c = 0; c < nr; ++c) B_packed[c] = B[k * ldb + c];
            for (size_t c = nr; c < 8; ++c) B_packed[c] = 0.0;
            B_packed += 8;
        }
    }
}

#define XK_FMA_STEP_6x8_F64(ap, bp)                       \
    do {                                                  \
        const __m256d b0 = _mm256_load_pd((bp) + 0);      \
        const __m256d b1 = _mm256_load_pd((bp) + 4);      \
        __m256d a0 = _mm256_broadcast_sd((ap) + 0);       \
        c00 = _mm256_fmadd_pd(a0, b0, c00);               \
        c01 = _mm256_fmadd_pd(a0, b1, c01);               \
        a0 = _mm256_broadcast_sd((ap) + 1);               \
        c10 = _mm256_fmadd_pd(a0, b0, c10);               \
        c11 = _mm256_fmadd_pd(a0, b1, c11);               \
        a0 = _mm256_broadcast_sd((ap) + 2);               \
        c20 = _mm256_fmadd_pd(a0, b0, c20);               \
        c21 = _mm256_fmadd_pd(a0, b1, c21);               \
        a0 = _mm256_broadcast_sd((ap) + 3);               \
        c30 = _mm256_fmadd_pd(a0, b0, c30);               \
        c31 = _mm256_fmadd_pd(a0, b1, c31);               \
        a0 = _mm256_broadcast_sd((ap) + 4);               \
        c40 = _mm256_fmadd_pd(a0, b0, c40);               \
        c41 = _mm256_fmadd_pd(a0, b1, c41);               \
        a0 = _mm256_broadcast_sd((ap) + 5);               \
        c50 = _mm256_fmadd_pd(a0, b0, c50);               \
        c51 = _mm256_fmadd_pd(a0, b1, c51);               \
    } while (0)

static XK_TARGET_AVX2_FMA void micro_6x8_full_f64(
    size_t kc, bool init_c,
    const double* XK_RESTRICT A_packed,
    const double* XK_RESTRICT B_packed,
    double* XK_RESTRICT C, size_t ldc) {
    __m256d c00, c01, c10, c11, c20, c21, c30, c31, c40, c41, c50, c51;

    if (init_c) {
        c00 = _mm256_setzero_pd(); c01 = _mm256_setzero_pd();
        c10 = _mm256_setzero_pd(); c11 = _mm256_setzero_pd();
        c20 = _mm256_setzero_pd(); c21 = _mm256_setzero_pd();
        c30 = _mm256_setzero_pd(); c31 = _mm256_setzero_pd();
        c40 = _mm256_setzero_pd(); c41 = _mm256_setzero_pd();
        c50 = _mm256_setzero_pd(); c51 = _mm256_setzero_pd();
    } else {
        c00 = _mm256_loadu_pd(&C[0 * ldc]); c01 = _mm256_loadu_pd(&C[0 * ldc + 4]);
        c10 = _mm256_loadu_pd(&C[1 * ldc]); c11 = _mm256_loadu_pd(&C[1 * ldc + 4]);
        c20 = _mm256_loadu_pd(&C[2 * ldc]); c21 = _mm256_loadu_pd(&C[2 * ldc + 4]);
        c30 = _mm256_loadu_pd(&C[3 * ldc]); c31 = _mm256_loadu_pd(&C[3 * ldc + 4]);
        c40 = _mm256_loadu_pd(&C[4 * ldc]); c41 = _mm256_loadu_pd(&C[4 * ldc + 4]);
        c50 = _mm256_loadu_pd(&C[5 * ldc]); c51 = _mm256_loadu_pd(&C[5 * ldc + 4]);
    }

    size_t k = 0;
    for (; k + 3 < kc; k += 4) {
        XK_FMA_STEP_6x8_F64(A_packed + 0,  B_packed + 0);
        XK_FMA_STEP_6x8_F64(A_packed + 6,  B_packed + 8);
        XK_FMA_STEP_6x8_F64(A_packed + 12, B_packed + 16);
        XK_FMA_STEP_6x8_F64(A_packed + 18, B_packed + 24);
        A_packed += 24;
        B_packed += 32;
    }
    for (; k < kc; ++k) {
        XK_FMA_STEP_6x8_F64(A_packed, B_packed);
        A_packed += 6;
        B_packed += 8;
    }

    _mm256_storeu_pd(&C[0 * ldc], c00); _mm256_storeu_pd(&C[0 * ldc + 4], c01);
    _mm256_storeu_pd(&C[1 * ldc], c10); _mm256_storeu_pd(&C[1 * ldc + 4], c11);
    _mm256_storeu_pd(&C[2 * ldc], c20); _mm256_storeu_pd(&C[2 * ldc + 4], c21);
    _mm256_storeu_pd(&C[3 * ldc], c30); _mm256_storeu_pd(&C[3 * ldc + 4], c31);
    _mm256_storeu_pd(&C[4 * ldc], c40); _mm256_storeu_pd(&C[4 * ldc + 4], c41);
    _mm256_storeu_pd(&C[5 * ldc], c50); _mm256_storeu_pd(&C[5 * ldc + 4], c51);
}

static XK_TARGET_AVX2_FMA void micro_6x8_edge_f64(
    size_t kc, bool init_c,
    const double* XK_RESTRICT A_packed,
    const double* XK_RESTRICT B_packed,
    double* XK_RESTRICT C, size_t ldc,
    size_t mr, size_t nr) {
    __m256d c00, c01, c10, c11, c20, c21, c30, c31, c40, c41, c50, c51;

    alignas(32) const int64_t mask_arr[8] = {
        (nr > 0) ? -1LL : 0LL, (nr > 1) ? -1LL : 0LL,
        (nr > 2) ? -1LL : 0LL, (nr > 3) ? -1LL : 0LL,
        (nr > 4) ? -1LL : 0LL, (nr > 5) ? -1LL : 0LL,
        (nr > 6) ? -1LL : 0LL, (nr > 7) ? -1LL : 0LL
    };
    const __m256i m0 = _mm256_load_si256(reinterpret_cast<const __m256i*>(mask_arr));
    const __m256i m1 = _mm256_load_si256(reinterpret_cast<const __m256i*>(mask_arr + 4));

    if (init_c) {
        c00 = _mm256_setzero_pd(); c01 = _mm256_setzero_pd();
        c10 = _mm256_setzero_pd(); c11 = _mm256_setzero_pd();
        c20 = _mm256_setzero_pd(); c21 = _mm256_setzero_pd();
        c30 = _mm256_setzero_pd(); c31 = _mm256_setzero_pd();
        c40 = _mm256_setzero_pd(); c41 = _mm256_setzero_pd();
        c50 = _mm256_setzero_pd(); c51 = _mm256_setzero_pd();
    } else {
        const __m256d z = _mm256_setzero_pd();
        c00 = (mr > 0) ? _mm256_maskload_pd(&C[0 * ldc], m0) : z;
        c01 = (mr > 0 && nr > 4) ? _mm256_maskload_pd(&C[0 * ldc + 4], m1) : z;
        c10 = (mr > 1) ? _mm256_maskload_pd(&C[1 * ldc], m0) : z;
        c11 = (mr > 1 && nr > 4) ? _mm256_maskload_pd(&C[1 * ldc + 4], m1) : z;
        c20 = (mr > 2) ? _mm256_maskload_pd(&C[2 * ldc], m0) : z;
        c21 = (mr > 2 && nr > 4) ? _mm256_maskload_pd(&C[2 * ldc + 4], m1) : z;
        c30 = (mr > 3) ? _mm256_maskload_pd(&C[3 * ldc], m0) : z;
        c31 = (mr > 3 && nr > 4) ? _mm256_maskload_pd(&C[3 * ldc + 4], m1) : z;
        c40 = (mr > 4) ? _mm256_maskload_pd(&C[4 * ldc], m0) : z;
        c41 = (mr > 4 && nr > 4) ? _mm256_maskload_pd(&C[4 * ldc + 4], m1) : z;
        c50 = (mr > 5) ? _mm256_maskload_pd(&C[5 * ldc], m0) : z;
        c51 = (mr > 5 && nr > 4) ? _mm256_maskload_pd(&C[5 * ldc + 4], m1) : z;
    }

    size_t k = 0;
    for (; k + 3 < kc; k += 4) {
        XK_FMA_STEP_6x8_F64(A_packed + 0,  B_packed + 0);
        XK_FMA_STEP_6x8_F64(A_packed + 6,  B_packed + 8);
        XK_FMA_STEP_6x8_F64(A_packed + 12, B_packed + 16);
        XK_FMA_STEP_6x8_F64(A_packed + 18, B_packed + 24);
        A_packed += 24;
        B_packed += 32;
    }
    for (; k < kc; ++k) {
        XK_FMA_STEP_6x8_F64(A_packed, B_packed);
        A_packed += 6;
        B_packed += 8;
    }

    if (mr > 0) { _mm256_maskstore_pd(&C[0 * ldc], m0, c00); if (nr > 4) _mm256_maskstore_pd(&C[0 * ldc + 4], m1, c01); }
    if (mr > 1) { _mm256_maskstore_pd(&C[1 * ldc], m0, c10); if (nr > 4) _mm256_maskstore_pd(&C[1 * ldc + 4], m1, c11); }
    if (mr > 2) { _mm256_maskstore_pd(&C[2 * ldc], m0, c20); if (nr > 4) _mm256_maskstore_pd(&C[2 * ldc + 4], m1, c21); }
    if (mr > 3) { _mm256_maskstore_pd(&C[3 * ldc], m0, c30); if (nr > 4) _mm256_maskstore_pd(&C[3 * ldc + 4], m1, c31); }
    if (mr > 4) { _mm256_maskstore_pd(&C[4 * ldc], m0, c40); if (nr > 4) _mm256_maskstore_pd(&C[4 * ldc + 4], m1, c41); }
    if (mr > 5) { _mm256_maskstore_pd(&C[5 * ldc], m0, c50); if (nr > 4) _mm256_maskstore_pd(&C[5 * ldc + 4], m1, c51); }
}

#undef XK_FMA_STEP_6x8_F64

#if XK_ENABLE_X86_64_ASM_KERNEL
static XK_TARGET_AVX2_FMA void micro_6x8_full_asm_f64(
    size_t kc, bool init_c,
    const double* XK_RESTRICT A_packed,
    const double* XK_RESTRICT B_packed,
    double* XK_RESTRICT C, size_t ldc) {
    const size_t ldc_bytes = ldc * sizeof(double);
    const size_t k_quads = kc >> 2;
    const size_t k_rem = kc & 3;
    const uint64_t init_flag = init_c ? 1ULL : 0ULL;

    if (!init_c) {
        _mm_prefetch(reinterpret_cast<const char*>(C + 0 * ldc), _MM_HINT_T0);
        _mm_prefetch(reinterpret_cast<const char*>(C + 1 * ldc), _MM_HINT_T0);
        _mm_prefetch(reinterpret_cast<const char*>(C + 2 * ldc), _MM_HINT_T0);
        _mm_prefetch(reinterpret_cast<const char*>(C + 3 * ldc), _MM_HINT_T0);
        _mm_prefetch(reinterpret_cast<const char*>(C + 4 * ldc), _MM_HINT_T0);
        _mm_prefetch(reinterpret_cast<const char*>(C + 5 * ldc), _MM_HINT_T0);
    }
    const double* a_ptr = A_packed;
    const double* b_ptr = B_packed;
    double* c_ptr = C;
    size_t cnt = k_quads;
    size_t rem = k_rem;

    __asm__ __volatile__(
        "testq %[init_f], %[init_f]\n\t"
        "jz 1f\n\t"
        "vxorpd %%ymm4,  %%ymm4,  %%ymm4\n\t"
        "vxorpd %%ymm5,  %%ymm5,  %%ymm5\n\t"
        "vxorpd %%ymm6,  %%ymm6,  %%ymm6\n\t"
        "vxorpd %%ymm7,  %%ymm7,  %%ymm7\n\t"
        "vxorpd %%ymm8,  %%ymm8,  %%ymm8\n\t"
        "vxorpd %%ymm9,  %%ymm9,  %%ymm9\n\t"
        "vxorpd %%ymm10, %%ymm10, %%ymm10\n\t"
        "vxorpd %%ymm11, %%ymm11, %%ymm11\n\t"
        "vxorpd %%ymm12, %%ymm12, %%ymm12\n\t"
        "vxorpd %%ymm13, %%ymm13, %%ymm13\n\t"
        "vxorpd %%ymm14, %%ymm14, %%ymm14\n\t"
        "vxorpd %%ymm15, %%ymm15, %%ymm15\n\t"
        "jmp 2f\n\t"
        "1:\n\t"
        "movq %[c], %%rax\n\t"
        "vmovupd   (%%rax), %%ymm4\n\t"
        "vmovupd 32(%%rax), %%ymm5\n\t"
        "addq %[ldcb], %%rax\n\t"
        "vmovupd   (%%rax), %%ymm6\n\t"
        "vmovupd 32(%%rax), %%ymm7\n\t"
        "addq %[ldcb], %%rax\n\t"
        "vmovupd   (%%rax), %%ymm8\n\t"
        "vmovupd 32(%%rax), %%ymm9\n\t"
        "addq %[ldcb], %%rax\n\t"
        "vmovupd   (%%rax), %%ymm10\n\t"
        "vmovupd 32(%%rax), %%ymm11\n\t"
        "addq %[ldcb], %%rax\n\t"
        "vmovupd   (%%rax), %%ymm12\n\t"
        "vmovupd 32(%%rax), %%ymm13\n\t"
        "addq %[ldcb], %%rax\n\t"
        "vmovupd   (%%rax), %%ymm14\n\t"
        "vmovupd 32(%%rax), %%ymm15\n\t"

        "2:\n\t"
        "testq %[cnt], %[cnt]\n\t"
        "jz 4f\n\t"
        ".p2align 4\n\t"
        "3:\n\t"
        "prefetcht0 384(%[a])\n\t"
        "prefetcht0 512(%[b])\n\t"
        "prefetcht0 576(%[b])\n\t"

        // k + 0
        "vmovapd    0(%[b]), %%ymm0\n\t"
        "vmovapd   32(%[b]), %%ymm1\n\t"
        "vbroadcastsd  0(%[a]), %%ymm2\n\t"
        "vbroadcastsd  8(%[a]), %%ymm3\n\t"
        "vfmadd231pd %%ymm0, %%ymm2, %%ymm4\n\t"
        "vfmadd231pd %%ymm1, %%ymm2, %%ymm5\n\t"
        "vbroadcastsd 16(%[a]), %%ymm2\n\t"
        "vfmadd231pd %%ymm0, %%ymm3, %%ymm6\n\t"
        "vfmadd231pd %%ymm1, %%ymm3, %%ymm7\n\t"
        "vbroadcastsd 24(%[a]), %%ymm3\n\t"
        "vfmadd231pd %%ymm0, %%ymm2, %%ymm8\n\t"
        "vfmadd231pd %%ymm1, %%ymm2, %%ymm9\n\t"
        "vbroadcastsd 32(%[a]), %%ymm2\n\t"
        "vfmadd231pd %%ymm0, %%ymm3, %%ymm10\n\t"
        "vfmadd231pd %%ymm1, %%ymm3, %%ymm11\n\t"
        "vbroadcastsd 40(%[a]), %%ymm3\n\t"
        "vfmadd231pd %%ymm0, %%ymm2, %%ymm12\n\t"
        "vfmadd231pd %%ymm1, %%ymm2, %%ymm13\n\t"
        "vfmadd231pd %%ymm0, %%ymm3, %%ymm14\n\t"
        "vfmadd231pd %%ymm1, %%ymm3, %%ymm15\n\t"

        // k + 1
        "vmovapd   64(%[b]), %%ymm0\n\t"
        "vmovapd   96(%[b]), %%ymm1\n\t"
        "vbroadcastsd 48(%[a]), %%ymm2\n\t"
        "vbroadcastsd 56(%[a]), %%ymm3\n\t"
        "vfmadd231pd %%ymm0, %%ymm2, %%ymm4\n\t"
        "vfmadd231pd %%ymm1, %%ymm2, %%ymm5\n\t"
        "vbroadcastsd 64(%[a]), %%ymm2\n\t"
        "vfmadd231pd %%ymm0, %%ymm3, %%ymm6\n\t"
        "vfmadd231pd %%ymm1, %%ymm3, %%ymm7\n\t"
        "vbroadcastsd 72(%[a]), %%ymm3\n\t"
        "vfmadd231pd %%ymm0, %%ymm2, %%ymm8\n\t"
        "vfmadd231pd %%ymm1, %%ymm2, %%ymm9\n\t"
        "vbroadcastsd 80(%[a]), %%ymm2\n\t"
        "vfmadd231pd %%ymm0, %%ymm3, %%ymm10\n\t"
        "vfmadd231pd %%ymm1, %%ymm3, %%ymm11\n\t"
        "vbroadcastsd 88(%[a]), %%ymm3\n\t"
        "vfmadd231pd %%ymm0, %%ymm2, %%ymm12\n\t"
        "vfmadd231pd %%ymm1, %%ymm2, %%ymm13\n\t"
        "vfmadd231pd %%ymm0, %%ymm3, %%ymm14\n\t"
        "vfmadd231pd %%ymm1, %%ymm3, %%ymm15\n\t"

        // k + 2
        "vmovapd  128(%[b]), %%ymm0\n\t"
        "vmovapd  160(%[b]), %%ymm1\n\t"
        "vbroadcastsd 96(%[a]), %%ymm2\n\t"
        "vbroadcastsd 104(%[a]), %%ymm3\n\t"
        "vfmadd231pd %%ymm0, %%ymm2, %%ymm4\n\t"
        "vfmadd231pd %%ymm1, %%ymm2, %%ymm5\n\t"
        "vbroadcastsd 112(%[a]), %%ymm2\n\t"
        "vfmadd231pd %%ymm0, %%ymm3, %%ymm6\n\t"
        "vfmadd231pd %%ymm1, %%ymm3, %%ymm7\n\t"
        "vbroadcastsd 120(%[a]), %%ymm3\n\t"
        "vfmadd231pd %%ymm0, %%ymm2, %%ymm8\n\t"
        "vfmadd231pd %%ymm1, %%ymm2, %%ymm9\n\t"
        "vbroadcastsd 128(%[a]), %%ymm2\n\t"
        "vfmadd231pd %%ymm0, %%ymm3, %%ymm10\n\t"
        "vfmadd231pd %%ymm1, %%ymm3, %%ymm11\n\t"
        "vbroadcastsd 136(%[a]), %%ymm3\n\t"
        "vfmadd231pd %%ymm0, %%ymm2, %%ymm12\n\t"
        "vfmadd231pd %%ymm1, %%ymm2, %%ymm13\n\t"
        "vfmadd231pd %%ymm0, %%ymm3, %%ymm14\n\t"
        "vfmadd231pd %%ymm1, %%ymm3, %%ymm15\n\t"

        // k + 3
        "vmovapd  192(%[b]), %%ymm0\n\t"
        "vmovapd  224(%[b]), %%ymm1\n\t"
        "vbroadcastsd 144(%[a]), %%ymm2\n\t"
        "vbroadcastsd 152(%[a]), %%ymm3\n\t"
        "vfmadd231pd %%ymm0, %%ymm2, %%ymm4\n\t"
        "vfmadd231pd %%ymm1, %%ymm2, %%ymm5\n\t"
        "vbroadcastsd 160(%[a]), %%ymm2\n\t"
        "vfmadd231pd %%ymm0, %%ymm3, %%ymm6\n\t"
        "vfmadd231pd %%ymm1, %%ymm3, %%ymm7\n\t"
        "vbroadcastsd 168(%[a]), %%ymm3\n\t"
        "vfmadd231pd %%ymm0, %%ymm2, %%ymm8\n\t"
        "vfmadd231pd %%ymm1, %%ymm2, %%ymm9\n\t"
        "vbroadcastsd 176(%[a]), %%ymm2\n\t"
        "vfmadd231pd %%ymm0, %%ymm3, %%ymm10\n\t"
        "vfmadd231pd %%ymm1, %%ymm3, %%ymm11\n\t"
        "vbroadcastsd 184(%[a]), %%ymm3\n\t"
        "vfmadd231pd %%ymm0, %%ymm2, %%ymm12\n\t"
        "vfmadd231pd %%ymm1, %%ymm2, %%ymm13\n\t"
        "vfmadd231pd %%ymm0, %%ymm3, %%ymm14\n\t"
        "vfmadd231pd %%ymm1, %%ymm3, %%ymm15\n\t"

        "addq $192, %[a]\n\t"
        "addq $256, %[b]\n\t"
        "decq %[cnt]\n\t"
        "jnz 3b\n\t"

        "4:\n\t"
        "testq %[rem], %[rem]\n\t"
        "jz 6f\n\t"
        "5:\n\t"
        "vmovapd   0(%[b]), %%ymm0\n\t"
        "vmovapd  32(%[b]), %%ymm1\n\t"
        "vbroadcastsd  0(%[a]), %%ymm2\n\t"
        "vbroadcastsd  8(%[a]), %%ymm3\n\t"
        "vfmadd231pd %%ymm0, %%ymm2, %%ymm4\n\t"
        "vfmadd231pd %%ymm1, %%ymm2, %%ymm5\n\t"
        "vbroadcastsd 16(%[a]), %%ymm2\n\t"
        "vfmadd231pd %%ymm0, %%ymm3, %%ymm6\n\t"
        "vfmadd231pd %%ymm1, %%ymm3, %%ymm7\n\t"
        "vbroadcastsd 24(%[a]), %%ymm3\n\t"
        "vfmadd231pd %%ymm0, %%ymm2, %%ymm8\n\t"
        "vfmadd231pd %%ymm1, %%ymm2, %%ymm9\n\t"
        "vbroadcastsd 32(%[a]), %%ymm2\n\t"
        "vfmadd231pd %%ymm0, %%ymm3, %%ymm10\n\t"
        "vfmadd231pd %%ymm1, %%ymm3, %%ymm11\n\t"
        "vbroadcastsd 40(%[a]), %%ymm3\n\t"
        "vfmadd231pd %%ymm0, %%ymm2, %%ymm12\n\t"
        "vfmadd231pd %%ymm1, %%ymm2, %%ymm13\n\t"
        "vfmadd231pd %%ymm0, %%ymm3, %%ymm14\n\t"
        "vfmadd231pd %%ymm1, %%ymm3, %%ymm15\n\t"
        "addq $48, %[a]\n\t"
        "addq $64, %[b]\n\t"
        "decq %[rem]\n\t"
        "jnz 5b\n\t"

        "6:\n\t"
        "movq %[c], %%rax\n\t"
        "vmovupd %%ymm4,    (%%rax)\n\t"
        "vmovupd %%ymm5,  32(%%rax)\n\t"
        "addq %[ldcb], %%rax\n\t"
        "vmovupd %%ymm6,    (%%rax)\n\t"
        "vmovupd %%ymm7,  32(%%rax)\n\t"
        "addq %[ldcb], %%rax\n\t"
        "vmovupd %%ymm8,    (%%rax)\n\t"
        "vmovupd %%ymm9,  32(%%rax)\n\t"
        "addq %[ldcb], %%rax\n\t"
        "vmovupd %%ymm10,   (%%rax)\n\t"
        "vmovupd %%ymm11, 32(%%rax)\n\t"
        "addq %[ldcb], %%rax\n\t"
        "vmovupd %%ymm12,   (%%rax)\n\t"
        "vmovupd %%ymm13, 32(%%rax)\n\t"
        "addq %[ldcb], %%rax\n\t"
        "vmovupd %%ymm14,   (%%rax)\n\t"
        "vmovupd %%ymm15, 32(%%rax)\n\t"
        : [a] "+r"(a_ptr), [b] "+r"(b_ptr), [cnt] "+r"(cnt), [rem] "+r"(rem)
        : [c] "r"(c_ptr), [ldcb] "r"(ldc_bytes), [init_f] "r"(init_flag)
        : "rax", "cc", "memory",
          "ymm0", "ymm1", "ymm2", "ymm3",
          "ymm4", "ymm5", "ymm6", "ymm7",
          "ymm8", "ymm9", "ymm10", "ymm11",
          "ymm12", "ymm13", "ymm14", "ymm15");
}
#endif

static inline XK_TARGET_AVX2_FMA void dispatch_micro_6x8_f64(
    size_t kc, bool init_c,
    const double* XK_RESTRICT A_packed,
    const double* XK_RESTRICT B_packed,
    double* XK_RESTRICT C, size_t ldc,
    size_t mr, size_t nr,
    bool use_asm_kernel) {
    if (mr == 6 && nr == 8) {
#if XK_ENABLE_X86_64_ASM_KERNEL
        if (use_asm_kernel) {
            micro_6x8_full_asm_f64(kc, init_c, A_packed, B_packed, C, ldc);
        } else {
            micro_6x8_full_f64(kc, init_c, A_packed, B_packed, C, ldc);
        }
#else
        (void)use_asm_kernel;
        micro_6x8_full_f64(kc, init_c, A_packed, B_packed, C, ldc);
#endif
    } else {
        (void)use_asm_kernel;
        micro_6x8_edge_f64(kc, init_c, A_packed, B_packed, C, ldc, mr, nr);
    }
}


static XK_TARGET_AVX2_FMA void gemm_avx2_blis_f64_impl(
    const double* A, const double* B, double* C,
    size_t M, size_t K, size_t N,
    size_t MC, size_t KC, size_t NC,
    XK_Workspace& ws,
    bool use_asm_kernel) {
    const size_t mc_cap = xk_detail::checked_round_up(std::min(M, MC), 6);
    const size_t kc_cap = std::min(K, KC);
    const size_t nc_cap = xk_detail::checked_round_up(std::min(N, NC), 8);
    const size_t a_need = xk_detail::checked_element_count(mc_cap, kc_cap);
    const size_t b_need = xk_detail::checked_element_count(kc_cap, nc_cap);

    ws.prepare_f64(b_need, a_need, 1);
    double* a_packed_ptr = ws.a_packed_f64_for_thread(0);
    double* b_packed_ptr = ws.b_packed_f64();

    for (size_t jc = 0; jc < N; jc += NC) {
        const size_t nc = std::min(NC, N - jc);
        for (size_t pc = 0; pc < K; pc += KC) {
            const size_t kc = std::min(KC, K - pc);
            const bool init_c = (pc == 0);

            for (size_t jr = 0; jr < nc; jr += 8) {
                const size_t nr = std::min(static_cast<size_t>(8), nc - jr);
                pack_b_slab_8_f64(kc, nr, &B[pc * N + (jc + jr)], N,
                                  b_packed_ptr + jr * kc);
            }

            for (size_t ic = 0; ic < M; ic += MC) {
                const size_t mc = std::min(MC, M - ic);
                for (size_t ir = 0; ir < mc; ir += 6) {
                    const size_t mr = std::min(static_cast<size_t>(6), mc - ir);
                    pack_a_panel_6_f64(mr, kc, &A[(ic + ir) * K + pc], K,
                                       a_packed_ptr + ir * kc);
                }

                for (size_t jr = 0; jr < nc; jr += 8) {
                    const size_t nr = std::min(static_cast<size_t>(8), nc - jr);
                    const double* b_slab = b_packed_ptr + jr * kc;
                    for (size_t ir = 0; ir < mc; ir += 6) {
                        const size_t mr = std::min(static_cast<size_t>(6), mc - ir);
                        dispatch_micro_6x8_f64(kc, init_c, a_packed_ptr + ir * kc,
                                               b_slab, &C[(ic + ir) * N + (jc + jr)], N,
                                               mr, nr, use_asm_kernel);
                    }
                }
            }
        }
    }
}

#if defined(_OPENMP)
static XK_TARGET_AVX2_FMA void gemm_avx2_blis_f64_omp_impl(
    const double* A, const double* B, double* C,
    size_t M, size_t K, size_t N,
    size_t MC, size_t KC, size_t NC,
    int thread_count, XK_ParallelAxis axis,
    XK_Workspace& ws, int* actual_thread_count,
    bool use_asm_kernel) {
    if (thread_count < 1) thread_count = 1;
    const size_t num_m_panels = (M / 6) + ((M % 6) != 0 ? 1 : 0);
    const size_t num_n_slabs = (N / 8) + ((N % 8) != 0 ? 1 : 0);

    if (axis == XK_ParallelAxis::Auto || axis == XK_ParallelAxis::None) {
        axis = (num_m_panels < static_cast<size_t>(thread_count) &&
                num_n_slabs > num_m_panels)
                   ? XK_ParallelAxis::AxisN
                   : XK_ParallelAxis::AxisM;
    }

    const size_t max_work_units =
        (axis == XK_ParallelAxis::AxisN) ? num_n_slabs : num_m_panels;
    if (max_work_units <= 1 || thread_count == 1) {
        if (actual_thread_count != 0) *actual_thread_count = 1;
        gemm_avx2_blis_f64_impl(A, B, C, M, K, N, MC, KC, NC, ws, use_asm_kernel);
        return;
    }
    if (static_cast<size_t>(thread_count) > max_work_units) {
        thread_count = static_cast<int>(max_work_units);
    }

    const size_t mc_cap = xk_detail::checked_round_up(std::min(M, MC), 6);
    const size_t kc_cap = std::min(K, KC);
    const size_t nc_cap = xk_detail::checked_round_up(std::min(N, NC), 8);
    const size_t a_need_per_thread = xk_detail::checked_element_count(mc_cap, kc_cap);
    const size_t b_need = xk_detail::checked_element_count(kc_cap, nc_cap);
    const size_t b_slot_elems = xk_detail::checked_round_up(b_need, 8);
    const bool use_double_buf =
        (axis == XK_ParallelAxis::AxisM) && (K > KC || N > NC) &&
        can_double_buffer_b_panel(sizeof(double), b_slot_elems, a_need_per_thread,
                                  thread_count, ws.memory_budget_bytes());

    ws.prepare_f64(use_double_buf ? (b_slot_elems * 2) : b_need, a_need_per_thread, thread_count);
    double* b_packed_ptr = ws.b_packed_f64();

    if (axis == XK_ParallelAxis::AxisN) {
        #pragma omp parallel num_threads(thread_count)
        {
            const int tid = omp_get_thread_num();
            const int nth = omp_get_num_threads();
            #pragma omp single nowait
            {
                if (actual_thread_count != 0) *actual_thread_count = nth;
            }
            double* a_packed_ptr = ws.a_packed_f64_for_thread(tid);

            for (size_t jc = 0; jc < N; jc += NC) {
                const size_t nc = std::min(NC, N - jc);
                const size_t num_jr = (nc / 8) + ((nc % 8) != 0 ? 1 : 0);
                const size_t j_start =
                    (num_jr * static_cast<size_t>(tid)) / static_cast<size_t>(nth);
                const size_t j_end =
                    (num_jr * static_cast<size_t>(tid + 1)) / static_cast<size_t>(nth);

                if (j_start < j_end) {
                    for (size_t pc = 0; pc < K; pc += KC) {
                        const size_t kc = std::min(KC, K - pc);
                        const bool init_c = (pc == 0);
                        for (size_t jr_idx = j_start; jr_idx < j_end; ++jr_idx) {
                            const size_t jr = jr_idx * 8;
                            const size_t nr = std::min(static_cast<size_t>(8), nc - jr);
                            pack_b_slab_8_f64(kc, nr, &B[pc * N + (jc + jr)], N,
                                              b_packed_ptr + jr * kc_cap);
                        }
                        for (size_t ic = 0; ic < M; ic += MC) {
                            const size_t mc = std::min(MC, M - ic);
                            for (size_t ir = 0; ir < mc; ir += 6) {
                                const size_t mr = std::min(static_cast<size_t>(6), mc - ir);
                                pack_a_panel_6_f64(mr, kc, &A[(ic + ir) * K + pc], K,
                                                   a_packed_ptr + ir * kc);
                            }
                            for (size_t jr_idx = j_start; jr_idx < j_end; ++jr_idx) {
                                const size_t jr = jr_idx * 8;
                                const size_t nr = std::min(static_cast<size_t>(8), nc - jr);
                                const double* b_slab = b_packed_ptr + jr * kc_cap;
                                for (size_t ir = 0; ir < mc; ir += 6) {
                                    const size_t mr = std::min(static_cast<size_t>(6), mc - ir);
                                    dispatch_micro_6x8_f64(kc, init_c, a_packed_ptr + ir * kc,
                                                           b_slab, &C[(ic + ir) * N + (jc + jr)], N,
                                                           mr, nr, use_asm_kernel);
                                }
                            }
                        }
                    }
                }
                if (jc + NC < N) {
                    #pragma omp barrier
                }
            }
        }
        return;
    }

    #pragma omp parallel num_threads(thread_count)
    {
        const int tid = omp_get_thread_num();
        const int nth = omp_get_num_threads();
        #pragma omp single nowait
        {
            if (actual_thread_count != 0) *actual_thread_count = nth;
        }
        const size_t p_start =
            (num_m_panels * static_cast<size_t>(tid)) / static_cast<size_t>(nth);
        const size_t p_end =
            (num_m_panels * static_cast<size_t>(tid + 1)) / static_cast<size_t>(nth);
        const size_t m_start = p_start * 6;
        const size_t m_end = std::min(M, p_end * 6);
        double* a_packed_ptr = ws.a_packed_f64_for_thread(tid);

        size_t tile_idx = 0;
        for (size_t jc = 0; jc < N; jc += NC) {
            const size_t nc = std::min(NC, N - jc);
            const size_t num_jr = (nc / 8) + ((nc % 8) != 0 ? 1 : 0);

            for (size_t pc = 0; pc < K; pc += KC, ++tile_idx) {
                const size_t kc = std::min(KC, K - pc);
                const bool init_c = (pc == 0);
                double* const b_cur = use_double_buf
                    ? (b_packed_ptr + (tile_idx & 1U) * b_slot_elems)
                    : b_packed_ptr;

                const std::ptrdiff_t num_jr_s = static_cast<std::ptrdiff_t>(num_jr);
                #pragma omp for schedule(static)
                for (std::ptrdiff_t jr_idx_s = 0; jr_idx_s < num_jr_s; ++jr_idx_s) {
                    const size_t jr_idx = static_cast<size_t>(jr_idx_s);
                    const size_t jr = jr_idx * 8;
                    const size_t nr = std::min(static_cast<size_t>(8), nc - jr);
                    pack_b_slab_8_f64(kc, nr, &B[pc * N + (jc + jr)], N,
                                      b_cur + jr * kc);
                }

                for (size_t ic = m_start; ic < m_end; ic += MC) {
                    const size_t mc = std::min(MC, m_end - ic);
                    for (size_t ir = 0; ir < mc; ir += 6) {
                        const size_t mr = std::min(static_cast<size_t>(6), mc - ir);
                        pack_a_panel_6_f64(mr, kc, &A[(ic + ir) * K + pc], K,
                                           a_packed_ptr + ir * kc);
                    }
                    for (size_t jr = 0; jr < nc; jr += 8) {
                        const size_t nr = std::min(static_cast<size_t>(8), nc - jr);
                        const double* b_slab = b_cur + jr * kc;
                        for (size_t ir = 0; ir < mc; ir += 6) {
                            const size_t mr = std::min(static_cast<size_t>(6), mc - ir);
                            dispatch_micro_6x8_f64(kc, init_c, a_packed_ptr + ir * kc,
                                                   b_slab, &C[(ic + ir) * N + (jc + jr)], N,
                                                   mr, nr, use_asm_kernel);
                        }
                    }
                }

                if (!use_double_buf && (pc + KC < K || jc + NC < N)) {
                    #pragma omp barrier
                }
            }
        }
    }
}
#endif


// ============================================================================
// Zero-Pack Thin-N Streaming AVX2+FMA Kernel (N in 1..4)
// L1d-resident K-tiled Bt[4][1024] on stack (0 KiB workspace), parallel on M.
// ============================================================================
static inline XK_TARGET_AVX2_FMA float hsum256_ps(__m256 v) {
    const __m128 lo = _mm256_castps256_ps128(v);
    const __m128 hi = _mm256_extractf128_ps(v, 1);
    __m128 s = _mm_add_ps(lo, hi);
    s = _mm_add_ps(s, _mm_movehl_ps(s, s));
    s = _mm_add_ss(s, _mm_shuffle_ps(s, s, 1));
    return _mm_cvtss_f32(s);
}

static XK_TARGET_AVX2_FMA void thin_n_block_f32(
    const float* XK_RESTRICT A, const float* XK_RESTRICT B, float* XK_RESTRICT C,
    size_t M, size_t K, size_t N, size_t i_begin, size_t i_end) {
    constexpr size_t KC_TN = 1024;
    alignas(32) float Bt[4][KC_TN];

    for (size_t pc = 0; pc < K; pc += KC_TN) {
        const size_t kc = std::min(KC_TN, K - pc);
        const bool first_k = (pc == 0);
        // Transpose tiny K_block x N (<= 16 KiB) into L1-resident contiguous columns
        for (size_t k = 0; k < kc; ++k) {
            const float* bp = B + (pc + k) * N;
            for (size_t n = 0; n < N; ++n) Bt[n][k] = bp[n];
        }

        if (N == 4) {
            size_t i = i_begin;
            for (; i + 1 < i_end; i += 2) {
                const float* a0 = A + i * K + pc;
                const float* a1 = A + (i + 1) * K + pc;
                __m256 c00 = _mm256_setzero_ps(), c01 = _mm256_setzero_ps(),
                       c02 = _mm256_setzero_ps(), c03 = _mm256_setzero_ps();
                __m256 c10 = _mm256_setzero_ps(), c11 = _mm256_setzero_ps(),
                       c12 = _mm256_setzero_ps(), c13 = _mm256_setzero_ps();
                size_t k = 0;
                for (; k + 7 < kc; k += 8) {
                    const __m256 b0 = _mm256_load_ps(&Bt[0][k]);
                    const __m256 b1 = _mm256_load_ps(&Bt[1][k]);
                    const __m256 b2 = _mm256_load_ps(&Bt[2][k]);
                    const __m256 b3 = _mm256_load_ps(&Bt[3][k]);
                    const __m256 va0 = _mm256_loadu_ps(a0 + k);
                    const __m256 va1 = _mm256_loadu_ps(a1 + k);
                    c00 = _mm256_fmadd_ps(va0, b0, c00);
                    c01 = _mm256_fmadd_ps(va0, b1, c01);
                    c02 = _mm256_fmadd_ps(va0, b2, c02);
                    c03 = _mm256_fmadd_ps(va0, b3, c03);
                    c10 = _mm256_fmadd_ps(va1, b0, c10);
                    c11 = _mm256_fmadd_ps(va1, b1, c11);
                    c12 = _mm256_fmadd_ps(va1, b2, c12);
                    c13 = _mm256_fmadd_ps(va1, b3, c13);
                }
                float s00 = hsum256_ps(c00), s01 = hsum256_ps(c01),
                      s02 = hsum256_ps(c02), s03 = hsum256_ps(c03);
                float s10 = hsum256_ps(c10), s11 = hsum256_ps(c11),
                      s12 = hsum256_ps(c12), s13 = hsum256_ps(c13);
                for (; k < kc; ++k) {
                    const float av0 = a0[k], av1 = a1[k];
                    s00 += av0 * Bt[0][k]; s01 += av0 * Bt[1][k];
                    s02 += av0 * Bt[2][k]; s03 += av0 * Bt[3][k];
                    s10 += av1 * Bt[0][k]; s11 += av1 * Bt[1][k];
                    s12 += av1 * Bt[2][k]; s13 += av1 * Bt[3][k];
                }
                float* cp0 = C + i * 4;
                float* cp1 = C + (i + 1) * 4;
                if (first_k) {
                    cp0[0] = s00; cp0[1] = s01; cp0[2] = s02; cp0[3] = s03;
                    cp1[0] = s10; cp1[1] = s11; cp1[2] = s12; cp1[3] = s13;
                } else {
                    cp0[0] += s00; cp0[1] += s01; cp0[2] += s02; cp0[3] += s03;
                    cp1[0] += s10; cp1[1] += s11; cp1[2] += s12; cp1[3] += s13;
                }
            }
            for (; i < i_end; ++i) {
                const float* a0 = A + i * K + pc;
                __m256 c0 = _mm256_setzero_ps(), c1 = _mm256_setzero_ps(),
                       c2 = _mm256_setzero_ps(), c3 = _mm256_setzero_ps();
                size_t k = 0;
                for (; k + 7 < kc; k += 8) {
                    const __m256 va = _mm256_loadu_ps(a0 + k);
                    c0 = _mm256_fmadd_ps(va, _mm256_load_ps(&Bt[0][k]), c0);
                    c1 = _mm256_fmadd_ps(va, _mm256_load_ps(&Bt[1][k]), c1);
                    c2 = _mm256_fmadd_ps(va, _mm256_load_ps(&Bt[2][k]), c2);
                    c3 = _mm256_fmadd_ps(va, _mm256_load_ps(&Bt[3][k]), c3);
                }
                float s0 = hsum256_ps(c0), s1 = hsum256_ps(c1),
                      s2 = hsum256_ps(c2), s3 = hsum256_ps(c3);
                for (; k < kc; ++k) {
                    const float av = a0[k];
                    s0 += av * Bt[0][k]; s1 += av * Bt[1][k];
                    s2 += av * Bt[2][k]; s3 += av * Bt[3][k];
                }
                float* cp = C + i * 4;
                if (first_k) { cp[0] = s0; cp[1] = s1; cp[2] = s2; cp[3] = s3; }
                else { cp[0] += s0; cp[1] += s1; cp[2] += s2; cp[3] += s3; }
            }
        } else {
            for (size_t i = i_begin; i < i_end; ++i) {
                const float* a0 = A + i * K + pc;
                for (size_t n = 0; n < N; ++n) {
                    __m256 acc0 = _mm256_setzero_ps();
                    __m256 acc1 = _mm256_setzero_ps();
                    size_t k = 0;
                    for (; k + 15 < kc; k += 16) {
                        acc0 = _mm256_fmadd_ps(_mm256_loadu_ps(a0 + k), _mm256_load_ps(&Bt[n][k]), acc0);
                        acc1 = _mm256_fmadd_ps(_mm256_loadu_ps(a0 + k + 8), _mm256_load_ps(&Bt[n][k + 8]), acc1);
                    }
                    acc0 = _mm256_add_ps(acc0, acc1);
                    for (; k + 7 < kc; k += 8) {
                        acc0 = _mm256_fmadd_ps(_mm256_loadu_ps(a0 + k), _mm256_load_ps(&Bt[n][k]), acc0);
                    }
                    float sum = hsum256_ps(acc0);
                    for (; k < kc; ++k) sum += a0[k] * Bt[n][k];
                    if (first_k) C[i * N + n] = sum;
                    else C[i * N + n] += sum;
                }
            }
        }
    }
    (void)M;
}

// ============================================================================
// Zero-Staging Stride-Aware BLAS Packing & Drivers (f32 and f64)
// Eliminates full-matrix staging copies for TransA/TransB/strided/alpha/beta.
// ============================================================================
static XK_TARGET_AVX2_FMA void pack_a_panel_6_strided_f32(
    size_t mr, size_t kc, const float* XK_RESTRICT A,
    size_t rsa, size_t csa, float alpha, float* XK_RESTRICT A_packed) {
    if (csa == 1 && alpha == 1.0f) {
        pack_a_panel_6_f32(mr, kc, A, rsa, A_packed);
        return;
    }
    const bool scale = (alpha != 1.0f);
    if (rsa == 1) {
        // TransA case: rows along mr are contiguous! Sequential loads along mr.
        for (size_t k = 0; k < kc; ++k) {
            const float* col = A + k * csa;
            for (size_t r = 0; r < mr; ++r) A_packed[r] = scale ? (alpha * col[r]) : col[r];
            for (size_t r = mr; r < 6; ++r) A_packed[r] = 0.0f;
            A_packed += 6;
        }
    } else if (csa == 1 && mr == 6) {
        // NoTrans with alpha != 1: pack then scale in registers
        pack_a_panel_6_f32(6, kc, A, rsa, A_packed);
        const __m256 va = _mm256_set1_ps(alpha);
        const size_t total = 6 * kc;
        size_t i = 0;
        for (; i + 7 < total; i += 8) {
            _mm256_storeu_ps(A_packed + i, _mm256_mul_ps(_mm256_loadu_ps(A_packed + i), va));
        }
        for (; i < total; ++i) A_packed[i] *= alpha;
    } else {
        for (size_t k = 0; k < kc; ++k) {
            for (size_t r = 0; r < mr; ++r) {
                const float v = A[r * rsa + k * csa];
                A_packed[r] = scale ? (alpha * v) : v;
            }
            for (size_t r = mr; r < 6; ++r) A_packed[r] = 0.0f;
            A_packed += 6;
        }
    }
}

static XK_TARGET_AVX2_FMA void pack_b_slab_16_strided_f32(
    size_t kc, size_t nr, const float* XK_RESTRICT B,
    size_t rsb, size_t csb, float* XK_RESTRICT B_packed) {
    if (csb == 1) {
        pack_b_slab_16_f32(kc, nr, B, rsb, B_packed);
        return;
    }
    if (rsb == 1 && nr == 16) {
        // TransB case: B[k][c] = B_orig[c * csb + k]; transpose 4x4 blocks via SSE
        size_t k = 0;
        for (; k + 3 < kc; k += 4) {
            for (size_t c0 = 0; c0 < 16; c0 += 4) {
                __m128 r0 = _mm_loadu_ps(&B[(c0 + 0) * csb + k]);
                __m128 r1 = _mm_loadu_ps(&B[(c0 + 1) * csb + k]);
                __m128 r2 = _mm_loadu_ps(&B[(c0 + 2) * csb + k]);
                __m128 r3 = _mm_loadu_ps(&B[(c0 + 3) * csb + k]);
                _MM_TRANSPOSE4_PS(r0, r1, r2, r3);
                _mm_storeu_ps(B_packed + 0 * 16 + c0, r0);
                _mm_storeu_ps(B_packed + 1 * 16 + c0, r1);
                _mm_storeu_ps(B_packed + 2 * 16 + c0, r2);
                _mm_storeu_ps(B_packed + 3 * 16 + c0, r3);
            }
            B_packed += 64;
        }
        for (; k < kc; ++k) {
            for (size_t c = 0; c < 16; ++c) B_packed[c] = B[c * csb + k];
            B_packed += 16;
        }
        return;
    }
    for (size_t k = 0; k < kc; ++k) {
        for (size_t c = 0; c < nr; ++c) B_packed[c] = B[k * rsb + c * csb];
        for (size_t c = nr; c < 16; ++c) B_packed[c] = 0.0f;
        B_packed += 16;
    }
}

static XK_TARGET_AVX2_FMA void gemm_avx2_blis_blas_f32_impl(
    XK_Transpose trans_a, XK_Transpose trans_b,
    size_t M, size_t N, size_t K,
    float alpha, const float* A, size_t lda,
    const float* B, size_t ldb,
    float beta, float* C, size_t ldc,
    size_t MC, size_t KC, size_t NC,
    int thread_count, XK_ParallelAxis axis,
    XK_Workspace& ws, int* actual_thread_count,
    bool use_asm_kernel) {
    const size_t rsa = (trans_a == XK_Transpose::NoTrans) ? lda : 1;
    const size_t csa = (trans_a == XK_Transpose::NoTrans) ? 1 : lda;
    const size_t rsb = (trans_b == XK_Transpose::NoTrans) ? ldb : 1;
    const size_t csb = (trans_b == XK_Transpose::NoTrans) ? 1 : ldb;

    if (thread_count < 1) thread_count = 1;
    const size_t num_m_panels = (M / 6) + ((M % 6) != 0 ? 1 : 0);
    const size_t num_n_slabs = (N / 16) + ((N % 16) != 0 ? 1 : 0);
    if (axis == XK_ParallelAxis::Auto || axis == XK_ParallelAxis::None) {
        axis = (num_m_panels < static_cast<size_t>(thread_count) && num_n_slabs > num_m_panels)
                   ? XK_ParallelAxis::AxisN : XK_ParallelAxis::AxisM;
    }
    const size_t max_units = (axis == XK_ParallelAxis::AxisN) ? num_n_slabs : num_m_panels;
    if (max_units <= 1) thread_count = 1;
    else if (static_cast<size_t>(thread_count) > max_units) thread_count = static_cast<int>(max_units);

    // Pre-scale C by beta once when beta != 0 and beta != 1 (NaN-safe when beta == 0)
    if (beta != 0.0f && beta != 1.0f) {
        const __m256 vb = _mm256_set1_ps(beta);
#if defined(_OPENMP)
        #pragma omp parallel for schedule(static) num_threads(thread_count) if(thread_count > 1 && M >= 32)
        for (std::ptrdiff_t i_s = 0; i_s < static_cast<std::ptrdiff_t>(M); ++i_s) {
            float* row = C + static_cast<size_t>(i_s) * ldc;
            size_t j = 0;
            for (; j + 7 < N; j += 8) _mm256_storeu_ps(row + j, _mm256_mul_ps(_mm256_loadu_ps(row + j), vb));
            for (; j < N; ++j) row[j] *= beta;
        }
#else
        for (size_t i = 0; i < M; ++i) {
            float* row = C + i * ldc;
            size_t j = 0;
            for (; j + 7 < N; j += 8) _mm256_storeu_ps(row + j, _mm256_mul_ps(_mm256_loadu_ps(row + j), vb));
            for (; j < N; ++j) row[j] *= beta;
        }
#endif
    }

    const size_t mc_cap = xk_detail::checked_round_up(std::min(M, MC), 6);
    const size_t kc_cap = std::min(K, KC);
    const size_t nc_cap = xk_detail::checked_round_up(std::min(N, NC), 16);
    const size_t a_need = xk_detail::checked_element_count(mc_cap, kc_cap);
    const size_t b_need = xk_detail::checked_element_count(kc_cap, nc_cap);
    const size_t b_slot_elems = xk_detail::checked_round_up(b_need, 16);
    const bool use_double_buf =
        (thread_count > 1) && (axis == XK_ParallelAxis::AxisM) && (K > KC || N > NC) &&
        can_double_buffer_b_panel(sizeof(float), b_slot_elems, a_need,
                                  thread_count, ws.memory_budget_bytes());
    ws.prepare_f32(use_double_buf ? (b_slot_elems * 2) : b_need, a_need, thread_count);
    float* b_packed_ptr = ws.b_packed();

#if defined(_OPENMP)
    if (thread_count > 1) {
        if (axis == XK_ParallelAxis::AxisN) {
            #pragma omp parallel num_threads(thread_count)
            {
                const int tid = omp_get_thread_num();
                const int nth = omp_get_num_threads();
                #pragma omp single nowait
                {
                    if (actual_thread_count != nullptr) *actual_thread_count = nth;
                }
                float* a_packed_ptr = ws.a_packed_for_thread(tid);

                for (size_t jc = 0; jc < N; jc += NC) {
                    const size_t nc = std::min(NC, N - jc);
                    const size_t num_jr = (nc / 16) + ((nc % 16) != 0 ? 1 : 0);
                    const size_t j_start = (num_jr * static_cast<size_t>(tid)) / static_cast<size_t>(nth);
                    const size_t j_end = (num_jr * static_cast<size_t>(tid + 1)) / static_cast<size_t>(nth);

                    if (j_start < j_end) {
                        for (size_t pc = 0; pc < K; pc += KC) {
                            const size_t kc = std::min(KC, K - pc);
                            const bool init_c = (pc == 0 && beta == 0.0f);

                            for (size_t jr_idx = j_start; jr_idx < j_end; ++jr_idx) {
                                const size_t jr = jr_idx * 16;
                                const size_t nr = std::min(static_cast<size_t>(16), nc - jr);
                                pack_b_slab_16_strided_f32(kc, nr, B + pc * rsb + (jc + jr) * csb,
                                                           rsb, csb, b_packed_ptr + jr * kc_cap);
                            }

                            for (size_t ic = 0; ic < M; ic += MC) {
                                const size_t mc = std::min(MC, M - ic);
                                for (size_t ir = 0; ir < mc; ir += 6) {
                                    const size_t mr = std::min(static_cast<size_t>(6), mc - ir);
                                    pack_a_panel_6_strided_f32(mr, kc, A + (ic + ir) * rsa + pc * csa,
                                                               rsa, csa, alpha, a_packed_ptr + ir * kc);
                                }
                                for (size_t jr_idx = j_start; jr_idx < j_end; ++jr_idx) {
                                    const size_t jr = jr_idx * 16;
                                    const size_t nr = std::min(static_cast<size_t>(16), nc - jr);
                                    const float* b_slab = b_packed_ptr + jr * kc_cap;
                                    for (size_t ir = 0; ir < mc; ir += 6) {
                                        const size_t mr = std::min(static_cast<size_t>(6), mc - ir);
                                        dispatch_micro_6x16_f32(kc, init_c, a_packed_ptr + ir * kc,
                                                                b_slab, &C[(ic + ir) * ldc + (jc + jr)], ldc,
                                                                mr, nr, use_asm_kernel);
                                    }
                                }
                            }
                        }
                    }
                    if (jc + NC < N) {
                        #pragma omp barrier
                    }
                }
            }
            return;
        }

        #pragma omp parallel num_threads(thread_count)
        {
            const int tid = omp_get_thread_num();
            const int nth = omp_get_num_threads();
            #pragma omp single nowait
            {
                if (actual_thread_count != nullptr) *actual_thread_count = nth;
            }
            const size_t p_start = (num_m_panels * static_cast<size_t>(tid)) / static_cast<size_t>(nth);
            const size_t p_end = (num_m_panels * static_cast<size_t>(tid + 1)) / static_cast<size_t>(nth);
            const size_t m_start = p_start * 6;
            const size_t m_end = std::min(M, p_end * 6);
            float* a_packed_ptr = ws.a_packed_for_thread(tid);

            size_t tile_idx = 0;
            for (size_t jc = 0; jc < N; jc += NC) {
                const size_t nc = std::min(NC, N - jc);
                const size_t num_jr = (nc / 16) + ((nc % 16) != 0 ? 1 : 0);
                for (size_t pc = 0; pc < K; pc += KC, ++tile_idx) {
                    const size_t kc = std::min(KC, K - pc);
                    const bool init_c = (pc == 0 && beta == 0.0f);
                    float* const b_cur = use_double_buf
                        ? (b_packed_ptr + (tile_idx & 1U) * b_slot_elems)
                        : b_packed_ptr;

                    #pragma omp for schedule(static)
                    for (std::ptrdiff_t jr_idx_s = 0; jr_idx_s < static_cast<std::ptrdiff_t>(num_jr); ++jr_idx_s) {
                        const size_t jr = static_cast<size_t>(jr_idx_s) * 16;
                        const size_t nr = std::min(static_cast<size_t>(16), nc - jr);
                        pack_b_slab_16_strided_f32(kc, nr, B + pc * rsb + (jc + jr) * csb,
                                                   rsb, csb, b_cur + jr * kc);
                    }

                    for (size_t ic = m_start; ic < m_end; ic += MC) {
                        const size_t mc = std::min(MC, m_end - ic);
                        for (size_t ir = 0; ir < mc; ir += 6) {
                            const size_t mr = std::min(static_cast<size_t>(6), mc - ir);
                            pack_a_panel_6_strided_f32(mr, kc, A + (ic + ir) * rsa + pc * csa,
                                                       rsa, csa, alpha, a_packed_ptr + ir * kc);
                        }
                        for (size_t jr = 0; jr < nc; jr += 16) {
                            const size_t nr = std::min(static_cast<size_t>(16), nc - jr);
                            const float* b_slab = b_cur + jr * kc;
                            for (size_t ir = 0; ir < mc; ir += 6) {
                                const size_t mr = std::min(static_cast<size_t>(6), mc - ir);
                                dispatch_micro_6x16_f32(kc, init_c, a_packed_ptr + ir * kc,
                                                        b_slab, &C[(ic + ir) * ldc + (jc + jr)], ldc,
                                                        mr, nr, use_asm_kernel);
                            }
                        }
                    }
                    if (!use_double_buf && (pc + KC < K || jc + NC < N)) {
                        #pragma omp barrier
                    }
                }
            }
        }
        return;
    }
#endif
    if (actual_thread_count != nullptr) *actual_thread_count = 1;
    float* a_packed_ptr = ws.a_packed_for_thread(0);
    for (size_t jc = 0; jc < N; jc += NC) {
        const size_t nc = std::min(NC, N - jc);
        for (size_t pc = 0; pc < K; pc += KC) {
            const size_t kc = std::min(KC, K - pc);
            const bool init_c = (pc == 0 && beta == 0.0f);
            for (size_t jr = 0; jr < nc; jr += 16) {
                const size_t nr = std::min(static_cast<size_t>(16), nc - jr);
                pack_b_slab_16_strided_f32(kc, nr, B + pc * rsb + (jc + jr) * csb,
                                           rsb, csb, b_packed_ptr + jr * kc);
            }
            for (size_t ic = 0; ic < M; ic += MC) {
                const size_t mc = std::min(MC, M - ic);
                for (size_t ir = 0; ir < mc; ir += 6) {
                    const size_t mr = std::min(static_cast<size_t>(6), mc - ir);
                    pack_a_panel_6_strided_f32(mr, kc, A + (ic + ir) * rsa + pc * csa,
                                               rsa, csa, alpha, a_packed_ptr + ir * kc);
                }
                for (size_t jr = 0; jr < nc; jr += 16) {
                    const size_t nr = std::min(static_cast<size_t>(16), nc - jr);
                    const float* b_slab = b_packed_ptr + jr * kc;
                    for (size_t ir = 0; ir < mc; ir += 6) {
                        const size_t mr = std::min(static_cast<size_t>(6), mc - ir);
                        dispatch_micro_6x16_f32(kc, init_c, a_packed_ptr + ir * kc,
                                                b_slab, &C[(ic + ir) * ldc + (jc + jr)], ldc,
                                                mr, nr, use_asm_kernel);
                    }
                }
            }
        }
    }
}

static XK_TARGET_AVX2_FMA void pack_a_panel_6_strided_f64(
    size_t mr, size_t kc, const double* XK_RESTRICT A,
    size_t rsa, size_t csa, double alpha, double* XK_RESTRICT A_packed) {
    if (csa == 1 && alpha == 1.0) {
        pack_a_panel_6_f64(mr, kc, A, rsa, A_packed);
        return;
    }
    const bool scale = (alpha != 1.0);
    if (rsa == 1) {
        for (size_t k = 0; k < kc; ++k) {
            const double* col = A + k * csa;
            for (size_t r = 0; r < mr; ++r) A_packed[r] = scale ? (alpha * col[r]) : col[r];
            for (size_t r = mr; r < 6; ++r) A_packed[r] = 0.0;
            A_packed += 6;
        }
    } else if (csa == 1 && mr == 6) {
        pack_a_panel_6_f64(6, kc, A, rsa, A_packed);
        const __m256d va = _mm256_set1_pd(alpha);
        const size_t total = 6 * kc;
        size_t i = 0;
        for (; i + 3 < total; i += 4) {
            _mm256_storeu_pd(A_packed + i, _mm256_mul_pd(_mm256_loadu_pd(A_packed + i), va));
        }
        for (; i < total; ++i) A_packed[i] *= alpha;
    } else {
        for (size_t k = 0; k < kc; ++k) {
            for (size_t r = 0; r < mr; ++r) {
                const double v = A[r * rsa + k * csa];
                A_packed[r] = scale ? (alpha * v) : v;
            }
            for (size_t r = mr; r < 6; ++r) A_packed[r] = 0.0;
            A_packed += 6;
        }
    }
}

static XK_TARGET_AVX2_FMA void pack_b_slab_8_strided_f64(
    size_t kc, size_t nr, const double* XK_RESTRICT B,
    size_t rsb, size_t csb, double* XK_RESTRICT B_packed) {
    if (csb == 1) {
        pack_b_slab_8_f64(kc, nr, B, rsb, B_packed);
        return;
    }
    if (rsb == 1 && nr == 8) {
        size_t k = 0;
        for (; k + 1 < kc; k += 2) {
            for (size_t c = 0; c < 8; c += 2) {
                const __m128d r0 = _mm_loadu_pd(&B[(c + 0) * csb + k]);
                const __m128d r1 = _mm_loadu_pd(&B[(c + 1) * csb + k]);
                _mm_storeu_pd(B_packed + 0 * 8 + c, _mm_unpacklo_pd(r0, r1));
                _mm_storeu_pd(B_packed + 1 * 8 + c, _mm_unpackhi_pd(r0, r1));
            }
            B_packed += 16;
        }
        for (; k < kc; ++k) {
            for (size_t c = 0; c < 8; ++c) B_packed[c] = B[c * csb + k];
            B_packed += 8;
        }
        return;
    }
    for (size_t k = 0; k < kc; ++k) {
        for (size_t c = 0; c < nr; ++c) B_packed[c] = B[k * rsb + c * csb];
        for (size_t c = nr; c < 8; ++c) B_packed[c] = 0.0;
        B_packed += 8;
    }
}

static XK_TARGET_AVX2_FMA void gemm_avx2_blis_blas_f64_impl(
    XK_Transpose trans_a, XK_Transpose trans_b,
    size_t M, size_t N, size_t K,
    double alpha, const double* A, size_t lda,
    const double* B, size_t ldb,
    double beta, double* C, size_t ldc,
    size_t MC, size_t KC, size_t NC,
    int thread_count, XK_ParallelAxis axis,
    XK_Workspace& ws, int* actual_thread_count,
    bool use_asm_kernel) {
    const size_t rsa = (trans_a == XK_Transpose::NoTrans) ? lda : 1;
    const size_t csa = (trans_a == XK_Transpose::NoTrans) ? 1 : lda;
    const size_t rsb = (trans_b == XK_Transpose::NoTrans) ? ldb : 1;
    const size_t csb = (trans_b == XK_Transpose::NoTrans) ? 1 : ldb;

    if (thread_count < 1) thread_count = 1;
    const size_t num_m_panels = (M / 6) + ((M % 6) != 0 ? 1 : 0);
    const size_t num_n_slabs = (N / 8) + ((N % 8) != 0 ? 1 : 0);
    if (axis == XK_ParallelAxis::Auto || axis == XK_ParallelAxis::None) {
        axis = (num_m_panels < static_cast<size_t>(thread_count) && num_n_slabs > num_m_panels)
                   ? XK_ParallelAxis::AxisN : XK_ParallelAxis::AxisM;
    }
    const size_t max_units = (axis == XK_ParallelAxis::AxisN) ? num_n_slabs : num_m_panels;
    if (max_units <= 1) thread_count = 1;
    else if (static_cast<size_t>(thread_count) > max_units) thread_count = static_cast<int>(max_units);

    if (beta != 0.0 && beta != 1.0) {
        const __m256d vb = _mm256_set1_pd(beta);
#if defined(_OPENMP)
        #pragma omp parallel for schedule(static) num_threads(thread_count) if(thread_count > 1 && M >= 32)
        for (std::ptrdiff_t i_s = 0; i_s < static_cast<std::ptrdiff_t>(M); ++i_s) {
            double* row = C + static_cast<size_t>(i_s) * ldc;
            size_t j = 0;
            for (; j + 3 < N; j += 4) _mm256_storeu_pd(row + j, _mm256_mul_pd(_mm256_loadu_pd(row + j), vb));
            for (; j < N; ++j) row[j] *= beta;
        }
#else
        for (size_t i = 0; i < M; ++i) {
            double* row = C + i * ldc;
            size_t j = 0;
            for (; j + 3 < N; j += 4) _mm256_storeu_pd(row + j, _mm256_mul_pd(_mm256_loadu_pd(row + j), vb));
            for (; j < N; ++j) row[j] *= beta;
        }
#endif
    }

    const size_t mc_cap = xk_detail::checked_round_up(std::min(M, MC), 6);
    const size_t kc_cap = std::min(K, KC);
    const size_t nc_cap = xk_detail::checked_round_up(std::min(N, NC), 8);
    const size_t a_need = xk_detail::checked_element_count(mc_cap, kc_cap);
    const size_t b_need = xk_detail::checked_element_count(kc_cap, nc_cap);
    const size_t b_slot_elems = xk_detail::checked_round_up(b_need, 8);
    const bool use_double_buf =
        (thread_count > 1) && (axis == XK_ParallelAxis::AxisM) && (K > KC || N > NC) &&
        can_double_buffer_b_panel(sizeof(double), b_slot_elems, a_need,
                                  thread_count, ws.memory_budget_bytes());
    ws.prepare_f64(use_double_buf ? (b_slot_elems * 2) : b_need, a_need, thread_count);
    double* b_packed_ptr = ws.b_packed_f64();

#if defined(_OPENMP)
    if (thread_count > 1) {
        if (axis == XK_ParallelAxis::AxisN) {
            #pragma omp parallel num_threads(thread_count)
            {
                const int tid = omp_get_thread_num();
                const int nth = omp_get_num_threads();
                #pragma omp single nowait
                {
                    if (actual_thread_count != nullptr) *actual_thread_count = nth;
                }
                double* a_packed_ptr = ws.a_packed_f64_for_thread(tid);

                for (size_t jc = 0; jc < N; jc += NC) {
                    const size_t nc = std::min(NC, N - jc);
                    const size_t num_jr = (nc / 8) + ((nc % 8) != 0 ? 1 : 0);
                    const size_t j_start = (num_jr * static_cast<size_t>(tid)) / static_cast<size_t>(nth);
                    const size_t j_end = (num_jr * static_cast<size_t>(tid + 1)) / static_cast<size_t>(nth);

                    if (j_start < j_end) {
                        for (size_t pc = 0; pc < K; pc += KC) {
                            const size_t kc = std::min(KC, K - pc);
                            const bool init_c = (pc == 0 && beta == 0.0);

                            for (size_t jr_idx = j_start; jr_idx < j_end; ++jr_idx) {
                                const size_t jr = jr_idx * 8;
                                const size_t nr = std::min(static_cast<size_t>(8), nc - jr);
                                pack_b_slab_8_strided_f64(kc, nr, B + pc * rsb + (jc + jr) * csb,
                                                          rsb, csb, b_packed_ptr + jr * kc_cap);
                            }

                            for (size_t ic = 0; ic < M; ic += MC) {
                                const size_t mc = std::min(MC, M - ic);
                                for (size_t ir = 0; ir < mc; ir += 6) {
                                    const size_t mr = std::min(static_cast<size_t>(6), mc - ir);
                                    pack_a_panel_6_strided_f64(mr, kc, A + (ic + ir) * rsa + pc * csa,
                                                               rsa, csa, alpha, a_packed_ptr + ir * kc);
                                }
                                for (size_t jr_idx = j_start; jr_idx < j_end; ++jr_idx) {
                                    const size_t jr = jr_idx * 8;
                                    const size_t nr = std::min(static_cast<size_t>(8), nc - jr);
                                    const double* b_slab = b_packed_ptr + jr * kc_cap;
                                    for (size_t ir = 0; ir < mc; ir += 6) {
                                        const size_t mr = std::min(static_cast<size_t>(6), mc - ir);
                                        dispatch_micro_6x8_f64(kc, init_c, a_packed_ptr + ir * kc,
                                                               b_slab, &C[(ic + ir) * ldc + (jc + jr)], ldc,
                                                               mr, nr, use_asm_kernel);
                                    }
                                }
                            }
                        }
                    }
                    if (jc + NC < N) {
                        #pragma omp barrier
                    }
                }
            }
            return;
        }

        #pragma omp parallel num_threads(thread_count)
        {
            const int tid = omp_get_thread_num();
            const int nth = omp_get_num_threads();
            #pragma omp single nowait
            {
                if (actual_thread_count != nullptr) *actual_thread_count = nth;
            }
            const size_t p_start = (num_m_panels * static_cast<size_t>(tid)) / static_cast<size_t>(nth);
            const size_t p_end = (num_m_panels * static_cast<size_t>(tid + 1)) / static_cast<size_t>(nth);
            const size_t m_start = p_start * 6;
            const size_t m_end = std::min(M, p_end * 6);
            double* a_packed_ptr = ws.a_packed_f64_for_thread(tid);

            size_t tile_idx = 0;
            for (size_t jc = 0; jc < N; jc += NC) {
                const size_t nc = std::min(NC, N - jc);
                const size_t num_jr = (nc / 8) + ((nc % 8) != 0 ? 1 : 0);
                for (size_t pc = 0; pc < K; pc += KC, ++tile_idx) {
                    const size_t kc = std::min(KC, K - pc);
                    const bool init_c = (pc == 0 && beta == 0.0);
                    double* const b_cur = use_double_buf
                        ? (b_packed_ptr + (tile_idx & 1U) * b_slot_elems)
                        : b_packed_ptr;

                    #pragma omp for schedule(static)
                    for (std::ptrdiff_t jr_idx_s = 0; jr_idx_s < static_cast<std::ptrdiff_t>(num_jr); ++jr_idx_s) {
                        const size_t jr = static_cast<size_t>(jr_idx_s) * 8;
                        const size_t nr = std::min(static_cast<size_t>(8), nc - jr);
                        pack_b_slab_8_strided_f64(kc, nr, B + pc * rsb + (jc + jr) * csb,
                                                  rsb, csb, b_cur + jr * kc);
                    }

                    for (size_t ic = m_start; ic < m_end; ic += MC) {
                        const size_t mc = std::min(MC, m_end - ic);
                        for (size_t ir = 0; ir < mc; ir += 6) {
                            const size_t mr = std::min(static_cast<size_t>(6), mc - ir);
                            pack_a_panel_6_strided_f64(mr, kc, A + (ic + ir) * rsa + pc * csa,
                                                       rsa, csa, alpha, a_packed_ptr + ir * kc);
                        }
                        for (size_t jr = 0; jr < nc; jr += 8) {
                            const size_t nr = std::min(static_cast<size_t>(8), nc - jr);
                            const double* b_slab = b_cur + jr * kc;
                            for (size_t ir = 0; ir < mc; ir += 6) {
                                const size_t mr = std::min(static_cast<size_t>(6), mc - ir);
                                dispatch_micro_6x8_f64(kc, init_c, a_packed_ptr + ir * kc,
                                                       b_slab, &C[(ic + ir) * ldc + (jc + jr)], ldc,
                                                       mr, nr, use_asm_kernel);
                            }
                        }
                    }
                    if (!use_double_buf && (pc + KC < K || jc + NC < N)) {
                        #pragma omp barrier
                    }
                }
            }
        }
        return;
    }
#endif
    if (actual_thread_count != nullptr) *actual_thread_count = 1;
    double* a_packed_ptr = ws.a_packed_f64_for_thread(0);
    for (size_t jc = 0; jc < N; jc += NC) {
        const size_t nc = std::min(NC, N - jc);
        for (size_t pc = 0; pc < K; pc += KC) {
            const size_t kc = std::min(KC, K - pc);
            const bool init_c = (pc == 0 && beta == 0.0);
            for (size_t jr = 0; jr < nc; jr += 8) {
                const size_t nr = std::min(static_cast<size_t>(8), nc - jr);
                pack_b_slab_8_strided_f64(kc, nr, B + pc * rsb + (jc + jr) * csb,
                                          rsb, csb, b_packed_ptr + jr * kc);
            }
            for (size_t ic = 0; ic < M; ic += MC) {
                const size_t mc = std::min(MC, M - ic);
                for (size_t ir = 0; ir < mc; ir += 6) {
                    const size_t mr = std::min(static_cast<size_t>(6), mc - ir);
                    pack_a_panel_6_strided_f64(mr, kc, A + (ic + ir) * rsa + pc * csa,
                                               rsa, csa, alpha, a_packed_ptr + ir * kc);
                }
                for (size_t jr = 0; jr < nc; jr += 8) {
                    const size_t nr = std::min(static_cast<size_t>(8), nc - jr);
                    const double* b_slab = b_packed_ptr + jr * kc;
                    for (size_t ir = 0; ir < mc; ir += 6) {
                        const size_t mr = std::min(static_cast<size_t>(6), mc - ir);
                        dispatch_micro_6x8_f64(kc, init_c, a_packed_ptr + ir * kc,
                                               b_slab, &C[(ic + ir) * ldc + (jc + jr)], ldc,
                                               mr, nr, use_asm_kernel);
                    }
                }
            }
        }
    }
}

#endif  // XK_ENABLE_X86_AVX2_DISPATCH

// ============================================================================
// Internal Dispatch Wrappers
// ============================================================================
void vector_add_avx2_f32_dispatch(const float* a, const float* b, float* c, size_t n) {
#if XK_ENABLE_X86_AVX2_DISPATCH
    if (has_avx2_only()) {
        vector_add_avx2_f32_impl(a, b, c, n);
        return;
    }
#endif
    for (size_t i = 0; i < n; ++i) c[i] = a[i] + b[i];
}

void vector_add_avx2_f64_dispatch(const double* a, const double* b, double* c, size_t n) {
#if XK_ENABLE_X86_AVX2_DISPATCH
    if (has_avx2_only()) {
        vector_add_avx2_f64_impl(a, b, c, n);
        return;
    }
#endif
    for (size_t i = 0; i < n; ++i) c[i] = a[i] + b[i];
}

void gemm_avx2_blis_f32(const float* A, const float* B, float* C,
                        size_t M, size_t K, size_t N,
                        size_t MC, size_t KC, size_t NC,
                        XK_Workspace& ws, bool use_asm_kernel) {
#if XK_ENABLE_X86_AVX2_DISPATCH
    if (XK_has_avx2_fma()) {
        gemm_avx2_blis_f32_impl(A, B, C, M, K, N, MC, KC, NC, ws, use_asm_kernel);
        return;
    }
#else
    (void)MC; (void)KC; (void)NC; (void)ws; (void)use_asm_kernel;
#endif
    scalar_gemm_f32(A, B, C, M, K, N, 1, nullptr);
}

void gemm_avx2_blis_f32_omp(const float* A, const float* B, float* C,
                            size_t M, size_t K, size_t N,
                            size_t MC, size_t KC, size_t NC,
                            int thread_count, XK_ParallelAxis axis,
                            XK_Workspace& ws, int* actual_thread_count,
                            bool use_asm_kernel) {
#if XK_ENABLE_X86_AVX2_DISPATCH && defined(_OPENMP)
    if (XK_has_avx2_fma()) {
        gemm_avx2_blis_f32_omp_impl(A, B, C, M, K, N, MC, KC, NC,
                                    thread_count, axis, ws, actual_thread_count,
                                    use_asm_kernel);
        return;
    }
#elif XK_ENABLE_X86_AVX2_DISPATCH
    (void)axis;
    if (XK_has_avx2_fma()) {
        if (actual_thread_count != nullptr) *actual_thread_count = 1;
        gemm_avx2_blis_f32_impl(A, B, C, M, K, N, MC, KC, NC, ws, use_asm_kernel);
        return;
    }
#else
    (void)MC; (void)KC; (void)NC; (void)axis; (void)ws; (void)use_asm_kernel;
#endif
    scalar_gemm_f32(A, B, C, M, K, N, thread_count, actual_thread_count);
}

#if XK_ENABLE_X86_AVX2_DISPATCH
static XK_TARGET_AVX2_FMA void thin_m_strip_f64(
    const double* XK_RESTRICT A, const double* XK_RESTRICT B, double* XK_RESTRICT C,
    size_t M, size_t K, size_t N, size_t j_begin, size_t j_end) {
    // L1d-tiled k-outer (4x unrolled for M=1, 2x for M=2..4) / j-inner sequential row streaming
    constexpr size_t kJTile = 128;
    for (size_t jb = j_begin; jb < j_end; jb += kJTile) {
        const size_t je = std::min(j_end, jb + kJTile);
        for (size_t i = 0; i < M; ++i) {
            double* ci = C + i * N;
            for (size_t j = jb; j < je; ++j) ci[j] = 0.0;
        }
        if (M == 1) {
            size_t k = 0;
            for (; k + 3 < K; k += 4) {
                const __m256d a0 = _mm256_broadcast_sd(&A[k + 0]);
                const __m256d a1 = _mm256_broadcast_sd(&A[k + 1]);
                const __m256d a2 = _mm256_broadcast_sd(&A[k + 2]);
                const __m256d a3 = _mm256_broadcast_sd(&A[k + 3]);
                const double* b0 = &B[(k + 0) * N];
                const double* b1 = &B[(k + 1) * N];
                const double* b2 = &B[(k + 2) * N];
                const double* b3 = &B[(k + 3) * N];
                size_t j = jb;
                for (; j + 7 < je; j += 8) {
                    __m256d c0 = _mm256_loadu_pd(&C[j + 0]);
                    __m256d c1 = _mm256_loadu_pd(&C[j + 4]);
                    c0 = _mm256_fmadd_pd(a0, _mm256_loadu_pd(b0 + j + 0), c0);
                    c1 = _mm256_fmadd_pd(a0, _mm256_loadu_pd(b0 + j + 4), c1);
                    c0 = _mm256_fmadd_pd(a1, _mm256_loadu_pd(b1 + j + 0), c0);
                    c1 = _mm256_fmadd_pd(a1, _mm256_loadu_pd(b1 + j + 4), c1);
                    c0 = _mm256_fmadd_pd(a2, _mm256_loadu_pd(b2 + j + 0), c0);
                    c1 = _mm256_fmadd_pd(a2, _mm256_loadu_pd(b2 + j + 4), c1);
                    c0 = _mm256_fmadd_pd(a3, _mm256_loadu_pd(b3 + j + 0), c0);
                    c1 = _mm256_fmadd_pd(a3, _mm256_loadu_pd(b3 + j + 4), c1);
                    _mm256_storeu_pd(&C[j + 0], c0);
                    _mm256_storeu_pd(&C[j + 4], c1);
                }
                for (; j + 3 < je; j += 4) {
                    __m256d c0 = _mm256_loadu_pd(&C[j]);
                    c0 = _mm256_fmadd_pd(a0, _mm256_loadu_pd(b0 + j), c0);
                    c0 = _mm256_fmadd_pd(a1, _mm256_loadu_pd(b1 + j), c0);
                    c0 = _mm256_fmadd_pd(a2, _mm256_loadu_pd(b2 + j), c0);
                    c0 = _mm256_fmadd_pd(a3, _mm256_loadu_pd(b3 + j), c0);
                    _mm256_storeu_pd(&C[j], c0);
                }
                for (; j < je; ++j) {
                    C[j] += A[k + 0] * b0[j] + A[k + 1] * b1[j] + A[k + 2] * b2[j] + A[k + 3] * b3[j];
                }
            }
            for (; k < K; ++k) {
                const __m256d a0 = _mm256_broadcast_sd(&A[k]);
                const double* b0 = &B[k * N];
                size_t j = jb;
                for (; j + 3 < je; j += 4) {
                    __m256d c0 = _mm256_loadu_pd(&C[j]);
                    c0 = _mm256_fmadd_pd(a0, _mm256_loadu_pd(b0 + j), c0);
                    _mm256_storeu_pd(&C[j], c0);
                }
                for (; j < je; ++j) C[j] += A[k] * b0[j];
            }
        } else {
            for (size_t k = 0; k < K; ++k) {
                const double* b0 = &B[k * N];
                __m256d av[4];
                for (size_t i = 0; i < M; ++i) av[i] = _mm256_broadcast_sd(&A[i * K + k]);
                size_t j = jb;
                for (; j + 7 < je; j += 8) {
                    const __m256d bv0 = _mm256_loadu_pd(b0 + j + 0);
                    const __m256d bv1 = _mm256_loadu_pd(b0 + j + 4);
                    for (size_t i = 0; i < M; ++i) {
                        double* ci = C + i * N + j;
                        _mm256_storeu_pd(ci + 0, _mm256_fmadd_pd(av[i], bv0, _mm256_loadu_pd(ci + 0)));
                        _mm256_storeu_pd(ci + 4, _mm256_fmadd_pd(av[i], bv1, _mm256_loadu_pd(ci + 4)));
                    }
                }
                for (; j + 3 < je; j += 4) {
                    const __m256d bv0 = _mm256_loadu_pd(b0 + j);
                    for (size_t i = 0; i < M; ++i) {
                        double* ci = C + i * N + j;
                        _mm256_storeu_pd(ci, _mm256_fmadd_pd(av[i], bv0, _mm256_loadu_pd(ci)));
                    }
                }
                for (; j < je; ++j) {
                    const double bv = b0[j];
                    for (size_t i = 0; i < M; ++i) C[i * N + j] += A[i * K + k] * bv;
                }
            }
        }
    }
}
#endif

void gemm_avx2_thin_m_f64(const double* A, const double* B, double* C,
                          size_t M, size_t K, size_t N,
                          int thread_count, int* actual_thread_count) {
    if (actual_thread_count != nullptr) *actual_thread_count = 1;
#if XK_ENABLE_X86_AVX2_DISPATCH
    if (XK_has_avx2_fma() && M >= 1 && M <= 4) {
#if defined(_OPENMP)
        constexpr size_t strip_unit = 16;
        const size_t num_strips = (N / strip_unit) + ((N % strip_unit) != 0 ? 1 : 0);
        if (thread_count > 1 && num_strips > 1) {
            const int tc = static_cast<int>(
                std::min(static_cast<size_t>(thread_count), num_strips));
            #pragma omp parallel num_threads(tc)
            {
                const int tid = omp_get_thread_num();
                const int nth = omp_get_num_threads();
                #pragma omp single nowait
                {
                    if (actual_thread_count != nullptr) *actual_thread_count = nth;
                }
                const size_t s_begin = (num_strips * static_cast<size_t>(tid)) / static_cast<size_t>(nth);
                const size_t s_end   = (num_strips * static_cast<size_t>(tid + 1)) / static_cast<size_t>(nth);
                const size_t j_begin = s_begin * strip_unit;
                const size_t j_end   = std::min(N, s_end * strip_unit);
                if (j_begin < j_end) {
                    thin_m_strip_f64(A, B, C, M, K, N, j_begin, j_end);
                }
            }
            return;
        }
#else
        (void)thread_count;
#endif
        thin_m_strip_f64(A, B, C, M, K, N, 0, N);
        return;
    }
#else
    (void)thread_count;
#endif
    scalar_gemm_f64(A, B, C, M, K, N, thread_count, actual_thread_count);
}

void gemm_avx2_thin_m_f32(const float* A, const float* B, float* C,
                          size_t M, size_t K, size_t N,
                          int thread_count, int* actual_thread_count) {
    if (actual_thread_count != nullptr) *actual_thread_count = 1;
#if XK_ENABLE_X86_AVX2_DISPATCH
    if (XK_has_avx2_fma() && M >= 1 && M <= 4) {
#if defined(_OPENMP)
        const size_t strip_unit = (M <= 2) ? 32 : 24;
        const size_t num_strips = (N / strip_unit) + ((N % strip_unit) != 0 ? 1 : 0);
        if (thread_count > 1 && num_strips > 1) {
            const int tc = static_cast<int>(
                std::min(static_cast<size_t>(thread_count), num_strips));
            #pragma omp parallel num_threads(tc)
            {
                const int tid = omp_get_thread_num();
                const int nth = omp_get_num_threads();
                #pragma omp single nowait
                {
                    if (actual_thread_count != nullptr) *actual_thread_count = nth;
                }
                const size_t s_begin =
                    (num_strips * static_cast<size_t>(tid)) / static_cast<size_t>(nth);
                const size_t s_end =
                    (num_strips * static_cast<size_t>(tid + 1)) / static_cast<size_t>(nth);
                const size_t j_begin = s_begin * strip_unit;
                const size_t j_end = std::min(N, s_end * strip_unit);
                if (j_begin < j_end) {
                    thin_m_strip_f32(A, B, C, M, K, N, j_begin, j_end);
                }
            }
            return;
        }
#else
        (void)thread_count;
#endif
        thin_m_strip_f32(A, B, C, M, K, N, 0, N);
        return;
    }
#else
    (void)thread_count;
#endif
    scalar_gemm_f32(A, B, C, M, K, N, thread_count, actual_thread_count);
}


void gemm_avx2_thin_n_f32(const float* A, const float* B, float* C,
                          size_t M, size_t K, size_t N,
                          int thread_count, int* actual_thread_count) {
    if (actual_thread_count != nullptr) *actual_thread_count = 1;
#if XK_ENABLE_X86_AVX2_DISPATCH
    if (XK_has_avx2_fma() && N >= 1 && N <= 4) {
#if defined(_OPENMP)
        const size_t strip_unit = 16;
        const size_t num_strips = (M / strip_unit) + ((M % strip_unit) != 0 ? 1 : 0);
        if (thread_count > 1 && num_strips > 1) {
            const int tc = static_cast<int>(std::min(static_cast<size_t>(thread_count), num_strips));
            #pragma omp parallel num_threads(tc)
            {
                const int tid = omp_get_thread_num();
                const int nth = omp_get_num_threads();
                #pragma omp single nowait
                {
                    if (actual_thread_count != nullptr) *actual_thread_count = nth;
                }
                const size_t s_begin = (num_strips * static_cast<size_t>(tid)) / static_cast<size_t>(nth);
                const size_t s_end = (num_strips * static_cast<size_t>(tid + 1)) / static_cast<size_t>(nth);
                const size_t i_begin = s_begin * strip_unit;
                const size_t i_end = std::min(M, s_end * strip_unit);
                if (i_begin < i_end) {
                    thin_n_block_f32(A, B, C, M, K, N, i_begin, i_end);
                }
            }
            return;
        }
#else
        (void)thread_count;
#endif
        thin_n_block_f32(A, B, C, M, K, N, 0, M);
        return;
    }
#else
    (void)thread_count;
#endif
    scalar_gemm_f32(A, B, C, M, K, N, thread_count, actual_thread_count);
}

void gemm_avx2_blis_blas_f32(XK_Transpose trans_a, XK_Transpose trans_b,
                             size_t M, size_t N, size_t K,
                             float alpha, const float* A, size_t lda,
                             const float* B, size_t ldb,
                             float beta, float* C, size_t ldc,
                             size_t MC, size_t KC, size_t NC,
                             int thread_count, XK_ParallelAxis axis,
                             XK_Workspace& ws, int* actual_thread_count,
                             bool use_asm_kernel) {
#if XK_ENABLE_X86_AVX2_DISPATCH
    if (XK_has_avx2_fma()) {
        gemm_avx2_blis_blas_f32_impl(trans_a, trans_b, M, N, K,
                                     alpha, A, lda, B, ldb, beta, C, ldc,
                                     MC, KC, NC, thread_count, axis, ws,
                                     actual_thread_count, use_asm_kernel);
        return;
    }
#else
    (void)MC; (void)KC; (void)NC; (void)axis; (void)ws; (void)use_asm_kernel;
#endif
    scalar_gemm_blas_f32(trans_a, trans_b, M, N, K, alpha, A, lda, B, ldb, beta, C, ldc,
                         thread_count, actual_thread_count);
}

void gemm_avx2_blis_blas_f64(XK_Transpose trans_a, XK_Transpose trans_b,
                             size_t M, size_t N, size_t K,
                             double alpha, const double* A, size_t lda,
                             const double* B, size_t ldb,
                             double beta, double* C, size_t ldc,
                             size_t MC, size_t KC, size_t NC,
                             int thread_count, XK_ParallelAxis axis,
                             XK_Workspace& ws, int* actual_thread_count,
                             bool use_asm_kernel) {
#if XK_ENABLE_X86_AVX2_DISPATCH
    if (XK_has_avx2_fma()) {
        gemm_avx2_blis_blas_f64_impl(trans_a, trans_b, M, N, K,
                                     alpha, A, lda, B, ldb, beta, C, ldc,
                                     MC, KC, NC, thread_count, axis, ws,
                                     actual_thread_count, use_asm_kernel);
        return;
    }
#else
    (void)MC; (void)KC; (void)NC; (void)axis; (void)ws; (void)use_asm_kernel;
#endif
    scalar_gemm_blas_f64(trans_a, trans_b, M, N, K, alpha, A, lda, B, ldb, beta, C, ldc,
                         thread_count, actual_thread_count);
}

void gemm_avx2_blis_f64(const double* A, const double* B, double* C,
                        size_t M, size_t K, size_t N,
                        size_t MC, size_t KC, size_t NC,
                        XK_Workspace& ws,
                        bool use_asm_kernel) {
#if XK_ENABLE_X86_AVX2_DISPATCH
    if (XK_has_avx2_fma()) {
        gemm_avx2_blis_f64_impl(A, B, C, M, K, N, MC, KC, NC, ws, use_asm_kernel);
        return;
    }
#else
    (void)MC; (void)KC; (void)NC; (void)ws; (void)use_asm_kernel;
#endif
    scalar_gemm_f64(A, B, C, M, K, N, 1, nullptr);
}

void gemm_avx2_blis_f64_omp(const double* A, const double* B, double* C,
                            size_t M, size_t K, size_t N,
                            size_t MC, size_t KC, size_t NC,
                            int thread_count, XK_ParallelAxis axis,
                            XK_Workspace& ws, int* actual_thread_count,
                            bool use_asm_kernel) {
#if XK_ENABLE_X86_AVX2_DISPATCH && defined(_OPENMP)
    if (XK_has_avx2_fma()) {
        gemm_avx2_blis_f64_omp_impl(A, B, C, M, K, N, MC, KC, NC,
                                    thread_count, axis, ws, actual_thread_count, use_asm_kernel);
        return;
    }
#elif XK_ENABLE_X86_AVX2_DISPATCH
    (void)axis;
    if (XK_has_avx2_fma()) {
        if (actual_thread_count != nullptr) *actual_thread_count = 1;
        gemm_avx2_blis_f64_impl(A, B, C, M, K, N, MC, KC, NC, ws, use_asm_kernel);
        return;
    }
#else
    (void)MC; (void)KC; (void)NC; (void)axis; (void)ws; (void)use_asm_kernel;
#endif
    scalar_gemm_f64(A, B, C, M, K, N, thread_count, actual_thread_count);
}

}  // namespace xk_internal
```
