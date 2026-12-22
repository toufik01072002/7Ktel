# A205W telephony stack port — oFono + Android Binder radio

## Decision

Use the SailfishOS/UBports oFono telephony stack as the high-level cellular
manager, with the `ofono-binder-plugin` (and its Binder transport libraries)
as the Android radio adapter.

Do not use upstream ModemManager as the primary A205W backend: its standard
plugins target AT, QMI, MBIM and other supported modem transports, and its
published device list does not identify the Exynos7885 A205W internal modem.
Do not use upstream libsamsung-ipc as a ready-made driver: it has no A20 /
A205W / S327AP device profile.

## Why this matches the A205W

The extracted SM-A205W Android 11 firmware declares Android Radio HIDL
services (including IRadio 1.4) and Samsung radio services. The Exynos7885
vendor stack already contains the matching Samsung RIL and baseband components.
The SailfishOS binder plugin is specifically designed to connect oFono to
Android IRadio Binder interfaces. This avoids writing a second Samsung modem
protocol implementation.

The postmarketOS A20 port is not a ready-made telephony solution: its original
device report explicitly says the modem was not working. We reuse the proven
telephony software architecture, not its unfinished A20 modem integration.

## Target architecture

```
A205W modem firmware + kernel drivers
              |
     Samsung vendor radio stack
       cbd / Samsung RIL / IRadio
              |
    Android HIDL Binder (hwbinder)
              |
      libgbinder + radio support
              |
      ofono-binder-plugin
              |
     SailfishOS oFono daemon
              |
        system D-Bus API
              |
     7ktel-modemd oFono adapter
              |
       existing 7Ktel SDL2 UI
```

oFono becomes the source of truth for SIM application state, PIN/PUK,
subscriber identity (subject to modem permissions), network registration,
operator selection, signal, SMS, calls and supplementary services when the
vendor radio HAL exposes them. 7Ktel remains the Alpine-facing application,
policy layer and graphical interface.

## A205W-specific facts and constraints

- Target: Samsung Galaxy A20 SM-A205W, Exynos7885 / S327AP.
- The user's Alpine kernel is the Eureka downstream kernel; Binder and
  HwBinder support must be verified in the *running* kernel before enabling
  the plugin.
- The Android 11 firmware inventory declares Android Radio HIDL 1.4 and
  Samsung ISehRadio 2.1 services. The exact service instance names and
  available interfaces must be discovered from the running compatibility
  environment; do not guess them in a production config.
- The Samsung vendor RIL remains the only owner of modem IPC in this mode.
  7Ktel and oFono must never open `/dev/umts_ipc0` or
  `/dev/umts_ipc1`.
- Never start a second `cbd`, `rild`, or RIL response callback while an
  existing radio stack owns the modem.
- Do not modify rmnet routes, DNS, or interface state as part of this port.
  Preserve the user's working 4G connection.
- Do not include proprietary Samsung firmware or vendor binaries in this repo.

## Components to package for Alpine

1. oFono Sailfish fork compatible with the Binder plugin (not an arbitrary
   upstream oFono build).
2. `libgbinder`, `libgbinder-radio`, `libgrilio` and the Binder transport
   library used by the selected plugin revision.
3. `ofono-binder-plugin`.
4. OpenRC service and oFono Binder configuration for the A205W, generated
   only after the live radio service names have been verified.
5. A 7Ktel adapter that consumes oFono's D-Bus API and maps modem, SIM,
   network, SMS and call events to the existing 7Ktel daemon API.

Alpine v3.24/v3.25 already packages oFono and libgbinder for aarch64, but the
Sailfish oFono fork and the radio Binder plugin may require separate Alpine
APKBUILD recipes and dependency pinning. Do not assume the stock Alpine oFono
package is ABI-compatible with the Sailfish Binder plugin.

## Porting gates

### Gate 1 — software packaging (no modem access)
- Pin compatible upstream revisions of Sailfish oFono, binder plugin and
  Binder libraries.
- Build all components for Alpine aarch64/musl.
- Run oFono's simulator and D-Bus integration tests.
- Add an OpenRC service that starts oFono only; it must not start Android
  baseband services or open modem device nodes.

### Gate 2 — Binder visibility (read-only)
- Verify the running kernel exposes Binder/HwBinder support and the expected
  device nodes.
- Enumerate radio services with the upstream Binder inspection tools.
- Record the actual IRadio instance/interface and service UID/context.
- Do not register a competing IRadio response callback.

### Gate 3 — vendor radio connection
- Use only the already-running, firmware-matched Samsung radio service.
- Verify oFono can enumerate the modem and read SIM state before enabling
  any mutating operation.
- Enforce a single radio owner. If ownership is ambiguous, fail closed.

### Gate 4 — feature integration
- Map oFono D-Bus modem/SIM/network interfaces into 7Ktel.
- Then integrate SMS, calls and call audio separately; audio needs its own
  Samsung Android audio-HAL compatibility path and is not guaranteed by
  successful radio control.
- Keep packet-data activation isolated from the existing working rmnet path
  until setup, teardown and routing are explicitly validated.

## Explicit non-goals

- No native SIPC5 transport in parallel with Samsung RIL.
- No direct ModemManager probing of Samsung IPC nodes.
- No use of guessed AT commands or generic libsamsung-ipc GPRS messages.
- No Android partition flashing or changes to boot/recovery/vbmeta.
- No claim that calls, SMS, VoLTE or data activation work until tested on the
  physical A205W.

## Upstream references

- SailfishOS Binder plugin: https://github.com/mer-hybris/ofono-binder-plugin
- Binder transport for oFono RIL: https://github.com/mer-hybris/ofono-ril-binder-plugin
- SailfishOS oFono architecture: https://docs.sailfishos.org/Reference/Core_Areas_and_APIs/Networking/Cellular_Modem_Abstraction/
- Android radio HAL overview: https://docs.sailfishos.org/Reference/Core_Areas_and_APIs/Networking/Android_Telephony_Hardware_Abstraction_Layer/
- Alpine oFono package: https://pkgs.alpinelinux.org/package/v3.25/community/aarch64/ofono
- Alpine libgbinder package: https://pkgs.alpinelinux.org/package/v3.25/community/aarch64/libgbinder
- postmarketOS A20 port status: https://gitlab.com/postmarketOS/pmaports/-/merge_requests/1880
