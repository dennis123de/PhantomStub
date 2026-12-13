# Outcome Observer

The outcome observer classifies deterministic scenario observations using only
explicit evidence available to the host and trace recorder.

| Outcome | Detection rule |
|---------|----------------|
| `recovered` | Final state is ready and no crash/watchdog/hung evidence |
| `degraded` | Final device state is degraded |
| `hung` | Caller supplies hung evidence; timeout alone is not a crash |
| `crashed` | Final state is failed or an explicit crash marker is observed |
| `watchdog_fired` | An explicit watchdog timeout marker is observed |

Detection limits:

- The host observer cannot distinguish a process crash unless the scenario or
  integration layer supplies an explicit crashed indicator.
- A silent non-response is classified as `hung` only with a timeout/heartbeat
  evidence source.
- A watchdog classification requires an explicit watchdog-fired trace or flag.
- State and trace evidence alone cannot prove application-level recovery; the
  expected state/value assertions must pass.

Scenario expectations may require final state, value bounds, fault trace
presence, and watchdog evidence.
