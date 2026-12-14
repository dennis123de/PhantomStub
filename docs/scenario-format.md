# Scenario File Format

Scenario JSON files are parsed by `ps_scenario_load()` and run with
`ps_scenario_run()`.

## Top-level fields

| Field | Type | Required | Description |
|-------|------|----------|-------------|
| `name` | string | No | Human-readable scenario name |
| `seed` | unsigned integer | Yes | Deterministic PRNG seed |
| `device` / `device_ref` | string | Yes | Device spec path or reference |
| `duration_ns` | unsigned integer | Yes | Scenario duration in nanoseconds |
| `step_ns` | unsigned integer | No | Runner cadence; default 1 ms |
| `timeline` / `faults` | array | No | Ordered timeline events/fault rules |
| `expected` | array | No | Optional outcome assertions |

## Timeline event

```json
{
  "at_ns": 500000000,
  "kind": "fault",
  "action": "stuck_value",
  "stuck_value": 42.0
}
```

Supported event kinds are `fault`, `state`, and `value`. Fault event actions
use canonical names from `docs/fault-catalogue.md`. A state event action uses
`init`, `ready`, `degraded`, or `failed`.

Currently, the scenario runner applies value faults `stuck_value`,
`out_of_range`, and `corrupt_value` to generated samples. Other catalogued
fault kinds are not yet supported as scenario timeline events and return an
unsupported error instead of silently appearing to run. A value fault may
include `duration_ns` and its kind-specific parameters. Its activation time is
evaluated against the scenario timeline; corrupt-value behavior uses the
scenario seed.
