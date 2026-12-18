# CPEFS inspection #16 — A20 partition evidence and unresolved mapping

## New evidence

A public Galaxy A20 repair report contains a GPT/EMMC partition inventory with these named entries:

- EFS — 20 MiB
- SEC_EFS — 20 MiB
- CPEFS — 8 MiB

The same report states that the device mounts CPEFS at `/mnt/vendor/cpefs`. This is substantially more specific than cross-model Samsung fstab examples and supports the existence of a distinct CPEFS partition on an A20-family layout.

The report also contains a separate statement that kernel source associates CPEFS with `/dev/block/mmcblk0p5`. That device-node claim is not sufficiently corroborated: the same report's GPT entry ordering and mount-point partition numbering do not make a clean, unambiguous mapping available in the excerpt. Other A20 reports and variants can differ.

## Evidence classification

| Claim | Status |
|---|---|
| A20-family GPT contains a CPEFS entry | Reported by a device repair log |
| Reported CPEFS size is 8 MiB | Reported; not independently verified on this SM-A205W |
| Mount path `/mnt/vendor/cpefs` | Reported for an A20-family device |
| `mmcblk0p5` is CPEFS on this SM-A205W | Unverified; do not use as a device path |
| `mmcblk0p9` is CPEFS on this SM-A205W | Unverified; do not use as a device path |
| CPEFS contains LTE APN or packet-data profiles | Not established |

## Why the partition number remains open

Partition names in GPT/PIT reports, Linux kernel partition indices, and vendor mount records are not interchangeable without the exact device's partition table and fstab/device-tree mapping. A report can also describe a different A20 model, firmware revision, storage layout, or numbering convention.

No block device should be opened, mounted, checked, or copied based on a guessed index. This project does not need to touch CPEFS to continue generic packet-data stack development.

## Next read-only verification

For the user's exact SM-A205W, use already available system metadata only:

1. Read the kernel's existing `/dev/block/by-name` symlinks and record which node the CPEFS name resolves to, if such a symlink exists.
2. Cross-check that target against `/sys/class/block/<partition>/uevent` and the parent eMMC device.
3. Compare the resulting partition name/index with the exact A205W PIT or GPT metadata.
4. Record size and filesystem type only from existing metadata; do not mount or run filesystem repair/check tools.
5. Keep all EFS/CPEFS contents, calibration data, identifiers, certificates, keys, and subscriber information private.

## Impact on 7Ktel

CPEFS is a separate firmware/provisioning investigation. It is not a reason to delay the independent Alpine mobile-data controller. Continue the data path as distinct stages: modem protocol discovery, packet-session request/response, network-interface association, address acquisition, and reversible route/DNS configuration. None of those stages is proven operational by the CPEFS partition listing.

## Source

- A20 repair discussion with GPT inventory, CPEFS size and mount path, plus an unverified `mmcblk0p5` statement: https://hostingunlock.com/threads/samsung-a205-error-fmp-sec_efs-dañada.45629/

The source is community-reported repair evidence, not an authoritative Samsung PIT or the user's own partition table.
