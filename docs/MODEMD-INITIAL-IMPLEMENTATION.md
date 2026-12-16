# 7ktel-modemd: initial implementation

## Current milestone

This is the independent daemon foundation. It is intentionally a **simulation-only**
service. It does not open, read, write, poll, or issue ioctls on any modem node.

## Build

```sh
make
make check
```

The dedicated GitHub Actions workflow builds inside Alpine 3.24 on a native
ARM64 runner and publishes the two binaries as an artifact.

## Run a local simulation

Create the runtime directory first, then:

```sh
mkdir -p /run/7ktel
/usr/bin/7ktel-modemd --serve
```

The default API socket is `/run/7ktel/modemd.sock`. A different absolute
socket path can be supplied with `--socket`. The socket is created with mode
0660. Existing paths are never replaced. The daemon removes the socket it
created when it exits normally.

The initial newline-delimited request vocabulary is deliberately small:

- `status`: returns daemon version, simulation mode and hardware-disabled state.
- `version`: returns the daemon version.
- Any other request returns `unsupported_request`.

This is a temporary development API, not yet a stable public protocol.
No control command is implemented.

## Safety properties

- The source contains no modem device path and no modem open/read/write/ioctl.
- No legacy service is stopped, signalled, or modified.
- No OpenRC service file is installed or enabled.
- No network interface, route, DNS, audio service, or mixer is changed.
- The daemon refuses to replace an existing socket path.
- The test suite verifies the simulation response and socket permissions.

## Next engineering steps

1. Validate build and tests on the native ARM64 GitHub runner.
2. Define a versioned, length-bounded local API and client authentication policy.
3. Add a transport abstraction and offline SIPC5/SBD tests without hardware access.
4. Audit Eureka R24U transport behavior and ownership semantics.
5. Only after review, implement a separate opt-in hardware backend with fail-closed
   ownership checks and explicit handover. Do not enable it by default.
