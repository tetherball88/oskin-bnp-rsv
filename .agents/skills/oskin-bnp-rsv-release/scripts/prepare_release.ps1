param(
    [Parameter(Mandatory = $true)]
    [string]$Version,

    [switch]$ApplyVersion
)

$ErrorActionPreference = "Stop"

$CleanVer = $Version.Trim() -replace '^[vV]', ''
if ($CleanVer -notmatch '^(\d+)\.(\d+)\.(\d+)(?:[-.]([A-Za-z0-9._-]+))?$') {
    Write-Error "Invalid version '$Version'. Expected vX.Y.Z (e.g. v1.0.0)."
    exit 1
}

$Major      = $Matches[1]
$Minor      = $Matches[2]
$Patch      = $Matches[3]
$BaseSemVer = "$Major.$Minor.$Patch"
$FullVer    = $CleanVer
$Tag        = "v$FullVer"
$CommaVer   = "$Major,$Minor,$Patch,0"
$DotFourVer = "$Major.$Minor.$Patch.0"

$RepoRoot = (Resolve-Path (Join-Path $PSScriptRoot "..\..\..\..")).Path

$script:PassCount = 0
$script:WarnCount = 0
$script:FailCount = 0

function Write-Pass([string]$Msg) { $script:PassCount++; Write-Host "[PASS] $Msg" -ForegroundColor Green }
function Write-Warn([string]$Msg) { $script:WarnCount++; Write-Host "[WARN] $Msg" -ForegroundColor Yellow }
function Write-Fail([string]$Msg) { $script:FailCount++; Write-Host "[FAIL] $Msg" -ForegroundColor Red }
function Write-Utf8NoBom([string]$Path, [string]$Text) {
    [System.IO.File]::WriteAllText($Path, $Text, (New-Object System.Text.UTF8Encoding($false)))
}

$CMakePath  = Join-Path $RepoRoot "SKSE_Source\CMakeLists.txt"
$VersionRc  = Join-Path $RepoRoot "SKSE_Source\version.rc"
$MetaIni    = Join-Path $RepoRoot "meta.ini"
$Changelog  = Join-Path $RepoRoot "CHANGELOG.md"
$BuiltDll   = Join-Path $RepoRoot "SKSE_Source\build\release\Release\OSkinBnPRSV.dll"
$DeployDll  = Join-Path $RepoRoot "SKSE\Plugins\OSkinBnPRSV.dll"

Write-Host "=== OSkin - BnP RSV Release Audit ($Tag) ===" -ForegroundColor Cyan

if ($ApplyVersion) {
    $cmakeRaw = [System.IO.File]::ReadAllText($CMakePath)
    $newCmake = [regex]::Replace($cmakeRaw, '(project\(\s*OSkinBnPRSV\s+VERSION\s+)[^\s\)]+(\s+LANGUAGES\s+CXX\s*\))', ('${1}' + $BaseSemVer + '${2}'), 1)
    Write-Utf8NoBom $CMakePath $newCmake
    Write-Host "[UPDATED] CMakeLists.txt -> $BaseSemVer" -ForegroundColor Green

    $rcRaw = [System.IO.File]::ReadAllText($VersionRc)
    $newRc = [regex]::Replace($rcRaw, '(?m)^(\s*FILEVERSION\s+)\d+,\d+,\d+,\d+', ('${1}' + $CommaVer))
    $newRc = [regex]::Replace($newRc, '(?m)^(\s*PRODUCTVERSION\s+)\d+,\d+,\d+,\d+', ('${1}' + $CommaVer))
    $newRc = [regex]::Replace($newRc, '(VALUE\s+"FileVersion",\s*")[^"]*(")', ('${1}' + $DotFourVer + '${2}'))
    $newRc = [regex]::Replace($newRc, '(VALUE\s+"ProductVersion",\s*")[^"]*(")', ('${1}' + $DotFourVer + '${2}'))
    Write-Utf8NoBom $VersionRc $newRc
    Write-Host "[UPDATED] version.rc -> $DotFourVer" -ForegroundColor Green

    if (Test-Path $MetaIni) {
        $metaRaw = [System.IO.File]::ReadAllText($MetaIni)
        $newMeta = [regex]::Replace($metaRaw, '(?m)^(version=).*$', ('${1}' + $BaseSemVer))
        Write-Utf8NoBom $MetaIni $newMeta
        Write-Host "[UPDATED] meta.ini -> $BaseSemVer" -ForegroundColor Green
    }
}

# 1. Version sync checks
if ((Test-Path $CMakePath) -and ([System.IO.File]::ReadAllText($CMakePath) -match ('project\(\s*OSkinBnPRSV\s+VERSION\s+' + [regex]::Escape($BaseSemVer) + '\b'))) {
    Write-Pass "CMakeLists.txt VERSION is '$BaseSemVer'"
} else {
    Write-Fail "CMakeLists.txt VERSION mismatch"
}

if ((Test-Path $VersionRc) -and ([System.IO.File]::ReadAllText($VersionRc) -match ('VALUE\s+"FileVersion",\s*"' + [regex]::Escape($DotFourVer) + '"'))) {
    Write-Pass "version.rc matches '$DotFourVer'"
} else {
    Write-Fail "version.rc mismatch"
}

if ((Test-Path $Changelog) -and ([System.IO.File]::ReadAllText($Changelog) -match ('(?m)^##\s+v?' + [regex]::Escape($FullVer) + '\b'))) {
    Write-Pass "CHANGELOG.md contains section for $Tag"
} else {
    Write-Warn "CHANGELOG.md missing section for $Tag"
}

# 2. DLL existence & SHA-256 parity
if ((Test-Path $DeployDll) -and (Test-Path $BuiltDll)) {
    $h1 = (Get-FileHash -LiteralPath $DeployDll -Algorithm SHA256).Hash
    $h2 = (Get-FileHash -LiteralPath $BuiltDll -Algorithm SHA256).Hash
    if ($h1 -eq $h2) {
        Write-Pass "SKSE/Plugins/OSkinBnPRSV.dll matches Release build SHA-256 ($($h1.Substring(0,12))...)"
    } else {
        Write-Fail "Deployed DLL hash does not match Release build DLL hash"
    }
} else {
    Write-Fail "Missing OSkinBnPRSV.dll in SKSE/Plugins or build/release/Release"
}

# 3. Placeholder JSON files & SPID neutralizers
foreach ($rel in @(
    "SKSE\Plugins\OSkin\OSkin_Settings.json",
    "SKSE\Plugins\OSkin\oskin_packs\BnP_RSV_AutoPacks.json",
    "SKSE\Plugins\OSkin\oskin_includes\50_BnP_RSV_AutoRules.json"
)) {
    $fp = Join-Path $RepoRoot $rel
    if (Test-Path $fp) {
        try {
            $null = Get-Content -LiteralPath $fp -Raw | ConvertFrom-Json
            Write-Pass "Valid JSON placeholder: $rel"
        } catch {
            Write-Fail "Invalid JSON: $rel"
        }
    } else {
        Write-Fail "Missing required USVFS placeholder: $rel"
    }
}

$iniCount = (Get-ChildItem -LiteralPath $RepoRoot -Filter "RSV*_DISTR.ini" -File).Count
if ($iniCount -eq 0) {
    Write-Pass "Zero obsolete RSV*_DISTR.ini stubs (legacy RSV completely dropped)"
} else {
    Write-Fail "Found $iniCount obsolete RSV*_DISTR.ini stubs; remove them"
}

Write-Host ""
Write-Host "Summary: $script:PassCount PASS, $script:WarnCount WARN, $script:FailCount FAIL" -ForegroundColor Cyan
if ($script:FailCount -gt 0) { exit 1 }
