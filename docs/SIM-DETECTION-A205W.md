# SM-A205W SIM detection — implementation plan

## Current implementation

- The SIM state model distinguishes unknown, absent, not-ready, PIN-required, PUK-required, ready, and error.
- `sim-status` exposes the current state and its source through the local 7Ktel API.
- The SDL2 SIM page now reads `sim-status` periodically instead of showing a hard-coded label.
- ICCID and IMSI are not displayed by the UI.
- The production daemon no longer accepts `sim-set-*` requests. A local API client must not be able to fabricate a physical SIM state.
- With no radio backend connected, the only valid initial result is `unknown`, source `offline`, and `hardware_access=false`.

## A205W hardware path

The exact SM-A205W Android 11 vendor manifest identifies Android Radio HIDL 1.4 and Samsung radio extensions. The intended authoritative source for card presence/state is the firmware-matched radio service's ICC card status response (Radio 1.4 `getIccCardStatus_1_4`, or the exact supported compatible method exposed by the runtime).

The adapter must map the radio response into the existing `ktel_sim_snapshot` model:

| Radio card/application result | 7Ktel state |
|---|---|
| Card state ABSENT | `absent` |
| Card present but application not ready | `not_ready` |
| PIN required | `pin_required` |
| PUK required | `puk_required` |
| Application READY | `ready` |
| Radio query failed / service unavailable | `unknown` or `error`, never `absent` |

The adapter must not infer card absence from a failed socket, missing Binder service, missing SIM identity, or an unreadable sysfs path.

## Ownership and privacy

- In Samsung-RIL mode, only the firmware-matched Android radio stack owns modem IPC. 7ktel-modemd consumes typed radio status and must not open `umts_ipc0`, `umts_ipc1`, or `umts_rfs0`.
- Do not start the native SIPC5 owner in parallel with Samsung RIL.
- ICCID and IMSI must remain out of routine logs, UI, and CI artifacts. The UI shows only whether identifiers are available, not their values.
- Do not issue PIN/PUK operations as part of detection.
- Do not add a guessed GPIO, sysfs, device-tree, or AT-command detector without evidence from the exact A205W kernel/firmware.

## Remaining acceptance gates

1. Assemble the exact Android 11 compatibility runtime and verify Binder/HwBinder services.
2. Confirm the actual running kernel exposes the required Binder and Samsung modem interfaces without opening modem IPC nodes.
3. Start the minimum firmware-matched Samsung radio stack under exclusive ownership.
4. Implement a read-only adapter for the actual radio card-status response and feed `ktel_sim_service_apply_backend_snapshot()`.
5. Verify on the physical SM-A205W with SIM inserted, SIM removed, PIN-locked SIM, and unlocked SIM. Record state/source only; never include ICCID/IMSI in logs.
6. Confirm daemon restart and radio-service loss return the UI to an unknown/unavailable state rather than retaining stale READY.

A successful compile or unit test does not count as physical SIM detection.
