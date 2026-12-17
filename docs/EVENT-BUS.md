# 7Ktel event bus

The bounded event bus carries SIM status, authentication, and identity-changed
notifications without embedding ICCID, IMSI, PIN, or PUK values.

The FIFO holds 32 events. Publishing to a full queue returns -ENOBUFS and
increments a dropped counter; it never overwrites older events. Reading an
empty queue returns -EAGAIN. The API is synchronous and currently not
thread-safe; callers must serialize access until a dedicated worker model
and synchronization are introduced.

Events contain a type, monotonic producer-supplied sequence, and typed status
fields. This module does not poll hardware or produce SIM observations itself.
