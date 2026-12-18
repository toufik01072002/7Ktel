# Exact SM-A205W Android 11 RIL: data-control disassembly

## Firmware identity and provenance

The extracted vendor image is from the exact Samsung SM-A205W firmware:

- AP / vendor fingerprint: `samsung/a20cs/a20:11/RP1A.200720.012/A205WVLSCCWD1:user/release-keys`
- Incremental build: `A205WVLSCCWD1`
- Vendor board: `exynos7884B`
- Vendor device: `a20`
- Firmware version resolved from Samsung FUS: `A205WVLSCCWD1/A205WOYVCCWD1/A205WVLSCCWD1/A205WVLSCCWD1`
- Extracted library: `vendor/lib64/libsec-ril.so`
- ELF: AArch64, stripped, 3,848,160 bytes
- SHA-256: `c8401886d765a3b6e9910f75ef8b31f43ed2e30295155e9f307f75c8a1c16f53`

Evidence was produced by GitHub Actions run [50181258712](https://github.com/toufik01072002/7Ktel/actions/runs/50181258712), artifact `exact-a205w-android11-ril`.

## Confirmed mobile-data-setting request body

The exact target binary exports these functions:

- `DataCallManager::DoSetMobileDataSetting(Request*)` at `0x20c0fc`
- `IpcModem::SetMobileDataSetting(Message*, bool, bool)` at `0x2c30e4`
- `IpcModemImplData::SetMobileDataSetting(Message*, bool, bool)` at `0x2d3010`
- `IpcProtocol41Data::IpcTxSetMobileDataSetting(bool, bool)` at `0x2ed498`

Disassembly of `IpcModemImplData::SetMobileDataSetting` shows it obtains IPC protocol instance **2**, allocates internal RIL transaction type `1311 (0x51f)`, then invokes the protocol implementation. The transaction value is an internal RIL transaction identifier, not the modem command.

The exact `IpcProtocol41Data::IpcTxSetMobileDataSetting` function constructs a 9-byte buffer and calls the selected IO channel's `Write(buffer, 9)`. The bytes written are:

| Offset | Width | Value / meaning |
|---:|---:|---|
| 0 | 4 | `09 00 00 00` — buffer length 9, little-endian |
| 4 | 2 | `0d 1d` — command identifier `0x1d0d`, little-endian |
| 6 | 1 | `03` — protocol/type byte |
| 7 | 1 | first boolean argument, normalized to 0 or 1 |
| 8 | 1 | second boolean argument, normalized to 0 or 1 |

This is the exact 9-byte payload passed to the RIL IO-channel abstraction. The Linux IPC driver may add the outer SIPC5 framing when this payload is written through the corresponding device endpoint; do not wrap it in another SIPC5 header without verifying the selected channel's write path.

**Important:** the disassembly proves the two boolean fields are serialized, but this static pass has not yet established their semantic names or which value combination represents the user's mobile-data toggle on this carrier/region. The handler also contains region checks before dispatching the modem operation. Do not guess the two booleans or transmit this request yet.

## Separate data-call-establish control command

A second, distinct method is present in the exact target binary:

- `IpcModemImplData::SetDataCallEstablish(Message*, bool)` at `0x2d3508`
- `IpcModem::SetDataCallEstablish(Message*, bool)` at `0x2c34a4`
- `IpcProtocol41Data::IpcTxSetDataCallEstablish(bool)` at `0x2ecafc`

The implementation obtains protocol instance 2, allocates internal transaction type `306 (0x132)`, then dispatches to the protocol method. The protocol method writes this exact 8-byte payload:

| Offset | Width | Value |
|---:|---:|---|
| 0 | 4 | `08 00 00 00` — payload length |
| 4 | 2 | `03 02` — command identifier `0x0203`, little-endian |
| 6 | 1 | `03` — protocol/type byte |
| 7 | 1 | `01` when the bool is true; `02` when false |

Unlike the two-boolean `0x1d0d` setting request, this is a one-boolean data-call-establish request. The exact A205W payload serializer is now implemented and unit-tested in `src/a205w_data_protocol.c`. It is deliberately not connected to `data_backend.c` and cannot transmit anything.

The method name and byte-level bool mapping are established by the exact binary. The remaining integration questions are which RIL state transitions call it, what modem response/event confirms completion, and how its selected IO channel is configured. Therefore the production backend remains disabled.

## PDP context path

The exact target binary also exports:

- `IpcModemImplData::ActivatePdpContext(...)` at `0x2d28a0`
- `IpcModem::ActivatePdpContext(...)` at `0x2c2df8`
- `IpcProtocol41Data::IpcTxSetPdpContext(...)` at `0x2eb424`
- `IpcProtocol41Data::IpcTxSetPdpContextLegacy(...)` at `0x2eb19c`
- `IpcProtocol41Data::IpcTxPsAttach(...)` at `0x2eb830`
- `IpcProtocol41Data::IpcRxGprsPsState(...)` at `0x2ee848`
- `IpcProtocol41Data::IpcRxGprsCallStatus(...)` at `0x2ede64`
- `IpcProtocol41Data::IpcRxIpConfiguration(...)` at `0x2ed87c`

`ActivatePdpContext` obtains protocol instance 2 and allocates internal RIL transaction type `1301 (0x515)`. It then dispatches through a protocol virtual method selected by its state/arguments. The internal transaction identifier is not a modem command identifier.

The `IpcTxSetPdpContext` implementation constructs a 248-byte payload whose leading fields include length `0x00f8`, command `0x040d`, and type `0x03`; it fills the remaining profile/APN/authentication fields. This is a separate PDP-profile operation, not the 9-byte mobile-data-setting request. The precise activation/deactivation request/response sequence and selected legacy-vs-current method still need to be resolved before implementing a complete data session.

## IO-channel and modem endpoint findings

The exact RIL contains these channel implementations:

- `DevIoctlIoChannel`
- `SockMHIIoChannel`
- `SockPhonetIoChannel`
- `SockUnixIoChannel`
- `HalIoChannel`
- `VmIoChannel`

`IpcModem::CreateIoChannel` selects a channel using an enum-like field at object offset `0x24`. The constructor shown in the current disassembly does not initialize that field; it is inherited/configured elsewhere. Therefore, merely finding the channel classes does not prove which one is selected on this A205W boot.

The exact RIL strings include `/dev/umts_ipc0`. `DevIoctlIoChannel::Read` uses ioctl request `0x6f27` on its opened descriptor. The RIL also contains MHI socket code (including `rmnet_mhi0`) and Phonet socket code. The selected channel, open path, and matching write semantics remain to be traced through the modem factory/configuration path. Do not probe or open these endpoints from Alpine to discover them.

## Exact IO-channel selection dependency

The channel selector is now traced one level further:

- `IpcModem::CreateIoChannel` switches on the modem object's 32-bit field at offset `0x24`.
- `Modem::Init(ModemProxy*, ModemConfig*)` copies `ModemConfig` field offset `0x0c` into that modem field.
- The corresponding `ModemConfig::Init` argument is typed `ModemIntfType`.
- `ModemFactory::LoadModemConfiguration` loads modem configuration records from the Samsung configuration XML path assembled as `/mnt/vendor/cpefs/%s/%s/cp.xml`.

Therefore the active IO-channel class is selected by the A205W's CPEFS modem configuration, not by the mere presence of `/dev/umts_ipc0` or a channel class in the RIL binary. The exact AP firmware artifact does not contain the mounted CPEFS partition image, so the selected `ModemIntfType` value remains unresolved. The Android init script confirms that the CPEFS partition is mounted at `/mnt/vendor/cpefs`.

This narrows the remaining static-analysis target to the exact device CPEFS `cp.xml` configuration. Do not substitute an A205FN/A305FN config or guess the enum value.

## Android vendor startup evidence

The exact firmware's extracted init files show:

- `init.vendor.rilchip.rc` starts `/vendor/bin/hw/rild` and a second `rild -c 2` instance.
- `init.baseband.rc` symlinks the radio partition to `/dev/mbin0` and starts `cbd -d -tss310 -bm -mm -P platform/13500000.dwmmc0/by-name/radio`.
- `init.baseband.rc` configures `rmnet0` through `rmnet7`.
- `build.prop` identifies the vendor RIL as `/vendor/lib64/libsec-ril.so`.

These are Android vendor startup requirements. 7Ktel must not start Android's `rild` or `cbd` services in Alpine.

## 7Ktel implementation decision

The exact firmware extraction materially advances the protocol reverse engineering, but it does **not** yet validate a complete live data controller:

1. Keep `ktel_data_backend_available()` false and keep enable/disable requests fail-closed.
2. Do not send the 9-byte `0x1d0d` request until the two boolean meanings, region gate, selected IO channel, and response semantics are proven.
3. Resolve the PDP activation/deactivation sequence, APN/profile setup, attach state, IP configuration, and completion events.
4. Preserve exclusive modem ownership in the 7Ktel daemon; never share the endpoint with Android RIL processes.
5. Treat an IPC write, `rmnet0` carrier flag, or interface existence as insufficient evidence of a connected data session.
6. Only enable the production backend after static protocol analysis and a controlled, consented A205W hardware test confirm both state transitions.

This report records exact-target static disassembly evidence. It does not claim that 4G data activation has been implemented or tested.


## Next extraction: exact CP/CSC firmware configuration audit

A separate GitHub Actions workflow, `.github/workflows/a205w-cpefs-config.yml`, now resolves the same exact Samsung FUS version and selectively downloads only the CP and CSC components. It inventories their TAR members, scans modem/filesystem images for CPEFS and `cp.xml` markers, and records any candidate configuration evidence. It does not flash the device or write to any partition.

This is necessary because the AP vendor image alone does not contain the mounted CPEFS configuration used by `ModemFactory::LoadModemConfiguration`. The workflow is intentionally evidence-only; the production backend remains fail-closed until the exact `ModemIntfType` and transport semantics are confirmed.


### CP/CSC inventory result

The exact CP/CSC extraction completed successfully in GitHub Actions run [50183048188](https://github.com/toufik01072002/7Ktel/actions/runs/50183048188). Samsung FUS returned the exact target version and the component packages were:

- `CP_A205WVLSCCWD1_CP24120225_CL21984420_QB64566239_REV00_user_low_ship.tar.md5`
- `CSC_OMC_OYV_A205WOYVCCWD1_CL21984420_QB64566239_REV00_user_low_ship.tar.md5`

The CP package contains `modem.bin.lz4` and `modem_debug.bin.lz4`. The modem binary strings identify `S327APT515`, `S327AP_A205`, and `A205W.001`, independently confirming the exact A205W/S327AP modem firmware family. The CSC package contains `A20_CAN_SINGLE.pit`, `cache.img.lz4`, `omr.img.lz4`, and `product.img.lz4`. The first scan did not recover `cp.xml`; the modem-debug payload is a ZIP archive and the CSC images are Android sparse filesystems, so the workflow has been extended to inspect their contents rather than treating them as opaque blobs.

Evidence artifact: `exact-a205w-cpefs-config-evidence`, Actions run 50183048188.


The exact `A20_CAN_SINGLE.pit` table has now been extracted from the CSC package and parsed with the pinned Samsung tooling. The target PIT reports:

- Partition name: `CPEFS`
- Partition ID: `5`
- Device type: MMC
- Start block: `114688`
- Partition block count: `16384` (8 MiB at 512-byte sectors)
- Flash filename: empty
- FOTA filename: empty

This proves the partition's location and size in the target PIT, but the CP/CSC package inventory does not provide a CPEFS image to extract. Do not treat the PIT entry as the CPEFS contents and do not read or write the live partition as part of this offline audit. The next investigation is limited to recovering the exact modem-debug configuration archive and determining whether it contains a usable `cp.xml`; if not, a read-only, user-authorized acquisition path for the device's existing CPEFS contents must be designed separately.


### CP debug archive extraction result — run 50186965892

The corrected inspection workflow now installs and invokes 7-Zip successfully. It identifies the decoded `modem_debug.bin.lz4` payload as a ZIP archive with trailing data and extracts its two entries:

- `const.bin` (4,928,496 bytes)
- `trace.bin` (9,533,192 bytes)

The extracted strings independently identify `SM-A205W`, `A205W.001`, and `S327AP_A205`, but neither extracted binary contains a recoverable `cp.xml`, `ModemIntfType`, or IO-channel selection marker. The ZIP warning reports 2,007,347 bytes after the archive end; this tail is not evidence of a CPEFS image or configuration and has not been treated as one.

The run therefore closes the tooling failure from the previous attempt: archive extraction now works, but the exact transport configuration is still absent from the available CP/CSC package. The artifact contains only inspection evidence, not the device's live CPEFS partition. Do not guess the channel enum or enable transmission. A read-only, explicitly authorized acquisition of the existing CPEFS contents remains the evidence needed to identify the selected transport.

Evidence: [GitHub Actions run 50186965892](https://github.com/toufik01072002/7Ktel/actions/runs/50186965892), artifact `exact-a205w-cpefs-config-evidence`.


## Kernel-side S327AP transport evidence from Eureka R24U

A separate source audit of the user's Eureka kernel branch `R24U` found the matching Universal7885/S327AP platform data at `arch/arm64/boot/dts/exynos/dtb/modem-s327ap-sipc-pdata.dtsi`:

- Modem platform name: `s327ap`; modem type: `SEC_SS310AP`.
- IPC version: `50` (SIPC 5.0).
- Link type/name: `LINKDEV_SHMEM` / `shmem`.
- Link attributes: `0x7C9`, including `SBD_IPC`.
- FMT endpoints: `umts_ipc0` ID 235 and `umts_ipc1` ID 236, both `IPC_FMT`, `IODEV_MISC`, shared-memory link, SIPC5 + SBD-IPC attributes.
- RFS endpoint: `umts_rfs0` ID 245.
- Packet-data netdevs: `rmnet0` through `rmnet7`, IDs 10 through 17, with `IODEV_NET` and SBD-IPC/no-link-header attributes.

Source: [Eureka-Kernel R24U modem-s327ap-sipc-pdata.dtsi](https://github.com/toufik01072002/Eureka-Kernel/blob/R24U/arch/arm64/boot/dts/exynos/dtb/modem-s327ap-sipc-pdata.dtsi).

This materially narrows the kernel-side transport: the R24U platform description is SIPC5 over shared memory with SBD-IPC, not a generic serial AT modem. It supports investigating the kernel's SBD-IPC queues and the `umts_ipc0` misc endpoint as the RIL FMT path. However, this DTS is platform source, not a dump of the exact live A205W DTB, and it does not resolve the RIL's CPEFS-selected `ModemIntfType` or prove which userspace `IoChannel` implementation is instantiated. No production write path is enabled by this finding.


### R24U kernel FMT/SBD read-write path

The R24U kernel implementation was then traced in `drivers/misc/modem_v1/modem_io_device.c`, `link_device_shmem.c`, and `link_device_memory_sbd.c`:

- `misc_open()` binds the opened misc IO device and calls the link device's `init_comm`.
- `misc_write()` copies the userspace IPC payload into an skb. For an IO device with `link_header=true`, it constructs the SIPC5 link header in the kernel, then calls `ld->send()`.
- The same source initializes `iod->sbd_ipc` from `ATTR_SBD_IPC`; the S327AP platform data marks `umts_ipc0` with this attribute.
- The shared-memory link initializes SBD rings and moves IPC skbs through those rings. The receive path dequeues frames into the IO device RX queue; `misc_read()` returns those userspace IPC frames, with a 100 ms wait timeout.
- Thus, for this kernel configuration, the RIL's 9-byte/8-byte protocol payload must be written as the userspace IPC message to the FMT misc endpoint; the kernel is responsible for SIPC5 link framing and SBD ring transport. Do not manually prepend a second SIPC5 link header to that payload.

Source files in the user's kernel tree:
- [modem_io_device.c](https://github.com/toufik01072002/Eureka-Kernel/blob/R24U/drivers/misc/modem_v1/modem_io_device.c)
- [link_device_shmem.c](https://github.com/toufik01072002/Eureka-Kernel/blob/R24U/drivers/misc/modem_v1/link_device_shmem.c)
- [link_device_memory_sbd.c](https://github.com/toufik01072002/Eureka-Kernel/blob/R24U/drivers/misc/modem_v1/link_device_memory_sbd.c)
- [sbd.h](https://github.com/toufik01072002/Eureka-Kernel/blob/R24U/drivers/misc/modem_v1/include/sbd.h)

This is source-level evidence for the kernel endpoint and framing path. It does not prove that Alpine currently has the same active driver configuration, that the CP is online, or that the RIL's CPEFS configuration selects `DevIoctlIoChannel`. The production controller remains disabled until the selected userspace channel and the full modem response/PDP state machine are established.
