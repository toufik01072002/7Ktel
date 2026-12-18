# Android compatibility port for the SM-A205W

## Decision

7Ktel will follow the proven Android-to-Linux adaptation pattern used by Halium and Droidian: preserve device-specific Android userspace components required to operate proprietary hardware, isolate them behind a minimal compatibility environment, and expose stable Linux-facing services to Alpine.

This is a target architecture, not a claim that an Android container or telephony service is already working on the SM-A205W.

## Target arrangement

- Alpine Linux remains the primary operating system and owns applications, OpenRC, storage, user configuration, and network policy.
- A minimal, device-matched Android compatibility userspace may host vendor components that cannot run natively under musl.
- The Samsung vendor RIL and its exact dependencies are preferred over a newly invented modem protocol implementation.
- There must be exactly one physical modem transport owner. If Samsung rild/vendor RIL owns the IPC nodes, 7Ktel must use its documented socket/API and must not open those same nodes.
- oFono or a dedicated 7Ktel adapter may consume the selected RIL interface. Competing RIL and native IPC clients are forbidden.

## Device-specific source of truth

The initial target is Samsung Galaxy A20 SM-A205W, firmware A205WVLSCCWD1, Exynos 7884B/7885 family, and the Eureka 4.4.302 downstream kernel.

Do not mix vendor blobs from another Galaxy A20 variant or Android release. Every imported binary must be recorded with source firmware, ABI, architecture, dependencies, and cryptographic hash. Never commit subscriber data, modem calibration, EFS/CPEFS contents, keys, certificates, IMEI, or device secrets.

## Required implementation work

1. Inventory exact firmware RIL libraries, rild, service definitions, init scripts, HAL libraries, linker namespaces, and required Android properties. Record filenames and dependency metadata only.
2. Determine whether the vendor RIL runs directly in a compatible runtime. If it requires Bionic, Binder, Android properties, or Android services, build the smallest compatible userspace/container using matching Android components. Do not assume a glibc/musl shim is sufficient.
3. Verify the exact kernel IPC driver interface, device nodes, permissions, framing, channel routing, and exclusive-open behavior against the installed Eureka kernel. No guessed ioctl or protocol command.
4. Select one transport owner. Prefer Samsung RIL if it provides a working interface for this firmware. Otherwise implement native transport only from verified source or firmware evidence.
5. Connect the RIL adapter to Alpine's telephony framework or 7Ktel typed API. Keep calls, SMS, USSD, SIM, registration, and packet data as distinct services.
6. Implement packet data from the actual modem APN/PDP lifecycle and confirmed indications. Configure only the modem-selected rmnet interface; preserve Wi-Fi and Ethernet routes and DNS.
7. Implement call audio only after the actual audio HAL/PCM route and mixer behavior are identified. Never stop unrelated audio services.
8. Package services for Alpine with OpenRC, deterministic startup order, health checks, redacted logs, and clean shutdown.

## Acceptance criteria — no simulated completion

A feature is complete only after it passes on the physical SM-A205W with a real SIM and target Alpine boot:
- SIM: modem-reported presence, readiness, and PIN state.
- Registration: modem-reported operator and radio registration.
- Voice: real outgoing and incoming calls, answer/reject/hang-up, and bidirectional call audio.
- SMS: real send and receive, with decoded content verified.
- USSD: real request and modem response where supported.
- Mobile data: real APN/PDP activation and deactivation, modem-confirmed session state, assigned addressing and DNS, working traffic over rmnet, and no disruption to Wi-Fi/Ethernet.
- Lifecycle: daemon restart, modem restart, timeout, radio loss, and clean recovery without stale success state.

CI may validate compilation, packaging, static analysis, and unit tests. CI must never label a hardware feature operational. Synthetic fixtures are allowed only for parser/unit tests and must not be presented as real modem results.

## Safety and installation constraints

- Do not modify boot, recovery, vbmeta, or other Android partitions.
- Do not flash Odin/TWRP or replace the boot chain.
- Do not mount, inspect, repair, write, or restore EFS, SEC_EFS, or CPEFS.
- Do not expose or log subscriber identifiers, SIM secrets, APN passwords, modem keys, certificates, or calibration data.
- Do not enable live modem writes until the selected transport owner, command/response path, and recovery behavior are verified.
- Keep all repository changes and build workflows on GitHub.

## Current status

This document establishes the porting direction. It does not mean the compatibility userspace, Samsung RIL runtime, or real telephony functions have been implemented or tested. The first deliverable is the exact A205W firmware dependency inventory, followed by a minimal bootable compatibility runtime and a real read-only RIL health check.

## Public SM-A205W vendor-tree lead

A public repository named AndroidBlobs/vendor_samsung_a20 describes itself as a vendor tree for SM-A205W. Its generated a20-vendor.mk lists device-specific radio components including vendor/bin/hw/rild, vendor/bin/cbd, vendor/lib/libsec-ril.so, vendor/lib64/libsec-ril.so, libvndsecril-client, Samsung radio channel/secbridge/sechook libraries, and RIL init scripts. This is a concrete inventory lead for the compatibility port, not proof that those binaries match firmware A205WVLSCCWD1 or can run outside Android. The exact firmware match, dependency closure, and runtime requirements must be checked before reuse.

The vendor tree is useful for reconstructing the Android-side dependency graph. It does not authorize copying proprietary binaries into the 7Ktel repository. Keep blobs external and device-sourced unless their redistribution terms are confirmed.
