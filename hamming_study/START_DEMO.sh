#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$SCRIPT_DIR"

if command -v python3 >/dev/null 2>&1; then
    exec python3 demo/demo_server.py
elif command -v python >/dev/null 2>&1; then
    exec python demo/demo_server.py
else
    echo "[ERROR] Khong tim thay python3 hoac python. Hay mo truc tiep tep demo/index.html bang trinh duyet." >&2
    exit 1
fi
