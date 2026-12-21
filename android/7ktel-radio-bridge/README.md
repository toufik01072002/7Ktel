# 7Ktel Android SIM bridge

This is a privileged, read-only Android companion for the SM-A205W
compatibility runtime. Its manifest minimum is API 30 (Android 11); it must be
built in the same Soong platform tree as the Android ROM installed on the
phone (including Android 15-based crDroid builds). It does **not** open Samsung IPC devices and does not
register a second HIDL `IRadioResponse` callback.

## Data path

`Samsung RIL / Radio HAL -> Android telephony framework -> TelephonyManager.getSimState(0) -> 7KtelRadioBridge -> abstract AF_UNIX socket -> 7ktel-modemd`

The bridge intentionally uses the existing Android telephony framework rather
than calling `IRadio.setResponseFunctions()` itself. That HIDL method installs
the response callback used by the active RIL client; a second independent
registration could steal callbacks from Android telephony and break radio
operation. The app is therefore a read-only observer of the state already
maintained by the Android framework.

## Build and installation

Add this directory to the Android source tree used to build the SM-A205W ROM,
include `product.mk` from the device product configuration, and build with
that ROM's matching Soong environment. Do not build it against a different
platform tree and then assume its privileged-app integration is compatible. `product.mk` adds `7KtelRadioBridge` to `PRODUCT_PACKAGES`
and installs `default-permissions-7ktel.xml` under
`/system_ext/etc/default-permissions/` to pre-grant `READ_PHONE_STATE` to the
preinstalled bridge. The module installs as a platform-signed privileged
system_ext app and runs under `android.uid.system` (UID 1000).

Runtime prerequisites:
- Android `system_server` telephony services are running.
- The firmware-matched `com.android.phone` / RIL stack is active and remains
  the sole owner of Samsung modem IPC.
- The app is installed in `/system_ext/priv-app` and Android package-manager
  scans it at boot.
- Android and Alpine share the same Linux network namespace, because Linux
  abstract Unix sockets are scoped to a network namespace.

The app starts at boot as a foreground service. It accepts only root-owned
clients (peer UID 0) and returns one line per connection:
`7KTEL-SIM/1 <state>\n`.

Supported states are `absent`, `not_ready`, `pin_required`,
`puk_required`, `ready`, and `error`. It never reads or emits ICCID,
IMSI, PIN, PUK, or other subscriber identifiers.

## Important limitation

This source and its host-side state-mapping tests are committed. The APK has
not yet been built inside the exact Android 11 A205W runtime, installed, or
tested against a physical SIM. A GitHub host test does not validate Android
framework startup, SELinux policy, package installation, socket namespace
sharing, or the modem.
