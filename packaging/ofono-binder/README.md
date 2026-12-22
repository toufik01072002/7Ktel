# oFono Binder transport build for Alpine / SM-A205W

## Selected integration path

The selected path follows the SailfishOS modem call chain:

```
oFono RIL driver
    -> libgrilio
    -> ofono-ril-binder-plugin
    -> libgbinder-radio
    -> libgbinder
    -> Android Radio HIDL
```

The target firmware inventory for SM-A205W identifies Android Radio HIDL
services, including IRadio 1.4. This is the matching Android-HAL generation
for the Binder transport approach documented by SailfishOS for Android BSP
8 and newer.

## Reproducible source pins

- libgrilio: `sailfishos/libgrilio`
  commit `014c4cdd0feb17c3d723dde90dbd9ad7376798dc`
- libgbinder-radio: `mer-hybris/libgbinder-radio`
  commit `4937906a3d5574333f285dd073a08ece028e9de1`
- ofono-ril-binder-plugin: `mer-hybris/ofono-ril-binder-plugin`
  commit `37d407ac30d56b9e914326a8bf5ba46d6b37df00`
- Sailfish oFono RIL constants header: `sailfishos/ofono`
  commit `4b07c0ce1ac69a5cb833ed69a2558bc56c317cf7`

Alpine v3.24 provides oFono development files, libgbinder and libglibutil.
It does not provide libgrilio or libgbinder-radio in the aarch64 community
repository, so the workflow builds those two libraries from pinned sources.

## Build

GitHub Actions workflow:
`.github/workflows/ofono-binder-build.yml`

The workflow builds inside Alpine 3.24 and checks that both produced shared
objects are AArch64 ELF files. It publishes
`7ktel-ofono-binder-alpine-aarch64` as a workflow artifact.

Expected staged files:

- `/usr/lib/ofono/plugins/rilbinderplugin.so`
- `/usr/lib/libgrilio-binder.so.1.2.8`

The build uses Alpine's `ofono-dev` headers plus the pinned Sailfish RIL constants
header, which is not exported by Alpine's development package. This only fills
the missing compile-time constants header; it does not replace Alpine's oFono
runtime or prove binary compatibility with the Sailfish oFono fork.

The artifact is a build-validation package, not a ready-to-run modem stack.
The exact oFono plugin ABI, dynamic dependencies and runtime configuration
must still be validated before installation on the phone.

## A205W runtime gates

1. Verify that the running Eureka kernel exposes Binder and HwBinder support.
2. Verify the actual HIDL radio service instance and its permissions using
   read-only Binder service inspection.
3. Confirm that the installed oFono build contains the RIL driver ABI expected
   by the plugin.
4. Configure the Binder transport for the verified HIDL instance only.
5. Validate modem enumeration and read-only SIM state before enabling
   mutating radio operations.

Do not start another `cbd` or `rild` process, do not install a competing
IRadio response callback, and do not open `/dev/umts_ipc0` or
`/dev/umts_ipc1` from 7Ktel. The Samsung vendor radio stack remains the
single modem owner in this architecture.

No routes, DNS settings, rmnet interface state, boot partitions, recovery
partition or vbmeta are changed by this build workflow.

## Acceptance boundary

A successful GitHub build proves only that the selected Binder transport
components compile for Alpine aarch64. It does not prove that the A205W radio
service can be reached from the Alpine runtime, nor that SIM, SMS, voice,
VoLTE or packet-data operations work on the device.
