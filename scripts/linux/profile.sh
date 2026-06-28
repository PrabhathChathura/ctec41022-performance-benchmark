#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR=$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)
ENVIRONMENT=${1:-wsl2}
OUTPUT_DIR="$ROOT_DIR/evidence/$ENVIRONMENT/profiling-$(date -u +%Y%m%dT%H%M%SZ)"
TEMP_DIR="$ROOT_DIR/tmp/$ENVIRONMENT-profile"
mkdir -p "$OUTPUT_DIR"

cd "$ROOT_DIR"
make clean o0 o3 profile valgrind-build
mkdir -p "$TEMP_DIR"

COMMON=(--threads 1 --seed 41022 --repetition 1 --environment "$ENVIRONMENT-profile" --run-id profile --temp-dir "$TEMP_DIR")

/usr/bin/time -v -o "$OUTPUT_DIR/time-cpu.txt" \
    "$ROOT_DIR/build/o3/benchmark" --workload cpu --implementation baseline --size 5000000 \
    "${COMMON[@]}" --output "$OUTPUT_DIR/time-results.csv" >/dev/null

rm -f "$ROOT_DIR/gmon.out"
"$ROOT_DIR/build/profile/benchmark" --workload cpu --implementation baseline --size 5000000 \
    "${COMMON[@]}" --output "$OUTPUT_DIR/gprof-results.csv" >/dev/null
gprof "$ROOT_DIR/build/profile/benchmark" "$ROOT_DIR/gmon.out" > "$OUTPUT_DIR/gprof-cpu.txt"
rm -f "$ROOT_DIR/gmon.out"

if command -v valgrind >/dev/null 2>&1; then
    for implementation in baseline optimized; do
        valgrind --tool=cachegrind --cache-sim=yes --branch-sim=yes \
            --cachegrind-out-file="$OUTPUT_DIR/cachegrind-$implementation.out" \
            "$ROOT_DIR/build/valgrind/benchmark" --workload memory --implementation "$implementation" \
            --threads 1 --size 512 --seed 41022 --repetition 1 \
            --environment "$ENVIRONMENT-profile" --run-id "cachegrind-$implementation" \
            --output "$OUTPUT_DIR/cachegrind-results.csv" --temp-dir "$TEMP_DIR" >/dev/null
        cg_annotate "$OUTPUT_DIR/cachegrind-$implementation.out" > "$OUTPUT_DIR/cachegrind-$implementation.txt"
    done
else
    echo "Valgrind is not installed" > "$OUTPUT_DIR/cachegrind-unavailable.txt"
fi

objdump -d -C "$ROOT_DIR/build/o0/benchmark" > "$OUTPUT_DIR/benchmark-O0.asm"
objdump -d -C "$ROOT_DIR/build/o3/benchmark" > "$OUTPUT_DIR/benchmark-O3.asm"
size "$ROOT_DIR/build/o0/benchmark" "$ROOT_DIR/build/o3/benchmark" > "$OUTPUT_DIR/binary-size.txt"

if command -v perf >/dev/null 2>&1 && perf stat true >/dev/null 2>&1; then
    perf stat -o "$OUTPUT_DIR/perf-cpu.txt" \
        "$ROOT_DIR/build/o3/benchmark" --workload cpu --implementation optimized --threads 1 \
        --size 5000000 --seed 41022 --repetition 1 --environment "$ENVIRONMENT-profile" \
        --run-id perf --output "$OUTPUT_DIR/perf-results.csv" --temp-dir "$TEMP_DIR" >/dev/null
else
    echo "perf counters are unavailable in this environment" > "$OUTPUT_DIR/perf-unavailable.txt"
fi

echo "Profiling evidence written to $OUTPUT_DIR"
