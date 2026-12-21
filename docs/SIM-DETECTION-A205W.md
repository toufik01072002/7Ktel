# SM-A205W SIM detection — implementation

## Implemented software path

The production data path is now:

`Samsung RIL / Radio HAL -> Android telephony framework -> TelephonyManager.getSimState(0) -> 7KtelRadioBridge -> abstract AF_UNIX socket -> 7ktel-modemd -> 7ktel-ui`

The Android companion is in `android/7ktel-radio-bridge/`. It is a platform-signed,
privileged Android 11 app running as system UID 1000. At boot it starts a
foreground service, queries only `TelephonyManager.getSimState(0)`, and
publishes one narrow state line through the Linux abstract socket
`@7ktel-radio-sim`.

This deliberately uses the state already maintained by Android telephony.
It does **not** call `IRadio.setResponseFunctions()`: that HIDL call installs
the response callback used by the active RIL client. A second independent
callback registration could steal responses from Android telephony and break
the radio stack. The bridge is a read-only framework observer, not a second
radio client and not a modem IPC owner.

## State mapping

| Android TelephonyManager state | 7Ktel state |
|---|---|
| `SIM_STATE_ABSENT` | `absent` |
| `SIM_STATE_PIN_REQUIRED` | `pin_required` |
| `SIM_STATE_PUK_REQUIRED` | `puk_required` |
| `SIM_STATE_NETWORK_LOCKED` | `not_ready` |
| `SIM_STATE_READY` | `ready` |
| `SIM_STATE_NOT_READY` | `not_ready` |
| `SIM_STATE_UNKNOWN`, permanently disabled, I/O error, restricted, or unrecognized | `error` |

Unknown or failed queries are never converted to `absent`. The bridge does
not read ICCID, IMSI, PIN, PUK, IMEI, or phone number.

## Socket and trust boundary

- Linux abstract AF_UNIX stream socket: `@7ktel-radio-sim`.
- Android service runs as UID 1000 (`android.uid.system`).
- Android side accepts only root clients (peer UID 0).
- Alpine daemon accepts only the Android service peer UID 1000.
- Each connection returns exactly one ASCII line and then closes:
  `7KTEL-SIM/1 <state>\n`.
- Only the six defined 7Ktel states are accepted.
- Abstract sockets are scoped to a Linux network namespace. Android and
  Alpine userspaces must share that namespace.
- If the service is unavailable, the daemon resets the SIM state to
  `unknown`, source `offline`, and `hardware_access=false`.

## Build integration

The Soong module is `android/7ktel-radio-bridge/Android.bp`, named
`7KtelRadioBridge`. Add it to the Android 11 product's
`PRODUCT_PACKAGES` and build it in the firmware-matched Android 11 Soong
environment. The app must be installed under `/system_ext/priv-app` and
signed with the platform certificate.

The provider requires Android `system_server` telephony services and the
firmware-matched `com.android.phone` / Samsung RIL stack to be running.
It is not a standalone HIDL client. The runtime therefore needs the minimal
Android framework telephony services, but not SystemUI, launcher, or the full
Android user experience.

## CI and hardware acceptance

The GitHub workflow `A205W Android SIM bridge checks` compiles and tests the
state mapper on a host JDK and checks the read-only boundary. This does not
compile the APK or validate Android framework startup.

Still required on the SM-A205W:
1. Build/install the APK in the exact Android 11 compatibility runtime.
2. Confirm Android telephony and Samsung RIL are active before starting the
   bridge.
3. Confirm Android and Alpine share the Linux network namespace and the
   abstract socket peer credentials are UID 1000 / UID 0 respectively.
4. Test physical SIM removal/insertion, PIN lock, PUK lock, and unlocked SIM.
5. Confirm radio-service loss returns 7Ktel to unknown rather than retaining
   stale READY.

No physical SIM detection is claimed until those device tests pass.
