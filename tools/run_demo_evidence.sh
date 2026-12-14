#!/bin/sh
set -eu

DEMO_BIN="${DEMO_BIN:-./build/demo_scenario}"
OUT_DIR="${1:-build/demo_evidence}"
mkdir -p "$OUT_DIR"

if "$DEMO_BIN" demo/demo_scenarios/sensor_faulty.json \
    "$OUT_DIR/failing_trace.jsonl" "$OUT_DIR/failing_report.json" \
    > "$OUT_DIR/failing_run.txt" 2>&1; then
    echo "Expected the out-of-range scenario to fail" >&2
    exit 1
else
    STATUS=$?
fi
if [ "$STATUS" -ne 1 ]; then
    echo "Failing scenario returned unexpected status $STATUS" >&2
    exit 1
fi

"$DEMO_BIN" demo/demo_scenarios/sensor_fixed.json \
    "$OUT_DIR/passing_trace_1.jsonl" "$OUT_DIR/fixed_report.json" \
    > "$OUT_DIR/fixed_run.txt" 2>&1
"$DEMO_BIN" demo/demo_scenarios/sensor_fixed.json \
    "$OUT_DIR/passing_trace_2.jsonl" "$OUT_DIR/determinism_report.json" \
    > "$OUT_DIR/determinism_run.txt" 2>&1
"$DEMO_BIN" demo/demo_scenarios/sensor_stuck.json \
    "$OUT_DIR/stuck_trace.jsonl" "$OUT_DIR/stuck_report.json" \
    > "$OUT_DIR/stuck_run.txt" 2>&1
"$DEMO_BIN" demo/demo_scenarios/sensor_corrupt.json \
    "$OUT_DIR/corrupt_trace.jsonl" "$OUT_DIR/corrupt_report.json" \
    > "$OUT_DIR/corrupt_run.txt" 2>&1
cmp "$OUT_DIR/passing_trace_1.jsonl" "$OUT_DIR/passing_trace_2.jsonl"
cmp "$OUT_DIR/fixed_report.json" "$OUT_DIR/determinism_report.json"

echo "status=pass" > "$OUT_DIR/evidence_summary.txt"
echo "failing_scenario_exit=$STATUS" >> "$OUT_DIR/evidence_summary.txt"
echo "same_seed_traces=identical" >> "$OUT_DIR/evidence_summary.txt"
echo "same_seed_reports=identical" >> "$OUT_DIR/evidence_summary.txt"
echo "value_fault_scenarios=out_of_range,stuck_value,corrupt_value" >> "$OUT_DIR/evidence_summary.txt"
echo "Demo evidence captured in $OUT_DIR"
