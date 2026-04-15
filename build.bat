@echo off
:: Tab5 build helper — sets up ESP-IDF environment then builds

set IDF_PATH=C:\Espressif\frameworks\esp-idf-v5.5.4-3
set IDF_TOOLS_PATH=C:\Espressif\tools
set PYTHON=C:\Espressif\tools\idf-python\3.11.2\python.exe

:: Add python to PATH so install/export can find it
set PATH=%IDF_TOOLS_PATH%\idf-python\3.11.2;%PATH%

:: Check if virtualenv exists — if not, run install first
if not exist "%IDF_TOOLS_PATH%\python_env\idf5.5_py3.11_env\Scripts\python.exe" (
    echo Python virtualenv not found — running install.bat first...
    call %IDF_PATH%\install.bat esp32p4
    if errorlevel 1 (
        echo ERROR: install.bat failed
        pause
        exit /b 1
    )
)

echo Setting up ESP-IDF environment...
call %IDF_PATH%\export.bat
if errorlevel 1 (
    echo ERROR: export.bat failed
    pause
    exit /b 1
)

echo.
echo Building project...
idf.py %*

pause
