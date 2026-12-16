# Alpine system protection and safety boundaries

These rules are mandatory for all 7Ktel changes.

## Scope

7Ktel is an add-on telephony module. It must not replace Alpine Linux, change the boot chain or alter unrelated system functionality.

## Protected areas

Unless the user explicitly requests a separately reviewed change, 7Ktel must not modify:

- U-Boot, EDK2, boot images, boot partitions, recovery or vbmeta.
- Eureka kernel source/build configuration, kernel modules or initramfs.
- /etc/network/interfaces, /etc/resolv.conf or global DNS configuration.
- Existing Wi-Fi, Ethernet, NetworkManager, ConnMan or wpa_supplicant configuration.
- Global default routes or unrelated routing policy.
- General-purpose audio services, desktop audio configuration or global mixer state outside a reversible call session.
- udev rules, input devices, framebuffer configuration or unrelated OpenRC services.
- Existing applications, user data or Alpine packages unrelated to 7Ktel.

## Network rules

- Never assume a modem data interface name.
- Discover and validate the interface before use.
- Do not bring up mobile data automatically at daemon startup.
- Do not replace the default route or DNS automatically.
- Keep packet-data setup scoped to the modem session.
- Any optional system-wide routing mode requires explicit user action, a preview of changes and a rollback path.
- Do not invoke arbitrary shell strings. Use narrowly defined operations with validated arguments.

## Audio rules

- Never kill, stop or suspend PipeWire, WirePlumber, PulseAudio or other system audio services.
- Snapshot every mixer control that 7Ktel changes.
- Restore the exact previous values on every exit path, including errors and crashes where recovery is possible.
- Do not claim voice support until real bidirectional audio has been tested.

## Privilege and data rules

- Use the least privilege needed for each device operation.
- Do not create world-writable sockets or state files.
- Validate client requests, lengths, numbers and protocol fields.
- Keep SIM identifiers, phone numbers, SMS contents, PIN/PUK values and authentication material out of routine logs.
- Store secrets only when necessary and protect them with restrictive permissions.
- Never hardcode a carrier, APN, SMSC, phone number or subscriber identity.

## Change procedure

Before any operation that could affect the wider system:

1. Explain the exact files, interfaces or settings involved.
2. Confirm that the operation is within the 7Ktel scope.
3. Capture the current state.
4. Apply the smallest reversible change.
5. Verify the result.
6. Restore the original state if verification fails.

No device-level changes are authorized merely by compiling or installing 7Ktel.
