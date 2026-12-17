# 7Ktel SIM identity manager

The independent identity model is transport-independent. It holds validated ICCID
and IMSI values in process memory and tracks an authentication state. It does not
query the modem, persist identifiers, or write identifiers to logs.

ICCID validation accepts 19 or 20 decimal digits; IMSI validation accepts 14 or
15 decimal digits. Invalid updates return -EINVAL without changing the old value.
The clear operation wipes both buffers and resets authentication.

Authentication values are unknown, not_authenticated, authenticated, and rejected.
No PIN or PUK values are part of this API.

The daemon command 7KTEL/1 sim-identity exposes only availability booleans and
authentication state; it never returns ICCID or IMSI values. The current source
is offline and both availability flags remain false. No modem device access,
ioctl, APDU, AT command, network configuration, or persistent storage occurs.

The daemon initializes an empty identity object at startup and derives availability flags, authentication label, and sequence from that object. Since the hardware source is intentionally offline, these values remain false/unknown/zero until a future trusted protocol adapter updates the model.
