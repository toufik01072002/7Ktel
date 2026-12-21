# A205W Android 11 compatibility runtime — implementation gates

## Objective

Keep Alpine as the primary OS and run only the Android 11 components needed
for the firmware-matched Samsung telephony stack. Alpine owns 7Ktel policy,
APN profiles, UI, and Linux network configuration. The compatibility runtime
must not modify Android partitions.

The SIM status provider uses the existing Android telephony framework as a
read-only observer. This requires a minimal Android framework telephony
environment (`system_server`, PackageManager, Binder services, and the
firmware-matched `com.android.phone` / RIL stack), but not SystemUI, launcher,
or the full Android user experience.

## Evidence already collected

- Exact SM-A205W Android 11 firmware AP/CSC extraction completed in GitHub Actions.
- Exact vendor inventory identifies `cbd`, `rild`, `libsec-ril.so`, `libsec-ril-dsds.so`, `libril.so`, `libsecril-client.so`, and Samsung radio bridge/channel libraries.
- Vendor init metadata declares `cpboot-daemon`, `ril-daemon`, `ril-daemon1`, and `secril_config_svc` services.
- Vendor VINTF declares Android Radio 1.4 and Samsung ISehRadio 2.1 services over HwBinder.
- Vendor VNDK property is 30 and the VNDK APEX manifest identifies `com.android.vndk.v30`.
- The R24U full Exynos7885 A20 defconfig source enables Android Binder IPC and BinderFS with binder/hwbinder/vndbinder device names. This is source-defconfig evidence, not proof of the running kernel configuration or mounted devices.

## Runtime layers

1. **Firmware root assembly:** stage only required `/system`, runtime/VNDK/i18n APEX, `/vendor`, and configuration paths from the exact firmware. Preserve symlinks, file modes, ownership metadata, and SELinux labels where needed. Never include userdata, EFS, CPEFS, SIM data, keys, calibration, or subscriber information.
2. **Bionic loader closure:** preserve Android 11 linker64 and Bionic layout, resolve DT_NEEDED under correct linker namespaces, and account for APEX symlinks.
3. **Android telephony substrate:** provide Android init/property semantics, Binder/HwBinder managers, PackageManager, the minimum `system_server` telephony services, and the matching `com.android.phone` package. This is required for `TelephonyManager.getSimState(0)`.
4. **Kernel gate:** verify the actual running Eureka kernel `.config`, Binder/HwBinder support, binderfs/device nodes, Samsung IPC drivers, and required modem interface nodes without opening modem nodes.
5. **Radio owner gate:** start the minimum firmware-matched baseband support chain and Samsung RIL only after prior gates pass. Confirm exactly one process stack owns modem IPC.
6. **7Ktel bridge:** the Android privileged app observes the SIM state already maintained by Android telephony and exposes it over the abstract socket `@7ktel-radio-sim`. The Alpine daemon validates the Android peer UID 1000 and accepts only root as its client. Do not register a second HIDL response callback.
7. **Physical acceptance:** verify SIM state and registration first, then packet-data setup, IP address, traffic, and teardown on the actual A205W. CI cannot pass these hardware criteria.

## Ownership and safety

- Samsung RIL remains the only modem IPC owner in this mode.
- 7Ktel does not open `umts_ipc0`, `umts_ipc1`, or `umts_rfs0`.
- Do not start native SIPC5 transport while Samsung RIL owns the modem.
- Do not create a second `IRadio.setResponseFunctions()` registration; it could replace the active telephony response callback.
- Do not fabricate Android properties, HIDL services, Binder nodes, or modem responses.
- Do not publish proprietary firmware binaries in the Git repository.

## Current state

The Android bridge app source, Soong module, daemon abstract-socket consumer,
and host-side SIM mapping tests are committed. The app still needs to be built
inside the exact Android 11 Soong environment, installed, and run with the
Android telephony framework and Samsung RIL. The compatibility root itself
has not yet been assembled or launched, and no physical SIM test has passed.
