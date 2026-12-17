# 7Ktel SIM state model

This module defines the protocol-independent SIM state exposed by 7Ktel.

## States

- `unknown`: no trusted observation has been received. This is the initial state.
- `absent`: the modem explicitly reports that no SIM is present.
- `not_ready`: a SIM is detected but not initialized or not yet usable.
- `pin_required`: SIM authentication requires a PIN.
- `puk_required`: SIM authentication requires a PUK.
- `ready`: the modem explicitly reports that the SIM is usable.
- `error`: the SIM status could not be determined because of an error.

SIM state is independent of modem power, modem registration, and packet-data connectivity.

## API

`ktel_sim_state_init()` initializes the state to `unknown` and sequence 0.
`ktel_sim_state_set()` validates and stores a status. The sequence increments only
when the value changes. Invalid values return `-EINVAL`.

The caller must serialize access; this model is not internally synchronized.
No PIN or PUK values are accepted, retained, logged, or exposed.

## Current integration boundary

The daemon reports `unknown` with source `offline`. No SIM status has yet been
read from the S327AP modem. This module performs no device I/O, AT commands,
SIPC5 requests, APDU exchanges, or ioctl calls. It does not claim that a SIM is
present or ready. Hardware integration requires a verified Samsung FMT request/
response mapping before any command is sent.
