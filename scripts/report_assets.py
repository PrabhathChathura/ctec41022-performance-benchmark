#!/usr/bin/env python3
"""Create report figures from the validated official summary."""

from __future__ import annotations

import csv
from pathlib import Path

import matplotlib.pyplot as plt
from matplotlib.patches import FancyBboxPatch


ROOT = Path(__file__).resolve().parents[1]
SUMMARY = ROOT / "results/processed/official-combined/summary.csv"
OUTPUT = ROOT / "report/figures"
ENVIRONMENTS = ["windows", "wsl2", "docker"]
ENV_LABELS = {"windows": "Native Windows", "wsl2": "Ubuntu on WSL2", "docker": "Docker (Ubuntu)"}
COLORS = {"windows": "#4472C4", "wsl2": "#70AD47", "docker": "#ED7D31"}


def load_rows() -> list[dict[str, str]]:
    with SUMMARY.open(newline="", encoding="utf-8") as handle:
        return list(csv.DictReader(handle))


def select(rows: list[dict[str, str]], **wanted: str) -> dict[str, str]:
    matches = [row for row in rows if all(row[key] == value for key, value in wanted.items())]
    if len(matches) != 1:
        raise ValueError(f"expected one summary row for {wanted}, found {len(matches)}")
    return matches[0]


def save(name: str) -> None:
    plt.tight_layout()
    plt.savefig(OUTPUT / name, dpi=180, bbox_inches="tight")
    plt.close()


def environment_comparison(rows: list[dict[str, str]]) -> None:
    workloads = ["cpu", "memory", "io", "mixed"]
    x = list(range(len(workloads)))
    width = 0.24
    fig, ax = plt.subplots(figsize=(10.5, 5.8))
    for offset, env in enumerate(ENVIRONMENTS):
        values = [float(select(rows, environment=env, workload=workload, implementation="optimized",
                               optimization_level="O3", threads="1")["median_seconds"])
                  for workload in workloads]
        ax.bar([value + (offset - 1) * width for value in x], values, width, label=ENV_LABELS[env],
               color=COLORS[env])
    ax.set_yscale("log")
    ax.set_xticks(x, [name.upper() if name == "cpu" else name.title() for name in workloads])
    ax.set_ylabel("Median wall time (seconds, log scale)")
    ax.set_title("O3 optimized single-thread performance")
    ax.grid(axis="y", alpha=0.25, which="both")
    ax.legend()
    save("environment-comparison.png")


def optimization_speedups(rows: list[dict[str, str]]) -> None:
    workloads = ["cpu", "memory", "io", "mixed"]
    x = list(range(len(workloads)))
    width = 0.24
    fig, ax = plt.subplots(figsize=(10.5, 5.8))
    for offset, env in enumerate(ENVIRONMENTS):
        values = []
        for workload in workloads:
            baseline = float(select(rows, environment=env, workload=workload, implementation="baseline",
                                    optimization_level="O3", threads="1")["median_seconds"])
            optimized = float(select(rows, environment=env, workload=workload, implementation="optimized",
                                     optimization_level="O3", threads="1")["median_seconds"])
            values.append(baseline / optimized)
        ax.bar([value + (offset - 1) * width for value in x], values, width, label=ENV_LABELS[env],
               color=COLORS[env])
    ax.set_yscale("log")
    ax.set_xticks(x, [name.upper() if name == "cpu" else name.title() for name in workloads])
    ax.set_ylabel("Speedup over baseline (×, log scale)")
    ax.set_title("Effect of targeted code optimization at O3")
    ax.axhline(1.0, color="#444444", linewidth=1)
    ax.grid(axis="y", alpha=0.25, which="both")
    ax.legend()
    save("optimization-speedups.png")


def parallel_speedups(rows: list[dict[str, str]]) -> None:
    labels = []
    values = []
    colors = []
    for env in ENVIRONMENTS:
        for workload in ("cpu", "memory"):
            one = float(select(rows, environment=env, workload=workload, implementation="optimized",
                               optimization_level="O3", threads="1")["median_seconds"])
            six = float(select(rows, environment=env, workload=workload, implementation="optimized",
                               optimization_level="O3", threads="6")["median_seconds"])
            labels.append(f"{ENV_LABELS[env]}\n{workload.upper()}")
            values.append(one / six)
            colors.append(COLORS[env])
    fig, ax = plt.subplots(figsize=(11, 5.5))
    bars = ax.bar(range(len(values)), values, color=colors)
    ax.axhline(6.0, linestyle="--", color="#777777", label="Ideal 6×")
    ax.set_xticks(range(len(labels)), labels, rotation=18, ha="right")
    ax.set_ylabel("Six-thread speedup over one thread (×)")
    ax.set_title("OpenMP scaling at O3 with optimized code")
    ax.grid(axis="y", alpha=0.25)
    ax.legend()
    for bar, value in zip(bars, values):
        ax.text(bar.get_x() + bar.get_width() / 2, value + 0.08, f"{value:.2f}×", ha="center", fontsize=9)
    save("parallel-speedups.png")


def screenshot_placeholder() -> None:
    fig, ax = plt.subplots(figsize=(10, 4.5))
    ax.set_xlim(0, 10)
    ax.set_ylim(0, 4.5)
    ax.axis("off")
    border = FancyBboxPatch((0.3, 0.3), 9.4, 3.9, boxstyle="round,pad=0.03",
                            facecolor="#FAFAFA", edgecolor="#777777",
                            linewidth=2, linestyle="--")
    ax.add_patch(border)
    ax.text(5, 2.55, "INSERT SCREENSHOT HERE", ha="center", va="center",
            fontsize=22, fontweight="bold", color="#555555")
    ax.text(5, 1.75, "Run the matching command in SCREENSHOT-GUIDE.md",
            ha="center", va="center", fontsize=12, color="#666666")
    ax.text(5, 1.15, "Delete this box and paste the captured image at the same position",
            ha="center", va="center", fontsize=11, color="#777777")
    save("screenshot-placeholder.png")


def main() -> None:
    OUTPUT.mkdir(parents=True, exist_ok=True)
    rows = load_rows()
    environment_comparison(rows)
    optimization_speedups(rows)
    parallel_speedups(rows)
    screenshot_placeholder()
    print(f"Wrote report figures to {OUTPUT}")


if __name__ == "__main__":
    main()
