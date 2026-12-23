#!/usr/bin/env python3
"""
NVXK KHKT 2026-2027 Statistical Analysis & Roofline Plotter
Computes Median, Q1, Q3, IQR, P95, CV% (N>=30), Mann-Whitney U tests,
and generates publication-ready Roofline plots (B&W for PL IV + Color for Poster).

Usage:
    python analyze_roofline_khkt.py --demo --out-dir ./khkt_plots
    python analyze_roofline_khkt.py --csv results/archive/i7-7700-v5/nvxk_vs_openblas.csv --out-dir ./khkt_plots
    python analyze_roofline_khkt.py --compare-csv ram_sweep.csv --group-col budget --group-a 256KiB --group-b 512KiB --value-col gflops
"""

import argparse
import csv
import math
from collections import defaultdict
from pathlib import Path
from typing import Dict, List, Tuple

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
import numpy as np

try:
    from scipy.stats import mannwhitneyu as _scipy_mwu
except ImportError:
    _scipy_mwu = None


def mann_whitney_u_test(x: List[float], y: List[float]) -> Tuple[float, float]:
    """Two-sided Mann-Whitney U test (uses scipy if available, else exact normal approx with tie correction)."""
    if _scipy_mwu is not None:
        res = _scipy_mwu(x, y, alternative="two-sided")
        return float(res.statistic), float(res.pvalue)

    n1, n2 = len(x), len(y)
    if n1 == 0 or n2 == 0:
        return float("nan"), float("nan")

    combined = [(v, 0) for v in x] + [(v, 1) for v in y]
    combined.sort(key=lambda t: t[0])

    ranks = [0.0] * (n1 + n2)
    tie_sum = 0.0
    i = 0
    while i < len(combined):
        j = i
        while j < len(combined) and combined[j][0] == combined[i][0]:
            j += 1
        avg_rank = 0.5 * (i + 1 + j)
        for k in range(i, j):
            ranks[k] = avg_rank
        t = j - i
        if t > 1:
            tie_sum += t * (t * t - 1)
        i = j

    r1 = sum(ranks[idx] for idx, (_, grp) in enumerate(combined) if grp == 0)
    u1 = r1 - n1 * (n1 + 1) / 2.0
    u2 = n1 * n2 - u1
    u_stat = min(u1, u2)

    n_tot = n1 + n2
    mu = n1 * n2 / 2.0
    var = (n1 * n2 / 12.0) * ((n_tot + 1.0) - tie_sum / (n_tot * (n_tot - 1.0)))
    if var <= 0:
        return u_stat, 1.0
    z = (abs(u1 - mu) - 0.5) / math.sqrt(var)
    p_val = math.erfc(max(z, 0.0) / math.sqrt(2.0))
    return u_stat, min(max(p_val, 0.0), 1.0)


def compute_stats(values: List[float]) -> Dict[str, float]:
    arr = np.asarray(values, dtype=float)
    q1, med, q3, p95 = np.percentile(arr, [25, 50, 75, 95])
    mean = float(np.mean(arr))
    std = float(np.std(arr, ddof=1)) if len(arr) > 1 else 0.0
    cv_pct = (std / mean * 100.0) if mean != 0 else 0.0
    return {
        "n": int(len(arr)),
        "median": float(med),
        "q1": float(q1),
        "q3": float(q3),
        "iqr": float(q3 - q1),
        "p95": float(p95),
        "mean": mean,
        "std": std,
        "cv_pct": cv_pct,
    }


def summarize_csv(csv_path: Path, out_dir: Path, group_cols: List[str], value_col: str) -> None:
    groups: Dict[Tuple[str, ...], List[float]] = defaultdict(list)
    with csv_path.open("r", encoding="utf-8-sig", newline="") as f:
        reader = csv.DictReader(f)
        if reader.fieldnames is None:
            raise ValueError(f"Empty CSV: {csv_path}")
        vcol = value_col
        if vcol not in reader.fieldnames:
            for cand in ["gflops", "GFLOPS", "nvxk_gflops", "median_gflops", "time_ms", "median_ms"]:
                if cand in reader.fieldnames:
                    vcol = cand
                    break
        gcols = [c for c in group_cols if c in reader.fieldnames]
        if not gcols:
            gcols = [reader.fieldnames[0]]

        for row in reader:
            try:
                val = float(row[vcol])
            except (ValueError, KeyError, TypeError):
                continue
            key = tuple(row.get(c, "").strip() for c in gcols)
            groups[key].append(val)

    md_lines = [
        f"# Statistical Summary: {csv_path.name} (`{vcol}`)",
        "",
        "| " + " | ".join(gcols) + " | N | Median | Q1 | Q3 | IQR | P95 | CV (%) |",
        "| " + " | ".join(["---"] * len(gcols)) + " | ---: | ---: | ---: | ---: | ---: | ---: | ---: |",
    ]
    csv_out = out_dir / f"stats_{csv_path.stem}.csv"
    with csv_out.open("w", encoding="utf-8", newline="") as f:
        writer = csv.writer(f)
        writer.writerow(gcols + ["N", "Median", "Q1", "Q3", "IQR", "P95", "CV_pct"])
        for key, vals in sorted(groups.items()):
            s = compute_stats(vals)
            writer.writerow(list(key) + [
                s["n"], f"{s['median']:.3f}", f"{s['q1']:.3f}", f"{s['q3']:.3f}",
                f"{s['iqr']:.3f}", f"{s['p95']:.3f}", f"{s['cv_pct']:.2f}"
            ])
            md_lines.append(
                "| " + " | ".join(key) +
                f" | {s['n']} | {s['median']:.2f} | {s['q1']:.2f} | {s['q3']:.2f}"
                f" | {s['iqr']:.2f} | {s['p95']:.2f} | {s['cv_pct']:.2f}% |"
            )

    md_out = out_dir / f"stats_{csv_path.stem}.md"
    md_out.write_text("\n".join(md_lines) + "\n", encoding="utf-8")
    print(f"[OK] Wrote {md_out} and {csv_out}")


def plot_roofline_i7_7700(points: List[Dict], out_path: Path, grayscale: bool = False) -> None:
    """
    Generates a clean, publication-grade Roofline model (Williams et al., 2009)
    for Intel Core i7-7700 (4C/8T, Kaby Lake, AVX2+FMA, DDR4-2400).
    """
    plt.rcParams.update({
        "font.family": "serif" if grayscale else "sans-serif",
        "font.size": 10,
        "axes.linewidth": 1.0,
    })

    # Intel Core i7-7700 architectural ceilings (4C @ 4.0 GHz all-core turbo)
    peak_fp32_4t = 512.0   # 4 cores * 4.0 GHz * 2 FMA units * 8 f32 * 2 FLOP/FMA
    peak_fp64_4t = 256.0   # 4 cores * 4.0 GHz * 2 FMA units * 4 f64 * 2 FLOP/FMA
    bw_dram_peak = 38.4    # Dual-channel DDR4-2400 theoretical peak (GB/s)
    bw_dram_1t   = 24.0    # Measured 1T sustained DRAM bandwidth (~22-26 GB/s)
    bw_l3_4t     = 110.0   # Representative L3 aggregate ceiling (GB/s)

    ai = np.logspace(-2, 2.7, 500)
    roof_fp32_dram = np.minimum(peak_fp32_4t, bw_dram_peak * ai)
    roof_fp64_dram = np.minimum(peak_fp64_4t, bw_dram_peak * ai)
    roof_fp32_l3   = np.minimum(peak_fp32_4t, bw_l3_4t * ai)
    roof_1t_dram   = np.minimum(peak_fp32_4t / 4.0, bw_dram_1t * ai)

    fig, ax = plt.subplots(figsize=(8.8, 5.5), dpi=300)

    if grayscale:
        c_fp32, c_fp64, c_l3, c_1t = "#111111", "#444444", "#777777", "#888888"
        cat_styles = {
            "GEMM_FP32": ("o", "#111111", "white"),
            "GEMM_FP64": ("s", "#333333", "#cccccc"),
            "ThinM":     ("^", "#111111", "#111111"),
            "Vec_MEM":   ("D", "#555555", "white"),
        }
    else:
        c_fp32, c_fp64, c_l3, c_1t = "#0B3954", "#2B6CB0", "#718096", "#A0AEC0"
        cat_styles = {
            "GEMM_FP32": ("o", "#D9480F", "#D9480F"),
            "GEMM_FP64": ("s", "#1971C2", "#1971C2"),
            "ThinM":     ("^", "#2F9E44", "#2F9E44"),
            "Vec_MEM":   ("D", "#7048E8", "#7048E8"),
        }

    ax.loglog(ai, roof_fp32_dram, color=c_fp32, lw=2.2, label="FP32 Peak (512 GF/s) / DDR4-2400 (38.4 GB/s)")
    ax.loglog(ai, roof_fp64_dram, color=c_fp64, lw=1.7, ls="--", label="FP64 Peak (256 GF/s) / DDR4-2400")
    ax.loglog(ai, roof_fp32_l3,   color=c_l3,   lw=1.3, ls=":",  label="L3 Cache Ceiling (~110 GB/s)")
    ax.loglog(ai, roof_1t_dram,   color=c_1t,   lw=1.2, ls="-.", label="1T DRAM Ceiling (~24 GB/s)")

    # Ridge point annotation placed cleanly above the FP32 ceiling
    ridge_ai = peak_fp32_4t / bw_dram_peak  # 13.33 FLOP/B
    ax.axvline(ridge_ai, color="#888888", lw=0.9, ls=":")
    ax.annotate(
        f"Ridge Point ({ridge_ai:.1f} FLOP/B)",
        xy=(ridge_ai, peak_fp32_4t),
        xytext=(ridge_ai * 1.15, 640),
        fontsize=8.5,
        color="#222222",
        bbox=dict(boxstyle="round,pad=0.2", fc="white", ec="none", alpha=0.85),
        arrowprops=dict(arrowstyle="->", color="#666666", lw=0.7),
    )

    plotted_cats = set()
    for pt in points:
        cat = pt.get("category", "GEMM_FP32")
        marker, edge, face = cat_styles.get(cat, ("o", "#111111", "#111111"))
        lbl = cat.replace("_", " ") if cat not in plotted_cats else None
        plotted_cats.add(cat)
        ax.scatter(
            pt["ai"], pt["gflops"],
            marker=marker, s=70, edgecolor=edge, facecolor=face, linewidth=1.3, zorder=5, label=lbl
        )
        dx, dy = pt.get("offset", (8, 8))
        ha = pt.get("ha", "left")
        ax.annotate(
            f"{pt['name']}\n({pt['gflops']:.1f} GF/s)",
            xy=(pt["ai"], pt["gflops"]),
            xytext=(dx, dy),
            textcoords="offset points",
            ha=ha,
            fontsize=8.0,
            color="#111111",
            bbox=dict(boxstyle="round,pad=0.18", fc="white", ec="none", alpha=0.88),
            arrowprops=dict(arrowstyle="-", color="#666666", lw=0.65) if (abs(dx) > 14 or abs(dy) > 14) else None,
            zorder=6,
        )

    ax.set_xlim(0.045, 420)
    ax.set_ylim(0.8, 1050)
    ax.set_xlabel("Arithmetic Intensity (FLOP / Byte)", fontweight="bold")
    ax.set_ylabel("Attained Performance (GFLOP/s)", fontweight="bold")
    ax.set_title("Roofline Model — Intel Core i7-7700 (4C/8T, AVX2+FMA, DDR4-2400)", fontweight="bold", pad=10)
    ax.grid(True, which="major", ls="-", alpha=0.35)
    ax.grid(True, which="minor", ls=":", alpha=0.18)
    ax.legend(loc="lower right", fontsize=8.0, frameon=True, framealpha=0.95, ncol=1)

    fig.tight_layout()
    fig.savefig(out_path, dpi=300)
    plt.close(fig)
    print(f"[OK] Saved Roofline chart: {out_path}")


def default_i7_7700_demo_points() -> List[Dict]:
    """
    Illustrative NVXK kernels on Intel Core i7-7700 (replace with fresh N=30 CSV values).
    AI formula for GEMM(M,N,K) FP32 (4B): 2*M*N*K / (4*(M*K + K*N + 2*M*N))
    """
    return [
        {"name": "vec_add (N=8M)",    "ai": 0.083, "gflops": 2.0,   "category": "Vec_MEM",   "offset": (10, -14), "ha": "left"},
        {"name": "dot (N=8M, 1T)",    "ai": 0.25,  "gflops": 6.0,   "category": "Vec_MEM",   "offset": (10, -14), "ha": "left"},
        {"name": "Thin-M 4x1024^2",   "ai": 1.98,  "gflops": 22.7,  "category": "ThinM",     "offset": (12, -26), "ha": "left"},
        {"name": "SGEMM 512^3 (4T)",  "ai": 64.0,  "gflops": 196.9, "category": "GEMM_FP32", "offset": (-14, 22), "ha": "right"},
        {"name": "SGEMM 1024^3 (4T)", "ai": 128.0, "gflops": 178.3, "category": "GEMM_FP32", "offset": (8, 22),   "ha": "center"},
        {"name": "DGEMM 1024^3 (4T)", "ai": 64.0,  "gflops": 86.5,  "category": "GEMM_FP64", "offset": (-14, -22),"ha": "right"},
    ]


def main() -> None:
    parser = argparse.ArgumentParser(description="NVXK KHKT Statistical & Roofline Analyzer")
    parser.add_argument("--csv", type=Path, help="Benchmark CSV to compute Median/IQR/P95/CV%")
    parser.add_argument("--group-cols", nargs="+", default=["shape", "dtype", "threads", "impl"],
                        help="Grouping columns for summary table")
    parser.add_argument("--value-col", default="gflops", help="Numeric metric column")
    parser.add_argument("--compare-csv", type=Path, help="CSV for Mann-Whitney U two-group test")
    parser.add_argument("--group-col", default="budget", help="Column holding the two groups")
    parser.add_argument("--group-a", default="256KiB", help="First group label")
    parser.add_argument("--group-b", default="512KiB", help="Second group label")
    parser.add_argument("--roofline-csv", type=Path, help="CSV with columns: name,ai,gflops,category")
    parser.add_argument("--demo", action="store_true", help="Generate Roofline plots from baseline i7-7700 points")
    parser.add_argument("--out-dir", type=Path, default=Path("./khkt_analysis_out"), help="Output directory")
    args = parser.parse_args()

    args.out_dir.mkdir(parents=True, exist_ok=True)

    if args.csv and args.csv.exists():
        summarize_csv(args.csv, args.out_dir, args.group_cols, args.value_col)

    if args.compare_csv and args.compare_csv.exists():
        xa, xb = [], []
        with args.compare_csv.open("r", encoding="utf-8-sig", newline="") as f:
            for row in csv.DictReader(f):
                g = row.get(args.group_col, "").strip()
                try:
                    v = float(row[args.value_col])
                except (ValueError, KeyError):
                    continue
                if g == args.group_a:
                    xa.append(v)
                elif g == args.group_b:
                    xb.append(v)
        u_stat, p_val = mann_whitney_u_test(xa, xb)
        sa, sb = compute_stats(xa), compute_stats(xb)
        print(f"[Mann-Whitney U] {args.group_a} (Med={sa['median']:.2f}, IQR={sa['iqr']:.2f}, N={sa['n']}) "
              f"vs {args.group_b} (Med={sb['median']:.2f}, IQR={sb['iqr']:.2f}, N={sb['n']}): "
              f"U={u_stat:.1f}, p={p_val:.4g}")

    points = None
    if args.roofline_csv and args.roofline_csv.exists():
        points = []
        with args.roofline_csv.open("r", encoding="utf-8-sig", newline="") as f:
            for row in csv.DictReader(f):
                points.append({
                    "name": row["name"].strip(),
                    "ai": float(row["ai"]),
                    "gflops": float(row["gflops"]),
                    "category": row.get("category", "GEMM_FP32").strip(),
                })
    elif args.demo:
        points = default_i7_7700_demo_points()

    if points:
        plot_roofline_i7_7700(points, args.out_dir / "roofline_i7_7700_bw.png", grayscale=True)
        plot_roofline_i7_7700(points, args.out_dir / "roofline_i7_7700_color.png", grayscale=False)


if __name__ == "__main__":
    main()