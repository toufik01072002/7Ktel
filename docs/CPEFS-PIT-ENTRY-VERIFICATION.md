# SM-A205W CPEFS PIT entry — identifier versus Linux device index

Date: 2026-12-18
Target firmware: A205WVLSCCWD1
Target device: Samsung Galaxy A20 SM-A205W

## Parsed PIT metadata

The inspected PIT metadata contains a CPEFS entry with:

- PIT partition identifier: `5`
- Start block: `114688`
- Block count: `16384`
- Reported capacity: `8 MiB`

The arithmetic is consistent with 512-byte PIT blocks: 16,384 × 512 bytes = 8,388,608 bytes (8 MiB).

## Critical interpretation

The PIT partition identifier `5` is a field in the PIT record. It is **not proof** that Linux exposes this partition as `/dev/block/mmcblk0p5`. PIT identifiers, GPT partition numbers, Linux kernel partition indices, and by-name symlink targets must not be conflated.

The earlier A20 repair report's `mmcblk0p5` statement remains an independent community claim, not a verified mapping for this handset.

## Remaining exact-device checks

Before assigning a Linux node, compare the PIT record with the device's existing read-only metadata:

1. Existing `/dev/block/by-name` symlinks, if present.
2. The resolved target's `/sys/class/block/<partition>/uevent` metadata.
3. The partition start and size reported by the running kernel.
4. The exact A205W firmware fstab/DT mapping and runtime mount table.

No block device should be opened, mounted, copied, repaired, or written as part of this verification. Do not expose EFS/CPEFS contents, IMEI, subscriber data, calibration, keys, or certificates.

## 7Ktel impact

This PIT evidence improves identification of the CPEFS firmware partition but does not reveal its contents or the RIL `ModemIntfType`. It does not authorize modem commands or enable the production data backend. Continue the independent mobile-data controller and keep live modem activation fail-closed until the runtime transport and RIL contract are verified.
