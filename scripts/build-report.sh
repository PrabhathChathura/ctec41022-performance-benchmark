#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
SOURCE="$ROOT_DIR/report/assignment-report.md"
OUTPUT="$ROOT_DIR/report/CTEC41022-Performance-Benchmark-Report.docx"
PANDOC_BIN=${PANDOC_BIN:-pandoc}
export MPLCONFIGDIR=${MPLCONFIGDIR:-/tmp/ctec41022-matplotlib}

if ! command -v "$PANDOC_BIN" >/dev/null 2>&1 && [[ ! -x "$PANDOC_BIN" ]]; then
    echo "Pandoc was not found. Set PANDOC_BIN to the pandoc executable." >&2
    exit 2
fi

python3 "$ROOT_DIR/scripts/report_assets.py"

"$PANDOC_BIN" "$SOURCE" \
    --from=markdown+pipe_tables+link_attributes+fenced_code_blocks \
    --to=docx \
    --toc \
    --number-sections \
    --resource-path="$ROOT_DIR/report:$ROOT_DIR" \
    --output="$OUTPUT"

python3 "$ROOT_DIR/scripts/style_docx.py" "$OUTPUT"

echo "Word report written to $OUTPUT"
