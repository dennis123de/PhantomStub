# Contributing to PhantomStub

## Constraints

- **Language:** C11 (`-std=c11 -Wall -Wextra -Werror`). No C++, no GNU extensions in core code.
- **Target:** QNX SDP 8.0 (`qcc` for `aarch64le` and `x86_64`).
- **Portability:** All QNX-specific calls live in `src/qnx/`. Core logic (`src/core/`) must compile and pass unit tests on a plain Linux host using `src/host_mock/`.
- **Dependencies:** Only vendored `cJSON` (MIT) in `third_party/cjson/`. No other third-party runtime libraries.

## Workflow

1. **Pick an issue:** Choose an unassigned issue with satisfied dependencies.
2. **Branch:** Create a short-lived feature branch from `main` (e.g., `feat/12-devctl-handler` or `fix/8-spec-errors`).
3. **Implement & Test on Host:**
   - Keep functions small and C11-clean.
   - Add unit tests in `tests/unit/`.
   - Run `make host` and `make host-test` locally before opening a PR.
4. **Open a Pull Request:**
   - Reference the issue (`Closes #N` for `host-testable` issues; `Part of #N` or `Ready for Runner #N` for `runner:qnx` issues).
   - Host CI (`.github/workflows/host-ci.yml`) **must pass** before merging.

## Definition of Done

### For `host-testable` issues
- Code compiles cleanly with `-std=c11 -Wall -Wextra -Werror`.
- Unit tests cover the new behavior and pass in `make host-test` on CI.
- Documentation is updated if formats/APIs changed.
- PR is reviewed and merged to `main`.

### For `runner:qnx` issues
Only one team member (the **QNX Runner**) has QNX SDP 8.0 access. Therefore:
- **Issues labelled `runner:qnx` MUST NOT be closed from host testing alone.**
- Never claim something works on QNX unless the QNX Runner has posted evidence on the issue.
- Before handing an issue to the Runner:
  1. Ensure `tools/collect_evidence.sh` supports the feature.
  2. Post a comment on the issue with the **exact commands** the Runner should execute.
  3. Move/mark the issue as **Ready for Runner**.
- The Runner builds on QNX SDP 8.0, runs the commands, runs `tools/collect_evidence.sh`, and attaches the resulting evidence zip to the issue before closing it.
