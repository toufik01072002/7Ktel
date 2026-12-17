# 7Ktel local client library

`lib7ktel-client.a` is the small C client library for local 7Ktel services.
It communicates only with `7ktel-modemd` through its Unix-domain socket. It
does not open modem, IPC, RFS, network, or diagnostic device nodes.

## Build and install

The normal `make` target builds the static library. `make install` installs:

- `lib7ktel-client.a` under `$(PREFIX)/lib`;
- `7ktel/client.h` under `$(PREFIX)/include`.

## API

Include `7ktel/client.h` and call:

```c
char response[KTEL_CLIENT_RESPONSE_MAX];
int rc = ktel_client_request(NULL, "sim-status",
                             response, sizeof(response));
```

A NULL socket path selects `/run/7ktel/modemd.sock`. Commands are restricted
to lowercase letters, digits, and hyphens; the library adds the API v1 prefix
and newline itself. One JSON response line is returned without its newline.
The default I/O timeout is two seconds.

The function returns zero on success or a negative errno value. It rejects
relative/oversized socket paths, invalid command strings, malformed responses,
and responses that do not fit the caller's buffer. The library does not parse
JSON; consumers must validate response fields and API versions themselves.

## Ownership and security

The daemon remains the only component that may eventually own modem transport
interfaces. This library is a local API client, not a modem transport driver.
All current daemon responses explicitly report hardware access as disabled.

## Command-line client

The `7ktelctl` executable uses the same client library and never accesses
hardware directly. It sends one supported daemon command and prints the
JSON response unchanged:

```sh
7ktelctl status
7ktelctl sim-status
7ktelctl sim-set-ready
7ktelctl sim-set-absent
7ktelctl sim-identity
7ktelctl event-stats
7ktelctl events-next
7ktelctl --socket /run/7ktel/test.sock route-stats
```

The supported commands are `status`, `version`, `sim-status`, `sim-set-unknown`, `sim-set-absent`, `sim-set-not-ready`, `sim-set-pin-required`, `sim-set-puk-required`, `sim-set-ready`, `sim-set-error`,
`sim-identity`, `event-stats`, `events-next`, `route-stats`, and
`dispatch-stats`, `data-control-status`, `data-enable`, and `data-disable`. The optional `--socket` argument selects an alternate
absolute Unix socket path. A daemon/API error is returned as JSON; transport
errors are reported on standard error with a nonzero exit status.

## Independent mobile-data control (API v1)

The touchscreen and CLI use the following commands independently of
`telephony-ui` and its legacy socket:

- `data-control-status`: returns the controller state and whether a verified
  hardware backend is available;
- `data-enable`: requests packet-data activation;
- `data-disable`: requests packet-data deactivation.

The current backend is deliberately fail-closed: it reports
`state=unavailable`, `backend_available=false`, and returns
`data_backend_unavailable` for both write commands. It does not send guessed
SIPC commands or claim that packet data changed. The UI enables the toggle
only when the backend is available and its state is explicitly confirmed as
`enabled` or `disabled`. A successful command response must be followed by
a matching state read-back before the UI can display the new state.

## SIM state control (API v1)

The daemon accepts the explicit local-control commands `sim-set-unknown`,
`sim-set-absent`, `sim-set-not-ready`, `sim-set-pin-required`,
`sim-set-puk-required`, `sim-set-ready`, and `sim-set-error`.
These commands change only the daemon's in-memory SIM model and publish
normal SIM events. They do not query, authenticate, power, reset, or otherwise
operate the modem. They are intended for controlled service integration and
simulation until a verified hardware event source is implemented. Access is
restricted by the daemon's existing Unix peer-credential policy.
