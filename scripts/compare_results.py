"""So sánh data/raw_results.csv vừa đo với bản đã commit (HEAD).

Chạy từ thư mục gốc của kho, sau khi chạy benchmark:
    python scripts/compare_results.py
Script chỉ đọc, không ghi tệp nào.
"""
import csv
import io
import subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
KEY = ("problem", "algorithm", "m", "n", "case_type", "dataset", "run_id")


def load(text):
    return {tuple(r[k] for k in KEY): r for r in csv.DictReader(io.StringIO(text))}


old = load(subprocess.check_output(
    ["git", "-C", str(ROOT), "show", "HEAD:data/raw_results.csv"]).decode("utf-8"))
new = load((ROOT / "data" / "raw_results.csv").read_text(encoding="utf-8"))

common = old.keys() & new.keys()
same_ops = sum(old[k]["ops"] == new[k]["ops"] for k in common)
same_res = sum(old[k]["result"] == new[k]["result"] for k in common)
print(f"Số dòng: đã commit {len(old)}, vừa đo {len(new)}, khớp khóa {len(common)}")
print(f"Số phép so sánh trùng khớp: {same_ops}/{len(old)}")
print(f"Kết quả giải thuật trùng khớp: {same_res}/{len(old)}")

print("\nThời gian trung bình (ms), dữ liệu random, n lớn nhất:")
print(f"{'Bài':<6}{'Giải thuật':<14}{'n':>6}{'Báo cáo':>12}{'Vừa đo':>12}{'Tỉ lệ':>8}")
for problem, algo in sorted({(k[0], k[1]) for k in common}):
    keys = [k for k in common if k[:2] == (problem, algo) and k[4] == "random"]
    n = max(int(k[3]) for k in keys)
    keys = [k for k in keys if int(k[3]) == n]
    a = sum(float(old[k]["time_ms"]) for k in keys) / len(keys)
    b = sum(float(new[k]["time_ms"]) for k in keys) / len(keys)
    print(f"{problem:<6}{algo:<14}{n:>6}{a:>12.3f}{b:>12.3f}{b / a:>8.2f}")
