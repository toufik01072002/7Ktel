# SM-A205W Android 11 LinkerConfig reconstruction

Target firmware: `A205WVLSCCWD1` (SM-A205W, Android 11 / SDK 30).
Branch: `feature/transport-core-v1`.

## Latest exact-firmware evidence

The successful exact-firmware workflow run #47 (GitHub run ID
`50202441934`, artifact `17185880225`) confirms:

- The matching CSC archive contains a standalone `product.img.lz4`.
- The extracted `product.img` is an Android sparse image and the workflow
  expands it with `simg2img` before reading its ext filesystem.
- The product image contains `/build.prop`, which was extracted.
- The artifact's filtered property summary contains no matching VNDK,
  Treble, product-VNDK, or linkerconfig property line from that file.
- The exact system `/build.prop` reports `ro.treble.enabled=true`.
- The exact vendor `/default.prop` reports `ro.vndk.version=30`.
- The system image contains the expanded
  `/system/apex/com.android.vndk.current`, runtime and i18n APEX
  directories. The VNDK APEX library directory contains the Android Radio
  HIDL libraries needed by the RIL dependency inventory.

The absence of a matching line in the filtered product report is not yet
proof that the runtime property `ro.product.vndk.version` is undefined:
the first artifact did not retain a dedicated whitelist report or the
complete product directory inventory. The follow-up extraction now emits
only the relevant property whitelist and product directory listings; it
does not publish the complete product build.prop.

## Android 11 source behavior

The Android 11 LinkerConfig source defines
`IsProductVndkVersionDefined()` by checking whether
`ro.product.vndk.version` exists. In the Android 11 configuration
builder, the product linker section is created only when that property is
defined (and the device is not VNDK Lite); otherwise the product path is
redirected to the system section.

References:

- Android 11 LinkerConfig environment implementation:
  https://android.googlesource.com/platform/system/linkerconfig/+/refs/heads/android11-mainline-networkstack-release/modules/environment.cc
- Android 11 section selection:
  https://android.googlesource.com/platform/system/linkerconfig/+/refs/tags/android-platform-11.0.0_r13/contents/configuration/baseconfig.cc
- Android linker namespace generation inputs:
  https://source.android.com/docs/core/architecture/vndk/linker-namespace

This means the product-VNDK property is a real branch in the Android 11
algorithm, not a value that can safely be inferred from the existence of a
product partition or from the vendor's `ro.vndk.version=30`.

## Exact remaining inputs

Before generating a namespace-scoped ELF closure, the audit must establish:

1. Whether `ro.product.vndk.version` is actually defined at runtime.
2. Whether `ro.vndk.lite` is set, or whether the exact device follows the
   normal VNDK path.
3. The APEX manifest name/version fields that map
   `com.android.vndk.current` to the VNDK 30 runtime payload.
4. The exact system/vendor property inputs and APEX activation paths used
   by the Android 11 LinkerConfig build.
5. The linker namespace selected for `/vendor/bin/hw/rild` and the
   namespace links used for its dependencies.

The workflow follow-up records a narrow property whitelist, product
filesystem directory names, and APEX manifest strings. These outputs are
metadata only. No proprietary ELF payloads are retained or uploaded.

## Runtime boundary

Do not author guessed `search.paths` or `permitted.paths`, do not add a
fake `libandroidicu.so`, and do not substitute Alpine musl libraries for
Bionic. The current static dependency audit still has an unresolved
`libandroidicu.so` basename in the system-library variant path; the
vendor-namespace dependency closure must select the correct variant before
that finding can be classified as relevant or irrelevant.

No Android compatibility runtime has been assembled or launched. No
`cbd`, `rild`, `secril_config_svc`, or modem device has been started or
opened by this work. No call, SMS, USSD, or LTE data operation has been
performed.
