# Transport Core concurrency contract v1

## Decision

Transport Core v1 uses a **single-owner, serialized-call model**. One execution
context owns each `ktel_transport_t` instance and performs every operation on
that instance.

This is the initial contract for 7Ktel. It matches the modem-daemon design:
`7ktel-modemd` owns modem transport state and serializes modem transactions.
The transport layer does not create worker threads or impose a threading
runtime on its backends.

## Required caller behavior

For one transport instance, the owner must serialize:

- create and start;
- send and receive;
- stop;
- state inspection when it could overlap a state-changing operation;
- destroy.

No operation may overlap another operation on the same instance. In
particular, stop or destroy must not run while send or receive is in flight.
The owner must ensure all operations have returned before destroying the
instance.

Separate transport instances may be used by separate execution contexts only
when their backend contexts are also independent.

## Backend requirements

Backend callbacks are synchronous. A callback must not re-enter the public
Transport Core API for the same instance. A backend must not retain caller
buffers after its callback returns.

The simulator is subject to the same serialized-call rule. Its test-only RX
injection and TX extraction helpers also access its queues and must be called
by the same owner or otherwise externally serialized.

## Why there are no mutexes yet

The current daemon architecture already centralizes modem transactions. Adding
internal locks now would introduce lock ordering, callback, and shutdown
semantics without a demonstrated concurrent caller.

If a future design requires independent producer and consumer threads, that
will be a deliberate API revision. It must define queue ownership, wakeups,
cancellation, stop behavior, and destruction synchronization before adding
locks or asynchronous callbacks.

## Scope

This contract describes userspace API concurrency only. It does not describe
the Exynos SBD shared-memory synchronization protocol, cache coherency,
interrupt handling, or modem-side ownership. Those remain unverified and must
be researched separately before any hardware backend is enabled.
