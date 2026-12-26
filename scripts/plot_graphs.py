import csv
import math
from collections import defaultdict
from pathlib import Path

import matplotlib.pyplot as plt
import numpy as np

plt.rcParams["font.family"] = "DejaVu Sans"
plt.rcParams["axes.unicode_minus"] = False

RAW_CSV = Path("data/raw_results.csv")
SUMMARY_CSV = Path("data/summary_stats.csv")
FIT_CSV = Path("data/fit_constants.csv")
PLOTS_DIR = Path("plots")

CASE_STYLE = {
    "random": {"label": "Ngẫu nhiên (TB ± SD)", "color": "#1f77b4", "marker": "o"},
    "same": {"label": "Giống hệt (same)", "color": "#2ca02c", "marker": "s"},
    "diff": {"label": "Khác hoàn toàn (diff)", "color": "#d62728", "marker": "^"},
}

ALGO_LABELS = {
    "brute_force": "Vét cạn",
    "top_down": "Top-down DP (ghi nhớ)",
    "bottom_up": "Bottom-up DP (bảng)",
    "space_opt": "DP tối ưu bộ nhớ",
}

PROBLEM_LABELS = {
    "LCS": "LCS",
    "Edit": "Levenshtein (Edit Distance)",
}

# Hàm độ phức tạp lý thuyết theo kích thước n (m = n) và tập dùng để khớp hằng số c
THEORY = {
    ("LCS", "brute_force"): (lambda n: n * (2.0 ** n), r"n \cdot 2^n", "diff"),
    ("Edit", "brute_force"): (
        lambda n: ((3.0 + 2.0 * math.sqrt(2.0)) ** n) / math.sqrt(n),
        r"(3+2\sqrt{2})^n / \sqrt{n}",
        "diff",
    ),
    ("LCS", "top_down"): (lambda n: n * n, r"n^2", "diff"),
    ("LCS", "bottom_up"): (lambda n: n * n, r"n^2", "random"),
    ("LCS", "space_opt"): (lambda n: n * n, r"n^2", "random"),
    ("Edit", "top_down"): (lambda n: n * n, r"n^2", "diff"),
    ("Edit", "bottom_up"): (lambda n: n * n, r"n^2", "random"),
    ("Edit", "space_opt"): (lambda n: n * n, r"n^2", "random"),
}


def load_raw_data(path: Path):
    grouped = defaultdict(lambda: {"time_ms": [], "ops": []})
    with path.open("r", encoding="utf-8", newline="") as f:
        reader = csv.DictReader(f)
        for row in reader:
            key = (
                row["problem"],
                row["algorithm"],
                int(row["n"]),
                row["case_type"],
            )
            grouped[key]["time_ms"].append(float(row["time_ms"]))
            grouped[key]["ops"].append(float(row["ops"]))
    return grouped


def build_summary(grouped):
    summary = {}
    rows = []
    for key in sorted(grouped.keys()):
        times = np.array(grouped[key]["time_ms"], dtype=float)
        ops = np.array(grouped[key]["ops"], dtype=float)
        t_mean = float(np.mean(times))
        t_std = float(np.std(times, ddof=1)) if len(times) > 1 else 0.0
        o_mean = float(np.mean(ops))
        o_std = float(np.std(ops, ddof=1)) if len(ops) > 1 else 0.0
        summary[key] = {
            "count": len(times),
            "time_mean": t_mean,
            "time_std": t_std,
            "ops_mean": o_mean,
            "ops_std": o_std,
        }
        problem, algo, n, case_type = key
        rows.append([
            problem, algo, n, case_type, len(times),
            f"{t_mean:.6f}", f"{t_std:.6f}", f"{o_mean:.2f}", f"{o_std:.2f}",
        ])

    SUMMARY_CSV.parent.mkdir(parents=True, exist_ok=True)
    with SUMMARY_CSV.open("w", encoding="utf-8", newline="") as f:
        w = csv.writer(f)
        w.writerow([
            "problem", "algorithm", "n", "case_type", "samples",
            "time_mean_ms", "time_std_ms", "ops_mean", "ops_std",
        ])
        w.writerows(rows)
    return summary


def fit_constant(xs, ys, fn):
    fx = np.array([fn(x) for x in xs], dtype=float)
    ya = np.array(ys, dtype=float)
    mask = (fx > 0) & (ya > 0)
    if not np.any(mask):
        return 0.0
    denom = float(np.dot(fx[mask], fx[mask]))
    return float(np.dot(fx[mask], ya[mask]) / denom) if denom > 0 else 0.0


def safe_yerr(means, stds, log_scale):
    if not log_scale:
        return stds
    lows = np.minimum(stds, means * 0.9)
    return np.vstack([lows, stds])


def get_series(summary, problem, algo, case_type, metric):
    pts = []
    for (p, a, n, c), st in summary.items():
        if p == problem and a == algo and c == case_type:
            pts.append((n, st[f"{metric}_mean"], st[f"{metric}_std"]))
    pts.sort(key=lambda t: t[0])
    if not pts:
        return np.array([]), np.array([]), np.array([])
    xs, ms, ss = zip(*pts)
    return np.array(xs, dtype=float), np.array(ms, dtype=float), np.array(ss, dtype=float)


def plot_individual(summary, fit_rows):
    for (problem, algo), (fn, tex, fit_case) in THEORY.items():
        is_exp = algo == "brute_force"
        fig, axes = plt.subplots(1, 2, figsize=(13, 5))

        for ax, metric, ylabel, title_suffix in [
            (axes[0], "time", "Thời gian thực thi (ms)", "Thời gian thực thi"),
            (axes[1], "ops", "Số phép so sánh ký tự", "Số phép toán cơ bản"),
        ]:
            for case_type in ("random", "same", "diff"):
                xs, ms, ss = get_series(summary, problem, algo, case_type, metric)
                if len(xs) == 0:
                    continue
                if is_exp:
                    mask = ms > 0
                    xs, ms, ss = xs[mask], ms[mask], ss[mask]
                if len(xs) == 0:
                    continue
                style = CASE_STYLE[case_type]
                ax.errorbar(
                    xs, ms, yerr=safe_yerr(ms, ss, is_exp),
                    label=style["label"], color=style["color"],
                    marker=style["marker"], markersize=5, capsize=3,
                    linewidth=1.6, linestyle="-",
                )

            fxs, fms, _ = get_series(summary, problem, algo, fit_case, metric)
            c = fit_constant(fxs, fms, fn)
            if c > 0 and len(fxs) > 0:
                grid = np.linspace(fxs.min(), fxs.max(), 200)
                theory_y = np.array([c * fn(x) for x in grid], dtype=float)
                ax.plot(
                    grid, theory_y,
                    linestyle="--", color="#111111", linewidth=1.8,
                    label=f"Lý thuyết: ${tex}$ (c={c:.2e}, {fit_case})",
                )
                fit_rows.append([problem, algo, metric, fit_case, tex, f"{c:.8e}"])

            if is_exp:
                ax.set_yscale("log")
            ax.set_title(title_suffix)
            ax.set_xlabel("Kích thước chuỗi (m = n)")
            ax.set_ylabel(ylabel)
            ax.grid(True, which="both", linestyle=":", alpha=0.55)
            ax.legend(fontsize=8.5)

        fig.suptitle(
            f"{PROBLEM_LABELS[problem]} — {ALGO_LABELS[algo]}",
            fontsize=13, fontweight="bold",
        )
        fig.tight_layout(rect=[0, 0, 1, 0.94])
        fig.savefig(PLOTS_DIR / f"{problem}_{algo}.png", dpi=200)
        plt.close(fig)


def plot_comparison(summary, items, title, filename, log_xy=True):
    fig, axes = plt.subplots(1, 2, figsize=(13.5, 5.2))
    palette = [
        "#d62728", "#ff7f0e", "#1f77b4", "#2ca02c",
        "#9467bd", "#8c564b", "#e377c2", "#17becf",
    ]
    markers = ["o", "s", "^", "D", "v", "P", "X", "*"]

    for ax, metric, ylabel, sub_title in [
        (axes[0], "time", "Thời gian thực thi (ms)", "Thời gian thực thi (ngẫu nhiên)"),
        (axes[1], "ops", "Số phép so sánh ký tự", "Số phép toán cơ bản (ngẫu nhiên)"),
    ]:
        for idx, (problem, algo, label) in enumerate(items):
            xs, ms, ss = get_series(summary, problem, algo, "random", metric)
            if log_xy:
                mask = (xs > 0) & (ms > 0)
                xs, ms, ss = xs[mask], ms[mask], ss[mask]
            if len(xs) == 0:
                continue
            ax.errorbar(
                xs, ms, yerr=safe_yerr(ms, ss, log_xy),
                label=label, color=palette[idx % len(palette)],
                marker=markers[idx % len(markers)], markersize=5,
                capsize=2.5, linewidth=1.6,
            )

        if log_xy:
            ax.set_xscale("log")
            ax.set_yscale("log")
        ax.set_title(sub_title)
        ax.set_xlabel("Kích thước chuỗi (m = n)")
        ax.set_ylabel(ylabel)
        ax.grid(True, which="both", linestyle=":", alpha=0.55)
        ax.legend(fontsize=8)

    fig.suptitle(title, fontsize=13, fontweight="bold")
    fig.tight_layout(rect=[0, 0, 1, 0.94])
    fig.savefig(PLOTS_DIR / filename, dpi=200)
    plt.close(fig)


def main():
    if not RAW_CSV.exists():
        raise FileNotFoundError(f"Không tìm thấy {RAW_CSV}. Hãy chạy benchmark.exe trước.")

    PLOTS_DIR.mkdir(parents=True, exist_ok=True)
    grouped = load_raw_data(RAW_CSV)
    summary = build_summary(grouped)

    fit_rows = []
    plot_individual(summary, fit_rows)

    with FIT_CSV.open("w", encoding="utf-8", newline="") as f:
        w = csv.writer(f)
        w.writerow(["problem", "algorithm", "metric", "fit_case", "formula", "constant_c"])
        w.writerows(fit_rows)

    lcs_items = [("LCS", a, f"LCS - {ALGO_LABELS[a]}") for a in ("brute_force", "top_down", "bottom_up", "space_opt")]
    edit_items = [("Edit", a, f"Edit - {ALGO_LABELS[a]}") for a in ("brute_force", "top_down", "bottom_up", "space_opt")]
    dp_items = [
        ("LCS", a, f"LCS - {ALGO_LABELS[a]}") for a in ("top_down", "bottom_up", "space_opt")
    ] + [
        ("Edit", a, f"Edit - {ALGO_LABELS[a]}") for a in ("top_down", "bottom_up", "space_opt")
    ]

    plot_comparison(summary, lcs_items, "So sánh các giải thuật LCS (thang log-log)", "compare_LCS.png", log_xy=True)
    plot_comparison(summary, edit_items, "So sánh các giải thuật Levenshtein (thang log-log)", "compare_Edit.png", log_xy=True)
    plot_comparison(summary, lcs_items + edit_items, "So sánh tất cả giải thuật Đề 9 (thang log-log)", "compare_all_algorithms.png", log_xy=True)
    plot_comparison(summary, dp_items, "So sánh chi tiết nhóm Quy hoạch động (thang tuyến tính)", "compare_DP_linear.png", log_xy=False)

    print(f"[DONE] Đã lưu 12 đồ thị vào {PLOTS_DIR}/")
    print(f"[DONE] Đã lưu bảng thống kê (TB & SD) vào {SUMMARY_CSV}")
    print(f"[DONE] Đã lưu hằng số khớp lý thuyết vào {FIT_CSV}")


if __name__ == "__main__":
    main()