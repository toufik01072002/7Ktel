# SM-A205W Samsung RIL runtime dependency audit

## Scope and provenance

This audit uses public A20/Exynos7885 Android device trees as architectural evidence. One public SM-A205W vendor tree, AndroidBlobs/vendor_samsung_a20, is pinned to the old Android 9 firmware branch A205WVLU3ASK2. A separate Exynos7885 common tree on branch bumblebee lists a newer Android vendor layout and radio HAL manifest. Neither source is the user's installed A205WVLSCCWD1 firmware. These sources identify likely components and dependencies; they do not prove binary compatibility with the target firmware.

## Confirmed public-tree radio components

The A20 vendor makefile and Exynos7885 common proprietary-files list identify:
- `/vendor/bin/hw/rild`
- `/vendor/bin/cbd`
- `/vendor/lib64/libsec-ril.so`
- `/vendor/lib64/libsec-ril-dsds.so` (in the newer common tree)
- `/vendor/lib64/libril.so` (renamed from the Samsung-provided RIL support library in the common tree)
- `/vendor/lib64/libsecril-client.so`
- `/vendor/lib64/vendor.samsung.hardware.radio.bridge@2.0.so`
- `/vendor/lib64/vendor.samsung.hardware.radio.channel@2.0.so`
- `/vendor/etc/init/init.vendor.rilchip.rc`
- `/vendor/etc/init/init.vendor.rilcommon.rc`
- `/vendor/etc/vintf/manifest.xml` radio HAL declarations.

These are inventory references only. Do not copy or redistribute proprietary binaries from a public vendor tree without verifying source firmware and redistribution rights.

## Observed Android service contract

The public A20 `init.vendor.rilchip.rc` starts `ril-daemon` with `/vendor/bin/hw/rild -l ${vendor.sec.rild.libpath}` and a second `ril-daemon1` with `rild -c 2 -l ${vendor.sec.rild.libpath2}`. Both run as Android user `radio` with Android groups/capabilities. On restart they restart `cpboot-daemon` and `DIAG-daemon`.

The companion `init.vendor.rilcommon.rc` creates `/data/vendor/secradio`, stops the second daemon when `ro.vendor.multisim.simslotcount=1`, and restarts RIL daemons based on `hwservicemanager.ready`. This establishes that the RIL startup contract includes Android init properties, service supervision, modem boot support, diagnostics, and hardware service manager state.

A separate Exynos7885 Android device-tree `vendor.prop` sets `vendor.sec.rild.libpath=/vendor/lib64/libsec-ril.so` and `vendor.sec.rild.libpath2=/vendor/lib64/libsec-ril-dsds.so`.

## Radio HAL / Binder evidence

The Exynos7885 common VINTF manifest declares HIDL `android.hardware.radio` instances `@1.4::IRadio/slot1` and `slot2`, `android.hardware.radio.config`, Samsung `vendor.samsung.hardware.radio` (`ISehRadio`), `vendor.samsung.hardware.radio.bridge`, and Samsung radio channel services. The manifest declares `hwbinder` transport.

This means a plain Alpine process launch of `rild` is not a complete port. The vendor radio stack expects an Android runtime environment providing at least the matching Bionic ABI, Android init/property service semantics, Binder/HwBinder, servicemanager/hwservicemanager, and the matching HIDL service implementations and VINTF registration. Additional modem boot/diagnostic services and device permissions must also be established from the exact target firmware.

## Architecture decision for 7Ktel

Use a minimal Android compatibility userspace alongside Alpine, not a full Android desktop/system image and not an unmodified standalone `rild` binary.

Alpine remains the primary userspace. The compatibility environment hosts only the Android services and Samsung vendor components proven necessary for modem operation. A narrow bridge exposes typed radio operations and unsolicited events to 7Ktel. All application policy, user interface, APN profiles, and Alpine network configuration remain in Alpine.

Do not let 7ktel-modemd and Samsung RIL both open the same IPC endpoints. The first hardware milestone must select one owner. Given the observed Samsung stack, the preferred initial experiment is to let the matching Samsung RIL stack own modem IPC and make 7Ktel a client of its supported radio interface. The existing native SIPC backend must remain disabled unless a deliberate, tested ownership handover is implemented.

## Required exact-firmware checks before runtime assembly

1. Match the user's A205WVLSCCWD1 vendor image to the public tree version; do not substitute A205WVLU3ASK2 or another model's blobs.
2. Inventory radio executables, shared libraries, ELF class/ABI, DT_NEEDED dependencies, symbol versions, and hashes from the exact firmware. Do not collect EFS, CPEFS, SIM data, keys, certificates, calibration, or subscriber identifiers.
3. Identify the exact Android init service definitions, property values, HIDL/VINTF manifest, Binder device nodes/configuration, and required modem boot/diagnostic services.
4. Verify the running Eureka 4.4.302 kernel has the Binder/HwBinder driver support and device nodes required by the selected Android runtime. If missing, evaluate a kernel-side enablement separately; do not change boot chain or partitions.
5. Prove the minimal Android runtime starts without Android framework UI, then prove the radio HAL registers and reports modem state on the actual A205W.
6. Only after the read-only radio health check succeeds, integrate calls/SMS/USSD/data and validate each on physical hardware.

## Explicitly not done

No Android compatibility container, Binder service, vendor RIL process, or real modem session has been built or started by this audit. Public device-tree declarations are not hardware validation. No simulated result may satisfy any acceptance criterion.

## Eureka R24U kernel Binder capability (source-defconfig evidence)

The public Eureka-Kernel repository used by this project exposes `arch/arm64/configs/exynos7885-a20_defconfig` and `arch/arm64/configs/full/exynos7885-a20_defconfig` on branch R24U. Both enable `CONFIG_ANDROID=y` and `CONFIG_ANDROID_BINDER_IPC=y`; the full config additionally enables `CONFIG_ANDROID_BINDERFS=y` and sets `CONFIG_ANDROID_BINDER_DEVICES="binder,hwbinder,vndbinder"`. The same full defconfig enables the Samsung modem-side options `CONFIG_MCU_IPC`, `CONFIG_SHM_IPC`, `CONFIG_SEC_SIPC_MODEM_IF`, `CONFIG_SEC_MODEM_SS310AP`, and `CONFIG_UMTS_MODEM_SS310AP`.

This is strong evidence that the R24U source configuration already contains the kernel facilities needed to investigate a Binder/HwBinder compatibility runtime, and the device-specific modem driver stack. It is not yet proof of the exact running kernel's active `.config`, binder device nodes, binderfs mount, or successful userspace service registration. Verify the built artifact/config and live Alpine nodes before runtime launch. No kernel patch is justified by the source audit alone.


## Exact SM-A205W Android 11 firmware findings (A205WVLSCCWD1)

The exact AP component was resolved from Samsung FUS for model \`SM-A205W\`,
region \`SOL\`, firmware
\`A205WVLSCCWD1/A205WOYVCCWD1/A205WVLSCCWD1/A205WVLSCCWD1\`.
The vendor build fingerprint identifies \`samsung/a20cs/a20\`, Android 11
(\`RP1A.200720.012\`, SDK 30), incremental \`A205WVLSCCWD1\`.
This replaces older public-tree-only evidence for the components listed here.

The exact vendor image contains these ARM64 ELF components:

- \`/vendor/bin/hw/rild\`
- \`/vendor/bin/cbd\`
- \`/vendor/lib64/libsec-ril.so\`
- \`/vendor/lib64/libsec-ril-dsds.so\`
- \`/vendor/lib64/libril.so\`
- \`/vendor/lib64/libsecril-client.so\`
- Samsung radio bridge and channel HIDL libraries.

The exact \`init.vendor.rilchip.rc\` declares \`ril-daemon\` and a second
\`ril-daemon1\` (\`rild -c 2\`), both under Android user \`radio\`. The exact
\`init.baseband.rc\` declares \`cpboot-daemon\` using \`cbd\` in SS310
platform mode and configures RPS for \`rmnet0\` through \`rmnet7\`. The exact
VINTF manifest declares Android Radio \`@1.4::IRadio/slot1\` and \`slot2\`,
Samsung \`@2.1::ISehRadio/slot1\` and \`slot2\`, plus Samsung radio bridge and
channel services, all using \`hwbinder\`.

The exact \`libsec-ril.so\` dependency list includes Android/Bionic libraries,
HIDL/HwBinder libraries, standard Android radio HIDL interfaces through
1.4, Samsung radio interfaces, and Samsung support libraries such as
\`libengmode_client.so\`, \`libfloatingfeature.so\`,
\`libsemnativecarrierfeature.so\`, and
\`libprotobuf-cpp-full-3.9.1.so\`. The \`rild\` ELF interpreter is
\`/system/bin/linker64\`. The exact vendor RIL therefore cannot be treated
as a standalone musl executable.

The exact \`libsec-ril.so\` symbol table includes
\`DataCallManager::DoSetupDataCall\`, \`DoDeactivateDataCall\`,
\`DoSetAllowData\`, \`DoSetMobileDataSetting\`,
\`DoSetInitialAttachApn\`, \`DoAttach\`, \`DoDetach\`,
\`IpcModem::SetMobileDataSetting\`, and
\`IpcProtocol41Data::IpcTxSetMobileDataSetting(bool, bool)\`.
The exact RIL exports \`RIL_Init\`. This is direct firmware evidence for
using the Samsung RIL data-call manager rather than making 7Ktel send
unverified Protocol 41 payloads itself.

For the independent Alpine mobile-data switch, the preferred integration
path is a typed request through the exact Android Radio HIDL/RIL service
(\`setDataAllowed\` / its corresponding RIL request) and an asynchronous
confirmed response. The private Samsung \`setMobileDataSetting(bool,bool)\`
method is a distinct API with two boolean parameters whose independent
semantics are not established; do not map the user-facing toggle to those
booleans by guesswork. APN setup, PDP activation/deactivation, modem
indications, and the \`rmnetN\` mapping must be handled through the RIL data
call lifecycle and verified events.

The AP package also contains a separate \`system.img.lz4\`. A follow-up
GitHub Actions audit now extracts its text-only runtime inventory and checks
system/vendor shared-library dependencies and linker configuration. Until
that workflow completes, the full Bionic/HIDL dependency closure and
namespace configuration remain pending. No proprietary binaries are
published in artifacts.

The exact \`cbd\` init declaration references the modem radio partition as a
platform path. This is recorded only as service metadata: this project does
not mount, inspect, write, repair, or alter radio, EFS, SEC_EFS, or CPEFS
partitions. No firmware, calibration, key, certificate, or subscriber data
is collected.



## Android 11 system image layout audit

The exact AP package contains both `vendor.img.lz4` and
`system.img.lz4`. The vendor RIL inventory extraction completed. The first
system-image pass successfully selected and decompressed the system member,
but the expected top-level paths (`/bin`, `/etc`, `/lib64`) were not
resolvable by the ext filesystem inspection. Consequently, no Bionic linker,
libc, Android Binder, or HIDL library was confirmed by that first pass; the
dependency report correctly marks those names unresolved rather than
assuming they exist.

The follow-up workflow now records the system image type and filesystem
statistics, lists the filesystem root, and checks both Android system-root
layouts (`/system/bin`, `/system/lib64`, `/system/etc`) and direct-root
layouts. This is a metadata-only inspection of the AP system image on the
ephemeral GitHub runner. It does not mount or modify any device partition.
The corrected extraction report must complete before the Bionic/HwBinder
dependency closure can be considered established.


## Exact Android 11 system image findings (corrected filesystem traversal)

The successful exact-firmware audit artifact (GitHub Actions run
`50195396553`, artifact `17181598449`) resolves the earlier path issue:
the AP's `system.img.lz4` decompresses to an Android sparse image. After
sparse expansion, the ext filesystem root contains a real `/system`
directory. The top-level `/bin`, `/etc`, and `/lib64` entries are
symlinks, which explains why the first `debugfs dump` path checks did not
resolve the runtime files.

The actual `/system/bin` inventory contains `hwservicemanager`,
`servicemanager`, `linker64` (a symlink entry), and `linkerconfig`.
The actual `/system/lib64` inventory contains regular files for
`libbinder.so`, `libhidlbase.so`, `libhidltransport.so`, and
`libhwbinder.so`, plus the Android Radio `@1.0` interface library.
It also contains symlink entries for `libc.so`, `libdl.so`, and
`libm.so`; these are not missing libraries. The Android system image has
a `/linkerconfig` directory and the Android 11 `linkerconfig` executable,
so a static `/etc/ld.config.txt` must not be assumed to be the only
namespace configuration mechanism.

The exact vendor image independently contains `libhidltransport.so`,
`libhwbinder.so`, and `librilutils.so`. Thus the earlier report's
`UNRESOLVED_IN_LIB64_LIST` labels for these libraries were an artifact of
searching only one image's direct entries; they are present in the vendor
inventory. Android Radio interface libraries above version 1.0 still need
their exact locations and symlink/APEX resolution confirmed.

A follow-up audit now records symlink metadata and attempts to read runtime
files through `debugfs cat`, including the Android 11 runtime APEX paths
for the linker and Bionic libraries. That run must establish the resolved
targets and exact dependency closure before the runtime is assembled. The
current evidence is sufficient to confirm that the system image contains
the Android Binder/HwBinder service managers and core libraries; it is not
yet sufficient to claim a bootable minimal Android compatibility userspace.

No firmware binaries are published. The audit remains metadata-only and
does not access EFS, SEC_EFS, CPEFS, modem NV, calibration, keys, or
subscriber identifiers.


## Exact Android 11 runtime APEX path correction

The corrected filesystem inventory confirms that the system image is an ext4 filesystem expanded from Android sparse format. The root contains an `/apex` mount-point directory, while the Android system runtime uses symbolic links such as `/system/bin/linker64 -> /apex/com.android.runtime/bin/linker64` and `/system/lib64/libc.so -> /apex/com.android.runtime/lib64/bionic/libc.so`. The first APEX follow-up checked only one possible image path, so it did not yet establish the runtime APEX payload or the Bionic linker/libc files.

The extraction workflow has now been corrected to inventory both `/apex` and `/system/apex`, resolve the exact `com.android.runtime` entry found in either location, and inspect its payload for `linker64`, `libc.so`, `libdl.so`, and `libm.so`. This is still an offline metadata/extraction task on the ephemeral GitHub runner. The APEX payload result is pending; no Android runtime has been assembled or launched, and no modem hardware operation has been attempted.


## Exact Android 11 runtime APEX and HIDL inventory (run 50197487284)

The successful artifact for commit `7939e8ba7968f322d259c83d95001fe062e559ac`
confirms the expanded runtime APEX layout. The following files were extracted
as metadata-audit inputs from the exact AP system image and identified as
present: `com.android.runtime/bin/linker64`,
`com.android.runtime/lib64/bionic/libc.so`,
`libdl.so`, and `libm.so`. The runtime APEX stores `libc++.so` as a
symlink under its `lib64` directory; the regular system copy also exists at
`/system/lib64/libc++.so`. The previous audit output overwrote the ELF
type details after extraction; commit `197cf8ac304a71ff304ee2e7ad1f3f9b28cb8dda`
corrected that report preservation.

The exact system image root shows `/system_ext` as a symlink entry and
contains top-level `/product` and `/odm` directories. The previous
subdirectory scan incorrectly queried `/system/system_ext/lib64` and did
not resolve the symlink. Therefore, the absence of Radio HIDL libraries in
that scan is not evidence that they are absent from the firmware.

The base `/system/lib64` inventory currently confirms only
`android.hardware.radio@1.0.so`; it does not yet locate
`android.hardware.radio@1.1.so` through `@1.4.so` or the Radio Config
1.0–1.2 interfaces required by the exact vendor RIL dependency list. The
next audit revision checks the real root-level `/system_ext`, `/product`,
and `/odm` paths, as well as the `com.android.vndk.current` APEX and
its library subdirectories. These are unresolved locations, not a confirmed
missing dependency set.

The runtime linker path and Bionic files are now confirmed present, but
their complete ELF dependency closure, linker namespace configuration,
matching HIDL interface libraries, and service registration prerequisites
remain gates before building or starting the minimal Android compatibility
runtime. No proprietary firmware binary is retained in the repository or
uploaded artifacts.


## Exact Android 11 VNDK Radio HIDL discovery (run 50198111729)

The completed text-only artifact `exact-a205w-android11-ril` (artifact
`17182198001`) resolves the Radio HIDL library location. The exact Android 11
system image contains the expanded APEX directory
`/system/apex/com.android.vndk.current/lib64`. Its inventory includes:

- `android.hardware.radio@1.0.so` through `@1.5.so`;
- `android.hardware.radio.config@1.0.so` through `@1.2.so`;
- `android.hardware.radio.deprecated@1.0.so`;
- `libbinder.so` and `libhidlbase.so`.

In particular, every Android Radio HIDL interface named by the exact
vendor `libril.so` DT_NEEDED list through Radio 1.4 and Radio Config 1.2
is present in the VNDK APEX. The prior report that treated these interfaces
as missing was incomplete because it searched the base `/system/lib64`
directory but did not include the VNDK APEX library directory. This is a
path-resolution correction, not a newly obtained or substituted firmware
binary.

The root-level `/system_ext` entry is a symlink whose recorded target is
`/system/system_ext`; querying it as a directory with the raw ext4
inspector does not follow the link. The earlier scan of
`/system_ext/lib64` therefore did not establish whether additional
libraries exist in the real target directory. The follow-up workflow now
also inspects `/system/system_ext`, `/system/product`, and
`/system/odm`, alongside their root mount-point paths and the VNDK APEX.
The top-level `/product` entry is a directory mount point and its listing
alone is not a complete view of the mounted product filesystem.

The workflow was extended in commit `0d09b83d1f24606b866f4aef1b671e8c33bc748f`
to inspect those resolved system paths and to extract the Radio HIDL/VNDK
ELF files transiently on the GitHub runner for `readelf -d` dependency
metadata. Only text reports are retained as workflow artifacts; no
proprietary ELF binaries are uploaded or committed. The resulting
`vndk-radio-elf-audit.txt` is the next evidence gate for validating the
transitive dependency closure.

The VNDK discovery confirms that the Android Radio HIDL interface libraries
are available in the exact system image, but it does not yet prove that
every transitive dependency, linker namespace, service implementation,
property/init dependency, or runtime registration is satisfied. No minimal
Android compatibility runtime has been assembled or launched, and no
physical modem, call, SMS, USSD, or LTE data operation has been tested.


## Direct dependency inventory and next runtime gate (artifact 17183373368)

The exact AP extraction artifact for workflow run `50198557572` contains
the VNDK Radio HIDL ELF audit. Each of the nine Radio HIDL interface files
listed below is present as an ARM64 ELF shared object in
`/system/apex/com.android.vndk.current/lib64`:

- `android.hardware.radio@1.0.so` through `android.hardware.radio@1.4.so`;
- `android.hardware.radio.config@1.0.so` through `@1.2.so`;
- `android.hardware.radio.deprecated@1.0.so`.

Their `DT_NEEDED` entries were read with `readelf -d`. The interface
libraries depend on the expected HIDL base, Android logging/utilities,
C++ runtime and Bionic libraries; Radio 1.4 additionally needs
`android.hidl.safe_union@1.0.so`. The VNDK APEX also contains
`libbinder.so` and `libhidlbase.so`; it does not contain
`libhwbinder.so` or `libhidltransport.so` at that directory. Those
Samsung runtime libraries are inventoried separately in vendor/system
locations.

A name-level cross-check of the direct `DT_NEEDED` entries in the extracted
RIL executables and libraries found 37 distinct dependency names and matched
all 37 against the combined system, vendor and VNDK inventory lists. This is
only a presence check by basename. It is not yet a recursive ELF closure,
does not prove that the dynamic linker selects the correct copy, and does not
validate symbol-version compatibility or Android linker namespaces.

The linker configuration is generated under the root `/linkerconfig`
directory by Android's `linkerconfig` service at boot; the raw image's
`/linkerconfig` directory was empty in the captured static filesystem view.
The previous extraction queried only a few legacy `ld.config` paths and
did not establish the final runtime namespace configuration. The system
image does contain `/system/bin/linkerconfig`,
`/system/bin/hwservicemanager`, and `/system/bin/servicemanager`;
the vendor image contains `/bin/vndservicemanager` and
`/bin/secril_config_svc`. Their init declarations, VINTF configuration,
and ELF dependencies must be correlated before launching any service.

Commit `1815b44083bb865b5f89ecb28ea510c3df3eb7f3` extends the exact firmware
workflow to inventory these service managers, linkerconfig, system init
and VINTF directories, and candidate generated linker configuration paths.
It also corrects the direct-dependency classifier so VNDK APEX libraries
are not falsely reported as unresolved. The workflow retains text metadata
only; extracted proprietary executables and libraries remain transient on
the GitHub runner.

The next implementation gate is a recursive dependency and service-start
map for `linkerconfig`, `hwservicemanager`, `servicemanager`,
`vndservicemanager`, `rild`, and Samsung's RIL/HIDL libraries. Only after
that map can we define the smallest compatible Android runtime layer for
Alpine. Do not start `rild` yet: service registration, Binder/HwBinder
device availability, linker namespaces, Android properties, SELinux
permissions, and modem IPC ownership are not validated. No radio or LTE
hardware operation has been performed.


## Android 11 service-manager dependency findings (artifact 17181844051)

The exact firmware artifact from successful extraction run `50198950645`
confirms the following ARM64 executables in the exact Android 11 system/vendor
images:

- `/system/bin/linkerconfig` is statically linked.
- `/system/bin/hwservicemanager` is dynamically linked and requires
  `android.hidl.token@1.0.so`, `libcrypto.so`, `libbase.so`,
  `libhidl-gen-utils.so`, `libselinux.so`, `libutils.so`,
  `libvintf.so`, `libhidlbase.so`, `liblog.so`, `libcutils.so`,
  `libc++.so`, and Bionic `libc.so`, `libm.so`, `libdl.so`.
- `/system/bin/servicemanager` requires `libbase.so`, `libbinder.so`,
  `libvintf.so`, `libcutils.so`, `liblog.so`, `libutils.so`,
  `libselinux.so`, `libc++.so`, and Bionic.
- Vendor `vndservicemanager` requires `libbase.so`, `libbinder.so`,
  `libcutils.so`, `liblog.so`, `libutils.so`, `libselinux.so`,
  `libc++.so`, and Bionic.

The system image contains init declarations
`/system/etc/init/hwservicemanager.rc` and
`/system/etc/init/servicemanager.rc`, plus a VINTF manifest. The vendor
image's RIL init files declare two `rild` processes for dual-SIM operation,
and separate `secril_config_svc NetworkConfig` and
`secril_config_svc SimConfig` one-shot services. The baseband init file
declares `cbd` as a separate modem boot service. These are Android init
contracts, not commands that can be copied blindly into OpenRC.

The Android linker and Bionic paths are symlinked through the runtime APEX:
`/system/bin/linker64` points to
`/apex/com.android.runtime/bin/linker64`, and system `libc.so`,
`libdl.so`, and `libm.so` point into the runtime APEX's Bionic directory.
A static ext4 image inspection does not follow these absolute APEX symlinks;
the runtime APEX payload must be staged into its expected mount namespace
before Android executables can be launched. Replacing these with Alpine
musl libraries is not ABI-compatible.

Commit `33a7bc52a5d911c50a642dbe6b3a4a22ed03db23` adds a transient
recursive `DT_NEEDED` dependency audit over the system, vendor, VNDK and
runtime APEX library trees, starting from `rild`, `cbd`, the Samsung RIL
libraries, `secril_config_svc`, and the three service managers. It also
captures the non-sensitive system init and VINTF declarations. The workflow
does not upload proprietary ELF payloads: only text dependency and service
reports are retained.

Important operational constraint: do not start both vendor `rild`
instances, `cbd`, or another modem client independently under Alpine.
The final 7Ktel design must assign one coordinated modem-ownership authority
and reproduce only the required Android IPC services around the vendor RIL.
The two-slot Android init declarations are evidence of the stock topology,
not authorization to run two uncoordinated modem owners. No CPEFS/EFS
contents are read or changed by this audit. No hardware radio operation has
been performed.


## Recursive ELF closure and Android i18n APEX follow-up (run 50199343516)

The exact-firmware artifact for branch commit
`8462ab52c1ec6bb91d4752b91e2c94d67b8e30fd` includes a recursive
`DT_NEEDED` traversal across the extracted vendor RIL binaries, Android
system libraries, VNDK APEX, and runtime APEX. The scan visited the RIL
entry points and their transitive shared-library dependencies. It found
one unresolved SONAME basename, `libandroidicu.so`, reached through
the system `libsqlite.so` and `libxml2.so` copies. The matching VNDK
copies of those libraries did not report that dependency. This is a
basename-level static closure result, not proof that the Android linker
will fail: namespace selection and APEX search paths still matter.

The system image contains the expanded `/system/apex/com.android.i18n`
APEX. The previous closure did not include its `lib64` directory, so
`libandroidicu.so` is not yet classified as genuinely absent. The
extraction workflow was updated to inventory and recursively scan
`/system/apex/com.android.i18n/lib64` alongside the system, VNDK,
runtime, and vendor libraries. The next exact-firmware artifact must
confirm the SONAME and its own dependencies before this closure is marked
complete.

The same artifact confirms that `linkerconfig`, `hwservicemanager`,
and `servicemanager` executables are present. Their ELF dependencies
were inventoried, but the `/linkerconfig` directory is empty in the
offline filesystem image and no static `ld.config*.txt` file was found
at the checked locations. The runtime linker namespace configuration
must therefore be established from the Android 11 boot/init sequence and
the `linkerconfig` invocation, rather than fabricated from guessed
search paths. The presence of the executable alone does not prove that
the generated configuration is usable in Alpine.

The artifact also confirms that the exact system image has the VNDK
Radio HIDL libraries and the service-manager binaries. It does not
establish that Binder/HwBinder devices are mounted, that Android property
services are available, that vendor services register successfully, or
that the modem responds. No RIL process was started and no real radio,
call, SMS, USSD, or LTE data test was performed.


## Correction after exact i18n APEX artifact (commit 843821e)

The follow-up artifact does **not** contain `/system/apex/com.android.i18n/lib64`.
The i18n APEX directory in this image contains only its manifest, public key,
and `etc` directory. Consequently `libandroidicu.so` remains unresolved
by the current offline ELF inventory. It is incorrect to claim that adding
the i18n APEX directory resolved it. The next investigation must inspect
the i18n APEX payload/activation layout and all relevant system/vendor
library locations before deciding whether the dependency is missing or
provided by an activated APEX mount. No placeholder library or musl shim
will be substituted for Android ICU.

The artifact's recursive scan visited 85 ELF files across 1,411 indexed
candidates. All direct RIL/HIDL dependencies shown in the report were
matched, but the traversal still has one unresolved SONAME basename:
`libandroidicu.so`. This remains a static basename scan, not a linker
namespace or runtime-load validation.

## Transport validation runner correction

The native Transport Core job failed before checkout because the hosted
Ubuntu 26.04 image's unrelated Microsoft APT source returned HTTP 403.
The Alpine aarch64 build in the same run succeeded. The workflow now
comments out only source entries referencing `packages.microsoft.com`
before updating APT, then installs the SDL development packages and runs
the native test suite. This changes CI runner setup only; it does not
change product runtime behavior.


## Follow-up: classify the remaining libandroidicu finding (run 50200047807)

The exact-firmware extraction completed successfully and published artifact
`17184565342`. The recursive inventory still reports `libandroidicu.so`,
but the path-level evidence narrows the finding:

- `/system/apex/com.android.i18n` is an expanded directory containing
  `apex_manifest.pb`, `apex_pubkey`, and `etc`; it has no
  `lib64` directory in this image.
- The system-partition copies of `libsqlite.so` and `libxml2.so`
  declare `libandroidicu.so` in `DT_NEEDED`.
- Their matching copies under
  `/system/apex/com.android.vndk.current/lib64` do **not** declare
  `libandroidicu.so`; their direct dependencies are present in the
  indexed system/VNDK/runtime inventory.
- The broad recursive script explores both system and VNDK copies for
  each basename. It therefore reports the platform-copy dependency even
  when the vendor-compatible VNDK copy has a different dependency set.

This means `libandroidicu.so` is a confirmed unresolved dependency of
the scanned *system* variants, but it is not yet proven to be a required
dependency of the vendor RIL execution path. The VNDK variants are a
plausible vendor-namespace resolution; the exact generated Android 11
linker namespace configuration has not been recovered, so this is not
a closure pass and must not be described as one.

The next gate is to reproduce the Android 11 vendor linker namespace
selection from the exact firmware's linkerconfig inputs and service
startup contract, then run a namespace-scoped closure using only the
selected library variants. Do not add a fake `libandroidicu.so`, copy
a different Android release's ICU library, or substitute Alpine musl.
The RIL remains unlaunched; Binder/HwBinder runtime setup and live device
validation are still outstanding.


## Android 11 linkerconfig audit: exact firmware result (run 50200575938)

The exact AP/system extraction now confirms the Android 11 linkerconfig
mechanism and its limits:

- `/system/bin/linkerconfig` is present. Its embedded strings identify
  vendor/product VNDK version inputs, VNDK core and same-process library
  lists, APEX information, and vendor/ODM VNDK search roots.
- The exact system image has a `/linkerconfig` directory, but it is empty
  in the offline image. No static `ld.config*.txt` was found at the
  inspected system paths.
- The probed optional files `/system/etc/init/linkerconfig.rc`,
  `/system/etc/init/early-init.rc`, and
  `/system/etc/linker.config.pb` are absent. The public library list,
  system build properties, VINTF manifest, and runtime/VNDK/i18n APEX
  manifests were extracted.
- The system build properties confirm `ro.treble.enabled=true`. The
  linkerconfig executable contains the strings `PRODUCT_VNDK_VERSION`,
  `VENDOR_VNDK_VERSION`, `ro.product.vndk.version`, and
  `ro.vndk.version`; these strings alone do not establish the effective
  runtime property values or generated namespace paths.
- The exact runtime APEX symlinks resolve the system linker and Bionic
  `libc`, `libdl`, and `libm` to
  `/apex/com.android.runtime`. The exact vendor RIL DT_NEEDED inventory
  resolves the Android Radio HIDL dependencies from the VNDK APEX and
  Samsung-specific libraries from the vendor image. This is a basename
  inventory, not yet a namespace-accurate loader proof.

Therefore the vendor namespace is **not yet reconstructed**. We must not
invent `search.paths` or `permitted.paths`, treat the empty offline
`/linkerconfig` as a runtime config, or claim a complete loadable closure.
The next audit must correlate the exact vendor VNDK properties, vendor
service startup declarations, APEX activation state, and Android 11
linkerconfig generation model. Only after that static contract is
reproduced should a minimal Bionic/HwBinder runtime be assembled. No
Android service or modem process has been launched, and no physical
telephony or LTE data test has occurred.


## Exact Android 11 RIL init contract (artifact 17184121382, commit 85e6121)

The exact system init fragments have now been extracted from the matching
SM-A205W Android 11 AP, rather than inferred from a public device tree.
They refine the minimum service map:

- Vendor `init.vendor.rilchip.rc` starts `ril-daemon` as
  `/vendor/bin/hw/rild` and `ril-daemon1` as
  `/vendor/bin/hw/rild -c 2`. Both run as Android user `radio`.
  Vendor properties select `/vendor/lib64/libsec-ril.so` and
  `/vendor/lib64/libsec-ril-dsds.so`.
- Vendor `init.baseband.rc` starts `cpboot-daemon` with
  `/vendor/bin/cbd -d -tss310 -bm -mm` and the platform radio-device
  path. This is a separate modem boot service, not an optional library
  dependency. The file also contains CPEFS mount actions and EFS-related
  ownership/permission actions; those actions are explicitly excluded from
  the Alpine port and must not be executed or reproduced.
- Vendor `init.vendor.rilcommon.rc` creates
  `/data/vendor/secradio` and declares two invocations of
  `secril_config_svc`: `NetworkConfig` and `SimConfig`.
- System `init.rilcommon.rc` imports `/init.rilmptcp.rc` and
  `/init.rilmcpsd.rc`, defines supporting network/diagnostic services,
  and configures radio-related Android properties. These imported files
  and referenced executables still need exact presence/dependency checks;
  do not silently omit them or translate the whole file into OpenRC.
- System `init.rilchip.rc` contains SMD and DIAG service declarations,
  while `init.rilepdg.rc` defines the ERIS service. They are candidates
  for dependency classification, not automatic requirements for a first
  radio-only milestone.
- `hwservicemanager` and `servicemanager` are declared by system init.
  The former is a critical service and restarts Android service classes;
  the latter is also critical and manages Binder services. Their stock
  init stanzas depend on Android init semantics and cannot be copied
  verbatim into OpenRC.

The exact vendor `default.prop` sets `ro.vndk.version=30` and
`ro.radio.noril=no`. The exact vendor build properties select the two
Samsung RIL library paths. This is concrete input for the Android 11
vendor namespace reconstruction; it does not itself reveal the generated
namespace search/permitted paths.

### Consequence for the first runtime slice

The first implementation slice must be built around the actual chain:
modem boot service (`cbd`) -> single coordinated Samsung RIL owner
(`rild` with the correct RIL library) -> Android HIDL/HwBinder service
registration -> 7Ktel client bridge. The stock dual-SIM second `rild`
must not be started until slot topology and exclusive modem ownership are
implemented deliberately. The `secril_config_svc` invocations and their
library closure must be included or conclusively shown unnecessary before
declaring the service contract complete.

The extracted system fragments reference EFS paths and the vendor baseband
fragment contains CPEFS mount actions. These are not part of the extraction
or runtime deliverable: no EFS, SEC_EFS, CPEFS, NV, calibration, keys,
certificates, or subscriber data are accessed, copied, mounted, or modified.

The artifact confirms init declarations and metadata only. No service has
been launched under Alpine, no Binder/HwBinder registration has been
observed, and no physical modem, call, SMS, USSD, or LTE data operation
has been tested.


## Exact init-fragment and service dependency classification (artifact 17184900828)

The extraction for commit `ef93f37660da8b782d70dbd93c4110eb078ffbfd`
completed successfully. The artifact includes the actual system init fragments
and vendor init metadata from the matching Android 11 AP.

### Required for the first radio-service experiment

- Android property service semantics and service supervision are required:
  the vendor RIL init files rely on property triggers, Android users/groups,
  service restart behavior, and `hwservicemanager.ready`.
- `hwservicemanager` is required for the declared HIDL/HwBinder radio
  interfaces. Its stock stanza is disabled until Android init starts it,
  and it publishes readiness through `hwservicemanager.ready`.
- `rild` with the exact `libsec-ril.so` path is the selected single RIL
  owner for the initial single-slot experiment.
- `cbd` is separately declared as `cpboot-daemon` with SS310 mode and
  the platform radio-device path. Its exact startup prerequisites and
  access permissions must be established before it can be launched.
- `secril_config_svc NetworkConfig` and `SimConfig` are separate vendor
  services. Their ELF dependencies are present in the inventory, but their
  property/data inputs and startup ordering still need validation.
- Android Radio and Samsung radio HIDL declarations use `hwbinder`.
  The exact VINTF manifest declares Android Radio 1.4 slots 1/2,
  Radio Config 1.1, Samsung ISehRadio 2.1 slots 1/2, and Samsung bridge
  and channel interfaces.

### Not part of the minimal first slice

The exact system init files also declare or import factory diagnostics,
SMD/DIAG daemons, ERIS, ethernet/USB DHCP helpers, and carrier/network
helpers. The common RIL fragment imports `/init.rilmptcp.rc` and
`/init.rilmcpsd.rc`; the exact contents and executable dependencies of
those imported fragments are not included in the current extracted init
set. These services must be individually classified before inclusion;
they must not be started merely because they appear in stock init.

The RIL common fragment also contains EFS path ownership/permission
operations, SIM test-mode sysfs writes, and MVNO configuration copies.
The vendor baseband fragment contains CPEFS mount/bind operations and
EFS-related ownership actions. All such operations are explicitly outside
the 7Ktel port. Do not translate them into OpenRC scripts, do not access
those partitions or paths, and do not collect their contents.

### ELF closure interpretation

The recursive audit visited 85 ELF files and reports one unresolved
basename, `libandroidicu.so`. The trace reaches the system-partition
`libsqlite.so` and `libxml2.so` variants. The corresponding VNDK
variants are also indexed and do not carry that dependency. This does not
prove that `libandroidicu.so` is required by the selected vendor RIL
namespace. The Android 11 generated linker namespace configuration is
still unavailable, so the audit cannot select the correct variants yet.
No placeholder ICU library or musl replacement is acceptable.

The exact vendor properties confirm `ro.vndk.version=30`,
`ro.radio.noril=no`, and the two Samsung RIL library paths. These values
are inputs to namespace reconstruction, not the namespace configuration
itself.

### Gate before runtime assembly

The next implementation must recover/derive the Android 11 vendor linker
namespace from exact linkerconfig inputs, and separately inventory the
kernel's active Binder/HwBinder support and required device nodes. It must
also establish whether the imported `rilmptcp`/`rilmcpsd` fragments or
their executables are required for the first modem-state registration.
Until those gates are passed, no OpenRC service wrapper should launch
`cbd`, `rild`, or `secril_config_svc`.

This artifact is static firmware metadata only. No Android service,
modem process, or physical radio operation has been run.


## Exact firmware file-presence cross-check (artifact 17184900828)

A second pass correlated init references against the exact extracted system
and vendor directory inventories:

- The vendor image contains all four primary executables:
  `/vendor/bin/hw/rild`, `/vendor/bin/cbd`,
  `/vendor/bin/secril_config_svc`, and
  `/vendor/bin/vndservicemanager`.
- The system image contains `at_distributor`, `ddexe`,
  `connfwexe`, `diagexe`, `smdexe`, and `eris`, but these
  are not automatically included in the minimal RIL slice.
- The exact extracted `/system/etc/init` listing contains
  `init.rilchip.rc`, `init.rilcommon.rc`, and
  `init.rilepdg.rc`. The two imports
  `/init.rilmptcp.rc` and `/init.rilmcpsd.rc` referenced by
  `init.rilcommon.rc` were not found in the extracted system init
  directory listing. Their absence from this image inventory is recorded
  as unresolved; do not fabricate these files or silently translate their
  behavior.
- `restart_radio_process.sh` exists in the system etc inventory, but its
  behavior has not yet been inspected. It is only referenced by the
  recovery helper service and is not a reason to enable that service in
  the first radio bring-up.
- The vendor baseband init fragment configures rmnet0 through rmnet7
  clatd property triggers. This confirms the stock stack anticipates
  multiple rmnet interfaces, but does not establish which interface
  will carry the active LTE data call on Alpine.

The vendor baseband init also creates `/dev/mbin0` as a symlink to the
radio partition device and launches `cbd` with the SS310 modem boot
profile. This records the stock service contract only. 7Ktel must not
mount, read, write, repair, or otherwise manipulate radio, CPEFS, EFS,
SEC_EFS, or related sensitive storage. Any future modem boot integration
must be reviewed against a strict read-only boundary for those areas and
must not reproduce the CPEFS/EFS init actions.

This presence cross-check improves the exact binary/service inventory but
does not establish that `cbd` can safely initialize the modem in an
Alpine-only boot, nor that the Android service managers can register the
radio HAL. No daemon or radio device has been opened.


## Eureka R24U Binder and Alpine device-filesystem configuration audit

The source tree `toufik01072002/Eureka-Kernel`, branch `R24U`,
was inspected directly. Its A20 defconfig enables
`CONFIG_ANDROID`, `CONFIG_ANDROID_BINDER_IPC`, and
`CONFIG_ANDROID_BINDERFS`. The generated full defconfig sets
`CONFIG_ANDROID_BINDER_DEVICES="binder,hwbinder,vndbinder"`.
The kernel source includes the Binder and BinderFS implementations.

A relevant discrepancy was found in the full defconfig:
`CONFIG_DEVTMPFS` is disabled there, although the Alpine initramfs
mounts devtmpfs at `/dev`. The existing downstream Alpine kernel workflow
already enabled DEVTMPFS/DEVTMPFS_MOUNT, but did not explicitly enforce
the Android Binder settings or validate the final post-`olddefconfig`
configuration.

The Eureka R24U workflow was updated in commit
`8feab83b742145ffb2b64663ca166d96c8474cd8` to explicitly enable
Android Binder IPC and BinderFS, set the three Binder device contexts,
and fail the build if any of these options or the Alpine
DEVTMPFS/PROC/SYS/TMPFS prerequisites are absent after
`olddefconfig`. The workflow run was queued at the time of this audit;
the resulting kernel build and packaged `.config` must pass before
these settings are considered build-verified.

This is source/configuration work only. It does not establish that the
currently installed kernel on the phone contains these settings, that
Binder device nodes exist at runtime, or that a binderfs mount and HIDL
service registration succeed. Do not start the Samsung RIL until those
runtime checks are completed. No kernel image has been flashed or booted
as part of this change.


## Android 11 LinkerConfig model and missing product input

The AOSP Android 11 linker-namespace documentation confirms that
`/linkerconfig/ld.config.txt` is generated at boot, not stored as a
static file in the system image. Generation depends on VNDK support, the
vendor target VNDK version, the product VNDK version, and installed APEX
modules. The generated configuration resolves links between isolated
`default`, `vndk`, and `system` namespaces for vendor processes.
Reference: https://source.android.com/docs/core/architecture/vndk/linker-namespace

The exact SM-A205W AP audit establishes vendor `ro.vndk.version=30`
and the expanded `com.android.vndk.current`, `com.android.runtime`,
and `com.android.i18n` APEX entries. It does not establish the effective
product VNDK property. The AP archive contains system and vendor images,
but no standalone product image. A product mountpoint in the system ext4
root is not proof that its mounted partition contents are in that image.

To close this specific gap, the exact-firmware workflow now downloads the
matching CSC component and inspects only a standalone `product.img`, if
present, for non-sensitive build/VNDK properties and VINTF metadata. It
does not extract userdata, cache, EFS, SEC_EFS, CPEFS, or subscriber data.
The workflow records a clear NOT_FOUND result if CSC has no standalone
product image. The corresponding audit run must complete before the
product VNDK input is considered known.

No namespace search/permitted paths are authored by guesswork. The
Android 11 LinkerConfig source algorithm and exact property/APEX inputs
must be reconciled before the generated vendor namespace can be treated
as reproduced.


## Exact Android 11 telephony framework inventory (run 50911802414)

The successful GitHub Actions run 50911802414 (artifact 17483759988,
commit 85e5479967dfe6e9490cc93c07c8821736c4bea3) inspected the exact
A205WVLSCCWD1 system image. It confirms the following files:

- Present: /system/framework/framework.jar
- Present: /system/framework/services.jar
- Present: /system/framework/telephony-common.jar
- Present: /system/framework/telecom.jar
- Present: /system/priv-app/TeleService/TeleService.apk
- Not found at the tested path: telephony-ext.jar

The package-directory inventory also identifies Samsung-specific
/system/priv-app/SecTelephonyProvider, /system/priv-app/TelephonyUI,
/system/priv-app/Telecom, /system/priv-app/imsservice, and the system
CarrierDefaultApp and SimAppDialog applications. The initial exact-name
check for /system/priv-app/TelephonyProvider/TelephonyProvider.apk did not
find that AOSP-named package; the Samsung SecTelephonyProvider directory
is present and must be inspected as the likely vendor-specific provider.
The initial APK package search used a debugfs subcommand that is not
supported (the artifact records "Command not found find"). Therefore the
TeleService directory presence check is reliable, but a recursive APK
filename/package-ID inventory is still required. Do not treat the failed
find command as proof that other APKs are absent.

The same run completed successfully for all extraction and analysis steps.
It confirms Android framework JARs and the privileged TeleService APK are
available in the exact firmware image. This materially narrows the next
runtime assembly scope: preserve the matching Android 11 framework, its
telephony-common and Telecom APIs, Samsung TeleService/provider/IMS
components, and the vendor RIL/HIDL stack as one version-matched set.
Do not substitute framework files from a different Android release or
another A20 firmware revision.

The static vendor RIL dependency walk visited 50 ELF objects and left four
names unresolved in the candidate namespace scan: ld-android.so,
libcgrouprc.so, libselinux.so, and libvndksupport.so. The system-manager
closure was not traversed (visited=0), so it is not complete. These are
linker namespace/path-resolution and audit-coverage blockers, not proof
that the firmware lacks those libraries. The exact linkerconfig generation
inputs and Android runtime environment must be reproduced before executing
any vendor process.

The CSC component includes a product.img.lz4 member, but the current
product VNDK summary contains no extracted ro.product.vndk.version value.
The product VNDK input remains unresolved. No generated linker namespace
is claimed from the current metadata alone.

### Next implementation gate

1. Correct the APK inventory method (use debugfs ls/dump, not its unsupported
   find command) and record exact contents of TeleService, SecTelephonyProvider,
   Telecom, TelephonyUI, and imsservice directories. Extract APK manifests
   only transiently on the GitHub runner; retain text metadata, not blobs.
2. Resolve the four vendor ELF names against exact system/vendor/APEX files,
   including symlink targets, and separately run the system-manager recursive
   closure from the actual manager ELF files.
3. Recover the exact product VNDK property or document why it is absent, then
   derive the Android 11 linkerconfig output from the exact system/vendor/product
   inputs. Do not hand-author guessed namespace paths.
4. Only after those static gates, build a minimal Android 11 userspace
   compatibility runtime with the matching framework and vendor services.

No APK has been installed, no Android framework service or RIL process has
been launched, and no modem IPC, SIM, call, SMS, USSD, or LTE data operation
has been performed. The successful workflow is firmware extraction and
static metadata validation only.


## Exact firmware audit correction and package inventory (run 50912620817)

The corrected GitHub Actions run 50912620817 completed successfully against
the exact A205WVLSCCWD1 AP and matching CSC. Artifact 17486262607 confirms
that the Samsung telephony package directories contain these exact APKs:

- `TeleService.apk` (2,089,175 bytes)
- `SecTelephonyProvider.apk` (804,998 bytes)
- `TelephonyUI.apk` (23,314,643 bytes)
- `Telecom.apk` (8,044,849 bytes)
- `imsservice.apk` (4,469,312 bytes)
- `CarrierDefaultApp.apk` (37,752 bytes)
- `SimAppDialog.apk` (210,863 bytes)

The exact system framework JARs and these seven APKs are therefore present.
This is a filename/presence inventory; APK manifests, package IDs, signing
certificates, runtime dependencies, and Soong compatibility have not yet
been validated. APK payloads were not uploaded.

The matching CSC contains a standalone sparse `product.img.lz4`. Its
filesystem root contains `build.prop` (168 bytes), `etc/init/init.rc`,
`app`, `omc`, and `sipdb`; it has no `/apex`, `/etc/vintf`, or
`/etc/permissions` directory. The extracted product build.prop yielded no
`ro.product.vndk.version` or other VNDK/Treble property. The product VNDK
input remains unknown; do not substitute vendor `ro.vndk.version=30`
for the product value.

### Recursive ELF audit correction

The run's vendor candidate walk visited 50 ELF objects and reported four
unresolved names: `ld-android.so`, `libcgrouprc.so`,
`libselinux.so`, and `libvndksupport.so`. This is not evidence that
these files are absent. The system image directory inventory shows the
three latter libraries in `/system/lib64`; however, the current vendor
resolver deliberately excludes non-public system libraries unless the
generated vendor namespace permits them. `ld-android.so` is exposed via
the Android runtime APEX and requires correct symlink/namespace resolution.

A separate audit bug was found: the workflow extracted
`hwservicemanager` and `servicemanager` only temporarily for their direct
DT_NEEDED report, then deleted those files before the recursive closure
script used them. Consequently the reported system-manager closure
`visited=0` was invalid/incomplete, not a clean result. Commit
`b4f4fc0bc251a5b56233c5bb2308283ce7ca4af1` fixes the workflow to retain
these ELF files only in the ephemeral runner under `/tmp/a20-elf`, then
seed the recursive closure from those exact files. The next Actions run
must validate the correction.

No linker namespace is yet reproduced. No guessed search/permitted paths,
fake ICU library, musl substitute, or placeholder Android runtime is
acceptable. The next gate is a corrected recursive closure for both Android
service managers, exact runtime-APEX symlink targets, and an evidence-based
interpretation of the vendor namespace. No Android service or RIL process
has been executed; no SIM, call, SMS, USSD, or LTE operation has been tested.
