@echo off
setlocal
cd /d "%~dp0..\.."

where python >nul 2>&1
if not errorlevel 1 (
    python -m editor.ue_style.main
    set "EDITOR_EXIT=%ERRORLEVEL%"
) else (
    where py >nul 2>&1
    if errorlevel 1 (
        echo Python 3 was not found. Install Python 3 and PySide6 first.
        set "EDITOR_EXIT=9009"
    ) else (
        py -3 -m editor.ue_style.main
        set "EDITOR_EXIT=%ERRORLEVEL%"
    )
)

if not "%EDITOR_EXIT%"=="0" (
    echo.
    echo XWE Editor failed to start.
    echo Install dependencies with:
    echo   python -m pip install -r editor\pyside6\requirements.txt
    echo Then launch with:
    echo   python -m editor.ue_style.main
    echo.
    pause
)
exit /b %EDITOR_EXIT%
