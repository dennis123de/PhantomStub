#!/bin/sh
set -eu

SUITE_DIR="${1:-scenarios}"
SUMMARY="${2:-build/ci_suite_summary.json}"
mkdir -p "$(dirname "$SUMMARY")"

PASSED=0
FAILED=0
: > "$SUMMARY"
printf '{\n  "suite": "scenario",\n  "results": [\n' > "$SUMMARY"
FIRST=1
for scenario in "$SUITE_DIR"/*.json; do
    [ -f "$scenario" ] || continue
    if ./build/phantomstub run "$scenario" --ci --output "$SUMMARY.tmp" >/dev/null 2>&1; then
        STATUS=pass
        PASSED=$((PASSED + 1))
    else
        STATUS=fail
        FAILED=$((FAILED + 1))
    fi
    if [ "$FIRST" -eq 0 ]; then
        printf ',\n' >> "$SUMMARY"
    fi
    printf '    {"scenario":"%s","status":"%s"}' "$scenario" "$STATUS" >> "$SUMMARY"
    FIRST=0
done
printf '\n  ],\n  "passed": %s,\n  "failed": %s,\n  "status": "%s"\n}\n' \
    "$PASSED" "$FAILED" "$([ "$FAILED" -eq 0 ] && echo pass || echo fail)" >> "$SUMMARY"

rm -f "$SUMMARY.tmp"
echo "Scenario suite: passed=$PASSED failed=$FAILED"
[ "$FAILED" -eq 0 ]
