#!/usr/bin/env python3
"""
demo_server.py
May chu HTTP cuc bo (chi dung thu vien chuan Python, khong can cai goi ngoai)
phuc vu giao dien trinh chieu tuong tac demo/index.html va cho phep giang vien
bam nut chay truc tiep ma nguon C++ & Python that ngay tren trinh duyet.
"""

from http.server import BaseHTTPRequestHandler, HTTPServer
import hashlib
import json
import os
from pathlib import Path
import platform
import subprocess
import sys
import threading
import time
import webbrowser

HOST = "127.0.0.1"
PORT = 8765

DEMO_DIR = Path(__file__).resolve().parent
REPO_ROOT = DEMO_DIR.parent
RESULTS_DIR = REPO_ROOT / "results"
BUILD_DIR = REPO_ROOT / "build"
SRC_DIR = REPO_ROOT / "src"

IS_WINDOWS = platform.system() == "Windows"
EXE_SUFFIX = ".exe" if IS_WINDOWS else ""

RESULT_FILES = [
    "ber_simulation_results.csv",
    "log_01_hamming_simulation.txt",
    "log_02_verify_10_problems.txt",
    "log_03_independent_python_check.txt",
]


def read_text_safe(path: Path) -> str:
    if not path.exists():
        return ""
    return path.read_text(encoding="utf-8", errors="replace")


def compute_checksums() -> dict:
    checksums = {}
    lines = []
    for name in RESULT_FILES:
        fpath = RESULTS_DIR / name
        if fpath.exists():
            digest = hashlib.sha256(fpath.read_bytes()).hexdigest()
            checksums[name] = digest
            lines.append(f"{digest}  {name}")
    if lines:
        RESULTS_DIR.mkdir(parents=True, exist_ok=True)
        (RESULTS_DIR / "verification_checksums.txt").write_text(
            "\n".join(lines) + "\n", encoding="utf-8"
        )
    return checksums


def collect_results_payload() -> dict:
    return {
        "csv": read_text_safe(RESULTS_DIR / "ber_simulation_results.csv"),
        "log_01": read_text_safe(RESULTS_DIR / "log_01_hamming_simulation.txt"),
        "log_02": read_text_safe(RESULTS_DIR / "log_02_verify_10_problems.txt"),
        "log_03": read_text_safe(RESULTS_DIR / "log_03_independent_python_check.txt"),
        "checksums_text": read_text_safe(RESULTS_DIR / "verification_checksums.txt"),
        "repo_root": str(REPO_ROOT),
        "python_exe": sys.executable,
    }


def run_cmd(cmd, cwd=REPO_ROOT):
    t0 = time.perf_counter()
    proc = subprocess.run(
        cmd,
        cwd=str(cwd),
        capture_output=True,
        text=True,
        encoding="utf-8",
        errors="replace",
    )
    elapsed_ms = round((time.perf_counter() - t0) * 1000.0, 1)
    return proc.returncode, proc.stdout, proc.stderr, elapsed_ms


def execute_target(target: str) -> dict:
    BUILD_DIR.mkdir(parents=True, exist_ok=True)
    RESULTS_DIR.mkdir(parents=True, exist_ok=True)

    steps = []
    t_total_start = time.perf_counter()

    def compile_cpp(src_name: str, bin_name: str):
        src_path = SRC_DIR / src_name
        bin_path = BUILD_DIR / (bin_name + EXE_SUFFIX)
        cmd = [
            "g++", "-std=c++17", "-O2", "-Wall", "-Wextra",
            str(src_path), "-o", str(bin_path),
        ]
        rc, out, err, ms = run_cmd(cmd)
        steps.append({
            "step": f"Biên dịch {src_name}",
            "cmd": " ".join(cmd),
            "returncode": rc,
            "stdout": out,
            "stderr": err,
            "elapsed_ms": ms,
        })
        return rc == 0, bin_path

    def run_01():
        ok, bin_path = compile_cpp("01_hamming_bsc_simulation.cpp", "01_hamming_bsc_simulation")
        if not ok:
            return False
        csv_path = RESULTS_DIR / "ber_simulation_results.csv"
        cmd = [str(bin_path), str(csv_path)]
        rc, out, err, ms = run_cmd(cmd)
        if rc == 0:
            (RESULTS_DIR / "log_01_hamming_simulation.txt").write_text(out, encoding="utf-8")
        steps.append({
            "step": "Chạy 01_hamming_bsc_simulation (N = 10^6 nibble)",
            "cmd": f"./build/01_hamming_bsc_simulation results/ber_simulation_results.csv",
            "returncode": rc,
            "stdout": out,
            "stderr": err,
            "elapsed_ms": ms,
        })
        return rc == 0

    def run_02():
        ok, bin_path = compile_cpp("02_verify_10_problems.cpp", "02_verify_10_problems")
        if not ok:
            return False
        cmd = [str(bin_path)]
        rc, out, err, ms = run_cmd(cmd)
        if rc == 0:
            (RESULTS_DIR / "log_02_verify_10_problems.txt").write_text(out, encoding="utf-8")
        steps.append({
            "step": "Chạy 02_verify_10_problems (assert 10 bài toán)",
            "cmd": "./build/02_verify_10_problems",
            "returncode": rc,
            "stdout": out,
            "stderr": err,
            "elapsed_ms": ms,
        })
        return rc == 0

    def run_03():
        script_path = SRC_DIR / "03_independent_math_check.py"
        cmd = [sys.executable, str(script_path)]
        rc, out, err, ms = run_cmd(cmd)
        if rc == 0:
            (RESULTS_DIR / "log_03_independent_python_check.txt").write_text(out, encoding="utf-8")
        steps.append({
            "step": "Chạy 03_independent_math_check.py (Python độc lập)",
            "cmd": "python src/03_independent_math_check.py",
            "returncode": rc,
            "stdout": out,
            "stderr": err,
            "elapsed_ms": ms,
        })
        return rc == 0

    ok = True
    if target == "all":
        ok = run_01() and run_02() and run_03()
    elif target == "01":
        ok = run_01()
    elif target == "02":
        ok = run_02()
    elif target == "03":
        ok = run_03()
    else:
        return {"ok": False, "error": f"Unknown target: {target}"}

    compute_checksums()
    total_ms = round((time.perf_counter() - t_total_start) * 1000.0, 1)

    return {
        "ok": ok,
        "target": target,
        "total_ms": total_ms,
        "steps": steps,
        "results": collect_results_payload(),
    }


class DemoRequestHandler(BaseHTTPRequestHandler):
    def log_message(self, format, *args):
        # Giu terminal gon gang
        sys.stdout.write(f"[DEMO] {self.address_string()} - {format % args}\n")
        sys.stdout.flush()

    def _send_json(self, data: dict, status: int = 200):
        body = json.dumps(data, ensure_ascii=False).encode("utf-8")
        self.send_response(status)
        self.send_header("Content-Type", "application/json; charset=utf-8")
        self.send_header("Content-Length", str(len(body)))
        self.send_header("Cache-Control", "no-store")
        self.end_headers()
        self.wfile.write(body)

    def _send_html(self, html_bytes: bytes, status: int = 200):
        self.send_response(status)
        self.send_header("Content-Type", "text/html; charset=utf-8")
        self.send_header("Content-Length", str(len(html_bytes)))
        self.send_header("Cache-Control", "no-store")
        self.end_headers()
        self.wfile.write(html_bytes)

    def do_GET(self):
        if self.path in ("/", "/index.html"):
            index_file = DEMO_DIR / "index.html"
            self._send_html(index_file.read_bytes())
        elif self.path == "/api/health":
            self._send_json({"status": "ok", "mode": "live_server"})
        elif self.path == "/api/results":
            self._send_json(collect_results_payload())
        else:
            self.send_error(404, "Not Found")

    def do_POST(self):
        length = int(self.headers.get("Content-Length", "0"))
        raw = self.rfile.read(length) if length > 0 else b"{}"
        try:
            body = json.loads(raw.decode("utf-8"))
        except Exception:
            body = {}

        if self.path == "/api/run":
            target = str(body.get("target", "all"))
            result = execute_target(target)
            self._send_json(result, status=200 if result.get("ok") else 500)
        else:
            self.send_error(404, "Not Found")


def main():
    base_port = int(os.environ.get("HAMMING_DEMO_PORT", PORT))
    server = None
    port = base_port
    for candidate in range(base_port, base_port + 20):
        try:
            server = HTTPServer((HOST, candidate), DemoRequestHandler)
            port = candidate
            break
        except OSError:
            continue
    if server is None:
        raise RuntimeError(f"Khong tim duoc cong trong tu {base_port} den {base_port + 19}")
    url = f"http://{HOST}:{port}"

    print("=" * 66)
    print("  HAMMING (7,4) — PHONG THI NGHIEM & TRINH CHIEU HOC THUAT (HCMUS)")
    print("=" * 66)
    print(f"  Dia chi trinh duyet : {url}")
    print(f"  Thu muc du an       : {REPO_ROOT}")
    print("  Nhan Ctrl + C trong cua so nay de tat may chu sau khi bao cao.")
    print("=" * 66)

    # Tu dong mo trinh duyet sau 0.6s
    if "--no-browser" not in sys.argv:
        threading.Timer(0.6, lambda: webbrowser.open(url)).start()

    try:
        server.serve_forever()
    except KeyboardInterrupt:
        print("\n[DEMO] Da tat may chu trinh chieu.")
        server.server_close()


if __name__ == "__main__":
    main()
