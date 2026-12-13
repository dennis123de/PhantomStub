# Device Spec Format v1

This document defines **Device Spec Schema v1** for PhantomStub virtual devices and services.

A device spec is a JSON file describing a virtual device or service that PhantomStub presents to the application under test. The spec drives code generation, validation, and runtime behavior.

## Top-Level Fields

| Field | Type | Required | Description |
|-------|------|----------|-------------|
| `name` | string | Yes | Human-readable device/service name |
| `path` | string | Yes | `/dev/*` path for resource-manager devices, service name for IPC services |
| `kind` | string | No | `"resmgr"` (default) or `"ipc"` — see Device Kinds below |
| `update_rate_hz` | integer | No | Behavior update rate in Hz. `0` means event-driven (no timer). Default `0` |
| `behavior` | string | No | Data source type: `constant`, `ramp`, `sine`, `step`, or `scripted` |
| `behavior_config` | object | No | Optional source parameters (amplitude, frequency, offset, period, or scripted values) |
| `comment` | string | No | Free-form comment, ignored by the parser |

## Device Kinds

### `resmgr` (resource manager device)

A QNX resource manager attached at a `/dev/*` path. Clients open the path and issue `read()`, `write()`, `devctl()` calls.

**Example** (`specs/imu.json`):

```json
{
  "name": "imu_sensor",
  "path": "/dev/imu0",
  "kind": "resmgr",
  "update_rate_hz": 100,
  "behavior": "sine",
  "behavior_config": {
    "amplitude": 1.5,
    "frequency_hz": 2.0,
    "offset": 0.0,
    "period_sec": 1.0
  },
  "comment": "Three-axis inertial measurement unit"
}
```

### `ipc` (IPC service)

A QNX IPC service exposed via `name_attach`. Clients connect and exchange messages via `MsgSend()`/`MsgReply()`.

**Example** (`specs/virtual_service.json`):

```json
{
  "name": "virtual_ipc_service",
  "path": "/proxy/service",
  "kind": "ipc",
  "update_rate_hz": 0,
  "behavior": null,
  "comment": "IPC service for proxy fault injection"
}
```

## Behavior Data Sources

The optional `behavior` field selects one of the implemented deterministic data sources. When it is absent or `null`, the device produces no automatic output; data flows only through client `write()` calls. `behavior_config` is optional; omitted values default to amplitude `1.0`, frequency `1.0` Hz, offset `0.0`, and period `1.0` second. Amplitude and offset must be finite; frequency and period must be finite and greater than zero.

`behavior_config` is only valid when `behavior` selects a source. Invalid source
parameters are rejected by the spec loader with `PS_ERR_SPEC_INVALID_BEHAVIOR`;
the behavior API returns `PS_ERR_INVALID_ARG` for invalid runtime configurations.

For time `t` in seconds, the sources produce:

| Behavior | Output |
|----------|--------|
| `constant` | `offset` |
| `ramp` | `offset + amplitude * (fmod(t, period_sec) / period_sec)` |
| `sine` | `offset + amplitude * sin(2 * pi * frequency_hz * t)` |
| `step` | `offset` when `t < period_sec`; otherwise `offset + amplitude` |
| `scripted` | Indexed value from `values`; optional hold, interpolation, or looping |
| `replay` | Samples timestamped in a recorded v1 JSONL trace |

`scripted` accepts these `behavior_config` fields:

- `values` or `samples`: required finite number array, unless `script_file`/`file` is used
- `step_sec` or `step`: positive sample interval in seconds (default `1.0`)
- `loop`: boolean; repeat the sequence when it reaches the end (default `false`)
- `interpolate`: boolean; linearly interpolate between adjacent samples (default `false`)
- `mode`: shorthand: `hold`, `loop`, `interpolate`, `loop_interpolate`
- `script_file` or `file`: path to a JSON array or object containing `values`/`samples`

Timestamps before the first sample are clamped to the first sample. In hold mode,
timestamps at or beyond the end hold the final sample. In loop mode, timestamps
wrap by the sequence duration. Script arrays and files are validated as finite
numbers; malformed values return `PS_ERR_SPEC_INVALID_BEHAVIOR` from the spec
loader or `PS_ERR_PARSE` for a malformed script file.

Replay behavior accepts `replay_file` or `file` pointing to a trace JSONL/JSON
object and `loop` to repeat at EOF. Timestamps are in nanoseconds. Before the
first timestamp, replay holds the first value; at EOF it holds the last value
unless looping is enabled.

## Timer-driven generation

When `update_rate_hz` is greater than zero, applications may schedule a
`ps_behavior_timer_t` from the behavior API. The timer uses `ps_os_now_ns()`
and calculates deterministic samples from elapsed simulation time. Updates
occur no more often than the configured rate. The host implementation uses
`ps_os_mock_set_now_ns()` and `ps_os_sleep_ms()` so cadence tests are fully
deterministic.

Timer updates are allowed in `ready` and `degraded` states. `init` and `failed`
states return `PS_ERR_STATE`. An update before the next interval is successful
but reports `out_updated == 0`; an interval update reports `out_updated == 1`.
## Fault Catalogue and Scenario Contract

Device specs and scenarios use the canonical fault names documented in
`docs/fault-catalogue.md`: `delay`, `never_reply`, `error_code`,
`partial_read`, `stuck_value`, `out_of_range`, `corrupt_value`, `disappear`,
`reappear`, `pulse_drop`, and `event_drop`.

Fault activation is coordinated with device lifecycle states. Temporary timing,
reply, data, and event faults may apply in `ready` or `degraded`; persistent
device disappearance or fatal errors move a device to `failed`. Recovery uses
`degraded -> ready` or `failed -> init -> ready` according to the existing
state-transition contract.

## Device States

Both device kinds support the following lifecycle states:

- `init` — device being initialized
- `ready` — device operational, serving clients
- `degraded` — device operating with reduced functionality (fault injected)
- `failed` — device has failed, clients see errors

State transitions are driven by the fault trigger engine (Issue #26) and spec configuration.

The state machine starts in `init`. Same-state transitions are successful no-ops.
Its allowed transitions are:

| Current state | Allowed next states |
|---------------|---------------------|
| `init` | `init`, `ready`, `failed` |
| `ready` | `ready`, `degraded`, `failed` |
| `degraded` | `degraded`, `ready`, `failed` |
| `failed` | `failed`, `init` (explicit reset) |

Any other transition returns `PS_ERR_STATE` and is logged.

## JSON Schema Summary

```json
{
  "name": "string (required)",
  "path": "string (required)",
  "kind": "\"resmgr\" | \"ipc\" (optional, default \"resmgr\")",
  "update_rate_hz": "integer >= 0 (optional, default 0)",
  "behavior": "\"constant\" | \"ramp\" | \"sine\" | \"step\" | \"scripted\" | \"replay\" | null (optional)",
  "behavior_config": {
    "amplitude": "number (optional, default 1.0)",
    "frequency_hz": "number > 0 (optional, default 1.0)",
    "offset": "number (optional, default 0.0)",
    "period_sec": "number > 0 (optional, default 1.0)"
  },
  "comment": "string (optional)"
}
```

## Acceptance Criteria

- `docs/device-spec.md` documents all required and optional fields with examples
- Schema covers both resource-manager devices (`kind: "resmgr"`) and IPC services (`kind: "ipc"`)
- Corresponding C11 structs defined in `include/phantomstub/spec.h`
