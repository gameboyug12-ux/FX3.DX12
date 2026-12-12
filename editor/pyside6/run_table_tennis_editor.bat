@echo off
setlocal
cd /d "%~dp0"
python fx3_table_tennis_editor.py
if errorlevel 1 pause
