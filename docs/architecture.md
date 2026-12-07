# Architecture (Stub)

PhantomStub separates platform-independent core logic from QNX SDP 8.0 system calls:

- `src/core/`: C11 core (spec parser, behavior engine, fault engine, scenario runner, PRNG, trace, report).
- `src/qnx/`: Thin QNX SDP 8.0 wrapper (`resmgr_attach`, `iofunc`, `devctl`, `name_attach`, `MsgSend`/`MsgReply`, pulses, OS primitives).
- `src/host_mock/`: Mock OS and resource-manager layer enabling full unit testing on Linux hosts.
- `src/cli/`: Command-line interface (`phantomstub`).

Detailed architecture diagrams and data flows will be added as modules are implemented.
