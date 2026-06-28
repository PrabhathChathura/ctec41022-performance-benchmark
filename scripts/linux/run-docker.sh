#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR=$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)
MODE=${1:-pilot}
IMAGE=ctec41022-performance-benchmark:local

cd "$ROOT_DIR"
docker build -t "$IMAGE" .
docker run --rm --cpus=6 --memory=3g \
    -v "$ROOT_DIR/results:/workspace/results" \
    -v "$ROOT_DIR/evidence:/workspace/evidence" \
    "$IMAGE" bash -lc "scripts/linux/capture-environment.sh docker && scripts/linux/run-experiments.sh docker $MODE"

