#!/usr/bin/env python3
"""
sync_web_bundle.py
Nhung toan bo du lieu thuc nghiem that trong results/ (CSV, 3 file log, SHA-256)
vao ban web tinh doc lap va dong bo ra:
  - demo/index.html        (phuc vu may chu cuc bo START_DEMO.bat)
  - index.html             (thu muc goc — san sang bat GitHub Pages)
  - web_publish/index.html (thu muc sach chi chua web — keo tha len Netlify Drop)
"""

import json
from pathlib import Path
import re


def main():
    repo_root = Path(__file__).resolve().parent.parent
    results_dir = repo_root / "results"
    src_html = repo_root / "demo" / "index.html"

    payload = {
        "csv": (results_dir / "ber_simulation_results.csv").read_text(encoding="utf-8").strip(),
        "log_01": (results_dir / "log_01_hamming_simulation.txt").read_text(encoding="utf-8").strip(),
        "log_02": (results_dir / "log_02_verify_10_problems.txt").read_text(encoding="utf-8").strip(),
        "log_03": (results_dir / "log_03_independent_python_check.txt").read_text(encoding="utf-8").strip(),
        "checksums_text": (results_dir / "verification_checksums.txt").read_text(encoding="utf-8").strip(),
    }

    html = src_html.read_text(encoding="utf-8")
    replacement = (
        "// __FALLBACK_DATA_START__\n"
        f"const FALLBACK_DATA = {json.dumps(payload, ensure_ascii=False, indent=2)};\n"
        "// __FALLBACK_DATA_END__"
    )
    pattern = r"// __FALLBACK_DATA_START__[\s\S]*?// __FALLBACK_DATA_END__"
    new_html, count = re.subn(pattern, lambda _: replacement, html, count=1)
    assert count == 1, "Khong tim thay marker __FALLBACK_DATA_START__"

    # 1) Cap nhat demo/index.html
    src_html.write_text(new_html, encoding="utf-8")

    # 2) Xuat index.html o thu muc goc cho GitHub Pages
    (repo_root / "index.html").write_text(new_html, encoding="utf-8")
    (repo_root / ".nojekyll").write_text("", encoding="utf-8")

    # 3) Xuat thu muc sach web_publish/ chi chua index.html cho Netlify Drop
    pub_dir = repo_root / "web_publish"
    pub_dir.mkdir(parents=True, exist_ok=True)
    (pub_dir / "index.html").write_text(new_html, encoding="utf-8")

    print(f"[OK] Da dong bo {len(new_html):,} bytes vao:")
    print(f"  - {src_html}")
    print(f"  - {repo_root / 'index.html'} (GitHub Pages)")
    print(f"  - {pub_dir / 'index.html'} (Netlify Drop)")


if __name__ == "__main__":
    main()
