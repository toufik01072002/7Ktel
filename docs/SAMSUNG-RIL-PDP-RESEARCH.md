# Samsung RIL / PDP research for the Galaxy A20 SM-A205W

## Purpose

Record upstream implementation evidence that can guide 7Ktel's independent mobile-data control. This is a research reference, not an implementation authorization. No modem command is sent by this work.

## Target facts already established in 7Ktel

The A205W downstream device tree identifies the modem as `s327ap` and the kernel transport as SIPC 5.0 over shared memory/SBD IPC. The device exposes the FMT IPC endpoints and the `rmnet` network interfaces through the Samsung modem driver. These facts describe the AP/kernel transport; they do not by themselves prove that a particular userspace RIL implementation or message layout matches the installed modem firmware.

## Upstream reference inspected

Repository: [replicant-hardware_ril_samsung-ril](https://github.com/kbc-developers/replicant-hardware_ril_samsung-ril)

Associated library inspected: [external_libsamsung-ipc](https://github.com/kbc-developers/external_libsamsung-ipc), revision `00c0e2f3a09731f5b0161ab528e56c906c3f28aa`.

Inspected revision: `73cde24d9690e2b9d4fb588fa8cc54fa50ef0b3e`

Relevant source:
- [data.c](https://github.com/kbc-developers/replicant-hardware_ril_samsung-ril/blob/73cde24d9690e2b9d4fb588fa8cc54fa50ef0b3e/data.c)
- [samsung-ril.h](https://github.com/kbc-developers/replicant-hardware_ril_samsung-ril/blob/73cde24d9690e2b9d4fb588fa8cc54fa50ef0b3e/samsung-ril.h)
- [samsung-ril.c](https://github.com/kbc-developers/replicant-hardware_ril_samsung-ril/blob/73cde24d9690e2b9d4fb588fa8cc54fa50ef0b3e/samsung-ril.c)

The project is a historical Samsung RIL implementation (copyright notices in the inspected files cover 2011–2014). It provides useful architectural evidence, but its compatibility with the A205W's `s327ap` modem and current firmware has not been established.

## Observed PDP control sequence in the reference

The inspected `data.c` implements the Android RIL data-call lifecycle as a multi-stage operation:

1. `ril_request_setup_data_call()` validates the request and APN, then allocates a data-connection record and CID.
2. It calls `ipc_gprs_define_pdp_context_setup()` and sends an IPC FMT SET for `IPC_GPRS_DEFINE_PDP_CONTEXT`.
3. The response callback checks the generic phone response, builds a PDP-context SET using `ipc_gprs_pdp_context_request_set_setup()`, and sends `IPC_GPRS_PDP_CONTEXT`.
4. `ril_data_connection_enable()` calls `ipc_client_gprs_activate()` for the CID, then configures the network interface from the modem-provided IP, gateway, netmask and DNS values.
5. `ril_data_connection_disable()` first resets interface addresses and disables the interface, then calls `ipc_client_gprs_deactivate()` for the CID.

The same file also contains handlers for packet-service state, PDP context responses, IP configuration and data-call status. Thus, a complete implementation is not just one on/off command: it coordinates modem transactions, asynchronous responses, CID bookkeeping, status notifications and host network configuration. However, the meaning of the generic activation/deactivation callbacks depends on the selected device backend; inspecting the library backend is essential before treating these calls as modem operations.

## What this establishes — and what it does not

Established from the inspected source:
- Samsung's historical RIL separates PDP definition, PDP credentials/context configuration, an activation callback, IP configuration and a deactivation callback.
- The RIL tracks a CID and an interface per data connection.
- Interface setup occurs after the activation callback and uses modem-reported network parameters.
- The deactivation path coordinates host interface cleanup with a deactivation callback.
- The library's i9300 backend implements both GPRS activation and deactivation callbacks as unconditional `return 0;` stubs. The n7100 backend does the same. Therefore those callback invocations are not evidence that a modem activation/deactivation message was transmitted.

Not established for the A205W:
- That this exact RIL revision supports the `s327ap` modem. The inspected library revision's device table lists legacy devices such as crespo, aries, galaxys2, maguro, piranha, i9300 and n7100; it contains no A205W or `s327ap` device descriptor.
- That its command IDs, payload structures, field sizes, sequencing and response semantics match the A205W firmware.
- That the installed modem firmware accepts these requests over the current kernel's `umts_ipc0` endpoint.
- That the legacy implementation's network-interface handling is suitable for Alpine Linux.

## Library-level findings

At library revision `00c0e2f3a09731f5b0161ab528e56c906c3f28aa`:
- `include/gprs.h` declares legacy GPRS IPC command identifiers, including `IPC_GPRS_DEFINE_PDP_CONTEXT` (`0x0D01`) and `IPC_GPRS_PDP_CONTEXT` (`0x0D04`), and packed data structures for PDP definition, credentials/context, packet-service state, IP configuration and call status.
- `samsung-ipc/gprs.c` initializes the legacy PDP definition structure with an enable byte, CID, magic byte `0x02` and a 124-byte APN field. It also initializes the credentials/context structure with enable/CID, fixed magic fields and 32-byte username/password fields. These are observations about this legacy library only, not validated A205W wire layouts.
- `samsung-ipc/ipc.c` dispatches `ipc_client_gprs_activate()` and `ipc_client_gprs_deactivate()` through per-device function pointers. The generic API itself does not define a universal modem message.
- The inspected device table contains legacy targets including i9300 and n7100, but no A205W or `s327ap` descriptor. In `devices/i9300/i9300.c`, both GPRS callbacks simply return success without sending a GPRS IPC request; the n7100 callbacks are also no-op success stubs.
- The library's device-specific transport code is centered on legacy device backends (including XMM626-family paths), not the A205W Exynos7885/S327AP shared-memory/SIPC5 topology.

This materially narrows the value of the reference: the generic Samsung-RIL flow and legacy packet-data structures are useful historical documentation, but this particular library revision is not a drop-in backend for the A205W. In particular, a zero return from its generic activation callback must never be interpreted as proof of PDP activation.

## 7Ktel safety decision

Do not port or transmit the reference commands yet. In particular, the function names above are not wire-protocol specifications. Before enabling hardware access, 7Ktel must obtain and verify the matching Samsung IPC definitions and modem-generation support, then establish the exact message layouts and response handling for `s327ap`.

Required evidence before a live PDP implementation:
1. Identify the actual A205W vendor RIL implementation and the modem-generation protocol it uses.
2. Compare its modem-generation selection and GPRS/PDP definitions with the A205W kernel device tree. Treat the inspected legacy `libsamsung-ipc` revision as a protocol reference only, not as proof of compatibility.
3. Verify message IDs, structures, lengths, endianness, CID constraints and asynchronous response correlation from matching source or trustworthy captures.
4. Implement parsing and transaction tests offline first.
5. Only then design an explicitly gated hardware test with exclusive modem ownership and rollback handling.

Until those checks pass, 7Ktel's data-control backend must remain fail-closed and report unavailable (`-ENOTSUP`). It must not report mobile data enabled merely because `rmnet0` exists or has carrier set.

## Licensing note

The reference repository is GPL-3.0-or-later. This document records observations and links to the source; it does not copy implementation code. Any future code reuse or derivative work must be reviewed for license compatibility before integration.


## Primary library source links

The findings above can be checked against these exact source files at the inspected library revision:

- [GPRS command IDs and packed structures — include/gprs.h](https://github.com/kbc-developers/external_libsamsung-ipc/blob/00c0e2f3a09731f5b0161ab528e56c906c3f28aa/include/gprs.h)
- [Legacy PDP structure initialization — samsung-ipc/gprs.c](https://github.com/kbc-developers/external_libsamsung-ipc/blob/00c0e2f3a09731f5b0161ab528e56c906c3f28aa/samsung-ipc/gprs.c)
- [Per-device callback dispatch — samsung-ipc/ipc.c](https://github.com/kbc-developers/external_libsamsung-ipc/blob/00c0e2f3a09731f5b0161ab528e56c906c3f28aa/samsung-ipc/ipc.c)
- [Supported legacy device table — samsung-ipc/ipc_devices.c](https://github.com/kbc-developers/external_libsamsung-ipc/blob/00c0e2f3a09731f5b0161ab528e56c906c3f28aa/samsung-ipc/ipc_devices.c)
- [i9300 GPRS callbacks — samsung-ipc/devices/i9300/i9300.c](https://github.com/kbc-developers/external_libsamsung-ipc/blob/00c0e2f3a09731f5b0161ab528e56c906c3f28aa/samsung-ipc/devices/i9300/i9300.c)
- [n7100 GPRS callbacks — samsung-ipc/devices/n7100/n7100.c](https://github.com/kbc-developers/external_libsamsung-ipc/blob/00c0e2f3a09731f5b0161ab528e56c906c3f28aa/samsung-ipc/devices/n7100/n7100.c)

The command constants and structure sizes in these files must not be copied into the 7Ktel A205W implementation until corroborated by an A205W-matching vendor source or a trustworthy, decoded capture.


## Newer Exynos7885 RIL comparison (Android 11 family)

A newer 64-bit Samsung RIL reference has now been located in
[Roynas-Android-Playground/vendor_samsung_exynos7885-common](https://github.com/Roynas-Android-Playground/vendor_samsung_exynos7885-common),
branch `bumblebee`. Its common proprietary-files manifest identifies the
binary source as A305FN Android 11 firmware
`A305FNXXS6CWA3`; the separate A20 device manifest identifies A205FN
Android 11 device-specific blobs `A205FNXXSBCWC3`. Neither is the exact
SM-A205W firmware `A205WVLSCCWD1`.

Cross-architecture ELF inspection of the shared 64-bit `libsec-ril.so`
confirms a newer vendor implementation with:

- `DataCallManager::DoSetAllowData`
- `IpcModemImplData::SetMobileDataSetting`
- `IpcProtocol41Data::IpcTxSetMobileDataSetting`
- `IpcModemImplData::ActivatePdpContext`
- `LteEpdgDataCallManager::DoSetupDataCall` and `DoDeactivateDataCall`
- `DataCallManager::OnPsStateChanged`, `OnPsAttachDone`, and
  `OnPsDetachDone`

The observed shared-reference call path allocates internal RIL transaction
types 1311 (`0x51f`) for `SetMobileDataSetting` and 1301 (`0x515`) for
`ActivatePdpContext`, using IPC protocol instance 2. These are internal
transaction identifiers, not proven SIPC5 wire command IDs. The
`IpcProtocol41Data` methods build the modem-facing requests; their exact
wire encoding still requires matching firmware/configuration evidence.

The shared RIL also contains candidate channel classes
`SockMHIIoChannel`, `SockPhonetIoChannel`, and `DevIoctlIoChannel`,
plus the `rmnet_mhi0` and `pdpContextTable` strings. The presence of a
class or string does not prove that it is selected for the A205W. The
common device tree sets `vendor.sec.rild.libpath=/vendor/lib64/libsec-ril.so`
and `vendor.sec.rild.libpath2=/vendor/lib64/libsec-ril-dsds.so`; its
init scripts start `rild` and `rild -c 2`, while the baseband init starts
`cbd -tss310`. These are Android vendor runtime arrangements and must not
be copied into Alpine as services.

## Exact SM-A205W firmware extraction

The official Samsung firmware catalogue identifies
`A205WVLSCCWD1` as Android 11 for SM-A205W, CSC SOL/Canada, with CSC build
`A205WOYVCCWD1` and security patch 2023-05-01:
[SamFW firmware record](https://samfw.com/firmware/sm-a205w/SOL/A205WVLSCCWD1).

A GitHub Actions workflow now uses the pinned
[topjohnwu/samloader-rs 3.0.0](https://github.com/topjohnwu/samloader-rs/releases/tag/3.0.0)
FUS client to resolve the exact firmware from Samsung's update service and
selectively download only the AP component. It then extracts the vendor
partition and audits the exact `libsec-ril.so`, RIL init scripts and
vendor properties. The full firmware archive is not uploaded as an artifact;
only the extracted RIL evidence and report are retained.

Until that exact extraction succeeds, the A305FN/A205FN comparison remains
reference-only. The production 7Ktel backend in `src/data_backend.c`
must remain unavailable and return `-ENOTSUP`; no modem command is sent
by this research workflow.
