@echo off
setlocal enabledelayedexpansion
cd /d "%~dp0"

if exist "C:\msys64\ucrt64\bin" set "PATH=C:\msys64\ucrt64\bin;%PATH%"
if exist "C:\msys64\mingw64\bin" set "PATH=C:\msys64\mingw64\bin;%PATH%"

set "PYTHON_CMD="
if exist "C:\msys64\ucrt64\bin\python.exe" (
    set "PYTHON_CMD=C:\msys64\ucrt64\bin\python.exe"
) else if exist "C:\msys64\mingw64\bin\python.exe" (
    set "PYTHON_CMD=C:\msys64\mingw64\bin\python.exe"
) else (
    py -3 --version >nul 2>&1
    if !errorlevel! equ 0 (
        set "PYTHON_CMD=py -3"
    ) else (
        python --version >nul 2>&1
        if !errorlevel! equ 0 (
            set "PYTHON_CMD=python"
        )
    )
)

if "!PYTHON_CMD!"=="" (
    echo [THONG BAO] Khong tim thay Python trong may. Dang mo giao dien che do tinh (offline)...
    start "" "%~dp0demo\index.html"
    exit /b 0
)

!PYTHON_CMD! "%~dp0demo\demo_server.py"
pause
