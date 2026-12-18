# Exact SM-A205W Android 11 RIL runtime closure — run 48

## Firmware evidence

The exact firmware extraction workflow completed successfully for the SM-A205W build resolved from Samsung FUS. The artifact is an offline inventory; it is not a booted Android runtime or a modem test.

## Confirmed platform inputs

- System build properties contain ro.treble.enabled=true.
- Vendor default.prop contains ro.vndk.version=30 and ro.radio.noril=no.
- The expanded runtime APEX manifest identifies com.android.runtime; its payload is represented as an expanded directory, not an apex_payload.img.
- The VNDK APEX manifest identifies com.android.vndk.v30.
- The product partition contains /build.prop and /etc/init/init.rc. Its extracted build.prop contains no ro.product.vndk.version, ro.vndk.version, ro.vndk.lite, or Treble properties. The inspected product tree has no /etc/vintf/manifest.xml or /apex directory.
- Therefore, the available evidence establishes vendor VNDK 30, but does not establish a separate product VNDK version. Do not invent one or assume that product VNDK is enabled merely because a product partition exists.

## Exact Samsung radio startup contract

Vendor init metadata declares:
- cpboot-daemon executing /vendor/bin/cbd with the radio partition path.
- ril-daemon executing /vendor/bin/hw/rild.
- ril-daemon1 executing /vendor/bin/hw/rild -c 2.
- secril_config_svc NetworkConfig and secril_config_svc SimConfig.
- vendor.sec.rild.libpath=/vendor/lib64/libsec-ril.so and the DSDS library path.
- ro.radio.noril=no.

The vendor VINTF manifest declares Android Radio HIDL and Samsung Radio HIDL services over HwBinder, including Android Radio 1.4 slots and Samsung ISehRadio 2.1 slots. HwBinder is therefore a required part of the original Android service architecture; a standalone AT-port or a Linux netdev alone cannot replace it.

## Dependency closure caveat

The recursive ELF report currently searches all extracted system, VNDK, runtime, i18n, and vendor libraries by SONAME/basename and intentionally retains duplicate candidates. It is useful for locating candidate files but is not a namespace-correct Android linker closure. The report flags libandroidicu.so as unresolved while traversing system libraries such as libsqlite.so and libxml2.so; that result must be checked against actual linker namespaces, APEX symlinks, and the exact Android linker configuration before it is classified as a hard RIL dependency failure.

The next audit step records exact symlink metadata and probes candidate paths for libandroidicu.so. Do not copy arbitrary host libraries or substitute glibc libraries for Bionic dependencies.

## Runtime boundary and next implementation gate

Still unvalidated on the physical A205W:
1. Exact target kernel .config support for Binder, HwBinder and required vendor IPC drivers.
2. Actual device nodes and Binder context-manager/service registration.
3. Runtime resolution of every DT_NEEDED entry under the correct Android namespaces.
4. Required Android property service, init actions, SELinux permissions and filesystem mounts.
5. A controlled start of cbd, then the Samsung RIL service chain with exactly one IPC owner.
6. A real SIM registration and packet-data session using the physical modem.

No modem process was launched and no SIM, call, SMS, or 4G data test was performed by this workflow. Alpine build and Transport Core CI success validate the software build/tests only; they do not establish hardware operation.