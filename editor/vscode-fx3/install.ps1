$ErrorActionPreference = "Stop"
if (-not (Get-Command code -ErrorAction SilentlyContinue)) {
  throw "VS Code CLI 'code' is not in PATH. Enable shell command integration in VS Code."
}
Set-Location $PSScriptRoot
$vsix = Join-Path $PSScriptRoot "fx3-project-tools-0.2.0.vsix"
if (-not (Test-Path $vsix)) {
  if (-not (Get-Command py -ErrorAction SilentlyContinue)) {
    throw "Python 3 is required to create the VSIX. No npm/Node.js dependency is used."
  }
  py -3 package_vsix.py
}
if (-not (Test-Path $vsix)) { throw "VSIX package was not produced." }
code --install-extension $vsix
Write-Host "FX3 Project Tools installed. Open an FX3 workspace; the extension activates automatically."
