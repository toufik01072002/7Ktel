# Independent Exynos mobile-data control

## Goal

The mobile-data switch belongs to 7Ktel. It must not call Telephony-UI,
connect to `/run/telephony.sock`, or depend on the legacy
`a20-telephony-daemon` command protocol.

The SDL touchscreen UI is a client of `7ktel-modemd`. Only the daemon may
own modem IPC file descriptors. Network configuration is allowed only after
a modem-confirmed packet session.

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

These findings establish the kernel-side topology. They do not establish
the complete userspace PDP activation command or prove modem runtime state.

## Legacy implementation is not a dependency

The old `a20-modem.c` source contains candidate PDP-related message layouts
and command identifiers. Those definitions are research leads only. They
have not been validated against the installed modem firmware, a captured
known-good exchange, or the Samsung vendor RIL implementation. 7Ktel must
not copy or transmit those candidate commands until independently verified.

7Ktel must not connect to `/run/telephony.sock`, parse
`/run/telephony_state.json`, invoke `telephony-ui`, or invoke
`a20-telephony-daemon`.

## Implemented independent control boundary

- The daemon accepts typed `data-enable`, `data-disable`, and
  `data-control-status` requests.
- The UI obtains control state through the daemon API and does not connect
  to the legacy telephony socket.
- The backend currently reports unavailable and returns `-ENOTSUP`.
- Tests verify that enable and disable fail closed; no success is fabricated.
- The read-only `7ktel ownership` command inspects `/proc/<pid>/fd`
  symlinks and IPC node metadata. It never opens either modem endpoint.
- The daemon's instance lock prevents a second cooperating daemon instance;
  it does not prevent unrelated privileged processes from opening device nodes.

## Required live-session architecture

1. Validate the stored APN profile before activation.
2. The daemon exclusively owns the modem IPC endpoints and serializes
   transactions with receive processing.
3. A dedicated data-session controller sends a request using a verified
   A205W modem protocol.
4. It waits for the matching modem response/event. A successful write alone
   is not success.
5. Only after modem confirmation does 7Ktel configure and verify the assigned
   rmnet interface, addresses, route and DNS.
6. Deactivation requires modem confirmation and a verified network state
   transition. Administrative interface DOWN alone is insufficient.

## Ownership gate

Run `7ktel ownership` on the current Alpine boot before any future live
transport work. A SAFE result is only a point-in-time observation. Missing
device nodes, visible holders, or inaccessible `/proc/<pid>/fd` directories
must keep the verdict BLOCKED.

An earlier Android-session audit observed `a20-telephony-daemon` holding
modem endpoints. That historical observation is not evidence of current
Alpine ownership. Do not stop or kill any process automatically.

Never probe IPC endpoints by opening them. Never issue modem power, reset,
boot, firmware, crash, or dump operations. A userspace lock file cannot
prevent unrelated privileged processes from opening a character device.

## External library compatibility\n\nThe upstream [libsamsung-ipc compatibility audit](LIBSAMSUNG-IPC-A205W-COMPATIBILITY.md) found no registered A20/SM-A205W or s327ap device profile in the inspected upstream device table. Its generic GPRS helpers are not sufficient evidence for the A205W PDP command dialect and must not be transmitted as-is.\n\n## Current implementation status

- Kernel device-tree topology and misc I/O lifecycle: source-inspected.
- Independent daemon API and touchscreen control UI: implemented.
- Read-only IPC ownership audit: implemented and smoke-tested.
- Duplicate daemon instance lock and unsafe-lock-path tests: implemented.
- Verified A205W PDP activation/deactivation protocol: not established.
- Live modem backend: disabled.
- Real packet-session activation/deactivation and route/DNS management:
  not available yet.

The backend must remain unavailable until protocol compatibility, exclusive
ownership, and a controlled hardware test plan are established.
