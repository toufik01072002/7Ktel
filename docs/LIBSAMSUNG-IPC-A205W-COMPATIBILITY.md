# libsamsung-ipc compatibility audit for SM-A205W

## Result

The upstream `morphis/libsamsung-ipc` project is useful protocol reference
material, but its current device table does **not** provide a ready-made
SM-A205W / `a20` backend.

The upstream `samsung-ipc/device/` directory contains device profiles for
`aries`, `crespo`, `galaxys2`, `h1`, `maguro`, `piranha`, and
`xmm6260`. It has no `a20`, `a20e`, `a205w`, `exynos7884`,
`exynos7885`, or `s327ap` profile.

The upstream `samsung-ipc/ipc_devices.c` registers the device descriptors
and their per-device FMT, RFS, handler, and GPRS operation tables. None of
the registered descriptors identifies the A20 modem.

## Why the GPRS helpers are not enough

The upstream `samsung-ipc/gprs.c` contains helpers for GPRS port-list setup,
PDP-context definition, and PDP-context credentials. These are generic
message builders, not proof that the corresponding message IDs, payloads,
channel routing, attach sequence, or response semantics match the A205W
Shannon modem firmware.

In particular, the source itself marks the GPRS port-list byte values as
known-to-work on most devices, not all devices. 7Ktel must not copy or
transmit these messages on the A205W without a matching vendor implementation
or a known-good, sanitized modem exchange.

## A205W kernel evidence already established

The target Eureka R24U device tree identifies the modem as `s327ap`, uses
SIPC 5.0, and declares `umts_ipc0` / `umts_ipc1` as IPC_FMT misc devices.
The separate `rmnet0` through `rmnet7` devices are packet-data network
interfaces. This establishes the kernel transport topology, but it does not
supply the Samsung RIL's PDP activation/deactivation protocol.

See [EXYNOS-DATA-CONTROL.md](EXYNOS-DATA-CONTROL.md) and
[A205W-VENDOR-RIL-AUDIT.md](A205W-VENDOR-RIL-AUDIT.md).

## Engineering decision

- Do not treat upstream libsamsung-ipc as an A205W-ready modem driver.
- Reuse only protocol concepts that can be independently verified against
  the target kernel and vendor firmware.
- Keep the production data backend unavailable until the exact setup,
  deactivate, attach/detach, and asynchronous completion behavior is known.
- Use the **A205W vendor RIL analysis** GitHub Actions workflow to inspect the
  public Android 9-era A205W reference binary. Its results are historical
  evidence only and must be compared with the user's Android 11 firmware
  before implementation.
- Do not change rmnet routes, DNS, or interface state as a substitute for
  modem-confirmed PDP activation.

## Upstream references

- [morphis/libsamsung-ipc](https://github.com/morphis/libsamsung-ipc)
- [Device profiles](https://github.com/morphis/libsamsung-ipc/tree/master/samsung-ipc/device)
- [Device registration table](https://github.com/morphis/libsamsung-ipc/blob/master/samsung-ipc/ipc_devices.c)
- [GPRS message helpers](https://github.com/morphis/libsamsung-ipc/blob/master/samsung-ipc/gprs.c)
