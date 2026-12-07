$ErrorActionPreference = "Stop"
if (-not (Get-Command npm -ErrorAction SilentlyContinue)) {
  throw "Node.js/npm is required. Install the current Node.js LTS release first."
}
if (-not (Get-Command code -ErrorAction SilentlyContinue)) {
  throw "VS Code CLI 'code' is not in PATH. In VS Code, enable shell command / reinstall with PATH integration."
}
Set-Location $PSScriptRoot
npm install
npm run package
$vsix = Get-ChildItem -Path $PSScriptRoot -Filter "*.vsix" | Sort-Object LastWriteTime -Descending | Select-Object -First 1
if (-not $vsix) { throw "VSIX package was not produced." }
code --install-extension $vsix.FullName
Write-Host "FX3 Project Tools installed. Open any FX3 project folder in VS Code; the extension activates automatically."
