# Implementation status

## Milestone 0.1.0 — read-only discovery

Implemented:
- Alpine/musl-compatible C command-line utility.
- Reads MIF Device Tree properties when exposed by the running kernel.
- Checks modem device-node presence without opening those nodes.
- Reports rmnet operstate, carrier, packet counters, and assigned IPs.
- Does not alter Alpine network configuration.
- GitHub Actions build and smoke-test workflow.

## Milestone 0.2.0 — offline SIPC5 codec

Implemented:
- SIPC5 link-header decoder and encoder based on public Eureka kernel
  definitions reviewed in docs/RESEARCH-SIPC5.md.
- Validates start marker, header variants, frame lengths, multi-frame
  control, extended lengths, and AArch64 padding.
- Uses explicit little-endian decoding and bounds checks.
- Unit tests cover normal, padded, multi-frame, extended-length, truncated,
  invalid, and round-trip fragmented messages.
- No modem device is opened and no baseband communication occurs.

## Milestone 0.3.0 — transport core and ownership analysis

Implemented:
- Link lifecycle manager, SIPC5 receive pipeline, channel router,
  transaction dispatcher, event bus, and serialized TX/RX pump boundaries.
- Source analysis of misc-device open/release/read/write semantics,
  dangerous modem-control ioctl classes, and SBD shared-memory layout.
- Read-only `7ktel ownership` command inspects IPC device metadata and
  `/proc/<pid>/fd` symlinks without opening modem endpoints.
- Native-Alpine exclusive-owner decision and daemon/client boundary.

## Milestone 0.4.x — daemon, APN and independent data-control boundary

Implemented:
- `7ktel-modemd` with a protected Unix socket API and OpenRC service.
- Duplicate-instance protection using a private advisory lock; unsafe lock
  paths, symlinks, non-regular files and permissive lock modes are rejected.
- APN profile validation and secure storage; credentials are not returned
  by the status API.
- Read-only rmnet telemetry, including interface counters and observed IPs.
- Independent `data-enable`, `data-disable`, and
  `data-control-status` API operations.
- SDL2 touchscreen UI connected to the daemon API, independent of
  `telephony-ui` and `/run/telephony.sock`.
- Fail-closed production data backend and tests proving that unsupported
  operations are rejected rather than reported successful.
- Native and Alpine AArch64 GitHub Actions validation.

## oFono integration — read-only SIM and network observer

Implemented in 7Ktel:
- `src/ofono_backend.c` connects to the system D-Bus and reads the oFono
  `Manager.GetModems`, `SimManager.GetProperties`, and
  `NetworkRegistration.GetProperties` interfaces.
- SIM mapping uses oFono's `Present`, `PinRequired`,
  `CardIdentifier` (ICCID), and `SubscriberIdentity` (IMSI) properties.
- Network mapping reads registration state, radio technology, MCC/MNC,
  operator name, and signal strength percentage.
- `7ktel-modemd` uses oFono as the preferred read-only source and retains
  the A205W sysfs physical SIM detector as fallback when oFono is unavailable.
- The SIM and radio pages consume the daemon API; identifiers remain hidden
  from the public API.
- Mapping tests and Alpine AArch64/native CI validation are included.

Still in progress:
- The full Sailfish oFono + direct Binder plugin stack has built successfully
  for Alpine aarch64, including upstream plugin unit tests. The build pins
  libglibutil, libgbinder, libgbinder-radio, Sailfish oFono and
  `ofono-binder-plugin`; the final artifact workflow also packages the HIDL
  inventory utility and verifies the tarball checksum.
- The plugin uses the Alpine sysfs power-state adapter in
  `packaging/ofono-binder/binder_system_alpine.c`.
- A read-only `7ktel-binder-inventory` command and its `7ktel-binder-list`
  helper enumerate HIDL radio service names through libgbinder; they never
  open Samsung `umts_ipc` nodes or change modem state.
- The candidate A205W config expects one HIDL slot and disables oFono data
  control initially to protect the existing rmnet connection.
- No Binder radio service has yet been reached on the physical A205W.

## Not implemented or not hardware-validated

- Actual Android HIDL service availability from the Alpine runtime.
- Physical SIM state/ICCID/IMSI validation through the Binder plugin.
- PIN/PUK entry operations from the 7Ktel interface.
- SMS send/receive, USSD, voice call control, call audio and VoLTE.
- Real packet-session activation/deactivation through the Samsung RIL.
- Verified Alpine route and DNS configuration for an active modem session.

## Modem ownership decision and safety boundary

The selected integration uses the Samsung vendor RIL as the sole modem IPC
owner. It runs only inside a firmware-matched Android radio compatibility
runtime; oFono communicates with its Android Radio HIDL service over Binder.
7Ktel is a D-Bus client of oFono and must never open
`/dev/umts_ipc0` or `/dev/umts_ipc1` in this mode.

The alternative native SIPC5 mode is mutually exclusive and is not enabled.
Do not start a native 7Ktel transport while Samsung RIL owns the modem. Do not
start a second `cbd` or `rild`, register a competing IRadio response
callback, change rmnet routes/DNS, or modify boot/recovery/vbmeta partitions.

The Android radio compatibility runtime itself has not yet been assembled or
started on the phone. CI builds and unit tests do not prove hardware radio
operation. See docs/TELEPHONY-STACK-PORT-A205W.md and
docs/MODEM-EXCLUSIVE-OWNERSHIP.md.

## Source-validation caveat

The public Eureka source reviewed is recorded by commit in
docs/RESEARCH-SIPC5.md. The exact source revision used to build the installed
R24U kernel must still be matched before any native SIPC5 mode is considered.
