# 7Ktel route dispatcher

## Purpose

The dispatcher connects the SIPC5 router queues to independent 7Ktel
subsystems. It is a userspace-only component and does not access modem device
nodes, issue ioctls, configure network interfaces, or change Alpine services.

## Consumer contract

Each route class may have one registered callback. A callback receives a
read-only `ktel_route_message` and its private context pointer. The message
and payload are borrowed only for the duration of the callback; a consumer
must copy any data it needs to retain. The dispatcher releases the message
after the callback returns.

Calling dispatch for a route without a registered callback returns
`-ENXIO` and leaves the queued message untouched. An empty registered queue
returns `-EAGAIN`. A successful callback increments that route's delivered
counter.

Callbacks are synchronous and must not block waiting for modem or network
I/O. The router and dispatcher are currently single-threaded and are not
internally synchronized. Callers must serialize registration, enqueue and
dispatch operations. Add synchronization before introducing worker threads.

## Current consumers

No production subsystem callbacks are registered yet. The daemon creates the
dispatcher but intentionally leaves all six routes unclaimed until the
corresponding independent subsystem is implemented and tested.

The daemon API command `7KTEL/1 dispatch-stats` reports whether each route
has a consumer and how many messages it has delivered. All routes currently
report `registered:false` and `delivered:0`.

## Safety boundary

This is dispatch infrastructure only. It does not read from or write to
`/dev/umts_ipc0`, `/dev/umts_rfs0`, `/dev/umts_ipc1`, or any other modem
interface. It does not reuse `libsamsung-ipc` or the legacy A20 daemon.
