$ErrorActionPreference = "Stop"

$root = Resolve-Path (Join-Path $PSScriptRoot "..")
$buildDir = Join-Path $root "build"
$packageDir = Join-Path $root "dist_portable\NVXK_v5_Portable"
$runtimeDir = "C:\msys64\ucrt64\bin"

$required = @(
    "nvxk.exe",
    "nvxk_cli.exe",
    "nvxk_workbench.exe",
    "libnvxk.dll"
)

foreach ($name in $required) {
    $path = Join-Path $buildDir $name
    if (-not (Test-Path $path)) {
        throw "Missing build artifact: $path"
    }
}

foreach ($dll in @(
    "libgcc_s_seh-1.dll",
    "libgomp-1.dll",
    "libstdc++-6.dll",
    "libwinpthread-1.dll"
)) {
    $source = Join-Path $runtimeDir $dll
    if (-not (Test-Path $source)) {
        throw "Missing MSYS2 UCRT runtime DLL: $source"
    }
}

New-Item -ItemType Directory -Force $packageDir | Out-Null
New-Item -ItemType Directory -Force (Join-Path $packageDir "ui") | Out-Null
New-Item -ItemType Directory -Force (Join-Path $packageDir "results") | Out-Null

foreach ($name in $required) {
    Copy-Item (Join-Path $buildDir $name) (Join-Path $packageDir $name) -Force
}

foreach ($dll in @(
    "libgcc_s_seh-1.dll",
    "libgomp-1.dll",
    "libstdc++-6.dll",
    "libwinpthread-1.dll"
)) {
    Copy-Item (Join-Path $runtimeDir $dll) (Join-Path $packageDir $dll) -Force
}

$uiPackageDir = Join-Path $packageDir "ui\web"
if (Test-Path $uiPackageDir) {
    Remove-Item $uiPackageDir -Recurse -Force
}
Copy-Item (Join-Path $root "ui\web") $uiPackageDir -Recurse -Force

Get-ChildItem (Join-Path $root "results") -File -Filter "*.csv" |
    Copy-Item -Destination (Join-Path $packageDir "results") -Force

Copy-Item (Join-Path $root "README.md") (Join-Path $packageDir "README.md") -Force
Copy-Item (Join-Path $root "LICENSE") (Join-Path $packageDir "LICENSE.txt") -Force

@"
@echo off
setlocal
cd /d "%~dp0"
echo Dang khoi dong NVXK v5 Web Performance Workbench...
"%~dp0nvxk_workbench.exe" --port 8765 --ui-dir "%~dp0ui\web" --results-dir "%~dp0results"
if errorlevel 1 (
    echo.
    echo Khong the khoi dong Workbench. Ma loi: %errorlevel%
)
pause
"@ | Set-Content -Encoding ASCII (Join-Path $packageDir "Chay_NVXK_Workbench.bat")

@"
@echo off
setlocal
cd /d "%~dp0"
nvxk_cli.exe --info --topology --simd --backends
echo.
nvxk_cli.exe --verify --trace
pause
"@ | Set-Content -Encoding ASCII (Join-Path $packageDir "Kiem_Tra_NVXK.bat")


$archive = Join-Path $root "NVXK_v5_Portable.zip"
if (Test-Path $archive) { Remove-Item $archive -Force }
Compress-Archive -Path $packageDir -DestinationPath $archive -CompressionLevel Optimal

$hashLines = Get-ChildItem $packageDir -Recurse -File |
    Sort-Object FullName |
    ForEach-Object {
        $hash = (Get-FileHash $_.FullName -Algorithm SHA256).Hash
        $relative = $_.FullName.Substring($packageDir.Length).TrimStart('\')
        "$hash  $relative"
    }
$hashLines | Set-Content -Encoding ASCII (Join-Path $packageDir "SHA256SUMS.txt")

$zipHash = (Get-FileHash $archive -Algorithm SHA256).Hash
"$zipHash  NVXK_v5_Portable.zip" | Set-Content -Encoding ASCII (Join-Path $root "NVXK_v5_Portable_SHA256.txt")

Write-Output "Portable package: $packageDir"
Write-Output "Archive: $archive"
Write-Output "Archive SHA256: $zipHash"
