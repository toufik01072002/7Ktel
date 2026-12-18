# A205W Android 11 compatibility runtime — implementation gates

## Objective

Host only the firmware-matched Samsung radio stack inside an isolated Android userspace root under Alpine. Alpine remains PID 1/system OS and owns 7Ktel policy, APN profiles, UI, and mobile-network configuration. This is not a full Android boot and does not modify Android partitions.

## Evidence already collected

- Exact SM-A205W Android 11 firmware AP/CSC extraction completed in GitHub Actions.
- Exact vendor inventory identifies `cbd`, `rild`, `libsec-ril.so`, `libsec-ril-dsds.so`, `libril.so`, `libsecril-client.so`, and Samsung radio bridge/channel libraries.
- Vendor init metadata declares `cpboot-daemon`, `ril-daemon`, `ril-daemon1`, and `secril_config_svc` services.
- Vendor VINTF declares Android Radio 1.4 and Samsung ISehRadio 2.1 services over HwBinder.
- Vendor VNDK property is 30 and the VNDK APEX manifest identifies `com.android.vndk.v30`.
- The R24U full Exynos7885 A20 defconfig source enables Android Binder IPC and BinderFS with binder/hwbinder/vndbinder device names. This is source-defconfig evidence, not proof of the running kernel configuration or mounted devices.

## Runtime layers — do not collapse them into one step

1. **Firmware root assembly:** stage only required `/system`, runtime/VNDK/i18n APEX, `/vendor`, and configuration paths from the exact firmware into a separate root. Preserve symlinks, file modes, ownership metadata, and SELinux labels where needed. Never include userdata, EFS, CPEFS, SIM data, keys, calibration, or subscriber information.
2. **Bionic loader closure:** preserve the Android 11 linker64 and Bionic layout, resolve DT_NEEDED under the correct linker namespaces, and account for APEX symlinks. Basename-only dependency matches are not proof of a valid closure.
3. **Android service substrate:** provide matching property service, init service/action semantics, Binder/HwBinder context managers, VINTF registration, and only the support daemons required by the exact startup contract.
4. **Kernel gate:** verify the actual running Eureka kernel `.config`, Binder/HwBinder support, binderfs/device nodes, Samsung IPC drivers, and the required modem interface nodes without opening the modem nodes.
5. **Radio owner gate:** start the minimum baseband support chain and Samsung RIL only after all previous gates pass. Confirm that exactly one process stack owns modem IPC.
6. **7Ktel bridge:** connect 7ktel-modemd to the verified Android radio interface using typed operations and unsolicited events. Keep native SIPC5 backend disabled in Samsung-RIL mode.
7. **Physical acceptance:** verify SIM state and registration first, then packet-data setup, IP address, traffic, and teardown on the actual A205W. A CI build or offline test cannot pass these criteria.

## Important non-goals

- Do not port or launch the full Android framework, SystemUI, launcher, or Android app runtime.
- Do not assume that `rild` alone is executable in Alpine.
- Do not fabricate missing libraries, Android properties, HIDL services, Binder nodes, or modem responses.
- Do not start the native SIPC5 transport while Samsung RIL owns the modem.
- Do not publish proprietary firmware binaries in the Git repository. Runtime packaging must be built from the device owner's exact firmware inputs in a controlled workflow or on-device staging step.

## Current state

The repository currently builds the 7Ktel offline daemon/API and protocol tests. It does not yet assemble or launch this Android compatibility root, does not run Bionic `linker64`, does not start Binder/HwBinder managers, and does not launch any Samsung radio process. These are explicit implementation gates, not completed features.