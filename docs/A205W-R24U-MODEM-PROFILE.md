# SM-A205W R24U modem transport profile

## Scope and source identity

This profile records the hardware transport facts verified directly against
the user's Eureka-Kernel `R24U` branch, commit
`2bf3bfdc3ea5d54cd942bc97a826e4ef085878c4`.

Primary source files:

- `arch/arm64/boot/dts/exynos/dtb/modem-s327ap-sipc-pdata.dtsi`
- `drivers/misc/modem_v1/include/sipc5.h`
- `drivers/misc/modem_v1/include/sbd.h`
- `drivers/misc/modem_v1/modem_io_device.c`
- `drivers/misc/modem_v1/link_device_memory_sbd.c`

Source links:

- [A205W modem device tree](https://github.com/toufik01072002/Eureka-Kernel/blob/R24U/arch/arm64/boot/dts/exynos/dtb/modem-s327ap-sipc-pdata.dtsi)
- [SIPC5 link header](https://github.com/toufik01072002/Eureka-Kernel/blob/R24U/drivers/misc/modem_v1/include/sipc5.h)
- [SBD definitions](https://github.com/toufik01072002/Eureka-Kernel/blob/R24U/drivers/misc/modem_v1/include/sbd.h)
- [Modem I/O device driver](https://github.com/toufik01072002/Eureka-Kernel/blob/R24U/drivers/misc/modem_v1/modem_io_device.c)
- [SBD shared-memory transport](https://github.com/toufik01072002/Eureka-Kernel/blob/R24U/drivers/misc/modem_v1/link_device_memory_sbd.c)

## Confirmed platform configuration

The A205W device tree declares:

| Property | Verified value |
|---|---|
| Modem platform name | `s327ap` |
| Samsung modem driver type | `SEC_SS310AP` |
| IPC protocol version | SIPC 5.0 (`50`) |
| Link device | Shared memory (`LINKDEV_SHMEM`) |
| Link name | `shmem` |
| Link attributes | Includes SBD IPC |
| FMT IPC endpoints | `umts_ipc0` (ID 235), `umts_ipc1` (ID 236) |
| Packet-data net devices | `rmnet0` through `rmnet7` |

The two `umts_ipc*` devices are declared as FMT, misc I/O devices with
SIPC5 and SBD attributes. The eight `rmnet*` devices are network I/O
devices with SBD and no-link-header attributes. Their device-tree IDs are
10 through 17.

This establishes the AP/kernel transport topology. It does **not** establish
the FMT command identifiers, PDP payload layouts, transaction sequence,
CID policy, or modem response semantics required to activate a data session.

## Userspace transport implications

The kernel's misc-device implementation shows that:

- Opening an IPC misc device increments its open count and may initialize
  communication through the link driver.
- Reads consume data from the kernel receive queue.
- Writes pass userspace FMT bytes through the kernel's SIPC5 framing path.
- Closing the final open file can purge receive queues.
- The associated ioctl surface includes modem power, reset, boot, firmware,
  dump, and protocol-control operations.

Consequently, a userspace transport must not issue arbitrary ioctls and must
not open an IPC endpoint as a harmless probe. 7ktel-modemd remains the sole
owner allowed to open these endpoints. Any future open must be part of an
explicit, reviewed live-session lifecycle after exclusive ownership has been
established.

## Why this is not yet a working PDP driver

The SIPC5 link framing and SBD shared-memory topology are now tied to the
actual R24U kernel source. The remaining missing piece is the matching
Android 11 RIL's FMT command dialect and data-call state machine.

The older Android 9 A205W vendor RIL audit is not sufficient evidence for
firmware `A205WVLSCCWD1` (Android 11). Historical Replicant GPRS command
IDs and structures are not a substitute: the legacy library does not include
an A205W/S327AP backend, and some generic activation callbacks are no-op
success stubs.

Before implementing or transmitting PDP commands, 7Ktel must inspect the
matching Android 11 A205W `libsec-ril.so` and its configuration, then
correlate the RIL's request/response path with the R24U FMT transport.
Until that evidence is available, `ktel_data_backend_set_enabled()` must
remain fail-closed.

## Implementation boundary

Verified and reusable now:

- Device-specific modem identity and link topology.
- SIPC5 framing implementation already present in 7Ktel.
- The kernel's distinction between FMT IPC control and SBD-backed rmnet
  packet-data interfaces.

Not authorized yet:

- Opening either IPC endpoint during an unverified test.
- Sending guessed FMT messages or legacy PDP command IDs.
- Manually creating an rmnet session or inventing modem-provided IP,
  gateway, or DNS values.
- Reporting data enabled before a modem-confirmed PDP result.

The next implementation milestone is an A205W Android 11 RIL protocol
adapter over the verified R24U FMT transport, followed by the explicit
network-session configuration and rollback path.
