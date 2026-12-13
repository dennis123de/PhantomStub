# QNX Runner Guide

Only the QNX Runner has access to QNX SDP 8.0. All issues labelled `runner:qnx` require Runner verification before they can be closed.

## Setup

1. Source the QNX SDP 8.0 environment (`qnxsdp-env.sh`).
2. Build for your target architecture:
   ```sh
   make qnx-aarch64le
   # or
   make qnx-x86_64
   ```

## Running Verification & Collecting Evidence

1. Run the exact commands listed in the issue comment.
2. Run `tools/collect_evidence.sh` to package `uname -a`, `pidin`, tool version, git commit, scenario output, and report JSON:
   ```sh
   ./tools/collect_evidence.sh <issue_number> [scenario_output_file] [report_json_file]
   ```
3. Attach the generated `.zip` (or `.tar.gz` fallback) archive to the GitHub issue.

## Issue #5: hello resource-manager smoke test

On a QNX SDP 8.0 development host with the environment sourced, build for the
architecture that matches the target:

```sh
make qnx-hello-aarch64le
# or
make qnx-hello-x86_64
```

Copy the matching binary to the QNX target, then run it in a terminal and keep
it running:

```sh
./phantom_hello_aarch64le
# or ./phantom_hello_x86_64
```

From a second target terminal, verify the registered path and greeting:

```sh
cat /dev/phantom_hello
```

The expected output is `Hello from PhantomStub resource manager`. Stop the
smoke-test process with Ctrl-C after the check. Capture the build output and
the `cat` output in files, then pass the latter to the evidence collector:

```sh
./tools/collect_evidence.sh 5 build/hello_cat_output.txt
```

Attach the archive to issue #5. This smoke test is a foreground process; clean
signal-driven path detachment is covered separately by issue #15.
