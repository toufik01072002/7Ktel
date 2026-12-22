# oFono Binder telephony stack — Alpine / SM-A205W

## Selected backend

Use the current SailfishOS direct Binder modem plugin:

- Upstream: https://github.com/mer-hybris/ofono-binder-plugin
- Pinned source: `89e78ff2faec474510c995301dd4e6b0717d6613`
- Android interface family: `android.hardware.radio@1.x::IRadio` over HIDL
- Radio support library: `libgbinder-radio`
- Binder transport: `libgbinder`

The plugin replaces the classic oFono RIL driver and implements the modem
features directly against Android IRadio. This is the chosen integration for
the A205W Android 11 HIDL radio service. The older
`ofono-ril-binder-plugin` is a separate transport adapter for oFono's classic
RIL driver; it is retained only as a reference build and is not the selected
A205W backend.

## Alpine-specific system adapter

The upstream plugin defaults to Sailfish MCE for battery, charger and display
state. Alpine 3.24 does not provide the matching `libmce-glib` API, so 7Ktel
supplies `binder_system_alpine.c` and builds the plugin with
`SYSTEM=alpine`.

That adapter reads only:
- `/sys/class/power_supply/*/type`
- `/sys/class/power_supply/*/capacity`
- `/sys/class/power_supply/*/online`
- `/sys/class/backlight/*/bl_power`
- `/sys/class/backlight/*/brightness`

It reports battery, charger and display state to the plugin's existing
internal event interface. It does not access modem IPC, change network
configuration, or control the display.

## Reproducible source pins

- `mer-hybris/ofono-binder-plugin`:
  `89e78ff2faec474510c995301dd4e6b0717d6613`
- `sailfishos/libglibutil`:
  `200226596c201bb9e8a768284137c3ed33e2303f`
- `mer-hybris/libgbinder`:
  `2e7b22216ee1004f00421ea33c16dc63218f32e3`
- `mer-hybris/libgbinder-radio`:
  `4937906a3d5574333f285dd073a08ece028e9de1`
- `sailfishos/ofono`:
  `4b07c0ce1ac69a5cb833ed69a2558bc56c317cf7`
- Alpine v3.24 provides `libglibutil-dev`, `glib-dev`, `dbus-dev` and
  `dbus-glib-dev`. The workflow builds the pinned `libgbinder` and Sailfish
  oFono fork from source so the plugin is compiled against the correct API.

## Build

Workflow: `.github/workflows/ofono-native-binder.yml`

The workflow builds the matching libglibutil, libgbinder, libgbinder-radio and Sailfish oFono runtime, then
compiles the AArch64 plugin in Alpine 3.24, runs the upstream plugin unit tests
and verifies the resulting ELF architecture. A small patch adds the missing
musl `libgen.h` declaration to the Sailfish oFono build. If successful,
it publishes `7ktel-ofono-native-binder-alpine-aarch64`.

Expected files include the plugin `/usr/local/lib/ofono/plugins/binderplugin.so`,
the matching runtime libraries, `/etc/ofono/binder.conf`, and the guarded
OpenRC service `/etc/init.d/ofono`. The service is not enabled automatically. At start it creates the dedicated
`radio:radio` system account and refuses to start unless `/dev/hwbinder`
and the Binder configuration exist.

This is a compile/test artifact, not yet a phone-installable radio stack.
The Sailfish oFono runtime and plugin are built from pinned, ABI-matched
sources in the same job. The produced runtime still needs device-level Binder
service discovery and validation before enabling the service.

## Initial A205W configuration

The packaged `/etc/ofono/binder.conf` expects one SIM slot and requests
Android Radio HIDL 1.4. Packet-data control is explicitly disabled during
initial bring-up (`disableFeatures=data`) to preserve the existing Android
`rmnet0` connection. This is a temporary safety setting; 7Ktel must not
enable oFono data until the user explicitly authorizes a controlled handover.

## A205W runtime gates

1. Verify Binder and HwBinder support in the running Eureka kernel. The
   current `Eureka-Kernel/R24U` A20 defconfig has
   `CONFIG_ANDROID_BINDER_IPC=y` and `CONFIG_ANDROID_BINDERFS=y`;
   runtime device nodes and binderfs contexts still need to be checked.
2. Read-only enumerate the actual HIDL radio service instance and permissions.
3. Build/install the matching Sailfish oFono runtime and this plugin as one
   ABI-matched set; do not mix an unverified stock oFono daemon with a fork-only
   plugin ABI.
4. Confirm that only the Samsung vendor radio stack owns modem IPC.
5. Verify modem enumeration and read-only SIM state before enabling any
   mutating operation.

The Samsung RIL remains the only owner of `/dev/umts_ipc0` and
`/dev/umts_ipc1`. 7Ktel must not open those nodes or install a competing
IRadio response callback. Do not start another `cbd` or `rild` process.

No routes, DNS settings, rmnet interface state, boot partitions, recovery
partition or vbmeta are changed by the build workflow.

## Acceptance boundary

A successful build proves only that the Binder plugin compiles for Alpine
aarch64 and its host unit tests pass. It does not prove radio service access,
SIM readiness, SMS, voice, VoLTE, call audio or packet-data activation on the
physical SM-A205W.


## Read-only device inventory

The artifact also installs `/usr/bin/7ktel-binder-inventory`. Run it from
Alpine on the A205W before attempting to launch oFono:

```sh
/usr/bin/7ktel-binder-inventory
```

It reports Binder device-node presence and permissions, binderfs visibility,
and (when the Android `lshal` utility is available) matching HIDL radio
service names. It only enumerates metadata; it does not start or stop `cbd`,
open modem IPC, register a radio callback, change `rmnet0`, or modify routes
or DNS. An absent `lshal` means service enumeration remains unverified.


## First installation and safety check

The runtime also needs Alpine's `dbus`, `glib`, and `dbus-glib` packages:

```sh
apk add dbus glib dbus-glib
```

The artifact installs its libraries and oFono binary under `/usr/local`, so it
does not overwrite Alpine's package-managed `/usr/lib` libraries. It also
installs the Binder config, guarded OpenRC service, and read-only inventory
utility.

After downloading the GitHub Actions artifact and extracting its ZIP, install
the inner tar archive as root:

```sh
tar -xzf 7ktel-ofono-native-binder-aarch64.tar.gz -C /
/usr/bin/7ktel-binder-inventory
```

The inventory command lists Binder nodes and existing radio processes, then
uses the bundled `7ktel-binder-list` (libgbinder) to enumerate HIDL radio services. It does not open Samsung modem IPC nodes, start or stop
radio processes, or alter networking.

Do not start `ofono` yet. First review the inventory output and verify that
the HIDL service is available and that no existing Android telephony client
would compete for the IRadio response callback. Do not stop or restart
`cbd`, `rild`, or any existing radio process to make the test pass.
