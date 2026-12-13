# Trace Format v1

PhantomStub host and target traces use JSON Lines (JSONL) with a stable schema.
Each trace file is a single JSON object on one line:

```json
{"version":1,"events":[{"timestamp_ns":100000000,"event_type":1,"kind":"request","value":0},{"timestamp_ns":100100000,"event_type":2,"kind":"reply","value":0}]}
```

## Event fields

| Field | Type | Description |
|-------|------|-------------|
| `timestamp_ns` | unsigned integer | Monotonic or scenario-relative timestamp |
| `event_type` | integer | Request, reply, fault, or state event |
| `kind` | string | Human-readable event category |
| `value` | unsigned integer | Event payload or byte/status value |

Canonical event types:

- `1` request
- `2` reply
- `3` fault
- `4` state

The `kind` value for faults is the canonical fault name from
`docs/fault-catalogue.md`.

## Recording API

- `ps_trace_reset()` starts a trace
- `ps_trace_record()` appends an event
- `ps_trace_write_jsonl()` writes the complete v1 trace file
- `ps_trace_hash()` provides deterministic host comparison support

Trace writers must emit fixed-field JSONL without locale-dependent formatting.
Consumers must reject unsupported `version` values.
