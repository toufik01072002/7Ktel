# 7Ktel transmit pump

The transmit pump is a bounded writer boundary for complete, already-encoded
frames.

- The caller supplies the writer callback and owns its context/resources.
- The pump sends one frame at a time and handles partial writes.
- A zero-length write is treated as `-EPIPE`; negative errno-style errors
  are propagated.
- A callback must never report more bytes than requested.
- Each frame is limited to 65536 bytes and 1024 callback invocations.
- The pump does not construct SIPC5 headers, open devices, write descriptors,
  poll, or issue ioctls. No concrete hardware adapter is included.
- Callers serialize concurrent sends and must not assume a failed partial send
  can safely be retried from byte zero; the adapter must define recovery.

Tests use an in-memory fake writer. This module does not access the modem or
claim that a transport is online.
