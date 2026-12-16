# Implementation status

## Milestone 0.1.0 — read-only discovery

Implemented:
- Alpine/musl-compatible C command-line utility.
- Reads MIF Device Tree properties when exposed by the running kernel.
- Checks modem device-node presence without opening those nodes.
- Reports rmnet operstate, carrier, packet counters, and assigned IPs.
- Does not alter Android host networking or Alpine network configuration.
- GitHub Actions build and smoke-test workflow.

## Milestone 0.2.0 — offline SIPC5 header parser

Implemented in this milestone:
- SIPC5 link-header metadata parser based on public Eureka kernel
  definitions reviewed in docs/RESEARCH-SIPC5.md.
- Validates start marker, minimum header length, frame length, optional
  multi-frame control field, extended-length field, and AArch64 padding
  length.
- Uses explicit little-endian decoding and bounds checks.
- Synthetic unit tests for normal, padded, multi-frame, extended-length,
  truncated, and invalid headers.
- Parser does not open modem devices or communicate with the baseband.

Not implemented:
- Live SIPC5 transport or SBD shared-memory access.
- RIL command protocol or request engine.
- SIM/PIN/PUK operations.
- Network registration and operator queries.
- SMS, USSD, voice call control, or call audio.
- Mobile-data activation or Alpine route/DNS management.

## Milestone 0.3.0 — kernel transport and RIL ownership analysis

Documented in docs/RESEARCH-RIL-SBD.md:
- misc-device open/release/read/write semantics;
- why even open/close can initialize or terminate modem communication;
- SIPC5 payload handling and kernel-side header construction;
- dangerous modem-control ioctl classes;
- SBD shared-memory descriptors and signalling dependencies.

Documented in docs/RESEARCH-VENDOR-RIL.md:
- A205W RIL channel identities;
- vendor RIL protocol-generation compatibility gate;
- exclusive-reader and Android-RIL handover requirements;
- evidence required before implementing command codecs.

Implemented in this milestone:
- read-only `7ktel ownership` command that inspects `/proc/<pid>/fd` symlinks
  for `umts_ipc0` and `umts_ipc1` without opening either modem node;
- smoke test for the ownership-audit safety contract.

Still not implemented:
- vendor RIL command codec;
- live RIL daemon or modem I/O.

## Source-validation caveat

The public Eureka source reviewed is recorded by commit in
docs/RESEARCH-SIPC5.md. The exact source revision used to build the
installed R24U kernel must still be matched before live IPC is enabled.
