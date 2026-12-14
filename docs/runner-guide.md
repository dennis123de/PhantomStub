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

Copy the matching binary to the QNX target. Start it in the background and
retain its PID:

```sh
./phantom_hello_aarch64le > build/hello_server.log 2>&1 &
PHANTOM_PID=$!
# Use phantom_hello_x86_64 instead for the x86_64 build.
```

Verify that the resource path exists, read the greeting, then send SIGTERM and
confirm a clean exit and path removal:

```sh
test -e /dev/phantom_hello
cat /dev/phantom_hello
kill -TERM "$PHANTOM_PID"
wait "$PHANTOM_PID"
test ! -e /dev/phantom_hello
```

The expected `cat` output is `Hello from PhantomStub resource manager`. Repeat
with SIGINT if desired. Capture the build output and `cat` output in files,
then pass the latter to the evidence collector:

```sh
./tools/collect_evidence.sh 5 build/hello_cat_output.txt
```

Attach the archive to issue #5. This smoke test is a foreground process; clean
signal-driven path detachment is covered separately by issue #15.

## Issue #13: concurrent clients

With the hello resource manager running, build the test client for the same
target architecture:

```sh
make qnx-multiclient-aarch64le
# or
make qnx-multiclient-x86_64
```

Copy and run the matching `qnx_multiclient` binary on the target:

```sh
./qnx_multiclient_aarch64le > build/multiclient_output.txt 2>&1
# or ./qnx_multiclient_x86_64 > build/multiclient_output.txt 2>&1
```

The client starts two threads. Each opens `/dev/phantom_hello`, reads the
complete greeting through its own descriptor, and closes it. Both must finish
with `PASS: two concurrent clients read independent full greetings`. The
server's extended OCB also keeps a per-open read counter; the QNX iofunc layer
provides per-OCB locking, while its default attribute locking protects shared
resource attributes.

Collect the captured client output and attach the resulting archive to issue
#13:

```sh
./tools/collect_evidence.sh 13 build/multiclient_output.txt
```

## Issue #39: demo and determinism evidence

Build the full application and the scenario-driven demo for the target
architecture:

```sh
make qnx-aarch64le qnx-demo-aarch64le
# or
make qnx-x86_64 qnx-demo-x86_64
```

On the matching QNX SDP 8.0 target, run the evidence script with the matching
demo executable:

```sh
DEMO_BIN=./build/demo_scenario_aarch64le ./tools/run_demo_evidence.sh build/demo_evidence
# or use demo_scenario_x86_64
```

The script requires the modeled out-of-range run to exit 1, captures the fixed
passing run, and checks that two same-seed passing traces and reports match
byte-for-byte. Package all run logs, reports, traces, and the scenario summary:

```sh
./tools/collect_evidence.sh 39 \
  build/demo_evidence/failing_run.txt \
  build/demo_evidence/failing_report.json \
  build/demo_evidence/failing_trace.jsonl \
  build/demo_evidence/fixed_run.txt \
  build/demo_evidence/fixed_report.json \
  build/demo_evidence/passing_trace_1.jsonl \
  build/demo_evidence/passing_trace_2.jsonl \
  build/demo_evidence/determinism_run.txt \
  build/demo_evidence/determinism_report.json
```

The demo coverage JSON lists all catalogued fault types and their observed
trigger counts; only `out_of_range` is exercised by this demo. It does not
establish runtime coverage for every type. QNX execution and any additional
fault scenarios required by the team remain outstanding before #39 can close.
