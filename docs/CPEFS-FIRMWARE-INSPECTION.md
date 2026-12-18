# CPEFS inspection #15 — SM-A205W

## Scope

This note records what can be established from public firmware metadata and Samsung-family recovery/device sources. It does not claim that the CPEFS partition was read from the user's handset, and it does not authorize writing, formatting, mounting, or modifying EFS/CPEFS.

Target: Samsung Galaxy A20 SM-A205W, current reported baseband/build family A205WVLSCCWD1.

## Findings

### 1. CP firmware and CPEFS are distinct objects

The SM-A205W firmware record for build A205WVLSCCWD1 identifies a CP package named:

`CP_A205WVLSCCWD1_CP24120225_CL21984420_REV00_user_low_ship.tar.md5`

The same package record lists AP, CP, CSC and HOME_CSC archives, but does not list a standalone CPEFS image. Therefore, extracting the CP archive and finding no `cp.xml` or `ModemIntfType` does not establish that the device has no CPEFS partition or no carrier/modem provisioning data.

### 2. Public Samsung-family sources identify CPEFS as a separate EFS-related partition

Recovery fstab examples for other Samsung devices expose `/cpefs` as a separate filesystem/block partition, sometimes marked as a subpartition of `/efs`. Samsung-family SELinux file-context examples also label `/cpefs` as EFS-related data.

These are useful structural clues only. They are not proof of the SM-A205W partition number, filesystem, mount options, contents, or relationship to EFS. Do not copy partition numbers or mount instructions from another model.

### 3. What the A205W evidence does and does not establish

- The A205W CP firmware build is identifiable from public firmware metadata.
- The CP archive is not itself a CPEFS partition image.
- The earlier offline extraction of `const.bin` and `trace.bin` did not reveal `cp.xml` or `ModemIntfType`.
- No authoritative SM-A205W CPEFS partition mapping or directory inventory has yet been established in this inspection.
- No APN, carrier profile, LTE attach parameter, or RMNET configuration has been proven to reside in CPEFS.

## Next evidence gate

Before interpreting CPEFS contents, obtain read-only, model-specific evidence from the exact SM-A205W partition table and current system metadata:

1. Confirm the partition name and exact block-device mapping from the device's own PIT/partition metadata or its matching device-tree/by-name definitions.
2. Record filesystem type and partition size from metadata only; do not mount or probe by writing.
3. If a read-only image is already available, inventory its filesystem and paths offline. Do not publish IMEI, serial, EFS identifiers, calibration data, certificates, keys, or subscriber-specific values.
4. Compare only sanitized filenames, directory names, file types, and hashes against the matching firmware build.
5. Keep CP firmware analysis, CPEFS filesystem analysis, and the live SIPC5/RMNET data path as separate evidence tracks.

## Consequence for 7Ktel data development

CPEFS discovery is not a prerequisite for implementing the generic packet-data state machine. The known kernel-side RMNET interfaces and SIPC5 transport metadata remain separate inputs. APN selection, PDP/PDN activation messages, modem responses, interface configuration, IP assignment, routes, and DNS must each be independently verified; none should be inferred from the absence or presence of a guessed CPEFS file.

## Public references

- SM-A205W firmware metadata for A205WVLSCCWD1 and the CP archive filename: https://samfirm.shop/build/A205WVLSCCWD1
- Samsung-family recovery fstab showing a distinct CPEFS mount point on another model: https://github.com/ananjaser1211/android_device_samsung_jackpotlte/blob/master/recovery.fstab
- Samsung-family SELinux contexts identifying /cpefs as EFS-related data on another model: https://github.com/ananjaser1211/android_device_samsung_jackpotlte/blob/master/recovery/root/prebuilt_file_contexts

These references support the limited statements above; they do not establish the SM-A205W CPEFS layout.
