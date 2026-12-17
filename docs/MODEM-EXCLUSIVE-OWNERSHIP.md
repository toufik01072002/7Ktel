# Exclusive modem ownership

## Decision

7Ktel is the sole userspace owner of the Samsung modem IPC endpoints while
Alpine Linux is running natively on the Galaxy A20 SM-A205W.

Android is fully shut down during this Alpine boot. Android RIL is therefore
not a runtime peer and no Android-to-Alpine handover is part of the normal
boot path. This does not remove the need to inspect Alpine processes and
verify the actual device state before enabling live IPC.

## Ownership model

- `7ktel-modemd` is the only component permitted to open
  `/dev/umts_ipc0` and `/dev/umts_ipc1`.
- The modem daemon owns both file descriptors for their complete lifetime.
- Every other 7Ktel component (SIM, registration, calls, SMS, USSD, audio
  coordination, and packet-data control) uses a protected local Unix socket.
- No client module opens an IPC node, even for a status query.
- One daemon instance is allowed. `7ktel-modemd` holds an advisory `flock`
  on `/run/7ktel/modemd.lock` for its complete lifetime. The lock file must
  be a regular file owned by the daemon effective UID with mode `0600`.
  A second cooperating daemon fails before creating its socket or initializing
  services. The kernel releases the lock when the daemon exits.
- Device permissions must grant access only to the daemon's dedicated
  service identity (or a narrowly controlled privileged launcher).
- The daemon must not expose arbitrary device operations, raw ioctl calls,
  or unrestricted read/write requests to clients.

## Important Linux limitation

A userspace lock file only coordinates cooperating 7Ktel processes. It does
not prevent an unrelated privileged process from opening a character device.
Likewise, Unix socket permissions do not by themselves restrict access to
the device nodes.

Before live transport is enabled, inspect the device-node owner, group and
mode on Alpine, identify all processes with open descriptors, and establish
a system-level access policy. Do not change permissions, groups, udev/mdev
rules, or OpenRC services until the existing Alpine configuration has been
captured and the user has approved the exact change.

The kernel driver may or may not enforce exclusive open. Do not assume it
does. Confirm the behavior from the exact installed Eureka source revision
and controlled testing before relying on it.

## Startup and shutdown contract

1. Start only after Alpine has mounted `/proc`, `/sys`, and `/dev`.
2. Verify both expected IPC nodes and their character-device identities.
3. Verify no process currently holds either endpoint.
4. Acquire the private daemon-instance lock before initializing services.
5. Validate socket directory ownership and restrictive permissions.
6. Only after the transport implementation is validated may the daemon open
   the IPC endpoints.
7. If either endpoint cannot be acquired or validated, fail closed; do not
   start partial telephony services.
8. On shutdown, stop accepting client requests, finish or cancel transactions
   safely, close the daemon-owned descriptors, and remove only the daemon's
   own runtime socket. Keep the lock file in place; the kernel releases the
   advisory lock when the process closes its descriptor.

Opening and closing the current Eureka misc-device endpoints can trigger
communication initialization and termination. Therefore, discovery and
ownership audits must continue to inspect `/proc/<pid>/fd` symlinks only.
They must not probe endpoints by opening them.

## Client API boundary

The local API exposes typed operations and asynchronous events, not raw SIPC5
frames or arbitrary file descriptors. Clients must authenticate through
filesystem permissions and all request fields must be validated.

The daemon serializes transport transactions and routes responses/events to
the appropriate subsystem. A request is not reported successful merely
because bytes were queued or written; the modem's protocol response and
resulting state transition are required.

## Validation gates

Live IPC remains disabled until all of the following are documented:

- exact source revision and configuration of the installed Eureka 4.4.302
  kernel;
- actual Alpine device-node major/minor numbers, ownership and mode;
- read-only process ownership audit from native Alpine;
- exact open/release/read/write semantics and exclusive-open behavior;
- SIPC5 and SBD transport behavior, including concurrency and framing;
- verified RIL command dialect and response/event routing;
- tests showing duplicate daemon startup fails without touching the modem;
- a controlled device test plan with recovery steps.

A clean ownership audit is evidence only for the instant it was collected.
It does not guarantee that another process cannot open an endpoint later.
