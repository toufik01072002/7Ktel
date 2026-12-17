# SIPC5 encoder

7Ktel supports basic SIPC5 frames and multi-frame logical messages.

- Basic frames use a 4-byte header or a 6-byte extended-length header.
- Multi-frame messages use a 5-byte header and a 7-bit message ID.
- The MORE bit is set on every fragment except the last one.
- Multi-frame fragment lengths use the 16-bit length field; each fragment carries at most 65,530 payload bytes.
- Optional 8-byte alignment padding is zero-filled per fragment.
- A logical message is limited to 1 MiB by the encoder.
- The caller provides the output buffer; the function reports the required wire length through the output parameter only on success.

The round-trip test encodes a 70,000-byte message into multiple fragments, then feeds the resulting byte stream to the existing decoder in smaller chunks and verifies exact reconstruction. This remains hardware-independent: no modem device or ioctl is accessed.
