# Transport Core API v1

## Purpose

The Transport Core is the narrow boundary between `7ktel-modemd` and a
transport implementation. It carries opaque complete byte frames in both
directions. It does not parse SIPC5 and does not implement SBD.

This separation is intentional:

- SIPC5 remains a protocol/framing layer above the transport.
- SBD/shared-memory is a future backend implementation detail.
- The daemon owns transport lifecycle and serialization.
- SIM, call, SMS, registration and connectivity services never use this API
  to access hardware directly; they use the protected daemon API.

## Data contract

A frame is an opaque byte sequence. The Transport Core must not inspect,
rewrite, prepend, strip, or reinterpret any byte. The SIPC5 layer is
responsible for validating and constructing protocol frames.

A successful `ktel_transport_send()` means only that the backend accepted
the complete frame according to its own queueing contract. It does not mean
that the modem received, accepted, or completed the request.

A successful `ktel_transport_receive()` returns one complete frame. A
backend must not return a partial frame as success. If no complete frame is
available, it returns `KTEL_TRANSPORT_AGAIN`.

The caller owns all buffers. A backend may not retain pointers supplied to
send or receive after the function returns.

## Lifecycle

1. `ktel_transport_create()` validates the backend vtable and creates the
   wrapper in CREATED state.
2. `ktel_transport_start()` starts the backend and moves to STARTED only on
   success.
3. send/receive are permitted only in STARTED state.
4. `ktel_transport_stop()` is idempotent and moves a started instance to
   STOPPED.
5. `ktel_transport_destroy()` stops if necessary, invokes backend destroy
   exactly once, and releases the wrapper.

A failed start leaves the wrapper in FAILED state. The caller must destroy
that instance and create a new one rather than attempting an implicit retry.
No reconnect policy is defined in API v1.

## Result semantics

- OK: operation completed at the transport boundary.
- AGAIN: nonblocking receive has no complete frame available, or a bounded
  backend queue has no free frame slot.
- TIMEOUT: reserved for a future timed operation; not emitted by the v1
  nonblocking API.
- INVALID: invalid pointer, length, vtable, or argument; a receive buffer that
  is too small also returns INVALID without consuming the queued frame.
- NOT_READY: operation is not valid in the current lifecycle state.
- CLOSED: backend has been stopped or closed.
- IO_ERROR: backend reported an I/O failure.
- NO_MEMORY: wrapper/backend allocation failed.

API v1 does not impose a universal maximum frame size. Each backend must
document and enforce any capacity limit it actually has. The simulator's
queue capacity is measured in frames, not bytes.

## Strict exclusions for API v1

There is no device path, file descriptor, ioctl, memory mapping, shared-memory
address, SBD descriptor, interrupt, doorbell, modem reset/power operation, or
hardware discovery API. The simulator is the only permitted backend during
this phase. No code in this component may open `/dev/umts_ipc0` or
`/dev/umts_ipc1`.

## Future SBD backend gate

Before implementing an SBD backend, inspect the exact installed Eureka
R24U source and document the real shared-memory structures, ownership rules,
cache coherency requirements, producer/consumer indices, notification
mechanism, ordering barriers, and kernel driver semantics. Do not infer
these from the SBD name or invent descriptor layouts.

## Synthetic test coverage

- backend vtable validation and API version mismatch;
- lifecycle transitions and idempotent stop;
- send/receive before start and after stop;
- zero-length frame rejection;
- preservation of binary frame bytes;
- no partial-frame success (undersized receive buffer leaves frame queued);
- bounded queue-full behavior;
- backend failure propagation;
- nonblocking empty receive.

These tests are synthetic and do not validate the modem hardware.
