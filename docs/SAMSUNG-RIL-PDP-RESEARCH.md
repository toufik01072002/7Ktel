# Samsung RIL / PDP research for the Galaxy A20 SM-A205W

## Purpose

Record upstream implementation evidence that can guide 7Ktel's independent mobile-data control. This is a research reference, not an implementation authorization. No modem command is sent by this work.

## Target facts already established in 7Ktel

The A205W downstream device tree identifies the modem as `s327ap` and the kernel transport as SIPC 5.0 over shared memory/SBD IPC. The device exposes the FMT IPC endpoints and the `rmnet` network interfaces through the Samsung modem driver. These facts describe the AP/kernel transport; they do not by themselves prove that a particular userspace RIL implementation or message layout matches the installed modem firmware.

## Upstream reference inspected

Repository: [replicant-hardware_ril_samsung-ril](https://github.com/kbc-developers/replicant-hardware_ril_samsung-ril)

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

The same file also contains handlers for packet-service state, PDP context responses, IP configuration and data-call status. Thus, a complete implementation is not just one on/off command: it coordinates modem transactions, asynchronous responses, CID bookkeeping, status notifications and host network configuration.

## What this establishes — and what it does not

Established from the inspected source:
- Samsung's historical RIL separates PDP definition, PDP credentials/context configuration, activation, IP configuration and deactivation.
- The RIL tracks a CID and an interface per data connection.
- Interface setup occurs after the activation operation and uses modem-reported network parameters.
- The deactivation path coordinates host interface cleanup with a modem deactivation request.

Not established for the A205W:
- That this exact RIL revision supports the `s327ap` modem.
- That its command IDs, payload structures, field sizes, sequencing and response semantics match the A205W firmware.
- That the installed modem firmware accepts these requests over the current kernel's `umts_ipc0` endpoint.
- That the legacy implementation's network-interface handling is suitable for Alpine Linux.

## 7Ktel safety decision

Do not port or transmit the reference commands yet. In particular, the function names above are not wire-protocol specifications. Before enabling hardware access, 7Ktel must obtain and verify the matching Samsung IPC definitions and modem-generation support, then establish the exact message layouts and response handling for `s327ap`.

Required evidence before a live PDP implementation:
1. Identify the exact upstream `libsamsung-ipc` revision and supported modem generation associated with the reference RIL.
2. Compare its modem-generation selection and GPRS/PDP definitions with the A205W kernel device tree and the actual A205W vendor RIL.
3. Verify message IDs, structures, lengths, endianness, CID constraints and asynchronous response correlation from matching source or trustworthy captures.
4. Implement parsing and transaction tests offline first.
5. Only then design an explicitly gated hardware test with exclusive modem ownership and rollback handling.

Until those checks pass, 7Ktel's data-control backend must remain fail-closed and report unavailable (`-ENOTSUP`). It must not report mobile data enabled merely because `rmnet0` exists or has carrier set.

## Licensing note

The reference repository is GPL-3.0-or-later. This document records observations and links to the source; it does not copy implementation code. Any future code reuse or derivative work must be reviewed for license compatibility before integration.
