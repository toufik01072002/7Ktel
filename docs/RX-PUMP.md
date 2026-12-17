# 7Ktel receive pump

The receive pump is a bounded adapter boundary between an owner-provided byte
source and the existing session/SIPC5 receive pipeline.

- The caller supplies a read callback and owns its context and resources.
- Each call reads at most 4096 bytes into a private stack buffer.
- Positive callback results are passed to `ktel_session_feed()`.
- Zero means end-of-stream and is reported as `-ENODATA`.
- Negative results must be negative errno-style values and are propagated.
- The callback must never report more bytes than the supplied capacity.
- The pump does not open paths, create descriptors, poll, read, write, or issue
  ioctls itself. It has no built-in device adapter.
- The session must outlive the pump. The caller serializes pump calls and
  session lifecycle changes.

This module does not claim that the modem is online. Tests use only an in-memory
fake reader. No hardware node or shared-memory transport is accessed.
