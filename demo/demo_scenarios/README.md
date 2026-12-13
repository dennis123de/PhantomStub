# Demo scenarios

No end-to-end sensor fault scenarios are implemented here yet. The existing `demo_target` is a standalone host program and does not consume PhantomStub traces or scenario outputs. Do not present its output as a PhantomStub before/after result.

## Current host walkthrough

From the repository root:

```sh
make host
make host-test
./build/phantomstub validate specs/example_imu.json
./build/phantomstub validate scenarios/example_scenario.json
./build/phantomstub list-faults
./build/demo_target 120
```

This walkthrough demonstrates that the host build and tests run, that example inputs pass validation, that the CLI lists its fault kinds, and that the standalone demo target handles an in-range sample. It does not demonstrate QNX behavior, an injected fault reaching the target, or a failing-then-fixed application.

## One-minute presentation script

1. **Set expectations:** “PhantomStub is a prototype for repeatable fault modeling at selected resource-manager and message-passing boundaries. This walkthrough is host-only; QNX Runner verification is pending.”
2. **Build:** Run `make host` and `make host-test`.
3. **Inspect an input:** Run `./build/phantomstub validate specs/example_imu.json` and `./build/phantomstub validate scenarios/example_scenario.json`.
4. **Show modeled fault vocabulary:** Run `./build/phantomstub list-faults` and point to `docs/fault-catalogue.md`.
5. **Show the separate target example:** Run `./build/demo_target 120`. Explain that it is not wired to the scenario runner, so this is not evidence of fault injection or recovery.
6. **Close with limits:** Mention that MMIO, interrupts, and true hardware timing are outside scope, and QNX results require Runner evidence.

## Intended end-to-end demo (not yet available)

A future integrated demo should capture a reproducible failing run, apply a target-side fix, rerun with the identical seed, and include the report and determinism evidence. Until the target consumes the modeled scenario and those results are verified, do not claim this sequence has been demonstrated.
