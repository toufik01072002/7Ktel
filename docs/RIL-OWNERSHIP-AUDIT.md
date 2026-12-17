# RIL endpoint ownership audit

## Purpose

`tools/7ktel-ril-ownership-audit.sh` is a read-only Alpine/POSIX-shell
inventory helper for the two A205W RIL IPC misc endpoints:

- `/dev/umts_ipc0`
- `/dev/umts_ipc1`

It checks whether the device nodes exist and scans process file-descriptor
symlinks under `/proc` for exact references to those paths. It reports PID,
process comm name, executable symlink and descriptor number.

## Safety properties

- It does not open either modem endpoint.
- It does not issue ioctl, read, write, or transmit operations to the modem.
- It does not inspect process command lines, environments, SIM data or modem
  payloads.
- It does not terminate, signal, or reconfigure any process.
- It is an observation aid, not a handover mechanism.

Run it as root on Alpine when checking the current runtime:

```sh
sh /usr/local/share/7ktel/7ktel-ril-ownership-audit.sh
```

A process absent from the report is not proof that no other component can
access the endpoint; permissions, namespaces and races can affect visibility.
The audit is a point-in-time snapshot. Repeat it only after documenting the
boot state being examined (Alpine or Android).

## Test

The host-independent fixture test creates fake `/proc` and `/dev` trees and
checks both endpoints without touching real modem devices:

```sh
make check
```

No RIL binary is copied into 7Ktel. The proprietary Android 9-era A205W blobs
remain external reference material and are not assumed compatible with the
user's Android 11 firmware.
