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

The socket is created with mode 0660 and its group is selected with `--client-group NAME` or `--client-gid GID`. Existing paths are never replaced. The parent directory must be traversable only by root and the dedicated `7ktel` group; the socket is owned by root:7ktel.
Only one request is handled per connection.

## API v1 wire format

Requests are UTF-8/ASCII command lines terminated by one newline. The maximum
request payload is 512 bytes, excluding the newline. The protocol prefix is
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

The socket is not world-writable. Kernel Unix-socket path permissions are the access-control boundary. The daemon does not reject clients based only on their primary GID, so supplementary membership in `7ktel` works. Only trusted users belong in that group. The APN profile directory remains root-owned mode 0700; only the daemon accesses it. No client other than the daemon may ever access modem device nodes.

## Validation

GitHub Actions builds under Alpine 3.24. Tests exercise API versioning,
status response, unsupported commands, request-size limits, and socket mode.
Passing tests validate the simulator and local protocol only; they do not
validate modem hardware or authorize live transport.
