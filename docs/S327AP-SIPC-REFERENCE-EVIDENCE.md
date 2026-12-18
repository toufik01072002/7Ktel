# S327AP SIPC reference evidence for 7Ktel

Date: 2026-12-18
Target under development: Samsung Galaxy A20 SM-A205W
Branch: `feature/transport-core-v1`

## New upstream source located

A public Eureka-Kernel source snapshot contains:

- File: `arch/arm64/boot/dts/exynos/dtb/modem-s327ap-sipc-pdata.dtsi`
- Repository: https://github.com/eurekadevelopment/Eureka-Kernel
- Commit: `e1b8464bb29ce5bcb9d52bfcfc71bc2563e12563`
- Raw source: https://raw.githubusercontent.com/eurekadevelopment/Eureka-Kernel/e1b8464bb29ce5bcb9d52bfcfc71bc2563e12563/arch/arm64/boot/dts/exynos/dtb/modem-s327ap-sipc-pdata.dtsi

The source identifies a Samsung Universal7885 S327AP modem configuration and declares:

| Property | Reference value |
|---|---|
| Modem name | `s327ap` |
| IPC protocol | SIPC 5.0 |
| Link type | shared memory (`LINKDEV_SHMEM`) |
| Link name | `shmem` |
| Link attributes | `0x7C9` |
| FMT misc device | `umts_ipc0`, id 235 |
| FMT buffer sizes | UL 16 × 4096; DL 32 × 4096 |
| Network devices | `rmnet0` through `rmnet7` |
| Shared memory IPC size | 8 MiB |

The same file declares `umts_ipc1` as another FMT misc device and configures the RIL application on the FMT endpoints.

A second independent Universal7885 kernel tree contains a corresponding S327AP SIPC description:
https://github.com/topser9/kernel_samsung_universal7885/blob/ae3bd5aef8fd81bff8c8807fa9a16ef47970b9c3/arch/arm64/boot/dts/exynos/modem-s327ap-sipc-pdata.dtsi

## A20 overlay inclusion confirmed in upstream kernel source

A second file in the same Eureka-Kernel commit is:

- `arch/arm64/boot/dts/exynos/dtbo/exynos7884B-a20_common.dtsi`
- Source: https://github.com/eurekadevelopment/Eureka-Kernel/blob/e1b8464bb29ce5bcb9d52bfcfc71bc2563e12563/arch/arm64/boot/dts/exynos/dtbo/exynos7884B-a20_common.dtsi

Its include list explicitly contains:

`#include "modem-s327ap-sipc-pdata.dtsi"`

This directly ties the S327AP SIPC description to the upstream A20 common Exynos7884B overlay, rather than only to the generic Universal7885 board. The A20 common overlay also carries A20-specific display and touchscreen configuration.

The repository additionally has A20 Canada/single-related DTBO source files, but the exact production overlay selected by the SM-A205W firmware still needs confirmation against its shipped DTBO table and board revision.

## Interpretation — strong A20-family reference, not yet exact firmware proof

This is strong evidence that the S327AP family uses Samsung SIPC 5.0 over shared-memory IPC in Universal7885-derived configurations, with FMT misc endpoints and rmnet network endpoints.

It does **not** establish that this exact DTS overlay is selected by the A205W's shipped device tree or that the A205W's CPEFS `cp.xml` selects the same RIL `ModemIntfType`. It also does not establish the userspace ioctl protocol or authorize sending a mobile-data setting request.

The A205W-specific binding must still be established by tracing the exact A205W DT/DTBO selection and matching it to the running device's device tree and CPEFS configuration. Treat the above values as upstream reference data, not production constants.

## Required next checks

1. Locate the A205W DT/DTBO build target and determine whether it includes this S327AP SIPC overlay.
2. Compare the selected overlay against the exact A205W firmware DTBO and modem shared-memory layout.
3. Obtain the actual A205W `cp.xml` read-only to resolve `ModemIntfType`.
4. Only after those checks, implement a protocol-specific transport backend and response validation.

## Safety invariant

Until exact A205W selection and RIL configuration are confirmed, keep the mobile-data backend unavailable and fail-closed. Do not write CPEFS and do not send unverified IPC commands.
