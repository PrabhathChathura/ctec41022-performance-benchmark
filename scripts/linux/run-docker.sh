#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR=$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)
MODE=${1:-pilot}
IMAGE=ctec41022-performance-benchmark:local
source "$ROOT_DIR/config/experiment.conf"

cd "$ROOT_DIR"
docker build --build-arg SOURCE_REVISION="$SOURCE_REVISION" -t "$IMAGE" .
docker run --rm --cpus=6 --memory=3g \
    -e SOURCE_REVISION="$SOURCE_REVISION" \
    -v "$ROOT_DIR/results:/workspace/results" \
    -v "$ROOT_DIR/evidence:/workspace/evidence" \
    "$IMAGE" bash -lc "scripts/linux/capture-environment.sh docker && scripts/linux/run-experiments.sh docker $MODE"
