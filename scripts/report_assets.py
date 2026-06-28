#!/usr/bin/env python3
"""Create report figures from the validated official summary."""

from __future__ import annotations

import csv
from pathlib import Path

import matplotlib.pyplot as plt
from matplotlib.patches import FancyArrowPatch, FancyBboxPatch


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


def environment_flow() -> None:
    fig, ax = plt.subplots(figsize=(12, 5.2))
    ax.set_xlim(0, 12)
    ax.set_ylim(0, 6)
    ax.axis("off")

    def box(x: float, y: float, width: float, height: float, text: str, color: str) -> None:
        patch = FancyBboxPatch(
            (x, y), width, height, boxstyle="round,pad=0.08", facecolor=color,
            edgecolor="#333333", linewidth=1.2,
        )
        ax.add_patch(patch)
        ax.text(x + width / 2, y + height / 2, text, ha="center", va="center", fontsize=10)

    def arrow(x1: float, y1: float, x2: float, y2: float) -> None:
        ax.add_patch(FancyArrowPatch((x1, y1), (x2, y2), arrowstyle="-|>", mutation_scale=14,
                                     color="#555555", linewidth=1.3))

    box(4.2, 4.8, 3.6, 0.8, "Frozen C++17 source\nrevision 2139dc4", "#D9EAF7")
    positions = [(0.5, "Native Windows\nMSYS2 GCC 16.1", "windows"),
                 (4.4, "Ubuntu on WSL2\nGCC 13.3", "wsl2"),
                 (8.3, "Docker Ubuntu 24.04\nGCC 13.3", "docker")]
    for x, label, env in positions:
        box(x, 2.8, 3.2, 1.0, label, COLORS[env] + "55")
        arrow(6.0, 4.8, x + 1.6, 3.8)
        box(x + 0.3, 1.4, 2.6, 0.7, "260 official rows\n+ checksums", "#F2F2F2")
        arrow(x + 1.6, 2.8, x + 1.6, 2.1)
        arrow(x + 1.6, 1.4, 6.0, 0.9)
    box(4.2, 0.2, 3.6, 0.7, "Validation → medians → charts → Word report", "#FFF2CC")
    ax.set_title("Three-environment measurement and reporting flow", fontsize=14, fontweight="bold")
    save("environment-flow.png")


def optimization_map() -> None:
    fig, ax = plt.subplots(figsize=(12, 6.3))
    ax.axis("off")
    headers = ["Workload", "Baseline bottleneck", "Applied optimization", "Measured O3 benefit"]
    x_positions = [0.02, 0.22, 0.49, 0.78]
    widths = [0.17, 0.24, 0.26, 0.20]
    for x, width, header in zip(x_positions, widths, headers):
        ax.add_patch(FancyBboxPatch((x, 0.86), width, 0.1, boxstyle="round,pad=0.01",
                                    transform=ax.transAxes, facecolor="#D9EAF7", edgecolor="#555555"))
        ax.text(x + width / 2, 0.91, header, transform=ax.transAxes, ha="center", va="center",
                fontsize=10, fontweight="bold")

    rows = [
        ("CPU", "Too many divisor tests", "Test only 6k ± 1 candidates", "2.37×–3.12×"),
        ("Memory", "Column-major access", "Row-major cache locality", "27.85×–46.83×"),
        ("File I/O", "One record per operation", "Reusable 1 MiB chunks", "2.37×–5.17×"),
        ("Mixed", "Growth, copies, linear search", "Reserve, reuse, binary search", "1.18×–1.93×"),
    ]
    y_values = [0.68, 0.49, 0.30, 0.11]
    for y, row in zip(y_values, rows):
        for x, width, value in zip(x_positions, widths, row):
            ax.add_patch(FancyBboxPatch((x, y), width, 0.13, boxstyle="round,pad=0.01",
                                        transform=ax.transAxes, facecolor="#F8F8F8", edgecolor="#999999"))
            ax.text(x + width / 2, y + 0.065, value, transform=ax.transAxes, ha="center", va="center",
                    fontsize=9, wrap=True)
    ax.set_title("Profiling-led optimization map", fontsize=14, fontweight="bold")
    save("optimization-map.png")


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
    environment_flow()
    optimization_map()
    environment_comparison(rows)
    optimization_speedups(rows)
    parallel_speedups(rows)
    screenshot_placeholder()
    print(f"Wrote report figures to {OUTPUT}")


if __name__ == "__main__":
    main()
