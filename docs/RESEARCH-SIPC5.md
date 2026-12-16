# SIPC5 source review — Exynos 7885 / SM-A205W

## Source baseline

The public Eureka Development Community kernel tree was reviewed at commit
e1b8464bb29ce5bcb9d52bfcfc71bc2563e12563:

- drivers/misc/modem_v1/include/sipc5.h
- drivers/misc/modem_v1/modem_io_device.c
- drivers/misc/modem_v1/include/sbd.h
- drivers/misc/modem_v1/modem_main.c

The same four source paths were fetched directly from the user's own
Eureka-Kernel R24U branch. Their Git blob IDs match the reviewed upstream
commit exactly:

- sipc5.h: 957b1f77678bf0d79050e8cc2eec8e6397cb1127
- modem_io_device.c: 762ebd5c40fa8019e4962e2393c5f61667000725
- sbd.h: b0d3a41a444cb847a2f7363be5cabefa84f64cdb
- modem_main.c: 73e9ac31d0a02dffc7547511d1fda4e5bbfa18b2

The A205W runtime audit independently reports a platform device bound to
mif_sipc5, mif,ipc_version = 0x32, umts_ipc0, umts_ipc1, and rmnet0..rmnet7.
This confirms that the reviewed protocol definitions are present in the
user's R24U branch. A final build-commit identity check is still useful
before enabling any live modem transport.

## SIPC5 link header verified in kernel source

The packed link header begins with:

| Offset | Field | Size |
|---:|---|---:|
| 0 | config | 1 byte |
| 1 | channel ID | 1 byte |
| 2 | frame length | 2 bytes normally; 4 bytes in extended-length mode |
| 4 | multi-frame control or extended-length continuation | 1 or 2 bytes |

Kernel constants and helpers establish:

- Start marker check: (config & 0xF8) == 0xF8.
- Config low bits identify padding (bit 2), extended field (bit 1),
  and control field (bit 0).
- Minimum header: 4 bytes.
- Multi-frame/control header: 5 bytes when low two config bits equal 3.
- Extended-length header: 6 bytes when the extended field is present and
  the multi-frame form is not selected.
- Ordinary and multi-frame length fields are 16-bit.
- Extended-length mode reads a 32-bit length beginning at offset 2.
- Kernel frame length includes the link header.
- If padding is flagged, the kernel rounds the complete frame to the
  machine word size. On the AArch64 target this is 8-byte alignment.
- Multi-frame control uses bit 7 as the more-fragments-follow flag;
  the low 7 bits identify the multi-frame sequence.

These rules are transcribed into a defensive offline parser only. It does
not open /dev/umts_ipc0, /dev/umts_ipc1, or any other modem device.

## Kernel I/O ownership implications

The kernel misc-device open handler increments an internal open count and
may call the link driver's init_comm; release decrements the count and
purges queues when the final opener closes. Its read path consumes queued
RX data, while write constructs a SIPC5 link header and sends it to the
link device. Several ioctl commands can power, reset, boot, or otherwise
control the modem.

Therefore, userspace must not probe IPC nodes by opening them as a casual
diagnostic. The current 7Ktel milestone remains offline parsing and
read-only inventory. A future live backend requires explicit proof of
RIL ownership/handover, exact R24U source matching, command dialect
verification, and a controlled hardware test plan.

## SBD is a separate transport concern

The kernel source defines SBD global descriptors, per-channel descriptors,
ring-buffer descriptors, UL/DL directions, and shared-memory offsets.
This is not equivalent to reading an ordinary byte stream from a misc node.
7Ktel must not implement a userspace SBD ring-buffer driver based only on
the descriptor header; it requires the matching shared-memory layout,
mailbox/signalling path, cache/DMA rules, and exact platform ownership.

## Current implementation boundary

Implemented next: a bounded parser for SIPC5 link-header metadata with
unit tests using synthetic byte arrays.

Not implemented: live IPC reads/writes, modem commands, SIM operations,
registration, SMS, USSD, voice, SBD access, modem boot/reset, or data-session
activation. Those require further source and hardware validation.
