# Session-gated transmit

`ktel_session_send()` is the session-level entry point for transmitting an already-encoded frame through a caller-owned `ktel_tx_pump`.

- Sends are accepted only while the associated link state is `UP`.
- Calls while the link is not `UP` return `-ENETDOWN` without invoking the writer.
- The session does not own or destroy the transmit pump.
- The frame must already be encoded; this API does not construct SIPC5 headers or channel payloads.
- Session and pump calls must be serialized by their owner.
- Statistics distinguish accepted send calls/bytes from rejected sends.

The fake-writer test verifies that no bytes are emitted while down and that a frame is passed through while up. No modem node, descriptor, ioctl, or hardware transport is used.
