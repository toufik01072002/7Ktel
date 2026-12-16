# Alpine system protection and safety boundaries

These rules are mandatory for all 7Ktel changes.

## Scope

7Ktel is an add-on telephony and connectivity manager for Alpine Linux on
the Galaxy A20 SM-A205W. It must not replace Alpine Linux, change the boot
chain, or alter unrelated system functionality.

## Protected host and platform areas

7Ktel must not modify:

- Android host networking, Android routes/DNS, Android RIL services, or
  Android framework settings.
- U-Boot, EDK2, boot images, boot partitions, recovery, or vbmeta.
- Eureka kernel source/build configuration, kernel modules, or initramfs.
- Existing Wi-Fi/Ethernet configuration or unrelated network services.
- General-purpose audio services or global mixer state outside a reversible
  call session.
- udev rules, input devices, framebuffer configuration, or unrelated
  OpenRC services.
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
- Do not modify Android host networking or Android RIL ownership.
- Do not invoke arbitrary shell strings; use validated arguments and
  narrowly defined operations.

## Modem transport ownership

- Do not open or write modem IPC nodes for casual discovery.
- Do not issue modem power, reset, boot, or firmware commands.
- Before a live RIL client is enabled, establish which process owns each
  IPC endpoint and prove a safe handover from Android RIL.
- SIPC5 framing and SBD shared-memory transport must be validated against
  the exact installed Eureka R24U source before live use.
- Keep passive parsing and hardware inventory separate from live transport.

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
