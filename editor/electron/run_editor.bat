@echo off
setlocal
cd /d "%~dp0"
where npm >nul 2>nul || (echo Node.js and npm are required. & exit /b 1)
if not exist node_modules\ (
  echo Installing Electron editor dependencies...
  call npm install || exit /b 1
)
call npm run dev:app
