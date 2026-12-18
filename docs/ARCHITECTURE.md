# 7Ktel architecture

## Purpose and target

7Ktel is a standalone telephony and mobile-connectivity subsystem running
natively in Alpine Linux on the Samsung Galaxy A20 SM-A205W (Exynos 7884B /
7885 platform family). The full Android framework, launcher, and Android user experience are not
booted. Alpine remains the primary operating system. A minimal, device-matched
Android compatibility userspace may run alongside Alpine solely to host the
Samsung RIL, radio HIDL/HwBinder services, and the exact support daemons they
require. In that model, the Samsung RIL stack owns modem IPC and 7Ktel acts as
a typed client/bridge; a native 7Ktel transport must never compete for the same
modem endpoints.

The architecture is staged: protocol metadata can be parsed offline, but no
live modem endpoint is used until the exact installed kernel transport and
the Alpine device state have been verified.

## Logical components

- **Android compatibility runtime:** minimal device-matched Bionic/Android service environment for the Samsung radio stack when required.
- **Samsung radio stack:** candidate owner of modem IPC through `rild`, `libsec-ril`, radio HAL, and associated modem boot/diagnostic services. It becomes the owner only after exact-firmware validation.
- **Radio bridge / 7ktel-modemd:** exposes typed operations and events to Alpine clients. It must use the selected owner's supported interface and must not open modem IPC nodes in parallel.
- **Native transport/backend:** optional alternative only if Samsung RIL cannot be operated. It must not coexist as a second owner; SIPC5 framing, response/event demultiplexing, timeouts, and reconnect behavior require exact validation.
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

Exactly one process/service owns `/dev/umts_ipc0` and `/dev/umts_ipc1`. The preferred first port is the matching Samsung RIL stack inside the Android compatibility runtime, with 7ktel-modemd acting as a client/bridge. If later evidence selects the native 7ktel transport instead, the Samsung RIL owner must be disabled cleanly before ownership transfer. Never allow both stacks to open the endpoints concurrently.

All other 7Ktel modules communicate through a protected typed local API, never raw device handles, arbitrary ioctl calls, or unrestricted IPC access. The owner audit must include processes in the compatibility runtime and Alpine. A private lock prevents duplicate 7Ktel daemon instances; it is
not, by itself, a system-wide access-control mechanism. Device permissions
and the actual kernel driver's open semantics must be validated before
live transport is enabled.

See [Exclusive modem ownership](MODEM-EXCLUSIVE-OWNERSHIP.md) and [A205W RIL runtime dependencies](A205W-RIL-RUNTIME-DEPENDENCIES.md).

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
