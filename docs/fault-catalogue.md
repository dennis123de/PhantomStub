# Fault Model and Catalogue

PhantomStub faults reproduce externally observable hardware, bus, and IPC
failure modes without implementing hardware registers or emulating hardware
timing. Faults are deterministic when used in a seeded scenario.

## Canonical fault names

| Fault | Canonical name | Primary observable |
|-------|----------------|--------------------|
| Timing delay | `delay` | Operation completes late |
| No response | `never_reply` | Caller times out |
| Error status | `error_code` | Read/write/devctl returns an errno |
| Partial read | `partial_read` | Short data length |
| Stuck value | `stuck_value` | Sensor data remains fixed |
| Out-of-range value | `out_of_range` | Sensor data violates valid bounds |
| Corrupted value | `corrupt_value` | Payload differs without transport loss |
| Device dropout | `disappear` | Open/access operation reports unavailable |
| Device recovery | `reappear` | Device becomes available again |
| Pulse loss | `pulse_drop` | Pulse delivery is omitted |
| Event loss | `event_drop` | Event or notification delivery is omitted |

`errno` and `short_read` remain accepted compatibility names and map to
`error_code` and `partial_read`, respectively.

## Canonical parameters

All faults share `kind`, `active`, `start_ns`, and `duration_ns`.

| Parameter | Type | Meaning |
|-----------|------|---------|
| `kind` | string | Canonical fault name |
| `active` | boolean | Whether the fault is currently enabled |
| `start_ns` | integer | Relative scenario time at activation |
| `duration_ns` | integer | Active interval; `0` means until deactivation |
| `delay_ns` | integer | Additional reply/read/write delay |
| `error_code` | integer | Canonical errno value |
| `probability` | number | Independent activation/drop probability in `[0,1]` |
| `read_bytes` | integer | Maximum bytes returned by a partial read |
| `stuck_value` | number | Fixed reported value |
| `minimum_value` | number | Minimum intentionally invalid or valid bound |
| `maximum_value` | number | Maximum intentionally invalid or valid bound |

## Fault entries

### `delay`

**Real-world root causes:** bus arbitration, scheduling contention, interrupt
latency, congested IPC, or a slow peripheral.

**Observable symptom:** response arrives after `delay_ns`, while its payload
remains valid. Combine with `never_reply` for timeout behavior.

**C API:** `delay_ns`.

**Citation:** POSIX clock/time and timeout semantics, POSIX.1-2017
`nanosleep` and timers:
[https://pubs.opengroup.org/onlinepubs/9699919799/functions/nanosleep.html](https://pubs.opengroup.org/onlinepubs/9699919799/functions/nanosleep.html)

### `never_reply`

**Real-world root causes:** hung firmware, deadlocked driver, disconnected
peer, or an interrupt that never completes.

**Observable symptom:** no reply or completion is produced; a caller timeout
may return `ETIMEDOUT`.

**C API:** `duration_ns`; callers decide timeout externally.

**Citation:** POSIX `ETIMEDOUT` description:
[https://pubs.opengroup.org/onlinepubs/9699919799/functions/V2_chap02.html](https://pubs.opengroup.org/onlinepubs/9699919799/functions/V2_chap02.html)

### `error_code`

**Real-world root causes:** bus NACK, device reset, open failure, or rejected
resource-manager/IPC operation.

**Observable symptom:** operation returns `error_code` instead of success.
Common examples are `EIO` (hardware I/O failure) and `ETIMEDOUT`.

**C API:** `error_code`.

**Citation:** Linux errno definitions:
[https://man7.org/linux/man-pages/man3/errno.3.html](https://man7.org/linux/man-pages/man3/errno.3.html)

### `partial_read`

**Real-world root causes:** interrupted transfer, packet fragmentation,
sensor FIFO short-fill, or a truncated DMA/bus transaction.

**Observable symptom:** `read()` returns fewer than requested bytes, bounded
by `read_bytes`.

**C API:** `read_bytes`.

**Citation:** POSIX `read()` semantics:
[https://pubs.opengroup.org/onlinepubs/9699919799/functions/read.html](https://pubs.opengroup.org/onlinepubs/9699919799/functions/read.html)

### `stuck_value`

**Real-world root causes:** frozen ADC, failed firmware update, sensor latch,
or stale cached measurement.

**Observable symptom:** repeated samples remain at `stuck_value`.

**C API:** `stuck_value`.

**Citation:** NIST data-quality concepts for stale/frozen monitoring data:
[https://doi.org/10.6028/NIST.SP.1500-204](https://doi.org/10.6028/NIST.SP.1500-204)

### `out_of_range`

**Real-world root causes:** saturation, clipping, sensor drift, calibration
loss, or invalid conversion.

**Observable symptom:** output is outside `[minimum_value, maximum_value]`.

**C API:** `minimum_value`, `maximum_value`.

**Citation:** ISO/IEC 80001-1 application-risk example for medical sensor
boundaries:
[https://www.iso.org/standard/72026.html](https://www.iso.org/standard/72026.html)

### `corrupt_value`

**Real-world root causes:** memory corruption, bad conversion, checksum bypass,
or stale/incorrect data decoding.

**Observable symptom:** a valid-length response contains incorrect payload
values.

**C API:** `probability`, `stuck_value`, or implementation-specific transform.

**Citation:** IETF guidance on transport corruption and integrity:
[https://www.rfc-editor.org/rfc/rfc3552.html](https://www.rfc-editor.org/rfc/rfc3552.html)

### `disappear` and `reappear`

**Real-world root causes:** hot unplug, reset, power loss, driver unload,
restart, or service registration loss.

**Observable symptom:** operations fail while disappeared; they succeed again
after `reappear` is activated.

**C API:** separate `disappear`/`reappear` faults with `start_ns` and
`duration_ns`.

**Citation:** QNX resource-manager lifecycle and name/service registration:
[https://www.qnx.com/developers/docs/](https://www.qnx.com/developers/docs/)

### `pulse_drop` and `event_drop`

**Real-world root causes:** queue overflow, scheduling loss, coalescing,
interrupt masking, or notification backlog.

**Observable symptom:** independently selected pulses or events are omitted
without changing later sample values.

**C API:** `probability`, `start_ns`, `duration_ns`.

**Citation:** POSIX asynchronous I/O and event-notification concepts:
[https://pubs.opengroup.org/onlinepubs/9699919799/functions/poll.html](https://pubs.opengroup.org/onlinepubs/9699919799/functions/poll.html)

## State transitions

Fault activation must not bypass the device state machine:

| Transition | Allowed effect |
|------------|----------------|
| `init -> ready` | Normal initialization; faults may be armed |
| `ready -> degraded` | Active timeout, delay, stale, corruption, partial-read, or loss fault |
| `ready -> failed` | Persistent disappear or fatal error fault |
| `degraded -> ready` | Deactivate temporary fault; normal recovery |
| `degraded -> failed` | Fault persists or recovery is exhausted |
| `failed -> init` | Explicit reset/reappear lifecycle |

`disappear` normally moves `ready/degraded -> failed`; `reappear` followed by
explicit reset moves `failed -> init -> ready`. `delay`, `never_reply`,
`error_code`, data corruption, partial reads, and drop faults may be observed
from `ready` or `degraded`.

## Scenario JSON contract

```json
{
  "faults": [
    {
      "kind": "delay",
      "active": true,
      "start_ns": 100000000,
      "duration_ns": 500000000,
      "delay_ns": 25000000,
      "probability": 1.0
    },
    {
      "kind": "error_code",
      "active": true,
      "start_ns": 600000000,
      "duration_ns": 0,
      "error_code": 5
    },
    {
      "kind": "partial_read",
      "active": true,
      "read_bytes": 2,
      "probability": 0.25
    },
    {
      "kind": "stuck_value",
      "active": true,
      "stuck_value": 42.0
    },
    {
      "kind": "pulse_drop",
      "active": true,
      "probability": 0.10
    }
  ]
}
```

Implementations must validate `probability` in `[0,1]`, finite numeric values,
non-negative durations, and non-negative `read_bytes`. Unknown names and invalid
types return `PS_ERR_SPEC_INVALID_BEHAVIOR` for spec parsing or
`PS_ERR_INVALID_ARG` for direct C API calls, consistent with existing
PhantomStub error conventions.
