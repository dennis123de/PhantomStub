# Demo scenarios

These scenarios drive the demo target with samples emitted by PhantomStub's scenario engine. `sensor_faulty.json` schedules an `out_of_range` fault over a nominal in-range sensor value; `sensor_fixed.json` uses the same seed and nominal value without the fault. The demo report records the fault event and target's range observations. It covers this fault type only; it does not claim that a QNX device or every catalogued fault type was exercised.

## Current host walkthrough

From the repository root:

```sh
make host
make host-test
./build/phantomstub validate specs/example_imu.json
./build/phantomstub validate scenarios/example_scenario.json
./build/phantomstub list-faults
./build/demo_target 120
./tools/run_demo_evidence.sh
```

The demo runner accepts `<scenario> <trace.jsonl> <report.json>`. Its report covers the scheduled `out_of_range` fault and resulting sensor-range observations; it does not report every PhantomStub fault kind. The evidence script captures the expected failing scenario, the fixed passing run, and two fixed-run traces, then compares traces and fixed-run reports byte-for-byte. The same script can be used with a QNX-built executable by setting `DEMO_BIN` to its path. Host execution does not demonstrate QNX behavior.

## One-minute presentation script

1. **Set expectations:** “This demo feeds deterministic scenario samples into a sensor-consumer target. QNX SDP verification is pending.”
2. **Build:** Run `make host` and `make host-test`.
3. **Show the modeled failure:** Run `./build/demo_scenario demo/demo_scenarios/sensor_faulty.json build/failing_trace.jsonl build/failing_report.json`. The process exits 1 after reporting degraded state for out-of-range samples.
4. **Show the fix:** Run `./build/demo_scenario demo/demo_scenarios/sensor_fixed.json build/fixed_trace.jsonl build/fixed_report.json`. The target remains normal.
5. **Show repeatability:** Run `./tools/run_demo_evidence.sh`; it repeats the fixed scenario with the same seed and compares traces byte-for-byte.
6. **Close with limits:** State that this demo covers modeled sensor range handling. QNX behavior and other fault types require separate verification.
