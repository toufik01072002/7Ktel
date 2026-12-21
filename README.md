# 7Ktel

**Standalone telephony and mobile-connectivity stack for the Samsung Galaxy A20 SM-A205W running Alpine Linux.**

7Ktel is an independent userspace project intended to provide SIM, modem, voice-call, SMS, USSD and mobile-data management on the target device.

> **Status: design and hardware-validation phase.** No telephony feature is declared operational until it has passed tests on the actual SM-A205W hardware.

## Project goals

- Detect and manage the modem and SIM.
- Read SIM state and expose PIN/PUK operations only when supported by the modem.
- Manage network registration, operator information and radio access technology.
- Provide incoming and outgoing voice-call control.
- Implement a real bidirectional call-audio path while preserving the existing system audio state.
- Send and receive SMS, including GSM 03.38 and UCS2 handling.
- Expose USSD operations where supported.
- Manage mobile packet data with explicit user activation and isolated network configuration.
- Offer a local API and, later, a user interface.

## Target platform

- Device: Samsung Galaxy A20 SM-A205W (a20).
- SoC family: Samsung Exynos 7885 / 7884B platform.
- Userspace: Alpine Linux 3.24.4, aarch64.
- Current target kernel: Eureka downstream 4.4.302.

These are the target environment details, not a claim that every modem interface or feature has already been validated.

## Non-goals and system boundaries

7Ktel makes Alpine the primary operating system on the A20. A minimal, device-matched Android compatibility userspace may run alongside Alpine solely for Samsung vendor hardware services that require Android's Bionic, Binder/HwBinder, property service, or service manager. This is based on the Halium/Droidian porting pattern, not a full Android user environment. 7Ktel must not modify Android partitions or the boot chain, kernel, initramfs, UEFI or unrelated device configuration.

Mobile-data configuration inside Alpine is within 7Ktel's scope, but changes to Alpine routes or DNS must be explicit, previewed and reversible. Existing Wi-Fi/Ethernet configuration, general audio services, input devices, framebuffer settings and unrelated applications remain protected. The modem IPC endpoints must have exactly one owner. The preferred initial port is the matching Samsung RIL stack inside the compatibility runtime; `7ktel-modemd` then acts as a typed client/bridge. A native `7ktel-modemd` transport is an alternative only after a deliberate ownership handover. All feature modules must use the protected local API.

See [System boundaries and safety rules](docs/SAFETY-BOUNDARIES.md), [Architecture](docs/ARCHITECTURE.md), [Exclusive modem ownership](docs/MODEM-EXCLUSIVE-OWNERSHIP.md), and [A205W RIL runtime dependencies](docs/A205W-RIL-RUNTIME-DEPENDENCIES.md).

## Development principles

1. Inspect the real device interfaces before selecting a modem backend.
2. Separate protocol handling from policy, user interface and hardware access.
3. Treat modem responses and asynchronous events as authoritative; do not report success before confirmation.
4. Keep configuration explicit and operator-neutral. APN, SMSC and operator profiles must be configurable.
5. Make operations reversible and preserve pre-existing system state.
6. Test parsers and state machines with fixtures before hardware integration.
7. Distinguish build success, protocol-test success and real-device functionality.

## Planned components

The architecture is documented separately and may evolve after the modem-interface audit. Initial areas include daemon/API, modem transport, SIM, calls, audio, SMS, USSD, connectivity, configuration, tests and Alpine packaging.

## Current implementation\n\nThe independent `7ktel-modemd` daemon provides a protected local API and polls the read-only Android SIM observer bridge when that companion is available. Its status reports the bridge as active only while a valid state snapshot is received. It does not open modem IPC devices, start Samsung RIL, or provide calls/SMS/USSD/data-session control. See [the modem daemon implementation notes](docs/MODEMD-INITIAL-IMPLEMENTATION.md).\n\nThe current command-line utility provides read-only modem inventory (`7ktel status`) and a read-only process/file-descriptor ownership audit for the RIL nodes (`7ktel ownership`). The latter inspects `/proc` symlinks only; it does not open or read modem devices. An offline SIPC5 link-header parser is covered by synthetic unit tests.\n\nBuild and smoke tests are configured in GitHub Actions using Alpine Linux. A successful CI build does not yet establish AArch64 deployment or live modem compatibility.\n\n## Current limitations

- VoLTE support is unknown and must not be assumed.
- LTE data capability does not imply LTE voice capability.
- Voice calls may depend on circuit-switched fallback and modem firmware support.
- MMS depends on the modem, carrier, APN and additional protocol support.
- The exact IPC device nodes, message set and supported operations must be verified on the SM-A205W.

## Contributing and validation

Do not add device-specific assumptions without evidence from source inspection, runtime diagnostics or hardware tests. Record the test environment, commands, expected result and observed result. Never include SIM identifiers, phone numbers, authentication secrets or other private subscriber data in logs or issue reports.
