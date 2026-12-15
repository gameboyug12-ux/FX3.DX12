@echo off
setlocal EnableExtensions
cd /d "%~dp0..\.."

echo Starting XWE Editor 0.5.8_s from:
echo %CD%
echo.

set "PYTHON="
where py >nul 2>&1
if not errorlevel 1 set "PYTHON=py -3"
if not defined PYTHON (
    where python >nul 2>&1
    if not errorlevel 1 set "PYTHON=python"
)
if not defined PYTHON (
    echo Python 3 was not found on PATH.
    echo Install Python 3.10+ and enable the Python launcher or PATH entry.
    set "EDITOR_EXIT=9009"
    goto :failure
)

%PYTHON% -c "import sys; print('Python', sys.version)"
if errorlevel 1 (
    set "EDITOR_EXIT=%ERRORLEVEL%"
    goto :failure
)

%PYTHON% -c "import PySide6, moderngl; print('Editor dependencies: OK')" >nul 2>&1
if errorlevel 1 (
    echo Installing editor dependencies...
    %PYTHON% -m pip install -r editor\ue_style\requirements.txt
    if errorlevel 1 (
        set "EDITOR_EXIT=%ERRORLEVEL%"
        goto :failure
    )
)

%PYTHON% -X faulthandler -m editor.ue_style.launch
set "EDITOR_EXIT=%ERRORLEVEL%"
if "%EDITOR_EXIT%"=="0" exit /b 0

:failure
echo.
echo XWE Editor startup failed with exit code %EDITOR_EXIT%.
echo Check editor_startup.log in the repository root.
echo.
pause
exit /b %EDITOR_EXIT%
