# Transport simulator v1

The simulator is an in-memory contract test backend only. It has independent
bounded TX and RX queues. It does not model Exynos SBD descriptors, shared
memory, cache maintenance, interrupts, doorbells, modem timing, or hardware
ownership rules.

- TX frames are copied into the simulator queue before send returns.
- RX frames are injected by the test harness and returned one complete frame
  at a time.
- Queue capacity is configured in frames, independently for TX and RX.
- A full queue returns AGAIN and does not overwrite an existing frame.
- If the caller's receive buffer is too small, receive returns
  BUFFER_TOO_SMALL, sets the output length to zero, and leaves the queued
  frame untouched.
- Binary bytes, including embedded zero bytes, are preserved.
- One-shot start/send/receive failures allow deterministic error-path tests.

The simulator follows the Transport Core serialized-caller contract. Calls
that access one simulator instance must not run concurrently.

The simulator deliberately has no device paths or file descriptors. Its
success only validates the API contract and synthetic queue behavior; it is
not evidence of SBD or modem compatibility.
