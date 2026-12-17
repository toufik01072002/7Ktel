# Session-level SIPC5 transmission

`ktel_session_send_message()` accepts a logical payload and channel while the link is UP.

- Payloads fitting a basic SIPC5 frame use the basic encoder (including an optional extended header when requested).
- Larger payloads use the multi-frame encoder and the caller-supplied 7-bit multi-frame ID.
- The encoded byte stream is passed to the bounded TX stream API.
- The session owns the temporary encoding buffer only for the duration of the call; the TX callback must consume/copy bytes synchronously.
- The session and TX pump must be serialized by their owner.
- The session does not open a modem device or choose a hardware transport.

The legacy `ktel_session_send()` API remains available for an already-encoded single frame. The stream TX API has a separate 1 MiB-plus-overhead bound so the original single-frame limit remains unchanged.
