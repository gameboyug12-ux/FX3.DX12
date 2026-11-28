@echo off
setlocal
cd /d "%~dp0..\.."
python -m editor.ue_style.main
if errorlevel 1 pause
