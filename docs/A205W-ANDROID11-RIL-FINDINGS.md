# Android 11-era Exynos7885 RIL findings

## Exact target firmware

Samsung's update catalogue identifies SM-A205W build `A205WVLSCCWD1` as Android 11 (R), released 2023-05-12. The available public AndroidBlobs SM-A205W vendor tree is much older (Android 9, `A205WVLU3ASK2`) and must not be treated as the exact target binary.

## Closest public Android 11 / Exynos7885 reference located

The public repository [Roynas-Android-Playground/vendor_samsung_exynos7885-common](https://github.com/Roynas-Android-Playground/vendor_samsung_exynos7885-common), branch `bumblebee`, contains a 64-bit `vendor/lib64/libsec-ril.so` plus Samsung RIL and baseband support files.

The shared vendor tree's own [common-device proprietary-files manifest](https://github.com/Roynas-Android-Playground/device_samsung_exynos7885-common/blob/bumblebee/proprietary-files.txt) identifies its common blobs as originating from `samsung/a30cis/a30:11/RP1A.200720.012/A305FNXXS6CWA3` (Android 11). The separate [A20 device proprietary-files manifest](https://github.com/Roynas-Android-Playground/device_samsung_a20/blob/thirteen/proprietary-files.txt) identifies its device-specific blobs as originating from `samsung/a20cis/a20:11/RP1A.200720.012/A205FNXXSBCWC3`. Thus the shared RIL binary is an A305FN/Exynos7885 common reference, while A20-specific blobs in that ROM tree are A205FN. Neither source is the exact SM-A205W `A205WVLSCCWD1` firmware.

## Findings from the shared 64-bit RIL

Static ELF inspection confirms these symbols in the shared Exynos7885 `libsec-ril.so`:

- `DataCallManager::DoSetupDataCall`
- `DataCallManager::DoDeactivateDataCall`
- `DataCallManager::DoSetAllowData`
- `DataCallManager::DoSetInitialAttachApn`
- `DataCallManager::DoAttach` and `DoDetach`
- `DataCallManager::OnPsAttachDone`, `OnPsDetachDone`, and `OnPsStateChanged`
- `LteEpdgDataCallManager::DoSetupDataCall` and `DoDeactivateDataCall`
- `IpcModem::CreateIoChannel` and `IpcModem::SetMobileDataSetting`
- `ModemProxy::SetLteAttachProfile`

The binary also contains `SockMHIIoChannel`, `SockPhonetIoChannel`, `DevIoctlIoChannel`, `rmnet_mhi0`, `pdpContextTable`, and related data-call strings. These identify implementation paths and candidate transport classes, but do not by themselves prove which IO channel is selected on the SM-A205W or which exact modem message payloads are sent.

The common device tree sets `vendor.sec.rild.libpath=/vendor/lib64/libsec-ril.so` and `vendor.sec.rild.libpath2=/vendor/lib64/libsec-ril-dsds.so`. Its RIL init scripts start `rild` and a second instance (`rild -c 2`). The baseband init configures the `radio` partition as `/dev/mbin0`, starts `cbd` with `-tss310`, and adjusts `rmnet0` through `rmnet7`. These are Android vendor boot/runtime arrangements, not instructions for 7Ktel to start or take over those services in Alpine.

## Recovered data-control call chain (shared reference only)

Cross-architecture disassembly of the shared 64-bit RIL reveals a concrete internal call path:

- `DataCallManager::DoSetAllowData` creates an internal handler message (the observed handler message type is 142) and routes it through the RIL's asynchronous message/response machinery.
- `IpcModemImplData::SetMobileDataSetting` requests IPC protocol instance 2, allocates internal RIL transaction type 1311 (`0x51f`), and dispatches to `IpcProtocol41Data::IpcTxSetMobileDataSetting`.
- `IpcModemImplData::ActivatePdpContext` similarly requests protocol instance 2 and allocates internal RIL transaction type 1301 (`0x515`) before dispatching to the protocol implementation.
- The corresponding `IpcProtocol41Data` method constructs the modem-facing request structure. The values 142, 1311, and 1301 observed above are internal RIL handler/transaction identifiers, **not established SIPC5 wire message IDs**.

This establishes the vendor software's control-flow architecture, but not the target A205W wire protocol: the shared reference is A205FN/Exynos7885-family material, and protocol instance 2 plus its implementation must be matched to the target's modem configuration before any use. No request payload from this reference is enabled in 7Ktel.

## Comparison with the Android 9 SM-A205W RIL

The Android 9 SM-A205W 32-bit and 64-bit binaries expose the same broad data-call manager structure, including allow-data, attach/detach, initial attach APN and packet-service state callbacks. The Android 9 32-bit binary also exposes `SockMHIIoChannel`, `SockUnixIoChannel`, `DevIoctlIoChannel`, and `IpcModem::SetMobileDataSetting`.

The Android 11-era shared Exynos7885 RIL confirms that these architectural elements persisted in a newer A20-family/Exynos7885 vendor stack. It still does not supply a verified SIPC transaction specification for the target A205W firmware.

## Implementation decision for 7Ktel

1. Keep `ktel_data_backend_available()` false and all hardware enable/disable requests fail-closed.
2. Do not infer a successful PDP session from a successful IPC write, an `rmnet` carrier flag, or interface state alone.
3. Do not replay guessed SIPC5/GPRS packets or copy the generic `libsamsung-ipc` PDP helpers into the production backend.
4. Recover the target RIL's selected modem/IO-channel configuration and exact request/response semantics from a firmware-matched source/blob or a controlled, consented runtime trace.
5. Before any future live test, verify that no Android/vendor process owns the modem endpoints. Never start `cbd`, reset the modem, or open diagnostic/dump paths as part of discovery.

## Sources

- [Samsung official SM-A205W update history](https://doc.samsungmobile.com/SM-A205W/007316190619/eng.html)
- [Android 9 SM-A205W vendor tree](https://github.com/AndroidBlobs/vendor_samsung_a20/tree/a20cs-user-9-PPR1.180610.011-A205WVLU3ASK2-release-keys)
- [Android 11-era Exynos7885 common vendor tree](https://github.com/Roynas-Android-Playground/vendor_samsung_exynos7885-common/tree/bumblebee)
- [A20 Android 11 device blob manifest](https://github.com/Roynas-Android-Playground/device_samsung_a20/blob/thirteen/proprietary-files.txt)
- [Exynos7885 shared vendor init: RIL](https://github.com/Roynas-Android-Playground/vendor_samsung_exynos7885-common/blob/bumblebee/proprietary/vendor/etc/init/init.vendor.rilchip.rc)
- [Exynos7885 shared vendor init: baseband](https://github.com/Roynas-Android-Playground/vendor_samsung_exynos7885-common/blob/bumblebee/proprietary/vendor/etc/init/init.baseband.rc)


## Additional disassembly from Actions run #17 (2026-12-18)

The Actions artifact contains a closer inspection of the same shared Exynos7885
Android 11-era RIL. It confirms the following implementation details:

- `DataCallManager::DoAttach` delegates to
  `DataCallManager::SetLteAttachProfile`.
- `DataCallManager::DoSetAllowData` reads/writes Android system properties,
  creates internal handler message type `142` (`0x8e`), and completes the
  request through the RIL request-completion machinery. It is not simply an
  alias for the Protocol 41 data-call establish packet.
- `IpcModem::SetMobileDataSetting` allocates a transaction with internal
  message identifier `0x51f`, then calls the Protocol 41 encoder with its
  two boolean arguments. The response transaction is tracked by the RIL.
- `IpcProtocol41::IpcTxSetDataCallEstablish(bool)` builds an eight-byte
  request with command field `0x0203`, message type `3`, and a final byte
  selected by the boolean argument.
- The shared reference starts `rild` using
  `vendor.sec.rild.libpath`, configures a second `rild -c 2` instance, and
  starts `cbd` with `-tss310`. Its baseband init configures `rmnet0` to
  `rmnet7` and `multipdp`.

The above disassembly came from the shared A305FN/Exynos7885 Android 11
reference, not the exact SM-A205W A205WVLSCCWD1 binary. The internal RIL
transaction identifiers are not SIPC5 wire IDs. These findings must not be
used to send modem commands on the target.

## Exact-firmware extraction status

The RIL-analysis workflow completed successfully and uploaded its static
analysis artifact. The chained exact-firmware extraction workflow has not yet
produced a verified artifact for A205WVLSCCWD1. Therefore the exact target
`libsec-ril.so`, RIL property files, and modem channel selection remain
unverified. Keep the production modem backend disabled until this gap and
the full response/event semantics are resolved.
