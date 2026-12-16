# Alpine system protection and safety boundaries

These rules are mandatory for all 7Ktel changes.

## Scope

7Ktel is an add-on telephony and connectivity manager running natively in
Alpine Linux on the Galaxy A20 SM-A205W. Android is fully shut down during
the target Alpine boot. 7Ktel must not replace Alpine Linux, change the boot
chain, or alter unrelated system functionality.

## Protected platform areas

7Ktel must not modify:

- Android partitions, Android host networking, Android routes/DNS, Android
  framework settings, or Android system configuration.
- U-Boot, EDK2, boot images, boot partitions, recovery, or vbmeta.
- Eureka kernel source/build configuration, kernel modules, or initramfs.
- Existing Wi-Fi/Ethernet configuration or unrelated network services.
- General-purpose audio services or global mixer state outside a reversible
  call session.
- udev/mdev rules, input devices, framebuffer configuration, or unrelated
  OpenRC services without a separately reviewed and approved change.
- Existing applications, user data, or Alpine packages unrelated to 7Ktel.

## Alpine networking is within 7Ktel's scope

7Ktel may manage mobile-data networking inside Alpine userspace. This
includes a dedicated APN/profile store and, after modem data-session support
is proven, the selected rmnet interface, its address, routes, and DNS state.

All such operations must be explicit, narrowly scoped, and reversible:

- Never assume a modem interface name; discover and validate it.
- Do not activate mobile data automatically at daemon startup.
- Do not replace Alpine's default route or global DNS without an explicit
  user-selected routing mode and a preview of the proposed changes.
- Prefer per-session routing and DNS isolation where supported.
- Snapshot existing Alpine network state before changes and provide rollback.
- Do not invoke arbitrary shell strings; use validated arguments and
  narrowly defined operations.

## Exclusive modem transport ownership

- 7ktel-modemd is the only 7Ktel component permitted to open
  /dev/umts_ipc0 or /dev/umts_ipc1.
- Every SIM, registration, call, SMS, USSD, audio-coordination, connectivity,
  and UI component must use the protected local daemon API.
- No other 7Ktel component may open, read, write, or issue ioctl calls on
  either IPC endpoint.
- Audit Alpine process file descriptors before any live transport startup.
- Fail closed if another process holds an endpoint or if device identity,
  permissions, or kernel semantics are uncertain.
- A daemon lock prevents duplicate cooperating instances but does not stop
  an unrelated privileged process. Validate device-node permissions and the
  exact kernel driver's open behavior before enabling live IPC.
- Do not probe endpoints by opening and closing them. Eureka misc-device
  open/release callbacks may initialize or terminate modem communication.
- Do not issue modem power, reset, boot, firmware, crash, or dump commands.
- Validate SIPC5 framing and SBD transport against the exact installed
  Eureka R24U source before live use.

Android is fully shut down in the intended Alpine boot, so Android RIL
handover is not a normal runtime requirement. The ownership audit remains
necessary because Alpine processes may still hold or later open the nodes.

## Audio rules

- Never kill, stop, or suspend PipeWire, WirePlumber, PulseAudio, or other
  system audio services.
- Snapshot every mixer control that 7Ktel changes.
- Restore exact prior values on hang-up, error, daemon shutdown, and
  unexpected disconnect where recovery is possible.
- Do not claim voice support until real bidirectional audio is tested.

## Privilege and data rules

- Use the least privilege needed for each device operation.
- Do not create world-writable sockets or state files.
- Validate client requests, lengths, numbers, and protocol fields.
- Keep SIM identifiers, phone numbers, SMS contents, PIN/PUK values, and
  authentication material out of routine logs.
- Store secrets only when necessary and protect them with restrictive
  permissions.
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
