# SIPC5 frame encoder

7Ktel can encode one basic SIPC5 frame for a caller-selected channel.

- The encoder writes the basic 4-byte header or the extended 6-byte header.
- Extended length is selected automatically when the basic 16-bit length is insufficient; callers may also force it.
- Optional 8-byte alignment padding is zero-filled and included in the returned wire length.
- The encoder does not create multi-frame fragmentation, perform I/O, select modem channels, or access hardware.
- The caller owns the output buffer and must provide sufficient capacity.

The encoder is tested by decoding its output through the existing stream decoder, including extended-length and padding cases. No modem device is opened.
