#!/usr/bin/env python3
"""
Generate publication-quality scaling and scheduling plots from OpenMP DES benchmark CSVs.
"""

import argparse
from pathlib import Path
import numpy as np
import pandas as pd
import matplotlib.pyplot as plt
import matplotlib.ticker as ticker


def configure_style() -> None:
    plt.rcParams.update({
        "font.family": "DejaVu Sans",
        "font.size": 10,
        "axes.titlesize": 11,
        "axes.titleweight": "bold",
        "axes.labelsize": 10,
        "xtick.labelsize": 9,
        "ytick.labelsize": 9,
        "legend.fontsize": 8.5,
        "figure.dpi": 300,
        "savefig.dpi": 300,
        "axes.spines.top": False,
        "axes.spines.right": False,
        "axes.grid": True,
        "grid.linestyle": "--",
        "grid.alpha": 0.35,
    })


def format_target_label(target: int, rank: int) -> str:
    tag = ["Shallow", "Mid", "Deep"][rank] if rank < 3 else f"Target {rank + 1}"
    exp = int(np.floor(np.log10(target)))
    mantissa = target / (10 ** exp)
    return rf"$L = {mantissa:.1f} \times 10^{{{exp}}}$ ({tag})"


def plot_strong_scaling(df: pd.DataFrame, out_path: Path) -> None:
    targets = sorted(df["Target"].unique())
    threads_list = sorted(df[df["Threads"] > 0]["Threads"].unique())

    palette = ["#1f77b4", "#ff7f0e", "#2ca02c", "#d62728"]
    markers = ["o", "s", "^", "D"]

    fig, axes = plt.subplots(1, 3, figsize=(14.5, 4.2))

    # (a) Wall-clock Execution Time
    ax = axes[0]
    for idx, tgt in enumerate(targets):
        sub = df[(df["Target"] == tgt) & (df["Threads"] > 0)].sort_values("Threads")
        t_seq = df[(df["Target"] == tgt) & (df["Threads"] == 0)]["Mean"].values[0]
        color = palette[idx % len(palette)]
        marker = markers[idx % len(markers)]
        label = format_target_label(tgt, idx)

        ax.errorbar(
            sub["Threads"], sub["Mean"], yerr=sub["StDev"],
            color=color, marker=marker, linewidth=1.8, markersize=5.5,
            capsize=3, label=label
        )
        ax.axhline(t_seq, color=color, linestyle=":", alpha=0.55, linewidth=1.1)

    ax.axvline(10, color="#555555", linestyle="--", alpha=0.6, linewidth=1.0)
    ax.text(10.4, 38, "10 Phys.\nCores", fontsize=8, color="#444444")
    ax.set_xscale("log", base=2)
    ax.set_yscale("log")
    ax.set_xticks(threads_list)
    ax.get_xaxis().set_major_formatter(ticker.ScalarFormatter())
    ax.yaxis.set_major_formatter(ticker.ScalarFormatter())
    ax.set_yticks([0.5, 1, 2, 5, 10, 20, 40, 70])
    ax.set_xlabel("Number of Threads ($p$)")
    ax.set_ylabel("Mean Wall-Clock Time $T_p$ [s] (log scale)")
    ax.set_title("(a) Execution Time vs. Thread Count")
    ax.legend(loc="lower left", framealpha=0.92)

    # (b) Strong Scaling Speedup
    ax = axes[1]
    p_ideal = np.linspace(1, 12, 100)
    ax.plot(p_ideal, p_ideal, "k--", linewidth=1.2, alpha=0.65, label="Ideal Linear ($S_p = p$)")
    ax.axvspan(12, max(threads_list) * 1.08, color="#eeeeee", alpha=0.8, label="SMT / Oversubscription ($p > 12$)")

    for idx, tgt in enumerate(targets):
        sub = df[(df["Target"] == tgt) & (df["Threads"] > 0)].sort_values("Threads")
        t_seq = df[(df["Target"] == tgt) & (df["Threads"] == 0)]["Mean"].values[0]
        speedup = t_seq / sub["Mean"]
        ax.plot(
            sub["Threads"], speedup,
            color=palette[idx % len(palette)], marker=markers[idx % len(markers)],
            linewidth=1.8, markersize=5.5, label=format_target_label(tgt, idx)
        )

    ax.axvline(2, color="#888888", linestyle=":", alpha=0.7)
    ax.axvline(10, color="#555555", linestyle="--", alpha=0.6)
    ax.text(2.15, 0.7, "2 P-cores", fontsize=7.5, color="#555555")
    ax.text(10.3, 0.7, "10 Cores", fontsize=7.5, color="#444444")
    ax.set_xscale("log", base=2)
    ax.set_xticks(threads_list)
    ax.get_xaxis().set_major_formatter(ticker.ScalarFormatter())
    ax.set_xlim(0.9, max(threads_list) * 1.08)
    ax.set_ylim(0, 10.5)
    ax.set_xlabel("Number of Threads ($p$)")
    ax.set_ylabel(r"Speedup $S_p = T_{\mathrm{seq}} / T_p$")
    ax.set_title("(b) Strong Scaling Speedup")
    ax.legend(loc="upper left", framealpha=0.92, fontsize=8)

    # (c) Parallel Efficiency
    ax = axes[2]
    ax.axhline(100, color="k", linestyle="--", linewidth=1.2, alpha=0.65, label="Ideal Efficiency ($100\\%$)")
    ax.axvspan(12, max(threads_list) * 1.08, color="#eeeeee", alpha=0.8)

    for idx, tgt in enumerate(targets):
        sub = df[(df["Target"] == tgt) & (df["Threads"] > 0)].sort_values("Threads")
        t_seq = df[(df["Target"] == tgt) & (df["Threads"] == 0)]["Mean"].values[0]
        eff = (t_seq / (sub["Mean"] * sub["Threads"])) * 100.0
        ax.plot(
            sub["Threads"], eff,
            color=palette[idx % len(palette)], marker=markers[idx % len(markers)],
            linewidth=1.8, markersize=5.5, label=format_target_label(tgt, idx)
        )

    ax.axvline(10, color="#555555", linestyle="--", alpha=0.6)
    ax.text(10.4, 8, "10 Phys.\nCores", fontsize=8, color="#444444")
    ax.set_xscale("log", base=2)
    ax.set_xticks(threads_list)
    ax.get_xaxis().set_major_formatter(ticker.ScalarFormatter())
    ax.set_xlim(0.9, max(threads_list) * 1.08)
    ax.set_ylim(0, 118)
    ax.set_xlabel("Number of Threads ($p$)")
    ax.set_ylabel(r"Parallel Efficiency $E_p = S_p / p$ [%]")
    ax.set_title("(c) Parallel Efficiency")
    ax.legend(loc="upper right", framealpha=0.92, fontsize=8)

    plt.tight_layout()
    fig.savefig(out_path, dpi=300, bbox_inches="tight")
    plt.close(fig)


def plot_weak_scaling(df: pd.DataFrame, out_path: Path) -> None:
    df = df.sort_values("Threads").copy()
    threads_list = df["Threads"].tolist()
    t_base = df[df["Threads"] == 1]["Mean"].values[0]

    weak_eff = (t_base / df["Mean"]) * 100.0
    scaled_sp = df["Threads"] * (t_base / df["Mean"])
    ceiling = scaled_sp.iloc[-1]

    fig, axes = plt.subplots(1, 2, figsize=(11.2, 4.1))

    # (a) Execution Time vs Scaled Workload
    ax = axes[0]
    ax.errorbar(
        df["Threads"], df["Mean"], yerr=df["StDev"],
        color="#1f77b4", marker="o", linewidth=1.9, markersize=6,
        capsize=3.5, label=r"Measured Time $T_p$ ($L = 400\mathrm{k} \cdot p$)"
    )
    ax.axhline(
        t_base, color="#2ca02c", linestyle="--", linewidth=1.4,
        label=rf"Ideal Constant Time ($T_1 = {t_base:.3f}\mathrm{{s}}$)"
    )
    ax.axvspan(12, max(threads_list) * 1.08, color="#eeeeee", alpha=0.8, label="SMT / Oversubscription ($p > 12$)")
    ax.axvline(10, color="#555555", linestyle=":", linewidth=1.1)
    ax.text(10.3, 7.6, "10 Phys.\nCores", fontsize=8, color="#444444")

    ax.set_xscale("log", base=2)
    ax.set_xticks(threads_list)
    ax.get_xaxis().set_major_formatter(ticker.ScalarFormatter())
    ax.set_xlim(0.9, max(threads_list) * 1.08)
    ax.set_ylim(0, max(df["Mean"]) * 1.15)
    ax.set_xlabel(r"Number of Threads ($p$) & Scaled Depth ($400{,}000 \cdot p$)")
    ax.set_ylabel("Mean Wall-Clock Time $T_p$ [s]")
    ax.set_title("(a) Weak Scaling Execution Time")
    ax.legend(loc="upper left", framealpha=0.92, fontsize=8.2)

    # (b) Weak Efficiency & Gustafson Scaled Speedup
    ax = axes[1]
    ax2 = ax.twinx()
    ax2.spines["top"].set_visible(False)
    ax2.grid(False)

    l1 = ax.plot(
        df["Threads"], weak_eff, color="#d62728", marker="s",
        linewidth=1.9, markersize=6, label=r"Weak Efficiency $E_w = T_1 / T_p$ [%]"
    )
    l2 = ax2.plot(
        df["Threads"], scaled_sp, color="#9467bd", marker="^",
        linewidth=1.9, markersize=6, label=r"Scaled Speedup $S_w = p \cdot (T_1 / T_p)$"
    )
    ax2.axhline(ceiling, color="#9467bd", linestyle=":", alpha=0.6, linewidth=1.1)
    ax2.text(1.05, ceiling + 0.28, f"Compute Ceiling (~{ceiling:.1f}x P-core)", fontsize=7.8, color="#6a3d9a")

    ax.axvline(10, color="#555555", linestyle=":", linewidth=1.1)
    ax.set_xscale("log", base=2)
    ax.set_xticks(threads_list)
    ax.get_xaxis().set_major_formatter(ticker.ScalarFormatter())
    ax.set_xlim(0.9, max(threads_list) * 1.08)
    ax.set_ylim(0, 115)
    ax2.set_ylim(0, 9.0)
    ax.set_xlabel("Number of Threads ($p$)")
    ax.set_ylabel("Weak Scaling Efficiency [%]", color="#d62728")
    ax2.set_ylabel("Gustafson Scaled Speedup", color="#9467bd")
    ax.set_title("(b) Weak Efficiency & Scaled Speedup Ceiling")

    lines = l1 + l2
    ax.legend(lines, [l.get_label() for l in lines], loc="center left", framealpha=0.92, fontsize=8.2)

    plt.tight_layout()
    fig.savefig(out_path, dpi=300, bbox_inches="tight")
    plt.close(fig)


def plot_scheduling(df: pd.DataFrame, out_path: Path) -> None:
    sched_order = [
        "Static_Default", "Guided_1000", "Static_10000",
        "Dynamic_1000", "Static_1000", "Dynamic_10000"
    ]
    sched_labels = [
        "Static\n(Default)", "Guided\n(1,000)", "Static\n(10,000)",
        "Dynamic\n(1,000)", "Static\n(1,000)", "Dynamic\n(10,000)"
    ]
    bar_colors = ["#d62728", "#ff7f0e", "#1f77b4", "#2ca02c", "#17becf", "#2b5c8f"]

    targets = sorted(df["Target"].unique())
    fig, axes = plt.subplots(1, len(targets), figsize=(11.5, 4.1))
    if len(targets) == 1:
        axes = [axes]

    panel_titles = [
        r"(a) Shallow / Early-Exit Target ($L = 1.0 \times 10^6$, $p = 10$)",
        r"(b) Deep / Near-Worst-Case Target ($L = 1.4 \times 10^7$, $p = 10$)"
    ]

    for idx, tgt in enumerate(targets):
        ax = axes[idx]
        sub = df[df["Target"] == tgt].set_index("Schedule").loc[sched_order]
        x = np.arange(len(sched_order))
        ylim_max = max(sub["Mean"] + sub["StDev"]) * 1.16

        bars = ax.bar(
            x, sub["Mean"], yerr=sub["StDev"], capsize=3.5, width=0.58,
            color=bar_colors, edgecolor="#222222", linewidth=0.7, alpha=0.9
        )
        for bar, val in zip(bars, sub["Mean"]):
            ax.text(
                bar.get_x() + bar.get_width() / 2, val + ylim_max * 0.025,
                f"{val:.2f}s", ha="center", va="bottom", fontsize=8.2, fontweight="bold"
            )

        ax.set_xticks(x)
        ax.set_xticklabels(sched_labels, fontsize=8.3)
        ax.set_ylim(0, ylim_max)
        ax.set_ylabel("Mean Wall-Clock Time [s]")
        title = panel_titles[idx] if idx < len(panel_titles) else f"Target = {tgt}"
        ax.set_title(title)

    plt.tight_layout()
    fig.savefig(out_path, dpi=300, bbox_inches="tight")
    plt.close(fig)


def main() -> None:
    parser = argparse.ArgumentParser(description="Plot OpenMP DES cracker benchmark results.")
    parser.add_argument("--strong", type=Path, default=Path("strong_scaling_results.csv"), help="Strong scaling CSV path")
    parser.add_argument("--weak", type=Path, default=Path("weak_scaling_results.csv"), help="Weak scaling CSV path")
    parser.add_argument("--sched", type=Path, default=Path("scheduling_results.csv"), help="Scheduling CSV path")
    parser.add_argument("--outdir", type=Path, default=Path("plots"), help="Directory to save generated figures")
    args = parser.parse_args()

    configure_style()
    args.outdir.mkdir(parents=True, exist_ok=True)

    df_strong = pd.read_csv(args.strong)
    df_weak = pd.read_csv(args.weak)
    df_sched = pd.read_csv(args.sched)

    plot_strong_scaling(df_strong, args.outdir / "strong_scaling.png")
    plot_weak_scaling(df_weak, args.outdir / "weak_scaling.png")
    plot_scheduling(df_sched, args.outdir / "scheduling_comparison.png")
    print(f"Saved plots to {args.outdir.resolve()}")


if __name__ == "__main__":
    main()