# PhantomStub

PhantomStub is a deterministic fault-injection prototype for testing software at the QNX resource-manager and message-passing boundary. It loads JSON device specifications and scenarios, models selected failures, and provides trace and failure-coverage reporting.

**Verification status:** Host build and unit tests are available. QNX SDP 8.0 builds and runtime behavior have not yet been verified by the QNX Runner. See [the Runner guide](docs/runner-guide.md) and [limitations](docs/limitations.md).

## Current capabilities

- Parse and validate device specifications and scenario JSON.
- Run deterministic scenario models with seeded fault schedules.
- Generate traces and failure-coverage reports.
- Build the standalone sensor-consumer demo target on the host.
- Build host tests with the mock resource-manager layer.

This prototype does not currently replace a live QNX device or service for an unchanged target application. Treat the QNX integration layer as unverified until Runner evidence is available.

## Host quick start

Requires a C11 compiler, `make`, and the standard C library.

```sh
make host
make host-test
./build/phantomstub --help
./build/phantomstub validate specs/example_imu.json
./build/phantomstub validate scenarios/example_scenario.json
./build/phantomstub list-faults
./build/demo_target 120
```

The demo target accepts one numeric sensor value. It is a standalone host demonstration of the target application's range/watchdog state handling; it does not connect to PhantomStub or demonstrate a before/after fault-injection run.

## QNX build

The following targets are provided for an environment with QNX SDP 8.0 sourced. They have not yet been Runner-verified:

```sh
make qnx-aarch64le
# or
make qnx-x86_64
```

## Demo pitch

PhantomStub makes selected resource-manager and message-passing failures repeatable, so teams can observe how software responds to the same modeled fault schedule.

## Scope and limitations

PhantomStub models behavior at the resource-manager and message-passing boundary. It does not emulate registers, direct MMIO, hardware interrupts, or true hardware timing. Results depend on the modeled device specification, scenario, and available observations. See [docs/limitations.md](docs/limitations.md).

## Project documentation

- [Device specification format](docs/device-spec.md)
- [Scenario format](docs/scenario-format.md)
- [Fault catalogue](docs/fault-catalogue.md)
- [Trace format](docs/trace-format.md)
- [Outcome observer](docs/outcome-observer.md)
- [QNX Runner guide](docs/runner-guide.md)
- [Limitations](docs/limitations.md)

## Contributing

See [CONTRIBUTING.md](CONTRIBUTING.md) for development and verification rules.

## License

MIT; see [LICENSE](LICENSE).
