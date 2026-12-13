# PhantomStub

Deterministic fault-injection and virtual-device tool for **QNX SDP 8.0**.

> **Status:** Initial repository scaffold. QNX target execution has **not** yet been verified on QNX SDP 8.0; only the host-side scaffold is present.

## What It Is

PhantomStub replaces a device or service on a QNX system with a virtual one, generated from a short JSON device spec, and breaks it on a repeatable, seeded schedule. The application under test runs unchanged.

Planned capabilities:
- **Virtual devices** (`resmgr_attach` / `iofunc` / `devctl`)
- **Virtual services and IPC proxy** (`name_attach`, `MsgSend` / `MsgReply`, pulses)
- **Fault injection** (delays, never-reply, `EIO`/`ETIMEDOUT`, short reads, stuck/corrupted values, device disappear/reappear, pulse/event loss)
- **Seeded scenarios** (deterministic, repeatable timelines)
- **Record and replay** (versioned trace of requests and replies)
- **Failure-coverage report** (JSON + human-readable summary)
- **CI mode** (pass/fail exit code)

## Scope & Honest Limitations

PhantomStub operates strictly at the **QNX resource-manager and message-passing boundary** (`resmgr_attach`, `iofunc`, `devctl`, `name_attach`, `MsgSend`/`MsgReply`, pulses).

**Out of scope:**
- Register-level hardware emulation
- `mmap_device_io` / direct MMIO
- Hardware interrupts
- Cycle-accurate or real hardware timing

See [docs/limitations.md](docs/limitations.md) for details.

## Architecture

- **Core logic** (`src/core/`): C11, platform-independent, compiles and unit-tests on a plain Linux host.
- **QNX layer** (`src/qnx/`): thin QNX SDP 8.0 implementation (`qcc` for `aarch64le` and `x86_64`).
- **Host mock** (`src/host_mock/`): mock OS and resource-manager layer for Linux host testing.

## Quick Start (Placeholder)

Build and run unit tests on a Linux host:

```bash
make host
make host-test
```

Build for QNX SDP 8.0 (requires QNX SDP 8.0 environment sourced):

```bash
make qnx-aarch64le
# or
make qnx-x86_64
```

## Deterministic PRNG

PhantomStub uses a C11 xorshift64* generator with explicit seeding:

- `ps_prng_seed()` initializes a `ps_prng_t`; seed `0` is mapped to a fixed
  non-zero state.
- `ps_prng_next_u32()` and `ps_prng_next_u64()` generate fixed-width values.
- `ps_prng_next_unit()` and `ps_prng_next_float()` generate uniform values in
  `[0, 1)`.
- `ps_prng_next_int()` generates an inclusive bounded integer.
- `ps_prng_next_normal()` uses a deterministic sum-of-twelve approximation.

The same seed and call sequence produce the same values on Linux and QNX.

## Contributing

See [CONTRIBUTING.md](CONTRIBUTING.md) for branching, issue workflow, host CI, and QNX Runner verification rules.

## License

MIT — see [LICENSE](LICENSE).
