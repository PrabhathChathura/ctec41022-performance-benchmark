#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR=$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)
ENVIRONMENT=${1:-wsl2}
OUTPUT=${2:-"$ROOT_DIR/evidence/$ENVIRONMENT/environment.txt"}
mkdir -p "$(dirname "$OUTPUT")"

{
    echo "captured_utc=$(date -u +%Y-%m-%dT%H:%M:%SZ)"
    echo "environment=$ENVIRONMENT"
    echo "source_revision=$(git -C "$ROOT_DIR" rev-parse HEAD 2>/dev/null || echo "${SOURCE_REVISION:-unknown}")"
    echo
    echo "[kernel]"
    uname -a
    echo
    echo "[operating_system]"
    sed -n '1,20p' /etc/os-release
    echo
    echo "[cpu]"
    lscpu
    echo
    echo "[memory]"
    free -h
    echo
    echo "[storage]"
    lsblk -o NAME,TYPE,SIZE,ROTA,TRAN,FSTYPE,MOUNTPOINTS,MODEL
    df -hT / "${ROOT_DIR}" 2>/dev/null || true
    if [[ -d /mnt/c ]]; then
        df -hT /mnt/c
    fi
    echo
    echo "[toolchain]"
    gcc --version | sed -n '1p'
    g++ --version | sed -n '1p'
    make --version | sed -n '1p'
    /usr/bin/time --version 2>&1 | sed -n '1p'
    gprof --version | sed -n '1p'
    if command -v valgrind >/dev/null 2>&1; then
        valgrind --version
    else
        echo "valgrind=not-installed"
    fi
    if command -v perf >/dev/null 2>&1; then
        perf --version
    else
        echo "perf=not-installed"
    fi
} > "$OUTPUT"

echo "Environment evidence written to $OUTPUT"
