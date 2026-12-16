# 7Ktel architecture

## Purpose and target

7Ktel is a standalone telephony and mobile-connectivity subsystem running
natively in Alpine Linux on the Samsung Galaxy A20 SM-A205W (Exynos 7884B /
7885 platform family). Android is fully shut down during this Alpine boot;
Android RIL is not a runtime modem owner and no Android handover is part of
the normal operating model.

The architecture is staged: protocol metadata can be parsed offline, but no
live modem endpoint is used until the exact installed kernel transport and
the Alpine device state have been verified.

## Logical components

- **Modem daemon (7ktel-modemd):** sole userspace owner of modem IPC handles,
  serializes transactions, tracks transport state, and exposes a restricted
  local control API.
- **Transport/backend:** handles validated IPC endpoints, SIPC5 framing,
  response/event demultiplexing, timeouts, and reconnect behavior.
- **SIM manager:** SIM presence/readiness and supported PIN/PUK operations.
- **Network registration manager:** registration state, operator, and radio
  technology.
- **Call manager:** incoming/outgoing call state, answer, reject, and hang-up.
- **Audio backend:** separate call-audio path, enabled only after hardware
  routing and PCM behavior are demonstrated.
- **SMS service:** PDU encoding/decoding, storage, and delivery reports.
- **USSD service:** request/response transactions where supported.
- **Connectivity manager:** APN profiles, packet-data lifecycle, and Alpine
  interface/address/route/DNS configuration with preview and rollback.
- **Client/UI:** daemon API client; it must never access modem devices directly.
- **Alpine packaging:** optional package and dedicated OpenRC service without
  replacing unrelated system configuration.

## Exclusive modem ownership

Only 7ktel-modemd may open `/dev/umts_ipc0` and `/dev/umts_ipc1`. All other
7Ktel modules communicate with it through a protected Unix-domain socket.
The daemon serializes access and exposes typed operations, never raw device
handles, arbitrary ioctl calls, or unrestricted IPC read/write access.

Android is shut down in the target boot scenario, but 7Ktel must still audit
all Alpine processes and fail closed if another process already holds an
endpoint. A private lock prevents duplicate 7Ktel daemon instances; it is
not, by itself, a system-wide access-control mechanism. Device permissions
and the actual kernel driver's open semantics must be validated before
live transport is enabled.

See [Exclusive modem ownership](MODEM-EXCLUSIVE-OWNERSHIP.md).

## Alpine network configuration

Alpine network management is an intended 7Ktel feature, not a protected
read-only area. It is limited to the mobile-data session and explicit
user-selected policy. The manager must discover the actual rmnet device,
maintain APN/profile configuration, and use a transaction with state
snapshot, preview, apply, verification, and rollback. Global default route
or DNS changes require explicit confirmation. Existing Wi-Fi/Ethernet and
unrelated services remain untouched.

## State model

Asynchronous modem notifications and explicit modem responses drive state
transitions. A request is not successful merely because it was sent.
Distinguish request created, transmitted, accepted/rejected, completed,
timed out, and transport lost. SIM, registration, calls, and packet-data
state machines remain separate.

## Audio isolation

Do not stop or kill existing audio services. Snapshot mixer state before
any reversible call-session change and restore it on every exit path.
Voice is not complete until bidirectional audio and routing are verified.

## Backend selection gate

Before enabling a production modem backend, document:
1. Exact installed R24U source revision and driver configuration.
2. Device nodes, sysfs relationships, permissions, and Alpine process ownership.
3. SIPC5 framing and SBD transport details.
4. Channel IDs, formats, open/read/write/ioctl semantics and exclusive-open behavior.
5. RIL command dialect, transaction IDs, notifications, and error handling.
6. Sanitized fixtures and a controlled hardware test plan.
7. Duplicate-daemon and unauthorized-device-access tests.

## Build and test layers

1. Alpine/musl build and static checks on GitHub Actions.
2. Unit tests for SIPC5 framing, encoders, and state machines.
3. Protocol simulation with synthetic or sanitized fixtures.
4. Read-only hardware discovery on the SM-A205W.
5. Controlled hardware tests, one subsystem at a time.
6. Alpine packaging and OpenRC lifecycle tests.

A successful build is not proof of modem, SIM, voice, SMS, or data service.
