# 7ktel-modemd: API v1 foundation

## Current implementation

The independent daemon remains simulation-only. It does not open, read, write,
poll, or issue ioctls on modem device nodes. No legacy daemon is stopped or
modified, and no modem control command exists.

The daemon exposes a local Unix-domain stream socket, defaulting to
`/run/7ktel/modemd.sock`. Create the parent directory before starting it:

```sh
mkdir -p /run/7ktel
/usr/bin/7ktel-modemd --serve
```

The socket is created with mode 0660. Existing paths are never replaced.
Only one request is handled per connection.

## API v1 wire format

Requests are UTF-8/ASCII command lines terminated by one newline. The maximum
request payload is 128 bytes, excluding the newline. The protocol prefix is
mandatory:

- `7KTEL/1 status\n`
- `7KTEL/1 version\n`

Responses are one-line JSON objects terminated by newline and include
`api_version: "1"`. Unknown commands return `unsupported_request`;
oversized or incomplete requests fail closed. No raw modem transport,
arbitrary ioctl, power, reset, firmware, crash, or dump operation is exposed.

The CLI can query the daemon without accessing modem endpoints:

```sh
7ktel daemon-status
7ktel daemon-status /run/7ktel/modemd.sock
```

## Client and privilege boundary

The socket is not world-writable. Mode 0660 is a filesystem permission
boundary, not a complete authorization design. Before installation, the
dedicated group and OpenRC service account must be designed and tested.
No client other than the daemon may ever access modem device nodes.

## Validation

GitHub Actions builds under Alpine 3.24. Tests exercise API versioning,
status response, unsupported commands, request-size limits, and socket mode.
Passing tests validate the simulator and local protocol only; they do not
validate modem hardware or authorize live transport.
