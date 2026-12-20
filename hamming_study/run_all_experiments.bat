@echo off
setlocal enabledelayedexpansion

cd /d "%~dp0"

if not exist build mkdir build
if not exist results mkdir results

rem Tim trinh thong dich Python thuc te (tranh Windows Store stub)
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
    echo [ERROR] Khong tim thay trinh thong dich Python kha dung.
    exit /b 1
)

echo [1/5] Bien dich src\01_hamming_bsc_simulation.cpp ...
g++ -std=c++17 -O2 -Wall -Wextra src\01_hamming_bsc_simulation.cpp -o build\01_hamming_bsc_simulation.exe
if errorlevel 1 exit /b 1

echo [2/5] Bien dich src\02_verify_10_problems.cpp ...
g++ -std=c++17 -O2 -Wall -Wextra src\02_verify_10_problems.cpp -o build\02_verify_10_problems.exe
if errorlevel 1 exit /b 1

echo [3/5] Chay mo phong Hamming (7,4) tren kenh BSC ...
build\01_hamming_bsc_simulation.exe results\ber_simulation_results.csv > results\log_01_hamming_simulation.txt
if errorlevel 1 exit /b 1

echo [4/5] Chay kiem chung 10 bai toan ...
build\02_verify_10_problems.exe > results\log_02_verify_10_problems.txt
if errorlevel 1 exit /b 1

echo [5/5] Chay kiem chung doc lap bang Python ...
!PYTHON_CMD! src\03_independent_math_check.py > results\log_03_independent_python_check.txt
if errorlevel 1 exit /b 1

echo [SHA-256] Tao ma bam kiem chung -> results\verification_checksums.txt ...
!PYTHON_CMD! -c "import hashlib, pathlib; files = ['ber_simulation_results.csv', 'log_01_hamming_simulation.txt', 'log_02_verify_10_problems.txt', 'log_03_independent_python_check.txt']; p = pathlib.Path('results'); lines = [f'{hashlib.sha256((p / f).read_bytes()).hexdigest()}  {f}' for f in files]; (p / 'verification_checksums.txt').write_text('\n'.join(lines) + '\n', encoding='utf-8')"
if errorlevel 1 exit /b 1

echo.
echo [HOAN TAT] Toan bo thuc nghiem da chay thanh cong va luu tai thu muc results\.
exit /b 0
