# Independent Exynos mobile-data control

## Goal

The mobile-data switch belongs to 7Ktel. It must not call Telephony-UI,
connect to `/run/telephony.sock`, or depend on the legacy
`a20-telephony-daemon` command protocol.

The UI is a client of `7ktel-modemd`. Only the modem daemon may own modem IPC
file descriptors. The network interface is managed only after a modem packet
session has been confirmed.

## Verified target-kernel evidence

Inspected against the Eureka-Kernel `R24U` source tree:

- `arch/arm64/boot/dts/exynos/dtb/modem-s327ap-sipc-pdata.dtsi` declares
  `mif,name = "s327ap"`, `mif,ipc_version = <50>` (SIPC 5.0), a shared-memory
  link (`LINKDEV_SHMEM`) and SBD IPC (`SBD_IPC`).
- The same device tree declares `umts_ipc0` as an IPC_FMT misc device with
  channel id 235, `umts_ipc1` as IPC_FMT channel 236, and `umts_rfs0` as
  IPC_RFS channel 245.
- It separately declares `rmnet0` through `rmnet7` as network I/O devices
  with channel ids 10 through 17 and SBD IPC attributes.
- `drivers/misc/modem_v1/modem_io_device.c` shows that misc-device open calls
  the connected link's `init_comm`; final close calls `terminate_comm`.
  Writes are framed by the kernel's SIPC5 link-header builder and submitted
  to the connected link device. Reads dequeue received IPC payloads.

These findings establish the kernel-side topology and explain why opening
and closing IPC nodes is not a harmless probe. They do not establish the
complete userspace PDP activation command or prove the modem's runtime state.

## Legacy implementation is not a dependency

The old `a20-modem.c` source contains candidate PDP-related message layouts
and command identifiers. Those definitions are research leads only. They
have not been validated against the installed modem firmware, a captured
known-good exchange, or the Samsung vendor RIL implementation. 7Ktel must
not copy or transmit those candidate commands until independently verified.

7Ktel must not connect to `/run/telephony.sock`, parse
`/run/telephony_state.json`, invoke `telephony-ui`, or invoke
`a20-telephony-daemon`.

## Required 7Ktel architecture

1. The touchscreen UI sends typed `data-enable`, `data-disable`, and
   `data-status` requests to `7ktel-modemd`.
2. `7ktel-modemd` owns the modem IPC endpoints exclusively and serializes
   all control transactions with receive processing.
3. A dedicated data-session controller validates the APN profile and requests
   packet-session activation/deactivation through a verified modem protocol.
4. The controller waits for the modem's matching response/event. A successful
   socket write is not success.
5. Only after the modem confirms the session does 7Ktel configure and verify
   the assigned rmnet interface, addresses, route and DNS according to the
   selected routing policy.
6. Deactivation is confirmed by a modem response/event and a verified network
   state transition. Administrative interface DOWN alone is not a successful
   packet-session deactivation.

## Exclusive ownership gate

At the time this research was performed, the target's
`a20-telephony-daemon` process held `/dev/umts_ipc0` and
`/dev/umts_rfs0`. 7Ktel must not open either endpoint while that process
owns them. Do not stop or kill that process automatically. Before a future
live-backend test, capture a fresh read-only descriptor audit and arrange an
explicit, user-approved ownership handover.

Never probe the IPC endpoints by opening them. Never issue modem power,
reset, boot, firmware, crash, or dump operations.

## Current implementation status

- Kernel device-tree topology: source-inspected.
- Kernel misc open/read/write lifecycle: source-inspected.
- Independent 7Ktel API and UI: not implemented yet.
- Verified PDP activation/deactivation protocol: not established.
- Live modem backend: disabled.
- Real packet-session activation/deactivation: not available yet.

The implementation must fail closed and report backend unavailability until
the protocol and ownership requirements above are satisfied.
