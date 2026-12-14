#!/bin/sh
# Collects QNX Runner verification evidence and packages it for GitHub issue attachment.
# Usage: ./tools/collect_evidence.sh <issue_number> [run_output] [report_json] [extra_artifact ...]
set -eu

ISSUE_NUM="${1:-unknown}"
SCENARIO_OUT="${2:-}"
REPORT_JSON="${3:-}"

TS="$(date -u +%Y%m%dT%H%M%SZ 2>/dev/null || echo unknown)"
STAGE_DIR="evidence_issue_${ISSUE_NUM}_${TS}"
mkdir -p "$STAGE_DIR"

uname -a > "$STAGE_DIR/uname.txt" 2>&1 || true

if command -v pidin >/dev/null 2>&1; then
    pidin > "$STAGE_DIR/pidin.txt" 2>&1 || true
else
    echo "pidin not available (not running on QNX)" > "$STAGE_DIR/pidin.txt"
fi

if command -v git >/dev/null 2>&1; then
    git rev-parse HEAD > "$STAGE_DIR/git_commit.txt" 2>&1 || echo "unknown" > "$STAGE_DIR/git_commit.txt"
    git status --short > "$STAGE_DIR/git_status.txt" 2>&1 || true
else
    echo "git not available" > "$STAGE_DIR/git_commit.txt"
fi

if [ -x "./build/phantomstub" ]; then
    ./build/phantomstub --version > "$STAGE_DIR/tool_version.txt" 2>&1 || true
elif [ -x "./build/phantomstub_aarch64le" ]; then
    ./build/phantomstub_aarch64le --version > "$STAGE_DIR/tool_version.txt" 2>&1 || true
elif [ -x "./build/phantomstub_x86_64" ]; then
    ./build/phantomstub_x86_64 --version > "$STAGE_DIR/tool_version.txt" 2>&1 || true
else
    echo "phantomstub binary not found in ./build/" > "$STAGE_DIR/tool_version.txt"
fi

if [ -n "$SCENARIO_OUT" ] && [ -f "$SCENARIO_OUT" ]; then
    cp "$SCENARIO_OUT" "$STAGE_DIR/scenario_output.txt"
fi

if [ -n "$REPORT_JSON" ] && [ -f "$REPORT_JSON" ]; then
    cp "$REPORT_JSON" "$STAGE_DIR/report.json"
fi

shift
[ "$#" -eq 0 ] || shift
[ "$#" -eq 0 ] || shift
for artifact in "$@"; do
    if [ -f "$artifact" ]; then
        cp "$artifact" "$STAGE_DIR/$(basename "$artifact")"
    fi
done

OUT_ZIP="${STAGE_DIR}.zip"
if command -v zip >/dev/null 2>&1; then
    zip -r "$OUT_ZIP" "$STAGE_DIR" >/dev/null
    echo "Created $OUT_ZIP"
else
    OUT_TAR="${STAGE_DIR}.tar.gz"
    tar -czf "$OUT_TAR" "$STAGE_DIR"
    echo "zip not found; created $OUT_TAR"
fi

rm -rf "$STAGE_DIR"
