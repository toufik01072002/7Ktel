# RIL endpoints, kernel I/O semantics, and SBD transport — R24U

## Exact source revision

The following files were fetched from the user's Eureka-Kernel R24U branch:

- drivers/misc/modem_v1/modem_io_device.c
  blob 762ebd5c40fa8019e4962e2393c5f61667000725
- drivers/misc/modem_v1/include/sipc5.h
  blob 957b1f77678bf0d79050e8cc2eec8e6397cb1127
- drivers/misc/modem_v1/include/sbd.h
  blob b0d3a41a444cb847a2f7363be5cabefa84f64cdb
- drivers/misc/modem_v1/modem_v1.h
- drivers/misc/modem_v1/link_device_memory.h
  blob cbd9a76c3a7450089b34ca41971c7ab6bab578db
- drivers/misc/modem_v1/link_device_shmem.c
  blob 14dea01e1724604b2b6410c5093d396010437cab

## 1. Meaning of the userspace IPC node

The R24U `misc_io_fops` binds a misc device to these operations:

- open -> misc_open
- release -> misc_release
- poll -> misc_poll
- read -> misc_read
- write -> misc_write
- unlocked_ioctl and compat_ioctl -> misc_ioctl

This is not a passive byte file. Opening a misc endpoint increments
`iod->opened` and calls `ld->init_comm()` for each connected link device.
Closing decrements the count; the last close purges the RX and multi-frame
queues, and release calls `ld->terminate_comm()`.

For this reason, even an open/close probe can have protocol side effects.
7Ktel must not open `umts_ipc0` or `umts_ipc1` just to test whether they
exist.

## 2. Read semantics

`misc_read()` waits up to 100 ms for the kernel RX queue. If no data arrives,
it returns 0. If data exists, it dequeues an skb and copies up to the
requested byte count. If the skb is larger than the requested count, the
remainder is pushed back onto the queue.

Consequences for a future daemon:

- A zero-length return is not enough to classify the channel as permanently
  closed; it may simply be a 100 ms timeout.
- Reads consume messages from a shared per-I/O-device queue.
- Two concurrent readers would compete for the same queue and split
  notifications unpredictably.
- A single privileged owner and a single serialized reader are required.

## 3. Write semantics

`misc_write()` accepts an IPC payload from userspace, builds the SIPC5 link
header when `iod->link_header` is enabled, fragments the payload according
to `iod->max_tx_size`, applies link alignment padding when configured, and
passes each skb to `ld->send()`.

It does not accept an arbitrary full SIPC5 link frame by default: userspace
writes the payload and the kernel adds the link header. A userspace backend
must therefore not prepend another SIPC5 header unless the exact I/O-device
configuration explicitly disables kernel header construction.

The kernel also rejects certain writes while the CP is not online. This is
another reason not to treat a successful open as proof that the channel is
ready.

## 4. ioctl safety

The same file's ioctl switch includes operations for modem on/off/reset,
boot on/off/done, firmware download/update, forced crash, dump and ramdump.
These commands can change modem state or initiate destructive recovery
flows.

The status ioctl is not a purely observational API either: it clears the
SIM-state-changed flag when reporting SIM attach/detach, and can change
NV-rebuilding state back to online. It must not be used as a harmless
discovery probe.

7Ktel's first live backend must have a strict allow-list of verified
read/query operations. It must never expose arbitrary ioctl numbers to its
client UI or local socket.

## 5. RIL channels versus packet-data channels

The A205W device-tree audit identifies:

- `umts_ipc0`: channel ID 0xEB (235), application RIL, format 0 (IPC_FMT),
  I/O type 0 (IODEV_MISC).
- `umts_ipc1`: channel ID 0xEC (236), application RIL, format 0 (IPC_FMT),
  I/O type 0 (IODEV_MISC).
- `rmnet0..rmnet7`: network I/O devices, observed IDs 10..17.
- `multipdp` and `multipdp_hiprio`: format 3 (IPC_MULTI_RAW) in the
  reported device-tree inventory.

The kernel's enum confirms IODEV_MISC=0, IODEV_NET=1, IODEV_DUMMY=2 and
IPC_MULTI_RAW is a separate I/O format. The names alone do not establish
which process currently owns these channels, nor prove the command dialect
used by the Samsung Android RIL.

The FMT channels are the strongest candidates for a future RIL control
transport, but their exact upper-layer framing and message IDs still need
to be extracted from the matching Samsung RIL implementation.

## 6. SBD shared-memory model

R24U defines SBD as a shared-memory transport, not a character stream.
The descriptor structures include:

- Global descriptor: version, channel count, ring-buffer-pointer offset,
  channel descriptor array, and UL/DL ring-buffer descriptors.
- Per-channel descriptor: offsets for UL/DL ring descriptors and their
  SBD vector arrays.
- Per-ring descriptor: SIPC channel, direction, signalling mode,
  interrupt mask, ring length, link ID, buffer size, and payload offset.
- Per-ring runtime state: shared-memory base, read/write pointers, address
  and size vectors, buffer slots, queues, and flow-control state.

The header divides a 64 KiB command/descriptor region into a 1 KiB control
region, a 1 KiB command region, and the remaining descriptor region; the
buffer region begins at offset 64 KiB. These are source-level layout
constants, not sufficient information to map or manipulate the actual
phone's shared memory.

SBD additionally depends on shared-memory allocation, ring-pointer
synchronization, mailbox/interrupt signalling, flow control, and potentially
zero-copy DMA bookkeeping. Reimplementing it in userspace from the header
alone would be unsafe and incomplete.

## 7. What this means for 7Ktel

Current safe implementation:
- passive discovery;
- offline SIPC5 link-header parsing;
- synthetic protocol tests.

Not yet safe or implemented:
- opening either RIL node;
- reading or writing IPC messages;
- issuing ioctl commands;
- claiming ownership of the RIL channel;
- mapping or modifying SBD shared memory;
- activating packet-data sessions through modem control messages.

Next prerequisite is to identify the exact Android RIL process/library and
the RIL message dialect for this A205W firmware, then define a controlled
handover model. Only after that can a single-owner RIL daemon be designed.
