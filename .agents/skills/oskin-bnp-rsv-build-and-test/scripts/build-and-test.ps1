param(
    [ValidateSet("all", "tests", "dll")]
    [string]$Target = "all",

    [ValidateSet("release", "debug")]
    [string]$Preset = "release",

    [switch]$Reconfigure,

    [switch]$SkipHeaderCheck
)

$ErrorActionPreference = "Stop"

$RepoRoot = (Resolve-Path (Join-Path $PSScriptRoot "..\..\..\..")).Path
$SkseDir  = Join-Path $RepoRoot "SKSE_Source"
$BuildDir = Join-Path $SkseDir "build\$Preset"
$Config   = if ($Preset -eq "debug") { "Debug" } else { "Release" }

$CMakeExe = "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"
if (-not (Test-Path $CMakeExe)) {
    $fallback = Get-Command cmake -ErrorAction SilentlyContinue
    if ($fallback) {
        $CMakeExe = $fallback.Source
    } else {
        Write-Error "CMake executable not found at '$CMakeExe' or on PATH."
        exit 1
    }
}

if (-not $env:COMMONLIB_SSE_FOLDER) {
    $env:COMMONLIB_SSE_FOLDER = "E:/Skyrim/development/mods/_Sources/CommonLibVR"
}
if (-not $env:VCPKG_ROOT) {
    $env:VCPKG_ROOT = "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\vcpkg"
}

# 1. Pure-core header hygiene check
if (-not $SkipHeaderCheck) {
    $PurePaths = @(
        (Join-Path $SkseDir "core"),
        (Join-Path $SkseDir "tests")
    ) | Where-Object { Test-Path $_ }

    if ($PurePaths.Count -gt 0) {
        $PureFiles = Get-ChildItem -Path $PurePaths -Recurse -Include "*.h","*.hpp","*.cpp"
        $Forbidden = $PureFiles | Select-String -Pattern '^\s*#\s*include\s*[<"](RE/|SKSE/|Windows\.h|PCH\.h|SKSEMenuFramework)'
        if ($Forbidden) {
            Write-Host "[FAIL] Forbidden engine/Windows #include detected in pure core/tests:" -ForegroundColor Red
            $Forbidden | ForEach-Object { Write-Host ("  {0}:{1}: {2}" -f $_.Path, $_.LineNumber, $_.Line.Trim()) -ForegroundColor Red }
            exit 1
        }
        Write-Host "[PASS] Pure-core header hygiene check" -ForegroundColor Green
    }
}

Push-Location $SkseDir
try {
    $CacheFile = Join-Path $BuildDir "CMakeCache.txt"
    if ($Reconfigure -or -not (Test-Path $CacheFile)) {
        Write-Host "==> Configuring CMake preset '$Preset'..." -ForegroundColor Cyan
        $VcpkgInstalledDir = Join-Path $BuildDir "vcpkg_installed"
        if (Test-Path $VcpkgInstalledDir) {
            & $CMakeExe --preset $Preset -DVCPKG_MANIFEST_INSTALL=OFF
        } else {
            & $CMakeExe --preset $Preset
        }
        if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
    }

    if ($Target -eq "all" -or $Target -eq "tests") {
        Write-Host "==> Building native unit tests ($Config)..." -ForegroundColor Cyan
        & $CMakeExe --build $BuildDir --config $Config --target oskin_bnp_rsv_tests --parallel
        if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

        $TestExe = Join-Path $BuildDir "$Config\oskin_bnp_rsv_tests.exe"
        Write-Host "==> Running $TestExe..." -ForegroundColor Cyan
        & $TestExe
        if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
    }

    if ($Target -eq "all" -or $Target -eq "dll") {
        Write-Host "==> Building OSkinBnPRSV.dll ($Config)..." -ForegroundColor Cyan
        & $CMakeExe --build $BuildDir --config $Config --target OSkinBnPRSV --parallel
        if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
    }

    Write-Host "[OK] Build & test succeeded." -ForegroundColor Green
} finally {
    Pop-Location
}
