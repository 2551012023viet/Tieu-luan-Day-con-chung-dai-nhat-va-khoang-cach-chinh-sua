# Đề 9: Dãy con chung dài nhất (LCS) và Khoảng cách chỉnh sửa (Levenshtein)

**Nhóm thực hiện: Nhóm 9 

Thành viên:
- Đào Quốc Việt _ 2551012023
- Ngô Nguyễn Minh Thiện _ 2551012017
- HteinThar La Min Wai _ 255101N302

## 1. Cấu trúc thư mục

- `src/`
  - `algorithms.hpp`: Cài đặt 4 chiến lược cho LCS và Levenshtein (Vét cạn, Top-down DP có ghi nhớ, Bottom-up DP bảng, DP tối ưu bộ nhớ "O(min(m, n))".
  - `test_correctness.cpp`: Kiểm thử tự động (9 bộ test biết sẵn đáp án + 300 bộ test ngẫu nhiên).
  - `gen_tests.cpp`: Sinh bộ dữ liệu test cố định (`seed = 2026`).
  - `benchmark.cpp`: Đo thời gian (ms) và đếm số phép so sánh ký tự, xuất `data/raw_results.csv`.
  - `dna_demo.cpp`: Ứng dụng minh họa căn chỉnh chuỗi DNA và truy vết phép biến đổi.
- `scripts/`
  - `plot_graphs.py`: Tính thống kê trung bình/độ lệch chuẩn, khớp hằng số lý thuyết và xuất 12 đồ thị.
- `tests/`: Bộ dữ liệu kiểm thử (`known/`, `lcs_bf/`, `edit_bf/`, `dp/`).
- `data/`: Số liệu thô (`raw_results.csv`), bảng thống kê (`summary_stats.csv`) và hằng số khớp (`fit_constants.csv`).
- `plots/`: 12 ảnh đồ thị phân tích (.png).

## 2. Môi trường thực nghiệm

- **Hệ điều hành:** Microsoft Windows 10 Pro
- **CPU:** Intel(R) Core(TM) i5-6300U CPU @ 2.40GHz
- **RAM:** 8 GB (khả dụng 7.9 GB)
- **Trình biên dịch:** `g++.exe (Rev8, Built by MSYS2 project) 16.2.0` (chuẩn C++17, cờ tối ưu `-O2`)
- **Python (vẽ đồ thị):** Python đi kèm MSYS2 UCRT64 với `matplotlib` và `numpy`

Cài đặt thư viện vẽ đồ thị (chạy trong **MSYS2 UCRT64**):

```bash
pacman -S --needed mingw-w64-ucrt-x86_64-python-matplotlib mingw-w64-ucrt-x86_64-python-numpy
```

## 3. Định dạng bộ dữ liệu test

Mỗi tệp `.txt` trong `tests/` gồm 3 dòng: dòng 1 là `m n` (độ dài hai chuỗi), dòng 2 là chuỗi `X`, dòng 3 là chuỗi `Y`.

- `tests/known/`: 6 bộ test nhỏ biết sẵn đáp án kèm `expected.csv`.
- `tests/lcs_bf/`: 8 mức kích thước `{6, 8, 10, 12, 14, 16, 18, 20}`.
- `tests/edit_bf/`: 8 mức kích thước `{4, 5, 6, 7, 8, 9, 10, 11}`.
- `tests/dp/`: 8 mức kích thước `{50, 100, 200, 400, 800, 1500, 3000, 5000}`.

Mỗi mức kích thước gồm 5 bộ dữ liệu: 3 bộ ngẫu nhiên DNA (`random`), 1 bộ giống hệt (`same`) và 1 bộ khác hoàn toàn (`diff`), sinh với `seed = 2026`.

## 4. Hướng dẫn biên dịch và chạy lại

Chạy trong **PowerShell** tại thư mục gốc của dự án:

```powershell
# 1. Kiểm thử tính đúng đắn
g++ -std=c++17 -O2 -Wall -Wextra "src\test_correctness.cpp" -o "test_correctness.exe"
.\test_correctness.exe

# 2. Sinh lại bộ test (tùy chọn, dữ liệu đã có sẵn trong tests/)
g++ -std=c++17 -O2 -Wall -Wextra "src\gen_tests.cpp" -o "gen_tests.exe"
.\gen_tests.exe

# 3. Đo thực nghiệm (tăng stack lên 64 MB cho top_down với n = 5000)
g++ -std=c++17 -O2 -Wall -Wextra "-Wl,--stack,67108864" "src\benchmark.cpp" -o "benchmark.exe"
.\benchmark.exe

# 4. Vẽ lại toàn bộ đồ thị và bảng thống kê từ data/raw_results.csv
python "scripts\plot_graphs.py"

# 5. So số liệu vừa đo với bản đã commit, rồi trả lại bản đã commit
python "scripts\compare_results.py"
git restore data plots tests

# 6. Chạy ứng dụng minh họa căn chỉnh DNA
g++ -std=c++17 -O2 -Wall -Wextra "src\dna_demo.cpp" -o "dna_demo.exe"
.\dna_demo.exe
# Hoặc truyền hai chuỗi tùy chọn:
.\dna_demo.exe ACGTACGT AGGTTCGA
```