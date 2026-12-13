# Demo target

This directory contains a small standalone C11 sensor-consumer example. The executable accepts one sensor value, initializes a target state machine with a configured range and watchdog timeout, processes one update, and prints the resulting state and output.

Build it with the host target:

```sh
make host
./build/demo_target 120
```

The program is not connected to PhantomStub's scenario runner or QNX resource-manager layer. It is not currently an end-to-end fault-injection demonstration. The watchdog is evaluated from the elapsed time passed to the update function; this one-sample CLI does not wait for a real timer or sensor stream.
