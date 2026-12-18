# Exclusive modem ownership

## Decision

Exactly one userspace stack owns the Samsung modem IPC endpoints while Alpine is running on the Galaxy A20 SM-A205W. The selected owner may be the matching Samsung RIL stack inside a minimal Android compatibility runtime, or a native 7ktel-modemd backend after a deliberate handover. The preferred first port is Samsung RIL because it reuses the vendor's established modem protocol and radio service stack.

The two ownership modes are mutually exclusive. Android compatibility services are not allowed to coexist with a native 7ktel transport that opens the same IPC nodes.

## Ownership model

- In Samsung-RIL mode, only the Samsung RIL/vendor transport process may open `/dev/umts_ipc0` and `/dev/umts_ipc1`; 7ktel-modemd is a client of its validated radio interface.
- In native mode, only `7ktel-modemd` may open those endpoints and it owns both descriptors for their complete lifetime.
- The active mode must be explicit in configuration and status; starting one mode must fail if the other owner is detected.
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

Before live transport is enabled, inspect the device-node owner, group and mode, identify all processes with open descriptors across Alpine and the compatibility runtime, and establish a system-level access policy. Do not change permissions, groups, udev/mdev
rules, or OpenRC services until the existing Alpine configuration has been
captured and the user has approved the exact change.

The kernel driver may or may not enforce exclusive open. Do not assume it
does. Confirm the behavior from the exact installed Eureka source revision
and controlled testing before relying on it.

## Startup and shutdown contract

1. Start Alpine base services and mount `/proc`, `/sys`, and `/dev`.
2. Verify the expected IPC nodes and their character-device identities without opening them.
3. Start exactly one selected owner: Samsung RIL compatibility runtime or native 7ktel-modemd.
4. In Samsung-RIL mode, start the matching Android init/property/Binder/HIDL dependencies and modem boot services before RIL; 7ktel-modemd connects only to the verified radio API.
5. In native mode, acquire the private daemon lock and validate socket permissions before opening IPC.
6. If the owner is ambiguous, the competing owner is present, or required services are missing, fail closed and do not start partial telephony services.
7. On shutdown, stop clients, finish/cancel transactions safely, stop the active owner, and release only resources owned by that mode.

Opening and closing the current Eureka misc-device endpoints can trigger
communication initialization and termination. Therefore, discovery and
ownership audits must continue to inspect `/proc/<pid>/fd` symlinks only.
They must not probe endpoints by opening them.

## Client API boundary

The Alpine-facing API exposes typed operations and asynchronous events, not raw SIPC5 frames or arbitrary file descriptors. In Samsung-RIL mode, the bridge consumes the radio interface and vendor unsolicited events. In native mode, the daemon serializes transport transactions and routes verified responses/events. A request is not reported successful merely
because bytes were queued or written; the modem's protocol response and
resulting state transition are required.

## Validation gates

Live IPC remains disabled until all of the following are documented:

- exact source revision and configuration of the installed Eureka 4.4.302 kernel, including Binder/HwBinder support if Samsung-RIL mode is selected;
- exact installed A205W firmware version and matching vendor radio binaries;
- actual Alpine device-node major/minor numbers, ownership and mode;
- read-only process ownership audit from native Alpine;
- exact open/release/read/write semantics and exclusive-open behavior;
- SIPC5 and SBD transport behavior, including concurrency and framing;
- verified RIL command dialect and response/event routing;
- tests showing duplicate daemon startup fails without touching the modem;
- a controlled device test plan with recovery steps.

A clean ownership audit is evidence only for the instant it was collected.
It does not guarantee that another process cannot open an endpoint later.
