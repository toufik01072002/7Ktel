# SM-A205W mobile-data protocol evidence and activation gate

Target: Galaxy A20 SM-A205W
Firmware analyzed by the project: A205WVLSCCWD1
Branch: feature/transport-core-v1

## Evidence already in this repository

`src/a205w_data_protocol.c` contains two payload serializers recovered from
that exact firmware's `vendor/lib64/libsec-ril.so`:

1. `IpcProtocol41Data::IpcTxSetDataCallEstablish(bool)`
   - 8-byte payload.
   - Encoded command field: `0x0203`.
   - Encoded message type field: `3`.
   - Last byte: `1` for enabled, `2` for disabled.
2. `IpcProtocol41Data::IpcTxSetMobileDataSetting(bool, bool)`
   - 9-byte payload.
   - Encoded command field: `0x1d0d`.
   - Encoded message type field: `3`.
   - Two boolean bytes are serialized, but their exact product semantics are
     not mapped to the independent user-facing mobile-data toggle.

The serializers are pure byte encoders. They do not open modem nodes, create
SIPC5 frames, transmit commands, or interpret modem responses. Their unit test
checks byte-for-byte output only.

## Cross-check from the open Samsung RIL implementation

The public `Ksys-labs/samsung-ril` implementation documents a *different,
legacy Samsung IPC GPRS flow*. It performs a sequence involving:

- optional GPRS port-list setup;
- PDP definition with APN;
- PDP context enable with authentication parameters;
- modem IP-configuration notification;
- GPRS call-status notification;
- interface activation and interface-name lookup;
- data-call-context query and deactivation.

Its dispatcher handles `IPC_GPRS_IP_CONFIGURATION`,
`IPC_GPRS_CALL_STATUS`, and `IPC_GPRS_PDP_CONTEXT`. This is useful
architectural evidence for the kinds of modem events a Samsung data-call
manager must handle. It is **not** proof that these legacy command IDs,
payload structures, or ordering apply to A205WVLSCCWD1's Protocol 41 path.

## Required A205W-specific evidence before enabling the backend

Do not infer the response command IDs or transaction rules from the two
serializers. The following must be recovered from the exact A205W firmware
and matched against the running kernel transport:

1. Full logical message framing and routing for Protocol 41 data messages.
2. Response/acknowledgement command and success/failure payload for
   `DataCallEstablish`.
3. Whether a distinct PDP/APN context setup message is required, including
   APN/authentication field encoding.
4. The authoritative modem indications for session active, session failed,
   assigned IPv4/IPv6, DNS, and deactivation completion.
5. Transaction/sequence correlation and timeout/retry rules.
6. How the modem maps a confirmed session to the correct `rmnetN` interface.
7. Whether the interface is already configured by the kernel/vendor path or
   requires userspace address/route configuration.

## Safe controller contract

The independent controller must expose request, observed state, and confirmed
result as separate concepts:

- `disabled` / `enabled` only after modem-confirmed completion;
- `activating` / `deactivating` while awaiting the corresponding response;
- `failed` with a bounded error category on a negative response or timeout;
- `unknown` after daemon restart until state is reconciled with the modem.

A request accepted by the local Unix socket is not a successful data call.
The controller must not report enabled merely because a command was queued or
an `rmnet` interface exists.

Only `7ktel-modemd` may own the modem transport. The controller must not
depend on `telephony-ui` or the legacy `telephony.sock`. APN credentials must
not be logged or returned in status responses.

## Network configuration boundary

After a modem-confirmed session and verified link properties, a separate
network-configuration stage may apply the required address and DNS settings
only to the modem-selected `rmnetN` interface. Route changes must be
transactional and scoped to that interface. Existing Wi-Fi/Ethernet routes
and DNS must remain untouched. Roll back only changes made by 7Ktel.

## Current implementation status

- A205W command payload serializers: present; unit-tested as byte encoders.
- Independent controller API: present.
- Production data backend: intentionally unavailable (`-ENOTSUP`).
- Live modem TX/RX for mobile data: not enabled.
- A205W response/event decoder and confirmed PDP lifecycle: not yet validated.
- Real 4G activation: not yet demonstrated.

The next code milestone is a response/event model and offline decoder tests
based only on verified A205W response captures or firmware symbols. Do not
wire the serializers to the live transport until that evidence exists.


## Independent controller transition model (offline-only)

The repository now includes `data_control_machine`, a transport-independent
state transition model. It represents `unknown`, `activating`,
`deactivating`, `enabled`, `disabled`, and `failed` separately. Each new
request receives a monotonically increasing generation token; completion
with an older token is rejected as stale. A daemon restart begins at
`unknown`, and reconciliation changes the state only when an authoritative
observation is supplied.

This component performs no modem I/O and is not connected to the production
backend. Its unit tests validate state transitions, stale-completion
rejection, error retention, and generation overflow only. They are model
unit tests, not protocol or hardware tests. A future backend may call the
completion/reconciliation functions only after verified A205W modem
responses or indications.


## Bounded operation deadlines

The offline state model accepts a caller-supplied monotonic timestamp and a nonzero timeout for each pending operation. Before the deadline, expiration returns `-EAGAIN`; at or after it, the operation becomes `failed` with `-ETIMEDOUT`. Late completions are rejected by generation token. No clock is read internally and no retry or modem command is generated. Only a verified backend result may complete an operation.
