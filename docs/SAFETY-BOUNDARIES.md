# Alpine system protection and safety boundaries

These rules are mandatory for all 7Ktel changes.

## Scope

7Ktel runs natively in Alpine Linux on the Galaxy A20 SM-A205W. The full Android framework, launcher, and Android user experience are not booted. A minimal, device-matched Android compatibility userspace may run as an isolated chroot alongside Alpine solely for Samsung vendor radio services that require Bionic, Android init/property semantics, Binder/HwBinder, and the matching service managers. Alpine remains the primary OS.

The compatibility runtime must use firmware-matched system/vendor files staged in its own root directory. It must not mount Android partitions read-write, alter Android partitions, or change the boot chain. No compatibility service may be started until its dependencies and kernel interfaces are verified.

## Protected platform areas

7Ktel must not modify:
- U-Boot, EDK2, boot images, boot partitions, recovery, or vbmeta.
- Android partitions, Android host networking, Android framework settings, or Android partition contents.
- Eureka kernel source/build configuration, kernel modules, or initramfs without a separately reviewed and explicitly approved task.
- Existing Wi-Fi/Ethernet configuration or unrelated network services.
- General-purpose audio services or global mixer state outside a reversible call session.
- udev/mdev rules, input devices, framebuffer configuration, or unrelated OpenRC services without a separately reviewed and approved change.
- Existing applications, user data, or Alpine packages unrelated to 7Ktel.

Staging an isolated compatibility rootfs under Alpine storage is not permission to modify the Android firmware partitions. Firmware-derived proprietary files must remain tied to the exact target firmware and must not be replaced with blobs from another model/build.

## Exclusive modem transport ownership

Exactly one stack may own the Samsung modem IPC endpoints at a time:
- Samsung-RIL mode: the matching Samsung radio stack inside the compatibility runtime owns the modem IPC endpoints. 7ktel-modemd is only a typed client/bridge and must not open those endpoints.
- Native mode: 7ktel-modemd is the sole owner of the selected IPC endpoints. The Samsung RIL and its modem-IPC services must be stopped and prevented from starting.

The selected mode must be explicit. Fail closed if the owner is ambiguous, a competing process has descriptors open, the expected device identity is absent, or the kernel semantics are unknown. A private daemon lock is not a system-wide ownership mechanism.

Do not probe IPC endpoints by opening and closing them. Eureka misc-device open/release callbacks may initialize or terminate modem communication. Discovery and ownership audits must inspect `/proc/<pid>/fd` symlinks and sysfs metadata only.

Do not issue modem power, reset, boot, firmware, crash, or dump commands during discovery. Do not change device permissions, groups, mdev rules, or OpenRC startup until the existing state is captured and the exact change is approved.

## Alpine networking is within 7Ktel scope

7Ktel may manage mobile-data networking inside Alpine userspace only after a real modem data session is established. It may configure the selected rmnet interface, address, routes, and DNS state using an explicit, reversible transaction.

- Never assume a modem interface name; discover and validate it.
- Do not activate mobile data automatically at daemon startup.
- Do not replace Alpine's default route or global DNS without explicit user confirmation and a preview.
- Prefer per-session routing and DNS isolation where supported.
- Snapshot existing Alpine network state before changes and provide rollback.
- Do not invoke arbitrary shell strings; use validated arguments and narrowly defined operations.

## Android compatibility runtime boundaries

- Use only the exact A205W Android 11 system/vendor runtime inputs and firmware-matched radio binaries.
- Keep the runtime isolated under Alpine; do not start the full Android framework or UI.
- Provide the exact Bionic linker/APEX layout, property service, init service semantics, Binder/HwBinder contexts, and radio HIDL services required by the firmware. A bare `rild` invocation is not an acceptable runtime.
- Do not substitute glibc libraries for Bionic libraries or copy random libraries to satisfy unresolved SONAMEs.
- Do not start `cbd`, `rild`, or `secril_config_svc` until kernel Binder/modem prerequisites, service configuration, device permissions, and exclusive ownership have been verified.
- Do not run the Android compatibility owner and native 7ktel IPC backend concurrently.

## Audio rules

- Never kill, stop, or suspend PipeWire, WirePlumber, PulseAudio, or other system audio services.
- Snapshot every mixer control that 7Ktel changes.
- Restore exact prior values on hang-up, error, daemon shutdown, and unexpected disconnect where recovery is possible.
- Do not claim voice support until real bidirectional audio is tested.

## Privilege and data rules

- Use the least privilege needed for each device operation.
- Do not create world-writable sockets or state files.
- Validate client requests, lengths, numbers, and protocol fields.
- Keep SIM identifiers, phone numbers, SMS contents, PIN/PUK values, and authentication material out of routine logs and CI artifacts.
- Store secrets only when necessary and protect them with restrictive permissions.
- Never hardcode a carrier, APN, SMSC, phone number, or subscriber identity.

## Change procedure

Before any operation that could affect the wider Alpine system:
1. Explain the exact files, interfaces, or settings involved.
2. Preview the proposed change.
3. Capture the current state.
4. Apply the smallest reversible change.
5. Verify the result.
6. Restore the original state if verification fails.

Compiling or installing 7Ktel does not authorize device-level changes.