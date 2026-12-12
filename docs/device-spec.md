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
| `behavior` | string | No | Behavior data source reference name (see Behavior below) |
| `comment` | string | No | Free-form comment, ignored by the parser |

## Device Kinds

### `resmgr` (resource manager device)

A QNX resource manager attached at a `/dev/*` path. Clients open the path and issue `read()`, `write()`, `devctl()` calls.

**Example** (`specs/imu.json`):

```json
{
  "name": "example_imu",
  "path": "/dev/imu0",
  "kind": "resmgr",
  "update_rate_hz": 100,
  "behavior": "imu_sensor",
  "comment": "3-axis IMU virtual device"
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

## Behavior Reference

The optional `behavior` field names the behavior data source that drives the device's output values. Behavior sources are defined in `include/phantomstub/behavior.h`:

- `constant` — fixed value
- `ramp` — linearly increasing/decreasing value
- `sine` — sinusoidal waveform
- `step` — step function
- `scripted` — sequence of values from the spec
- `replay` — recorded trace data

When `behavior` is absent or `null`, the device produces no automatic output; data flows only through client `write()` calls.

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
  "behavior": "string | null (optional)",
  "comment": "string (optional)"
}
```

## Acceptance Criteria

- `docs/device-spec.md` documents all required and optional fields with examples
- Schema covers both resource-manager devices (`kind: "resmgr"`) and IPC services (`kind: "ipc"`)
- Corresponding C11 structs defined in `include/phantomstub/spec.h`
