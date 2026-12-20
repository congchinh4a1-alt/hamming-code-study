# Hướng dẫn Đưa Phòng Thí Nghiệm Mã Hamming Lên Web Miễn Phí

Toàn bộ giao diện tương tác (Tab 1–4, dữ liệu CSV thật, trọn bộ 3 log thực thi C++/Python, mã băm SHA-256 và bộ kiểm chứng 10 bài toán chạy trực tiếp trên trình duyệt) đã được đóng gói sẵn thành **web tĩnh 100% độc lập** ở hai vị trí:
- `web_publish/index.html` — Thư mục sạch chỉ chứa trang web (dùng kéo thả lên **Netlify Drop**).
- `index.html` (ở thư mục gốc, kèm `.nojekyll`) — Sẵn sàng bật **GitHub Pages** ngay khi đẩy dự án lên GitHub.

---

## Cách A: Nhanh nhất trong 30 giây — Netlify Drop (Không cần cài Git)

Phù hợp khi bạn cần có link web HTTPS ngay lập tức để test trên điện thoại hoặc gửi nhóm:

1. Mở trình duyệt vào: https://app.netlify.com/drop
2. Mở **File Explorer** vào `D:\hamming_study`.
3. Kéo thả nguyên thư mục **`web_publish`** vào khung kéo thả trên trang Netlify.
4. Đợi ~10 giây, Netlify sẽ cấp ngay một link web công khai dạng `https://xxxxx.netlify.app` *(đăng ký tài khoản miễn phí bằng GitHub/Google để giữ link vĩnh viễn và đổi tên đẹp như `hamming-hcmus-26thh1tn.netlify.app`)*.

---

## Cách B: Chuẩn học thuật nhất (2 phút) — GitHub Pages (Nộp chung cả Code + Web cho thầy)

Phù hợp nhất để gắn link vào **Mục 5.6 của báo cáo PDF**, vì thầy vừa mở được Web tương tác, vừa xem được nguyên mã nguồn C++/Python trong `src/` và dữ liệu trong `results/`:

1. Đăng nhập https://github.com → bấm **New repository** → đặt tên ví dụ `hamming-linear-algebra` → chọn **Public** → bấm **Create repository**.
2. Đưa toàn bộ thư mục `D:\hamming_study` lên repo (bằng giao diện **Add file → Upload files** trên web GitHub, hoặc gõ trong CMD tại `D:\hamming_study`):
   ```bat
   git init
   git add index.html .nojekyll README.md ACADEMIC_PRESENTATION_GUIDE.md Makefile run_all_experiments.bat run_all_experiments.sh START_DEMO.bat START_DEMO.sh src results demo
   git commit -m "Add Hamming (7,4) study, C++/Python verification and interactive web demo"
   git branch -M main
   git remote add origin https://github.com/<TEN_GITHUB_CUA_BAN>/hamming-linear-algebra.git
   git push -u origin main
   ```
3. Trên trang GitHub repo, vào **Settings** → mục **Pages** (cột bên trái):
   - **Source:** `Deploy from a branch`
   - **Branch:** chọn `main`, thư mục `/ (root)` → bấm **Save**.
4. Chờ 1–2 phút rồi tải lại trang Pages: bạn sẽ nhận được đường link web vĩnh viễn:
   ```text
   https://<TEN_GITHUB_CUA_BAN>.github.io/hamming-linear-algebra/
   ```

---

## Cập nhật lại web nếu bạn chạy lại thực nghiệm C++/Python

Nếu sau này bạn sửa mã nguồn và chạy lại `run_all_experiments.bat`, chỉ cần chạy thêm 1 dòng sau để tự động nhúng log & CSV mới nhất vào cả 3 bản `index.html`:

```bat
C:\msys64\ucrt64\bin\python.exe demo\sync_web_bundle.py
```

---

## Mẹo ghi điểm khi thuyết trình & nộp báo cáo

- Tạo một **mã QR** từ link web vừa deploy và đặt ở góc slide đầu hoặc trang Mục 5.6 của báo cáo PDF kèm chú thích:
  > *"Quét mã QR để trải nghiệm trực tiếp mô phỏng Mã Hamming (7,4) / SECDED (8,4), Mặt phẳng Fano, kênh nhiễu BSC và kiểm chứng tự động 10 bài toán."*
- Khi thuyết trình trên máy cá nhân, bạn vẫn có thể mở qua `START_DEMO.bat` để bấm nút biên dịch `g++` thật tại chỗ; còn thầy và các bạn quét QR vào link Web public sẽ tự tương tác mượt trên cả điện thoại lẫn máy tính.
