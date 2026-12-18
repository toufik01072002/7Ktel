# SM-A205W Samsung RIL runtime dependency audit

## Scope and provenance

This audit uses public A20/Exynos7885 Android device trees as architectural evidence. One public SM-A205W vendor tree, AndroidBlobs/vendor_samsung_a20, is pinned to the old Android 9 firmware branch A205WVLU3ASK2. A separate Exynos7885 common tree on branch bumblebee lists a newer Android vendor layout and radio HAL manifest. Neither source is the user's installed A205WVLSCCWD1 firmware. These sources identify likely components and dependencies; they do not prove binary compatibility with the target firmware.

## Confirmed public-tree radio components

The A20 vendor makefile and Exynos7885 common proprietary-files list identify:
- `/vendor/bin/hw/rild`
- `/vendor/bin/cbd`
- `/vendor/lib64/libsec-ril.so`
- `/vendor/lib64/libsec-ril-dsds.so` (in the newer common tree)
- `/vendor/lib64/libril.so` (renamed from the Samsung-provided RIL support library in the common tree)
- `/vendor/lib64/libsecril-client.so`
- `/vendor/lib64/vendor.samsung.hardware.radio.bridge@2.0.so`
- `/vendor/lib64/vendor.samsung.hardware.radio.channel@2.0.so`
- `/vendor/etc/init/init.vendor.rilchip.rc`
- `/vendor/etc/init/init.vendor.rilcommon.rc`
- `/vendor/etc/vintf/manifest.xml` radio HAL declarations.

These are inventory references only. Do not copy or redistribute proprietary binaries from a public vendor tree without verifying source firmware and redistribution rights.

## Observed Android service contract

The public A20 `init.vendor.rilchip.rc` starts `ril-daemon` with `/vendor/bin/hw/rild -l ${vendor.sec.rild.libpath}` and a second `ril-daemon1` with `rild -c 2 -l ${vendor.sec.rild.libpath2}`. Both run as Android user `radio` with Android groups/capabilities. On restart they restart `cpboot-daemon` and `DIAG-daemon`.

The companion `init.vendor.rilcommon.rc` creates `/data/vendor/secradio`, stops the second daemon when `ro.vendor.multisim.simslotcount=1`, and restarts RIL daemons based on `hwservicemanager.ready`. This establishes that the RIL startup contract includes Android init properties, service supervision, modem boot support, diagnostics, and hardware service manager state.

A separate Exynos7885 Android device-tree `vendor.prop` sets `vendor.sec.rild.libpath=/vendor/lib64/libsec-ril.so` and `vendor.sec.rild.libpath2=/vendor/lib64/libsec-ril-dsds.so`.

## Radio HAL / Binder evidence

The Exynos7885 common VINTF manifest declares HIDL `android.hardware.radio` instances `@1.4::IRadio/slot1` and `slot2`, `android.hardware.radio.config`, Samsung `vendor.samsung.hardware.radio` (`ISehRadio`), `vendor.samsung.hardware.radio.bridge`, and Samsung radio channel services. The manifest declares `hwbinder` transport.

This means a plain Alpine process launch of `rild` is not a complete port. The vendor radio stack expects an Android runtime environment providing at least the matching Bionic ABI, Android init/property service semantics, Binder/HwBinder, servicemanager/hwservicemanager, and the matching HIDL service implementations and VINTF registration. Additional modem boot/diagnostic services and device permissions must also be established from the exact target firmware.

## Architecture decision for 7Ktel

Use a minimal Android compatibility userspace alongside Alpine, not a full Android desktop/system image and not an unmodified standalone `rild` binary.

Alpine remains the primary userspace. The compatibility environment hosts only the Android services and Samsung vendor components proven necessary for modem operation. A narrow bridge exposes typed radio operations and unsolicited events to 7Ktel. All application policy, user interface, APN profiles, and Alpine network configuration remain in Alpine.

Do not let 7ktel-modemd and Samsung RIL both open the same IPC endpoints. The first hardware milestone must select one owner. Given the observed Samsung stack, the preferred initial experiment is to let the matching Samsung RIL stack own modem IPC and make 7Ktel a client of its supported radio interface. The existing native SIPC backend must remain disabled unless a deliberate, tested ownership handover is implemented.

## Required exact-firmware checks before runtime assembly

1. Match the user's A205WVLSCCWD1 vendor image to the public tree version; do not substitute A205WVLU3ASK2 or another model's blobs.
2. Inventory radio executables, shared libraries, ELF class/ABI, DT_NEEDED dependencies, symbol versions, and hashes from the exact firmware. Do not collect EFS, CPEFS, SIM data, keys, certificates, calibration, or subscriber identifiers.
3. Identify the exact Android init service definitions, property values, HIDL/VINTF manifest, Binder device nodes/configuration, and required modem boot/diagnostic services.
4. Verify the running Eureka 4.4.302 kernel has the Binder/HwBinder driver support and device nodes required by the selected Android runtime. If missing, evaluate a kernel-side enablement separately; do not change boot chain or partitions.
5. Prove the minimal Android runtime starts without Android framework UI, then prove the radio HAL registers and reports modem state on the actual A205W.
6. Only after the read-only radio health check succeeds, integrate calls/SMS/USSD/data and validate each on physical hardware.

## Explicitly not done

No Android compatibility container, Binder service, vendor RIL process, or real modem session has been built or started by this audit. Public device-tree declarations are not hardware validation. No simulated result may satisfy any acceptance criterion.

## Eureka R24U kernel Binder capability (source-defconfig evidence)

The public Eureka-Kernel repository used by this project exposes `arch/arm64/configs/exynos7885-a20_defconfig` and `arch/arm64/configs/full/exynos7885-a20_defconfig` on branch R24U. Both enable `CONFIG_ANDROID=y` and `CONFIG_ANDROID_BINDER_IPC=y`; the full config additionally enables `CONFIG_ANDROID_BINDERFS=y` and sets `CONFIG_ANDROID_BINDER_DEVICES="binder,hwbinder,vndbinder"`. The same full defconfig enables the Samsung modem-side options `CONFIG_MCU_IPC`, `CONFIG_SHM_IPC`, `CONFIG_SEC_SIPC_MODEM_IF`, `CONFIG_SEC_MODEM_SS310AP`, and `CONFIG_UMTS_MODEM_SS310AP`.

This is strong evidence that the R24U source configuration already contains the kernel facilities needed to investigate a Binder/HwBinder compatibility runtime, and the device-specific modem driver stack. It is not yet proof of the exact running kernel's active `.config`, binder device nodes, binderfs mount, or successful userspace service registration. Verify the built artifact/config and live Alpine nodes before runtime launch. No kernel patch is justified by the source audit alone.
