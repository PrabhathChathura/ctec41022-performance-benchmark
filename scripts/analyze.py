#!/usr/bin/env python3
"""Validate raw benchmark CSV files and create statistical summaries."""

from __future__ import annotations

import argparse
import csv
import math
import statistics
import sys
from collections import defaultdict
from pathlib import Path


FIELDS = [
    "run_id",
    "timestamp_utc",
    "source_revision",
    "environment",
    "os",
    "compiler",
    "workload",
    "implementation",
    "optimization_level",
    "threads",
    "input_size",
    "seed",
    "repetition",
    "wall_time_seconds",
    "cpu_time_seconds",
    "cpu_utilization_percent",
    "bytes_processed",
    "operation_count",
    "throughput_mib_per_second",
    "checksum",
    "status",
]

GROUP_FIELDS = [
    "environment",
    "workload",
    "implementation",
    "optimization_level",
    "threads",
    "input_size",
]

SUMMARY_FIELDS = GROUP_FIELDS + [
    "successful_runs",
    "median_seconds",
    "mean_seconds",
    "min_seconds",
    "max_seconds",
    "sample_stdev_seconds",
    "coefficient_of_variation_percent",
    "mean_cpu_utilization_percent",
    "mean_throughput_mib_per_second",
    "checksum",
]


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--input", type=Path, required=True, help="Raw CSV file or directory")
    parser.add_argument("--output", type=Path, required=True, help="Processed output directory")
    parser.add_argument(
        "--official",
        action="store_true",
        help="Require at least ten successful rows in every configuration",
    )
    return parser.parse_args()


def csv_files(path: Path) -> list[Path]:
    if path.is_file():
        return [path]
    if not path.is_dir():
        raise ValueError(f"input does not exist: {path}")
    return sorted(path.rglob("*.csv"))


def load_rows(path: Path) -> list[dict[str, str]]:
    rows: list[dict[str, str]] = []
    for csv_path in csv_files(path):
        with csv_path.open(newline="", encoding="utf-8-sig") as handle:
            reader = csv.DictReader(handle)
            if reader.fieldnames != FIELDS:
                raise ValueError(f"unexpected CSV header in {csv_path}")
            for line_number, row in enumerate(reader, start=2):
                row["_source"] = str(csv_path)
                row["_line"] = str(line_number)
                rows.append(row)
    if not rows:
        raise ValueError("no benchmark rows found")
    return rows


def number(row: dict[str, str], field: str) -> float:
    try:
        value = float(row[field])
    except ValueError as error:
        raise ValueError(f"invalid {field} at {row['_source']}:{row['_line']}") from error
    if not math.isfinite(value):
        raise ValueError(f"non-finite {field} at {row['_source']}:{row['_line']}")
    return value


def summarize(rows: list[dict[str, str]], official: bool) -> list[dict[str, object]]:
    groups: dict[tuple[str, ...], list[dict[str, str]]] = defaultdict(list)
    for row in rows:
        if row["status"] == "ok":
            groups[tuple(row[field] for field in GROUP_FIELDS)].append(row)

    summaries: list[dict[str, object]] = []
    for key, group in sorted(groups.items()):
        if official and len(group) < 10:
            label = ", ".join(f"{name}={value}" for name, value in zip(GROUP_FIELDS, key))
            raise ValueError(f"official configuration has fewer than ten successful rows: {label}")

        checksums = {row["checksum"] for row in group}
        if len(checksums) != 1:
            label = ", ".join(f"{name}={value}" for name, value in zip(GROUP_FIELDS, key))
            raise ValueError(f"checksum mismatch inside configuration: {label}")

        times = [number(row, "wall_time_seconds") for row in group]
        cpu = [number(row, "cpu_utilization_percent") for row in group]
        throughput = [number(row, "throughput_mib_per_second") for row in group]
        mean = statistics.fmean(times)
        stdev = statistics.stdev(times) if len(times) > 1 else 0.0
        summary: dict[str, object] = dict(zip(GROUP_FIELDS, key))
        summary.update(
            successful_runs=len(group),
            median_seconds=statistics.median(times),
            mean_seconds=mean,
            min_seconds=min(times),
            max_seconds=max(times),
            sample_stdev_seconds=stdev,
            coefficient_of_variation_percent=(stdev / mean * 100.0) if mean else 0.0,
            mean_cpu_utilization_percent=statistics.fmean(cpu),
            mean_throughput_mib_per_second=statistics.fmean(throughput),
            checksum=next(iter(checksums)),
        )
        summaries.append(summary)
    if not summaries:
        raise ValueError("no successful benchmark rows found")
    return summaries


def validate_cross_environment_checksums(summaries: list[dict[str, object]]) -> None:
    comparable: dict[tuple[str, ...], set[str]] = defaultdict(set)
    fields = ["workload", "implementation", "optimization_level", "threads", "input_size"]
    for summary in summaries:
        key = tuple(str(summary[field]) for field in fields)
        comparable[key].add(str(summary["checksum"]))
    for key, checksums in comparable.items():
        if len(checksums) != 1:
            label = ", ".join(f"{name}={value}" for name, value in zip(fields, key))
            raise ValueError(f"checksum mismatch across environments: {label}")


def write_csv(path: Path, fields: list[str], rows: list[dict[str, object]]) -> None:
    with path.open("w", newline="", encoding="utf-8") as handle:
        writer = csv.DictWriter(handle, fieldnames=fields, extrasaction="ignore")
        writer.writeheader()
        writer.writerows(rows)


def comparison_rows(summaries: list[dict[str, object]]) -> list[dict[str, object]]:
    index = {
        tuple(str(summary[field]) for field in GROUP_FIELDS): summary
        for summary in summaries
    }
    comparisons: list[dict[str, object]] = []

    def add(kind: str, reference: dict[str, object], test: dict[str, object], value: float) -> None:
        comparisons.append(
            {
                "comparison": kind,
                "environment": test["environment"],
                "workload": test["workload"],
                "implementation": test["implementation"],
                "optimization_level": test["optimization_level"],
                "threads": test["threads"],
                "input_size": test["input_size"],
                "reference_seconds": reference["median_seconds"],
                "test_seconds": test["median_seconds"],
                "value": value,
            }
        )

    for test in summaries:
        test_time = float(test["median_seconds"])
        if test_time <= 0:
            continue

        key = [str(test[field]) for field in GROUP_FIELDS]
        if test["optimization_level"] == "O3":
            key[3] = "O0"
            reference = index.get(tuple(key))
            if reference:
                add("compiler_speedup", reference, test, float(reference["median_seconds"]) / test_time)

        if test["implementation"] == "optimized":
            key = [str(test[field]) for field in GROUP_FIELDS]
            key[2] = "baseline"
            reference = index.get(tuple(key))
            if reference:
                add("manual_optimization_speedup", reference, test, float(reference["median_seconds"]) / test_time)

        if str(test["threads"]) == "6":
            key = [str(test[field]) for field in GROUP_FIELDS]
            key[4] = "1"
            reference = index.get(tuple(key))
            if reference:
                add("parallel_speedup", reference, test, float(reference["median_seconds"]) / test_time)

        if test["environment"] in {"wsl2", "docker"}:
            key = [str(test[field]) for field in GROUP_FIELDS]
            key[0] = "windows"
            reference = index.get(tuple(key))
            if reference:
                overhead = (test_time - float(reference["median_seconds"])) / float(reference["median_seconds"]) * 100.0
                add("environment_overhead_percent", reference, test, overhead)

        if test["environment"] == "docker":
            key = [str(test[field]) for field in GROUP_FIELDS]
            key[0] = "wsl2"
            reference = index.get(tuple(key))
            if reference:
                overhead = (test_time - float(reference["median_seconds"])) / float(reference["median_seconds"]) * 100.0
                add("docker_incremental_overhead_percent", reference, test, overhead)

    return comparisons


def make_charts(output: Path, summaries: list[dict[str, object]]) -> None:
    try:
        import matplotlib.pyplot as plt
    except ImportError:
        (output / "charts-unavailable.txt").write_text(
            "Matplotlib is not installed; CSV summaries were generated successfully.\n",
            encoding="utf-8",
        )
        return

    selected = [
        row
        for row in summaries
        if row["implementation"] == "optimized"
        and row["optimization_level"] == "O3"
        and str(row["threads"]) == "1"
    ]
    if selected:
        labels = [f"{row['environment']}\n{row['workload']}" for row in selected]
        values = [float(row["median_seconds"]) for row in selected]
        plt.figure(figsize=(max(8, len(labels) * 0.7), 5))
        plt.bar(labels, values)
        plt.ylabel("Median wall time (seconds)")
        plt.title("O3 optimized single-thread performance")
        plt.xticks(rotation=45, ha="right")
        plt.tight_layout()
        plt.savefig(output / "median-runtime.png", dpi=160)
        plt.close()

    compiler = [
        row
        for row in summaries
        if row["workload"] == "cpu"
        and row["implementation"] == "optimized"
        and str(row["threads"]) == "1"
    ]
    if compiler:
        labels = [f"{row['environment']}\n{row['optimization_level']}" for row in compiler]
        values = [float(row["median_seconds"]) for row in compiler]
        plt.figure(figsize=(max(8, len(labels) * 0.7), 5))
        plt.bar(labels, values)
        plt.ylabel("Median wall time (seconds)")
        plt.title("CPU compiler optimization levels")
        plt.xticks(rotation=45, ha="right")
        plt.tight_layout()
        plt.savefig(output / "compiler-levels.png", dpi=160)
        plt.close()


def main() -> int:
    args = parse_args()
    try:
        rows = load_rows(args.input)
        summaries = summarize(rows, args.official)
        validate_cross_environment_checksums(summaries)
        comparisons = comparison_rows(summaries)
        args.output.mkdir(parents=True, exist_ok=True)
        write_csv(args.output / "summary.csv", SUMMARY_FIELDS, summaries)
        comparison_fields = [
            "comparison",
            "environment",
            "workload",
            "implementation",
            "optimization_level",
            "threads",
            "input_size",
            "reference_seconds",
            "test_seconds",
            "value",
        ]
        write_csv(args.output / "comparisons.csv", comparison_fields, comparisons)
        make_charts(args.output, summaries)
    except ValueError as error:
        print(f"analysis error: {error}", file=sys.stderr)
        return 1

    print(f"Processed {len(rows)} rows into {args.output}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
