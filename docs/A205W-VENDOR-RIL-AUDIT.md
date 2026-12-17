# A205W vendor RIL audit

## Scope and firmware identity

This audit inspects the public vendor blob repository [AndroidBlobs/vendor_samsung_a20](https://github.com/AndroidBlobs/vendor_samsung_a20), whose repository description identifies it as the vendor tree for **SM-A205W**.

Inspected branch: `a20cs-user-9-PPR1.180610.011-A205WVLU3ASK2-release-keys`.

This is an older Android 9-era A205W firmware tree. It is not the user's currently reported Android 11 firmware/bootloader build (`A205WVLSCCWD1`). Therefore the findings are device-specific historical evidence, but must not be assumed binary- or protocol-compatible with the currently installed firmware.

## Confirmed vendor components

The vendor tree contains these proprietary files:

- `proprietary/vendor/bin/hw/rild`
- `proprietary/vendor/lib/libsec-ril.so`
- `proprietary/vendor/lib64/libsec-ril.so`
- `proprietary/vendor/lib/libvndsecril-client.so`
- `proprietary/vendor/lib64/libvndsecril-client.so`
- Samsung radio channel, secbridge and sechook libraries.

The RIL init file `proprietary/vendor/etc/init/init.vendor.rilchip.rc` starts two RIL daemon instances:

- `/vendor/bin/hw/rild -l ${vendor.sec.rild.libpath}`
- `/vendor/bin/hw/rild -c 2 -l ${vendor.sec.rild.libpath2}`

Both run as Android user `radio`, with radio/network-related groups and capabilities. This establishes the vendor's RIL process model, not a direct Alpine integration recipe.

## Baseband and network integration evidence

The vendor file `proprietary/vendor/etc/init/init.baseband.rc` shows:

- A baseband image symlink from the eMMC `by-name/radio` partition to `/dev/mbin0`.
- A `cpboot-daemon` service launching `/vendor/bin/cbd` with the `tss310` modem boot mode and the radio/debug partitions.
- Kernel-facing `rmnet0` through `rmnet7` queue tuning.
- Permissions for `/sys/devices/virtual/misc/umts_dm0/dm_state`.
- A permission adjustment for the `multipdp/waketime` sysfs node.

The companion `init.exynos7885.rc` imports `init.baseband.rc`. These facts tie the vendor software to the Exynos7885 platform and its baseband boot/network plumbing. They do not identify the exact RIL-to-modem data-control message format.

## RIL binary symbol audit

A printable-symbol/string inspection of the 32-bit `libsec-ril.so` confirms that the binary contains a substantial Samsung data-call implementation. Observed symbol names include:

- Request routing: `RouteSetupDataCall`, `RouteDeactivateDataCall`, `RouteSetInitialAttachApn`.
- Data-call manager: `DoSetupDataCall`, `DoDeactivateDataCall`, `DoGetDataCalls`, `DoSetInitialAttachApn`, `DoSetAllowData`, `DoAttach`, `DoDetach`.
- Lifecycle/state: `TryAttach`, `TryDetach`, `OnPsAttachDone`, `OnPsDetachDone`, `OnPsStateChanged`, `GetOverallState`.
- Profile/APN: `SetDataProfile`, `SetAttachApn`, `LoadApnProfile`, `ConvertDataProfile`.
- Modem abstraction: `IpcModem`, `ModemConfig`, `IoChannel`, `DevIoctlIoChannel`, `SockUnixIoChannel`, `SockPhonetIoChannel`, `SockInetIoChannel`, `SockMHIIoChannel`.

These are symbol names extracted from the ELF binary. They prove the presence of named code paths/classes in that binary, but they do **not** disclose their full implementation, actual runtime configuration, message IDs, payload structures, or which IO channel is selected for this device. In particular, the existence of several IO channel classes is not proof that any particular path is used by the A205W modem.

## Android 11-era Exynos7885 comparison lead

A second public reference has been identified:

- [Roynas-Android-Playground/vendor_samsung_exynos7885-common](https://github.com/Roynas-Android-Playground/vendor_samsung_exynos7885-common), branch `bumblebee`, contains a 64-bit `libsec-ril.so`, `rild`, `cbd`, `libsecril-client.so`, and the Samsung RIL/baseband init scripts.
- Its history shows the shared Exynos7885 vendor tree was initialized in April 2025 and the RIL blob was subsequently retained/updated in that tree.
- The related [A20 device vendor manifest](https://github.com/Roynas-Android-Playground/device_samsung_a20/blob/thirteen/proprietary-files.txt) states that its device-specific blobs are from `samsung/a20cis/a20:11/RP1A.200720.012/A205FNXXSBCWC3` (Android 11).

This is a substantially closer Android 11 / Exynos7885 reference than the Android 9 SM-A205W blob. However, the A205FN variant is **not** the SM-A205W, and the shared common RIL binary has not been proven to originate from the exact `A205WVLSCCWD1` firmware. It is a comparison target, not a replacement for the user's firmware.

The GitHub Actions audit now compares the historical SM-A205W 32-bit RIL with this shared Exynos7885 64-bit RIL and records the data-call symbols, modem channel classes, and init configuration side by side.

## Implications for 7Ktel

This is the strongest A205W-specific RIL evidence found so far. It changes the research direction:

1. The target vendor RIL has a first-class data-call manager, separate setup/deactivate routes, initial attach APN handling, packet-service attach/detach handling and data-allow handling.
2. The vendor RIL uses a modem abstraction with configurable modem/IO-channel objects. The exact selected modem protocol and IO channel still need to be recovered from matching configuration/source.
3. The init scripts show the modem boot service and kernel network plumbing that surround the RIL. They do not authorize 7Ktel to start `cbd`, open modem FMT nodes, or take over the baseband while Android components may own it.
4. The proprietary binary belongs to an Android 9-era A205W firmware branch. It must be compared against the user's Android 11 firmware before using any behavior as a compatibility claim.

## Next engineering steps

- Locate the matching modem configuration data and the property values that populate `vendor.sec.rild.libpath`, `vendor.sec.rild.libpath2`, modem type/protocol and IO channel.
- Inspect the matching Exynos7885 kernel source for the exact IPC channel and open/close behavior expected by that vendor RIL.
- If a matching Android 11 vendor RIL tree can be found, repeat this audit against it; otherwise explicitly label Android 9 findings as a compatibility hypothesis.
- Recover the internal implementations of `DoSetupDataCall`, `DoDeactivateDataCall`, `DoSetAllowData`, `DoAttach` and `DoDetach` from matching source or controlled binary analysis before implementing protocol code.
- Keep the 7Ktel mobile-data backend fail-closed (`-ENOTSUP`) until the protocol and response semantics are verified.

No PDP command was transmitted, no device was modified, and no hardware-control code was enabled by this audit.

## Primary source files

- [A205W vendor tree](https://github.com/AndroidBlobs/vendor_samsung_a20/tree/a20cs-user-9-PPR1.180610.011-A205WVLU3ASK2-release-keys)
- [RIL daemon init](https://github.com/AndroidBlobs/vendor_samsung_a20/blob/a20cs-user-9-PPR1.180610.011-A205WVLU3ASK2-release-keys/proprietary/vendor/etc/init/init.vendor.rilchip.rc)
- [Baseband init and rmnet setup](https://github.com/AndroidBlobs/vendor_samsung_a20/blob/a20cs-user-9-PPR1.180610.011-A205WVLU3ASK2-release-keys/proprietary/vendor/etc/init/init.baseband.rc)
- [Exynos7885 init](https://github.com/AndroidBlobs/vendor_samsung_a20/blob/a20cs-user-9-PPR1.180610.011-A205WVLU3ASK2-release-keys/proprietary/vendor/etc/init/init.exynos7885.rc)
- [RIL common init](https://github.com/AndroidBlobs/vendor_samsung_a20/blob/a20cs-user-9-PPR1.180610.011-A205WVLU3ASK2-release-keys/proprietary/vendor/etc/init/init.vendor.rilcommon.rc)
- [32-bit Samsung RIL binary](https://github.com/AndroidBlobs/vendor_samsung_a20/blob/a20cs-user-9-PPR1.180610.011-A205WVLU3ASK2-release-keys/proprietary/vendor/lib/libsec-ril.so)
- [64-bit Samsung RIL binary](https://github.com/AndroidBlobs/vendor_samsung_a20/blob/a20cs-user-9-PPR1.180610.011-A205WVLU3ASK2-release-keys/proprietary/vendor/lib64/libsec-ril.so)
