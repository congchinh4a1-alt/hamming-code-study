#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$SCRIPT_DIR"

mkdir -p build results

# Tim trinh thong dich Python kha dung
if command -v python3 >/dev/null 2>&1; then
    PYTHON_CMD="python3"
elif command -v python >/dev/null 2>&1; then
    PYTHON_CMD="python"
else
    echo "[ERROR] Khong tim thay python3 hoac python trong PATH." >&2
    exit 1
fi

echo "[1/5] Bien dich src/01_hamming_bsc_simulation.cpp ..."
g++ -std=c++17 -O2 -Wall -Wextra src/01_hamming_bsc_simulation.cpp -o build/01_hamming_bsc_simulation

echo "[2/5] Bien dich src/02_verify_10_problems.cpp ..."
g++ -std=c++17 -O2 -Wall -Wextra src/02_verify_10_problems.cpp -o build/02_verify_10_problems

echo "[3/5] Chay mo phong Hamming (7,4) tren kenh BSC -> results/log_01_hamming_simulation.txt & results/ber_simulation_results.csv ..."
./build/01_hamming_bsc_simulation results/ber_simulation_results.csv > results/log_01_hamming_simulation.txt

echo "[4/5] Chay kiem chung 10 bai toan -> results/log_02_verify_10_problems.txt ..."
./build/02_verify_10_problems > results/log_02_verify_10_problems.txt

echo "[5/5] Chay kiem chung doc lap bang Python -> results/log_03_independent_python_check.txt ..."
"$PYTHON_CMD" src/03_independent_math_check.py > results/log_03_independent_python_check.txt

echo "[SHA-256] Tao ma bam kiem chung -> results/verification_checksums.txt ..."
"$PYTHON_CMD" -c "
import hashlib, pathlib
files = [
    'ber_simulation_results.csv',
    'log_01_hamming_simulation.txt',
    'log_02_verify_10_problems.txt',
    'log_03_independent_python_check.txt',
]
res_dir = pathlib.Path('results')
lines = [f'{hashlib.sha256((res_dir / name).read_bytes()).hexdigest()}  {name}' for name in files]
(res_dir / 'verification_checksums.txt').write_text('\n'.join(lines) + '\n', encoding='utf-8')
"

echo ""
echo "[HOAN TAT] Toan bo thuc nghiem da chay thanh cong va luu tai thu muc results/."
