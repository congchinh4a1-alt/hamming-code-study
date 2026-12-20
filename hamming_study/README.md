# Mã Hamming & Ứng dụng Đại số Tuyến tính (K26 — Khoa Toán - Tin, HCMUS)

Kho lưu trữ mã nguồn, dữ liệu mô phỏng và bằng chứng kiểm chứng cho báo cáo nghiên cứu học phần Đại số tuyến tính: **"Tính ứng dụng của Đại số tuyến tính trong đời sống: Mã Hamming"**.

---

## 1. Cấu trúc thư mục & Ánh xạ với báo cáo PDF

```text
hamming_study/
├── src/
│   ├── 01_hamming_bsc_simulation.cpp      # (hamming.cpp - Phụ lục A) Mô phỏng kênh BSC, truyền văn bản & bảng BER
│   ├── 02_verify_10_problems.cpp          # (lab.cpp - Phụ lục B) Kiểm chứng assert toàn bộ 10 bài toán (Mục 4.1–4.10)
│   └── 03_independent_math_check.py       # (check_independent.py - Mục 3.9 & 5.6) Đối chiếu toán học độc lập bằng Python
├── results/
│   ├── ber_simulation_results.csv         # (ber.csv - Mục 5.4) Dữ liệu BER mô phỏng N = 10^6 nibble và lý thuyết
│   ├── log_01_hamming_simulation.txt      # Toàn bộ output terminal của chương trình 01
│   ├── log_02_verify_10_problems.txt      # Toàn bộ output terminal của chương trình 02
│   ├── log_03_independent_python_check.txt# Toàn bộ output terminal của chương trình 03
│   └── verification_checksums.txt         # Mã băm SHA-256 kiểm chứng toàn vẹn các tệp kết quả
├── build/                                 # Tệp thực thi sau biên dịch (tự sinh khi chạy script)
├── index.html                             # Bản web tĩnh hoàn chỉnh ở thư mục gốc (sẵn sàng bật GitHub Pages)
├── .nojekyll                              # Tắt Jekyll để GitHub Pages phục vụ trực tiếp index.html
├── web_publish/
│   └── index.html                         # Thư mục sạch chỉ chứa trang web (kéo thả trực tiếp lên Netlify Drop)
├── demo/
│   ├── index.html                         # Giao diện trình chiếu tương tác (đồng bộ với index.html ở gốc)
│   ├── demo_server.py                     # Máy chủ cục bộ (Python chuẩn) chạy trực tiếp g++ & Python từ trình duyệt
│   └── sync_web_bundle.py                 # Script tự động nhúng log & CSV thật từ results/ vào các bản web tĩnh
├── START_DEMO.bat                         # Mở ngay Phòng thí nghiệm tương tác trên Windows (1 cú nháy đúp)
├── START_DEMO.sh                          # Mở Phòng thí nghiệm tương tác trên Linux / macOS
├── DEPLOY_WEB_GUIDE.md                    # Hướng dẫn đưa trang web lên Netlify Drop (30s) hoặc GitHub Pages (2 phút)
├── run_all_experiments.bat                # Script chạy trọn bộ trên Windows (1 lệnh duy nhất)
├── run_all_experiments.sh                 # Script chạy trọn bộ trên Linux / macOS / MSYS2
├── Makefile                               # Quy tắc biên dịch & thực thi chuẩn GNU Make
├── ACADEMIC_PRESENTATION_GUIDE.md         # Hướng dẫn trình bày mã giả & bằng chứng chạy code chuẩn học thuật
└── README.md                              # Tài liệu này
```

### Bảng ánh xạ tệp nguồn & mục báo cáo

| Tệp trong dự án | Tên gốc trong PDF | Mục liên quan trong báo cáo | Chức năng chính |
| :--- | :--- | :--- | :--- |
| `src/01_hamming_bsc_simulation.cpp` | `hamming.cpp` | Mục 2, 3, 5.1–5.4, Phụ lục A | Cài đặt song song ma trận & bitmask, kiểm chứng $GH^T=0$, sửa $16 \times 7$ lỗi đơn, truyền văn bản (seed `2026`), Monte Carlo $10^6$ nibble |
| `src/02_verify_10_problems.cpp` | `lab.cpp` | Mục 4.1–4.10, Phụ lục B | Kiểm chứng tự động bằng `assert` lời giải tay của cả 10 bài toán ứng dụng (ECC, Gauss–Jordan, SECDED, Markov, RAID, DIMM, OLS, Soft decoding, Interleaving, Hadamard) |
| `src/03_independent_math_check.py` | `check_independent.py` | Mục 3.5, 3.9, 4.4, 4.7, 5.4, 5.6 | Tự viết bằng Python thuần (không dùng chung logic bitmask C++): kiểm tra phân bố trọng số, quy tắc $9/9/3$ & $9p^2$, bảng BER 128 mẫu lỗi, $P_{\text{khối}}$, mã lặp 3, Markov vét cạn $2^7$ trạng thái, hồi quy log-log |
| `results/ber_simulation_results.csv` | `ber.csv` | Mục 4.7, 5.4, 5.6 | Bảng kết quả BER (không mã, Hamming mô phỏng, Hamming lý thuyết) cho $p \in \{0.001, 0.01, 0.02, 0.05, 0.1, 0.2\}$ |

---

## 2. Yêu cầu môi trường

- Trình biên dịch C++ hỗ trợ C++17: `g++` (GCC / MinGW-w64 / MSYS2 / Clang).
- Python 3 (chỉ dùng thư viện chuẩn — **không cần cài thêm gói ngoài** như `numpy` hay `scipy`).

---

## 3. Hướng dẫn chạy lại toàn bộ thực nghiệm (Reproducibility)

Mọi thí nghiệm ngẫu nhiên đều dùng bộ sinh Mersenne Twister `std::mt19937` với hạt giống cố định `2026`, đảm bảo tái lập **chính xác từng bit** khi chạy lại.

### Cách 1: Chạy một lệnh duy nhất (Khuyến nghị)

- **Trên Windows (CMD / PowerShell):**
  ```bat
  .\run_all_experiments.bat
  ```
- **Trên Linux / macOS / Git Bash / MSYS2:**
  ```bash
  chmod +x run_all_experiments.sh
  ./run_all_experiments.sh
  ```
- **Hoặc dùng `make`:**
  ```bash
  make all
  ```

### Cách 2: Chạy thủ công từng chương trình

```bash
# 1. Biên dịch sạch không cảnh báo
g++ -std=c++17 -O2 -Wall -Wextra src/01_hamming_bsc_simulation.cpp -o build/01_hamming_bsc_simulation
g++ -std=c++17 -O2 -Wall -Wextra src/02_verify_10_problems.cpp -o build/02_verify_10_problems

# 2. Thực thi và lưu bằng chứng vào results/
./build/01_hamming_bsc_simulation results/ber_simulation_results.csv > results/log_01_hamming_simulation.txt
./build/02_verify_10_problems > results/log_02_verify_10_problems.txt
python3 src/03_independent_math_check.py > results/log_03_independent_python_check.txt
```

### Kiểm tra toàn vẹn kết quả bằng SHA-256

Sau khi chạy xong, so sánh mã băm trong `results/verification_checksums.txt`:
- Trên Linux/macOS: `cd results && sha256sum -c verification_checksums.txt`
- Trên Windows PowerShell: `Get-FileHash results\ber_simulation_results.csv, results\log_*.txt -Algorithm SHA256`
