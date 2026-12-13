# Limitations and scope

PhantomStub is a prototype for deterministic fault modeling at selected QNX resource-manager and message-passing interfaces. The current repository includes host-side scenario, trace, reporting, and mock layers plus a QNX-specific integration layer. The QNX layer has not yet been verified on QNX SDP 8.0; host builds and tests do not establish QNX compatibility or runtime behavior.

## Explicitly out of scope

PhantomStub does not provide:

- Register-level hardware emulation.
- `mmap_device_io` or other direct memory-mapped I/O (MMIO) emulation.
- Hardware interrupt generation or emulation.
- Cycle-accurate behavior or true hardware timing guarantees.

## Fidelity and observations

Scenario results describe the modeled device and fault schedule, not the physical device. Fidelity depends on the accuracy and completeness of the device specification, scenario, and any supplied traces. A deterministic seed makes a modeled run repeatable; it does not make the model equivalent to hardware.

Outcome classification is limited by the evidence supplied to the observer. For example, a timeout alone does not prove a process crash, and watchdog outcomes require explicit watchdog evidence. See [the outcome observer notes](outcome-observer.md).

## Demo boundary

The host demo target is a standalone sensor-consumer example. It does not currently communicate with PhantomStub, and the repository does not yet contain a verified end-to-end before/after demonstration of an application responding to injected faults.
