# A205W DTBO inventory — S327AP follow-up

Date: 2026-12-18
Target: Samsung Galaxy A20 SM-A205W
Reference tree: `eurekadevelopment/Eureka-Kernel`
Reference commit: `e1b8464bb29ce5bcb9d52bfcfc71bc2563e12563`

## Confirmed source-tree facts

The Exynos7884B A20 common overlay is present at:

`arch/arm64/boot/dts/exynos/dtbo/exynos7884B-a20_common.dtsi`

Its include list contains all of the following:

- `exynos7884-rmem_7884.dtsi`
- `display-lcd_a20_common.dtsi`
- `modem-s327ap-sipc-pdata.dtsi`
- `battery_data_a20_common.dtsi`

Therefore, any device-tree build that actually applies this A20 common overlay also receives the S327AP SIPC platform-data description. This confirms the relationship at the source-overlay level.

The same source tree contains Canada/single A20 board variants:

- `exynos7884B-a20_can_single_03.dts`
- `exynos7884B-a20_can_single_05.dts`
- corresponding `gpio_03` and `gpio_05` include files
- `dtbo/display-lcd_a20_can_single.dtsi`

The Canada/single display overlay is panel-specific; its presence alone does not establish modem configuration or prove that the A205W firmware selects either board revision.

## What is still not proven

The source inventory does not prove that SM-A205W firmware `A205WVLSCCWD1` selects the Canada/single revision 03 or 05 overlay. Nor does it prove the exact DTBO table entry, the runtime merged device tree, or the RIL `ModemIntfType` from CPEFS `cp.xml`.

The previous firmware-package inspection found the CSC PIT and CP package but did not recover the actual runtime DTBO selection or CPEFS `cp.xml`. Do not infer these from the model family or the filename.

## 7Ktel implementation gate

Keep the independent mobile-data controller fail-closed:

- backend availability remains false until exact A205W runtime transport and RIL configuration are identified;
- no unverified SIPC command or ioctl is sent;
- no CPEFS writes;
- no success state is inferred from an IPC node, rmnet interface, or successful local build.

## Next repository investigation

Trace the A205W board/revision mapping from the kernel DTBO build metadata and compare it with the exact firmware DTBO table. Then resolve the actual CPEFS `cp.xml` read-only. Only those matching artifacts can promote the S327AP overlay reference into an A205W-specific implementation contract.

Reference source:
https://github.com/eurekadevelopment/Eureka-Kernel/tree/e1b8464bb29ce5bcb9d52bfcfc71bc2563e12563/arch/arm64/boot/dts/exynos
