param(
    [ValidateSet("Debug", "Release")]
    [string]$Configuration = "Release",
    [string]$BuildDirectory = "build-engine",
    [string]$DxcPath = "C:/XWe0.2/cmp-utils/dx/bin/x64/dxc.exe"
)
$ErrorActionPreference = "Stop"
$root = (Resolve-Path (Join-Path $PSScriptRoot "..")).Path
$build = Join-Path $root $BuildDirectory

Write-Host "Configuring modular XWe DLLs (xwe_core + xwe_dx)."
$configureArgs = @(
    "-S", $root,
    "-B", $build,
    "-A", "x64",
    "-DFX3_BUILD_RENDERER=OFF",
    "-DXWE_BUILD_ENGINE=ON",
    "-DXWE_BUILD_CSHARP=ON"
)
if ($DxcPath -and (Test-Path $DxcPath)) {
    $configureArgs += "-DXC_EXECUTABLE=$DxcPath"
}
cmake @configureArgs
if ($LASTEXITCODE -ne 0) { throw "CMake configure failed: $LASTEXITCODE" }

cmake --build $build --config $Configuration --target xwe_core
if ($LASTEXITCODE -ne 0) { throw "Native XWe DLL build failed: $LASTEXITCODE" }

$bin = Join-Path $build "bin/$Configuration"
$core = Join-Path $bin "xwe_core.dll"
$dx = Join-Path $bin "xwe_dx.dll"
$legacy = Join-Path $bin "xwe_engine.dll"
if (-not (Test-Path $core)) { throw "Core DLL not found: $core" }
if (-not (Test-Path $dx)) { throw "DX DLL not found: $dx" }
if (-not (Test-Path $legacy)) { throw "Compatibility DLL not found: $legacy" }

Write-Host "XWe core: $core"
Write-Host "XWe DX12: $dx"
Write-Host "Legacy alias: $legacy"
$cs = Join-Path $bin "xwe_cs.dll"
if (Test-Path $cs) {
    Write-Host "XWe C# API: $cs"
} else {
    Write-Warning "xwe_cs.dll was not produced. Install the .NET SDK and reconfigure to build the managed API."
}
Write-Host ("Run: py -3 tests/python/engine_dll_test.py --dll '" + $core + "' --smoke")
