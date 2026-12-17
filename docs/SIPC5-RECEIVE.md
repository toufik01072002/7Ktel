# SIPC5 receive pipeline

The `ktel_sipc5_rx` module connects the existing stream decoder to the
existing channel router. It accepts byte fragments supplied by a caller,
decodes complete SIPC5 messages, and queues their payloads by route class.

The module is deliberately hardware-independent:
- It does not open, read, poll, or write any device.
- It does not issue ioctls or control modem power.
- It does not create threads or own the router.
- The caller owns the router and serializes calls to the receive pipeline.

The statistics distinguish input bytes, decoded messages, successfully routed
messages, decode errors, and route errors. A route failure is propagated to
the caller; the receive decoder resets its in-progress stream on callback
failure according to its existing error contract.

This is a userspace integration boundary for future transport adapters.
It is not yet connected to `/dev/umts_ipc0` or the SBD shared-memory transport.
