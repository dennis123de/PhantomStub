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
