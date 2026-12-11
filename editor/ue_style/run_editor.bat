@echo off
setlocal
cd /d "%~dp0..\.."

echo Starting XWE Editor 0.5.2 from:
echo %CD%
echo.

where python >nul 2>&1
if not errorlevel 1 (
    python -X faulthandler -m editor.ue_style.launch
    set "EDITOR_EXIT=%ERRORLEVEL%"
) else (
    where py >nul 2>&1
    if errorlevel 1 (
        echo Python 3 was not found on PATH.
        set "EDITOR_EXIT=9009"
    ) else (
        py -3 -X faulthandler -m editor.ue_style.launch
        set "EDITOR_EXIT=%ERRORLEVEL%"
    )
)

if not "%EDITOR_EXIT%"=="0" (
    echo.
    echo Editor startup failed with exit code %EDITOR_EXIT%.
    echo If the traceback was captured, inspect editor_startup.log in the repository root.
    echo Dependency install command:
    echo   python -m pip install -r editor\pyside6\requirements.txt
    echo.
    pause
)
exit /b %EDITOR_EXIT%
