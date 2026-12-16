<#
.SYNOPSIS
    NVXK KHKT 2026-2027 Automated Build, -Werror Check, CTest & Benchmark Runner
    Targets Windows MSYS2 UCRT64 (GCC 16.2.0) on Intel Core i7-7700.

.EXAMPLE
    powershell -ExecutionPolicy Bypass -File .\nvxk_khkt_audit_suite.ps1
    powershell -ExecutionPolicy Bypass -File .\nvxk_khkt_audit_suite.ps1 -SkipBuild -Repeats 30
#>

param(
    [string]$RepoDir   = "D:\gun\nvxk_v5_unified_computing_engine\NVXK_v5",
    [string]$BuildDir  = "build_khkt_audit",
    [int]$Repeats      = 30,
    [switch]$SkipBuild
)

$ErrorActionPreference = "Stop"

# 1. Prepend MSYS2 UCRT64 to avoid legacy C:\MinGW\bin collision
$MsysBin = "C:\msys64\ucrt64\bin"
if (-not (Test-Path $MsysBin)) {
    throw "MSYS2 UCRT64 not found at $MsysBin. Please verify installation."
}
$env:PATH = "$MsysBin;" + $env:PATH

# Do NOT force OMP_PROC_BIND=close on Windows MSYS2 (known regression on i7-7700)
Remove-Item Env:\OMP_PROC_BIND -ErrorAction SilentlyContinue
Remove-Item Env:\OMP_PLACES    -ErrorAction SilentlyContinue

Set-Location $RepoDir
$OutDir = Join-Path $RepoDir "results\khkt_audit"
New-Item -ItemType Directory -Force -Path $OutDir | Out-Null

$Stamp = Get-Date -Format "yyyyMMdd_HHmmss"
Write-Host "=== NVXK KHKT Audit Suite ($Stamp) ===" -ForegroundColor Cyan
Write-Host "RepoDir : $RepoDir"
Write-Host "OutDir  : $OutDir"
Write-Host "Compiler: $(& g++ --version | Select-Object -First 1)"
Write-Host "CMake   : $(& cmake --version | Select-Object -First 1)"

# Record system power plan & CPU info for reproducibility metadata
$MetaFile = Join-Path $OutDir "system_metadata_$Stamp.txt"
@(
    "Timestamp: $(Get-Date -Format o)"
    "PowerPlan: $(powercfg /getactivescheme)"
    "CPU: $((Get-CimInstance Win32_Processor | Select-Object -First 1).Name)"
    "Compiler: $(& g++ --version | Select-Object -First 1)"
) | Out-File -FilePath $MetaFile -Encoding utf8

# 2. Clean Release Build with -DNVXK_WARNINGS_AS_ERRORS=ON
$FullBuildPath = Join-Path $RepoDir $BuildDir
if (-not $SkipBuild) {
    Write-Host "`n[1/4] Configuring & building with -DNVXK_WARNINGS_AS_ERRORS=ON ..." -ForegroundColor Yellow
    if (Test-Path $FullBuildPath) {
        Remove-Item -Recurse -Force $FullBuildPath
    }
    $BuildLog = Join-Path $OutDir "build_werror_$Stamp.log"

    & cmake -S $RepoDir -B $FullBuildPath -G "MinGW Makefiles" `
        -DCMAKE_BUILD_TYPE=Release `
        -DNVXK_WARNINGS_AS_ERRORS=ON 2>&1 | Tee-Object -FilePath $BuildLog

    if ($LASTEXITCODE -ne 0) {
        throw "CMake configure failed. Check $BuildLog"
    }

    $Jobs = [Environment]::ProcessorCount
    & cmake --build $FullBuildPath -j $Jobs 2>&1 | Tee-Object -FilePath $BuildLog -Append
    if ($LASTEXITCODE -ne 0) {
        throw "Build failed (likely compiler warnings under -Werror). Check $BuildLog"
    }
    Write-Host "Build passed with 0 warnings (-Werror)." -ForegroundColor Green
}

# 3. Run CTest Suite
Write-Host "`n[2/4] Running CTest verification suite ..." -ForegroundColor Yellow
$CTestLog = Join-Path $OutDir "ctest_$Stamp.log"
& ctest --test-dir $FullBuildPath --output-on-failure 2>&1 | Tee-Object -FilePath $CTestLog
if ($LASTEXITCODE -ne 0) {
    throw "CTest failed. Check $CTestLog"
}
Write-Host "All CTest targets passed." -ForegroundColor Green

# 4. Run CLI Verification & Fair 1T / 4T Benchmarks (run from RepoDir)
Write-Host "`n[3/4] Running CLI --verify & 1T/4T benchmark sweeps ..." -ForegroundColor Yellow
$CliExe = Get-ChildItem -Path $FullBuildPath -Filter "nvxk_cli.exe" -Recurse | Select-Object -First 1
if ($null -ne $CliExe) {
    $VerifyLog = Join-Path $OutDir "cli_verify_$Stamp.log"
    & $CliExe.FullName --verify 2>&1 | Tee-Object -FilePath $VerifyLog

    foreach ($Threads in @(1, 4)) {
        $env:OMP_NUM_THREADS = "$Threads"
        $BenchLog = Join-Path $OutDir "cli_benchmark_${Threads}T_$Stamp.log"
        Write-Host "  -> Running nvxk_cli --benchmark (OMP_NUM_THREADS=$Threads)..."
        & $CliExe.FullName --benchmark 2>&1 | Tee-Object -FilePath $BenchLog
    }
} else {
    Write-Warning "nvxk_cli.exe not found in $FullBuildPath"
}

# 5. Run Main GEMM Benchmark Harness (if present) for 1T and 4T
Write-Host "`n[4/4] Checking for GEMM / OpenBLAS benchmark harnesses ..." -ForegroundColor Yellow
$BenchExes = Get-ChildItem -Path $FullBuildPath -Filter "*bench*.exe" -Recurse
foreach ($Exe in $BenchExes) {
    Write-Host "  Found benchmark binary: $($Exe.Name)"
    foreach ($Threads in @(1, 4)) {
        $env:OMP_NUM_THREADS = "$Threads"
        $CsvOut = Join-Path $OutDir "$($Exe.BaseName)_${Threads}T_$Stamp.csv"
        Write-Host "  -> Running $($Exe.Name) ($Threads T, $Repeats repeats if supported)..."
        # Try passing --help first to avoid unknown-flag crashes; log raw output
        $HelpOut = (& $Exe.FullName --help 2>&1 | Out-String)
        if ($HelpOut -match "--repeats" -and $HelpOut -match "--threads") {
            & $Exe.FullName --threads $Threads --repeats $Repeats 2>&1 | Out-File -FilePath $CsvOut -Encoding utf8
        } elseif ($HelpOut -match "--threads") {
            & $Exe.FullName --threads $Threads 2>&1 | Out-File -FilePath $CsvOut -Encoding utf8
        } else {
            Write-Host "     (Standard args not detected; run manually or after patching benchmarks/main.cpp)"
        }
    }
}

Remove-Item Env:\OMP_NUM_THREADS -ErrorAction SilentlyContinue

Write-Host "`n=== Done! Logs & CSVs saved to: $OutDir ===" -ForegroundColor Cyan
Write-Host "Next step: python analyze_roofline_khkt.py --demo --out-dir `"$OutDir`""
