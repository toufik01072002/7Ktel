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

## Implemented SIM observer bridge (software path)

- The daemon polls the privileged Android 11 companion over the abstract
  `@7ktel-radio-sim` socket.
- The peer UID is checked before a state line is accepted.
- `status` reports `android_sim_bridge` and `hardware_access=true` only
  while a valid Android framework SIM snapshot is being received; otherwise
  it reports `offline` and `hardware_access=false`.
- The daemon log distinguishes Android SIM observation from direct modem IPC.
  The bridge does not expose subscriber identifiers.

This is a read-only SIM-state bridge, not a complete radio backend.

## Not implemented

- Verified A205W vendor RIL command dialect and transaction/event mapping.
- Live SIPC5/SBD device transport and modem request engine.
- SIM/PIN/PUK operations and live network registration queries.
- SMS, USSD, voice call control, or call audio.
- Real packet-session activation/deactivation.
- Verified Alpine route and DNS configuration for an active modem session.

## Ownership decision and safety boundary

Alpine runs natively on the SM-A205W while Android is shut down. The
architecture designates `7ktel-modemd` as the sole userspace owner of
`/dev/umts_ipc0` and `/dev/umts_ipc1`. All feature modules must use its
typed local API and must never open modem endpoints themselves.

The read-only ownership audit is point-in-time evidence, not a reservation.
A lock file coordinates cooperating 7Ktel daemons only; it cannot prevent
an unrelated privileged process from opening a character device. Device
permissions and the installed kernel driver's actual open semantics must
be validated before live IPC is enabled. See
docs/MODEM-EXCLUSIVE-OWNERSHIP.md.

## Source-validation caveat

The public Eureka source reviewed is recorded by commit in
docs/RESEARCH-SIPC5.md. The exact source revision used to build the installed
R24U kernel must still be matched before live IPC is enabled.
