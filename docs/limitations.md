# Limitations & Scope

PhantomStub operates strictly at the **QNX resource-manager and message-passing boundary**:
- `resmgr_attach`, `iofunc` (`read`, `write`, `open`, `close`), `devctl`
- `name_attach`, `MsgSend` / `MsgReply`, pulses

## Out of Scope

PhantomStub does **not** emulate:
- Register-level hardware
- `mmap_device_io` or direct MMIO
- Hardware interrupts
- Cycle-accurate or real hardware timing

Fidelity depends on the accuracy of the JSON device spec and recorded traces.
