# 7Ktel channel routing

## Protocol mapping

The channel ranges below are copied from the Eureka Kernel R24U modem interface
definitions and its SIPC5 receive demultiplexer:

| Route class | SIPC5 channel IDs | Meaning |
| --- | ---: | --- |
| FMT | 235–244 | Formatted modem protocol |
| RFS | 245–254 | Remote file system |
| DATA | 10–24 | Packet-data PDP channels |
| BOOT | 215–224 | Modem boot/download transport |
| DUMP | 225–234 | Modem dump transport |
| MISC | Other non-reserved IDs | Other/raw modem channels |

IDs 0, 5, 6, 27 and 255 are rejected as reserved/invalid. The router does
not reinterpret unknown IDs as DATA. Channels 30 and 31 remain classified
as MISC: Eureka has special loopback/drain behavior for these IDs, and this
userspace router deliberately does not execute that behavior.

## Queue contract

Each route class owns a FIFO queue with independent limits:

- 64 messages maximum.
- 256 KiB payload bytes maximum.
- 64 KiB maximum for an individual payload.

Enqueue copies the payload. A full queue returns `-ENOBUFS` and leaves all
queued messages unchanged. Dequeue transfers payload ownership to the caller;
the caller must call `ktel_route_message_release()`.

The queue implementation is currently single-threaded and is not internally
synchronized. Callers must serialize access. Add synchronization before
connecting it to a multi-threaded daemon.

## Current safety boundary

This module is an offline userspace library. It does not open modem nodes,
perform SIPC5 I/O, issue ioctls, configure rmnet, or change system services.
BOOT and DUMP are separated so future control-plane work cannot accidentally
mix them with ordinary packet data. No modem boot, firmware, dump, reset, or
power operation is implemented.
