# 7Ktel architecture (initial proposal)

## Design constraints

7Ktel is a standalone userspace subsystem for Alpine Linux on the Samsung Galaxy A20 SM-A205W. It must coexist with the existing Alpine installation. The architecture is deliberately staged: no modem protocol or device node is assumed to work until verified on the target phone.

## Logical components

- **Core daemon (7kteld):** owns modem sessions, serializes requests, tracks state and exposes a restricted local control API.
- **Transport/backend:** discovers and opens only validated modem interfaces; owns framing, message parsing, timeouts and reconnect behavior.
- **SIM manager:** SIM presence, readiness, PIN/PUK state and subscriber-independent status.
- **Network registration manager:** registration state, operator and radio technology.
- **Call manager:** call state machine for incoming, outgoing, answer, reject and hang-up operations.
- **Audio backend:** separate call audio path, enabled only after hardware routing and PCM behavior are demonstrated.
- **SMS service:** PDU encoding/decoding, message storage and delivery reports where supported.
- **USSD service:** request/response transactions where supported.
- **Connectivity manager:** packet-data session lifecycle and isolated interface configuration.
- **Client/UI:** future client of the daemon API; it must not access modem devices directly.
- **Alpine packaging:** optional package and OpenRC service integration, installed without replacing unrelated configuration.

## Trust and ownership boundaries

Only the daemon/backend should own modem device handles. Clients submit validated requests over a local Unix socket and receive state/events. The socket must be owned by a dedicated service account or root and must not be world-writable.

Suggested paths (subject to packaging review):

- Configuration: /etc/7ktel/
- Persistent state: /var/lib/7ktel/
- Runtime socket: /run/7ktel/control.sock
- OpenRC service: /etc/init.d/7ktel

The daemon must create runtime paths with restrictive permissions and validate file ownership and permissions.

## State model

Asynchronous modem notifications and explicit modem responses drive state transitions. A request is not considered successful merely because it was sent. The state machine must distinguish at least:

- request created
- request transmitted
- modem accepted or rejected
- operation completed
- timed out or transport lost

Call state, SIM state, registration state and packet-data state are separate state machines. A transport reconnect must invalidate stale in-flight transactions safely.

## Connectivity isolation

Packet-data activation is opt-in. The first implementation should discover the actual data interface and report its properties without changing global routes or DNS. Any later routing integration must be separately requested, narrowly scoped, reversible and tested with rollback. Never assume an interface name such as rmnet0.

## Audio isolation

The audio backend must not stop, kill or suspend desktop audio services. Before changing any mixer control, it must capture the exact prior values and restore them on hang-up, error, daemon shutdown and unexpected disconnect. No call audio feature is complete until bidirectional capture/playback and call routing are verified on hardware.

## Backend selection gate

Before implementing a production modem backend, document:

1. Actual device nodes and sysfs relationships on the running target kernel.
2. Driver and protocol source evidence for each interface.
3. Message framing and transaction identifiers.
4. Supported commands and unsolicited notifications.
5. Error handling, timeouts and reconnect behavior.
6. A reproducible capture or fixture with private subscriber data removed.

Do not infer modem compatibility solely from a similar Samsung device profile.

## Build and test layers

1. Static source checks and reproducible cross-build.
2. Unit tests for parsers, encoders and state machines.
3. Protocol simulation with recorded, sanitized fixtures.
4. Read-only hardware discovery on the SM-A205W.
5. Controlled hardware tests, one subsystem at a time.
6. Packaging and OpenRC lifecycle tests.

A successful build is not proof of modem, SIM, voice, SMS or mobile-data functionality.
