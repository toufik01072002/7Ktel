# 7Ktel architecture

## Purpose and target

7Ktel is a standalone Alpine Linux telephony and mobile-connectivity
subsystem for the Samsung Galaxy A20 SM-A205W (Exynos 7884B / 7885
platform family). It runs in Alpine userspace. Android remains the host
environment and is outside the configuration-management scope.

The architecture is staged: protocol metadata can be parsed offline, but
no live modem endpoint is used until the exact kernel transport and RIL
ownership have been verified.

## Logical components

- **Core daemon (7kteld):** owns approved modem sessions, serializes
  requests, tracks state, and exposes a restricted local control API.
- **Transport/backend:** discovers validated modem interfaces and handles
  framing, message parsing, timeouts, and reconnect behavior.
- **SIM manager:** SIM presence/readiness and PIN/PUK state.
- **Network registration manager:** registration state, operator, and
  radio technology.
- **Call manager:** incoming/outgoing call state, answer, reject, and hang-up.
- **Audio backend:** separate call-audio path, enabled only after hardware
  routing and PCM behavior are demonstrated.
- **SMS service:** PDU encoding/decoding, storage, and delivery reports.
- **USSD service:** request/response transactions where supported.
- **Connectivity manager:** APN profiles, packet-data lifecycle, and Alpine
  interface/address/route/DNS configuration with preview and rollback.
- **Client/UI:** daemon API client; it must not access modem devices directly.
- **Alpine packaging:** optional package and OpenRC integration without
  replacing unrelated system configuration.

## Host and device ownership

Only the daemon/backend may own modem device handles. Clients submit
validated requests over a protected Unix socket.

Android host networking and Android RIL services must not be modified.
Before live modem access, 7Ktel must prove that Android RIL has released
the relevant IPC endpoints or that a documented safe broker/handover exists.
No concurrent competing reader/writer is permitted.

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
2. Device nodes, sysfs relationships, and process ownership on target.
3. SIPC5 framing and SBD transport details.
4. Channel IDs, formats, open/read/write/ioctl semantics.
5. RIL command dialect, transaction IDs, notifications, and error handling.
6. Safe Android-RIL handover or proof that no Android RIL owns the endpoints.
7. Sanitized fixtures and a controlled hardware test plan.

## Build and test layers

1. Alpine/musl build and static checks on GitHub Actions.
2. Unit tests for SIPC5 framing, encoders, and state machines.
3. Protocol simulation with synthetic or sanitized fixtures.
4. Read-only hardware discovery on the SM-A205W.
5. Controlled hardware tests, one subsystem at a time.
6. Alpine packaging and OpenRC lifecycle tests.

A successful build is not proof of modem, SIM, voice, SMS, or data service.
