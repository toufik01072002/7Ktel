# 7Ktel event bus

The bounded event bus carries SIM status, authentication, and identity-changed
notifications without embedding ICCID, IMSI, PIN, or PUK values.

The FIFO holds 32 events. Publishing to a full queue returns -ENOBUFS and
increments a dropped counter; it never overwrites older events. Reading an
empty queue returns -EAGAIN. The API is synchronous and currently not
thread-safe; callers must serialize access until a dedicated worker model
and synchronization are introduced.

SIM model changes can use the `*_evented()` setters. They publish only when
the underlying value actually changes. Status changes produce
`sim_status`; ICCID/IMSI changes and identity clearing produce
`sim_identity_changed`; authentication changes produce
`sim_authentication`. Event payloads contain only the event type, sequence,
and typed status/authentication fields. Identifier contents are never copied
into the event queue.

If event publication fails (for example, the queue is full), the SIM model
change remains applied and the setter returns the event publication error.
The caller must inspect the model sequence and event-bus dropped counter;
it must not blindly retry the state mutation.

The event bus does not poll hardware or produce SIM observations itself.
The daemon currently remains in offline simulation mode and has no hardware
access.

## Socket API

Authorized local clients can request `7KTEL/1 events-next` to consume one
queued event. The response reports the event name, sequence, SIM status, and
authentication state; it never includes ICCID or IMSI values. If the queue is
empty, the daemon returns `empty: true` immediately. Clients may poll this
command and use `event-stats` to monitor queue depth and dropped events.

The daemon is still offline-only. No SIM event is generated from modem hardware
at this stage; events become available only when an internal SIM model update
publishes them.
