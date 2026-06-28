#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR=$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)
ENVIRONMENT=${1:-wsl2}
MODE=${2:-pilot}
source "$ROOT_DIR/config/experiment.conf"

if [[ "$MODE" != "pilot" && "$MODE" != "official" ]]; then
    echo "Mode must be pilot or official" >&2
    exit 2
fi
if [[ "$MODE" == "official" && "$EXPERIMENT_STATUS" != "official" ]]; then
    echo "Refusing official run: config/experiment.conf is not calibrated and frozen" >&2
    exit 2
fi

if [[ "$MODE" == "official" && -d /mnt/c ]]; then
    FREE_KIB=$(df -Pk /mnt/c | awk 'NR==2 {print $4}')
    if (( FREE_KIB < 20 * 1024 * 1024 )); then
        if [[ "${ALLOW_LOW_DISK:-0}" == "1" ]]; then
            echo "Warning: Windows C: has less than 20 GiB free; continuing because ALLOW_LOW_DISK=1" >&2
        else
            echo "Refusing official run: Windows C: has less than 20 GiB free" >&2
            echo "Set ALLOW_LOW_DISK=1 only after moving benchmark temporary files to another drive." >&2
            exit 2
        fi
    fi
fi

if [[ "$MODE" == "pilot" ]]; then
    RUNS=2
    WARMUP_RUNS=1
else
    RUNS=$REPETITIONS
    WARMUP_RUNS=$WARMUPS
fi

RUN_ID="${MODE}-${ENVIRONMENT}-$(date -u +%Y%m%dT%H%M%SZ)"
RESULT_DIR="$ROOT_DIR/results/raw/$ENVIRONMENT"
TEMP_DIR=${BENCH_TEMP_DIR:-"$ROOT_DIR/tmp/$ENVIRONMENT"}
OUTPUT="$RESULT_DIR/$RUN_ID.csv"
WARMUP_OUTPUT="$TEMP_DIR/$RUN_ID-warmup.csv"
mkdir -p "$RESULT_DIR"
if [[ -e "$OUTPUT" ]]; then
    echo "Refusing to overwrite existing result file: $OUTPUT" >&2
    exit 2
fi

cd "$ROOT_DIR"
make REVISION="$SOURCE_REVISION" clean o0 o1 o2 o3 smoke
mkdir -p "$TEMP_DIR"
rm -f "$WARMUP_OUTPUT"

run_case() {
    local optimization=$1 workload=$2 implementation=$3 threads=$4 size=$5
    local binary="$ROOT_DIR/build/${optimization,,}/benchmark"
    local warmup
    for ((warmup = 1; warmup <= WARMUP_RUNS; ++warmup)); do
        "$binary" --workload "$workload" --implementation "$implementation" \
            --threads "$threads" --size "$size" --seed "$SEED" --repetition 0 \
            --environment "$ENVIRONMENT" --run-id "$RUN_ID-warmup" \
            --output "$WARMUP_OUTPUT" --temp-dir "$TEMP_DIR" >/dev/null
    done
    rm -f "$WARMUP_OUTPUT"

    local repetition
    for ((repetition = 1; repetition <= RUNS; ++repetition)); do
        "$binary" --workload "$workload" --implementation "$implementation" \
            --threads "$threads" --size "$size" --seed "$SEED" --repetition "$repetition" \
            --environment "$ENVIRONMENT" --run-id "$RUN_ID" \
            --output "$OUTPUT" --temp-dir "$TEMP_DIR"
    done
    sleep "$COOLDOWN_SECONDS"
}

for optimization in O0 O3; do
    for implementation in baseline optimized; do
        run_case "$optimization" cpu "$implementation" 1 "$CPU_SIZE"
        run_case "$optimization" cpu "$implementation" "$THREADS" "$CPU_SIZE"
        run_case "$optimization" memory "$implementation" 1 "$MEMORY_SIZE"
        run_case "$optimization" memory "$implementation" "$THREADS" "$MEMORY_SIZE"
        run_case "$optimization" io "$implementation" 1 "$IO_SIZE"
        run_case "$optimization" mixed "$implementation" 1 "$MIXED_SIZE"
    done
done

for optimization in O1 O2; do
    run_case "$optimization" cpu optimized 1 "$CPU_SIZE"
done

echo "Completed $MODE session: $OUTPUT"
