# Vendor RIL protocol research — A205W compatibility gate

## What is established

The SM-A205W kernel exposes Samsung MIF/SIPC5 endpoints. The A205W
device-tree audit identifies two RIL application channels:

- umts_ipc0, channel ID 235 (0xEB), format IPC_FMT.
- umts_ipc1, channel ID 236 (0xEC), format IPC_FMT.

The R24U kernel source shows that these misc endpoints transport userspace
IPC payloads. The kernel itself adds/removes the SIPC5 link header around
those payloads. The Android vendor RIL normally owns the primary endpoint
on Samsung devices; the exact process ownership on the Alpine boot must
still be audited.

## Why legacy libsamsung-ipc cannot be assumed compatible

The Replicant-derived samsung-ril and libsamsung-ipc projects are useful
reference implementations for older Samsung modem generations. They are
not a drop-in proof of compatibility with the A205W's modem firmware.

The vendor RIL protocol generation, command IDs, payload structures,
transaction handling, and unsolicited event set must be identified for
the exact A205W firmware. In particular, do not assume that IPC4.1 command
tables, an AT-command interface, or a generic 3GPP AT stack can control this
SIPC5 endpoint.

Reference projects and research:

- Ksys-labs/samsung-ril:
  https://github.com/Ksys-labs/samsung-ril
- morphis/libsamsung-ipc:
  https://github.com/morphis/libsamsung-ipc
- Samsung Exynos RIL analysis and device-node routing:
  https://github.com/shurleyindustries/sd-android/blob/main/docs/shannon-modem-diagnostic-implementation.md
- Reverse engineering vendor RIL commands (BaseMirror paper):
  https://zhiqlin.github.io/file/CCS24a.pdf

These are research references, not evidence that their binary protocol
tables match this A205W firmware.

## Required compatibility evidence

Before implementing a real RIL codec, collect and document:

1. Exact A205W firmware build and vendor RIL library identity/version.
2. Whether libsec-ril.so and rild are present in the Android firmware image.
3. Which process owns umts_ipc0 and umts_ipc1 while Android is active.
4. Whether those processes exist during Alpine boot, and whether any file
   descriptors remain open.
5. The vendor RIL's IPC protocol family and version.
6. Message header, command namespace, transaction IDs, response pairing,
   unsolicited notifications, and payload encoding.
7. A set of sanitized request/response fixtures from a known-good source.

Do not extract or publish subscriber identifiers, SIM authentication
material, phone numbers, SMS contents, or private modem logs.

## Handover model

The RIL endpoint is a shared kernel queue, not a broadcast event stream.
The kernel misc read path dequeues messages; multiple readers would compete
and consume each other's responses. The open/release handlers also call
link initialization/termination hooks.

Therefore 7Ktel must use one exclusive owner for each RIL endpoint. It must
not race Android's rild. If Android's RIL is active, use a documented
handover mechanism or keep 7Ktel in inventory-only mode. Never kill Android
radio processes or modify Android host settings as an implicit shortcut.

## Next implementation decision

Do not implement command IDs yet. First add a read-only runtime ownership
audit that reports process names and fd symlinks for the two device nodes
without opening them. Then compare the observed Alpine boot state with the
Android-active state. Only after ownership and protocol family are known
should a userspace RIL client be implemented.
