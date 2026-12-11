[CmdletBinding()]
param(
    [string]$BuildDir = "build",
    [string]$VcpkgRoot = "$env:LOCALAPPDATA\vcpkg",
    [switch]$SkipWingetTools
)
$ErrorActionPreference = "Stop"

function Ensure-WingetPackage([string]$Id, [string]$Name) {
    if (-not (Get-Command winget -ErrorAction SilentlyContinue)) {
        throw "winget is unavailable. Install App Installer from Microsoft Store, then rerun."
    }
    Write-Host "Installing/checking $Name ($Id) through winget..."
    winget install --id $Id --exact --source winget --accept-package-agreements --accept-source-agreements --silent
    if ($LASTEXITCODE -ne 0) {
        # winget may report a nonzero code when the package is already installed;
        # verify the executable rather than blindly failing.
        Write-Warning "winget returned $LASTEXITCODE; checking whether $Name is available."
    }
}

if (-not $SkipWingetTools) {
    if (-not (Get-Command git -ErrorAction SilentlyContinue)) { Ensure-WingetPackage "Git.Git" "Git" }
    if (-not (Get-Command cmake -ErrorAction SilentlyContinue)) { Ensure-WingetPackage "Kitware.CMake" "CMake" }
}
if (-not (Get-Command git -ErrorAction SilentlyContinue)) { throw "Git not found. Install Git for Windows (winget install Git.Git) and rerun." }
if (-not (Get-Command cmake -ErrorAction SilentlyContinue)) { throw "CMake not found. Install CMake (winget install Kitware.CMake) and rerun." }

if (-not (Test-Path (Join-Path $VcpkgRoot "vcpkg.exe"))) {
    if (Test-Path $VcpkgRoot) {
        $items = Get-ChildItem -Force $VcpkgRoot
        if ($items.Count -gt 0) { throw "$VcpkgRoot exists but is not a vcpkg checkout. Set -VcpkgRoot to another directory." }
    } else { New-Item -ItemType Directory -Path (Split-Path $VcpkgRoot -Parent) -Force | Out-Null }
    git clone https://github.com/microsoft/vcpkg.git $VcpkgRoot
    if ($LASTEXITCODE -ne 0) { throw "git clone vcpkg failed." }
    & (Join-Path $VcpkgRoot "bootstrap-vcpkg.bat") -disableMetrics
    if ($LASTEXITCODE -ne 0) { throw "vcpkg bootstrap failed." }
}
$env:VCPKG_ROOT = $VcpkgRoot
$Toolchain = Join-Path $VcpkgRoot "scripts\buildsystems\vcpkg.cmake"
$ManifestDir = (Resolve-Path (Join-Path $PSScriptRoot "..")).Path
$OutDir = Join-Path $ManifestDir $BuildDir
cmake -S $ManifestDir -B $OutDir -G "Visual Studio 17 2022" -A x64 -DCMAKE_TOOLCHAIN_FILE="$Toolchain" -DVCPKG_MANIFEST_MODE=ON
if ($LASTEXITCODE -ne 0) { throw "CMake configure failed." }
cmake --build $OutDir --config Release --target xwe_assets xwe_gameplay
if ($LASTEXITCODE -ne 0) { throw "Build failed." }
Write-Host "Done. libpng was resolved by vcpkg manifest and xwe_assets built."
