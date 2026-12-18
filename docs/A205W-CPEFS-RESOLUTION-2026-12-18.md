# SM-A205W CPEFS resolution checkpoint — 2026-12-18

## Exact target

- Device: Samsung Galaxy A20 SM-A205W
- Active development branch: `feature/transport-core-v1`
- Exact Samsung firmware: `A205WVLSCCWD1/A205WOYVCCWD1/A205WVLSCCWD1/A205WVLSCCWD1`
- CP package: `CP_A205WVLSCCWD1_CP24120225_CL21984420_QB64566239_REV00_user_low_ship.tar.md5`
- Modem family found in CP strings: `S327AP_A205`, `S327APT515`, `A205W.001`

## Confirmed CPEFS partition geometry

The exact CSC package contains `A20_CAN_SINGLE.pit`. Its 38-entry PIT table identifies:

| Field | Confirmed value |
|---|---:|
| Partition name | `CPEFS` |
| Partition ID | 5 |
| Device type | MMC |
| Start block | 114688 |
| Block count | 16384 |
| Sector size used for calculation | 512 bytes |
| Partition size | 8 MiB |
| Flash filename | empty |
| FOTA filename | empty |

This establishes the CPEFS partition location and size only. It does not provide its contents.

## Latest GitHub Actions evidence

The exact CP/CSC inspection completed successfully:

- Workflow: [Extract exact SM-A205W CPEFS modem configuration](https://github.com/toufik01072002/7Ktel/actions/runs/50188298076)
- Artifact: `exact-a205w-cpefs-config-evidence`
- Artifact SHA-256: `e647d388da66fc9155555ddd955a84b66c2201942f1fcfaa87a34aa1a2de85d4`

The artifact contains the PIT table, CP/CSC package inventory, modem firmware strings, and modem-debug archive inspection. The debug archive yielded `const.bin` and `trace.bin`; neither yielded a recoverable `cp.xml` or `ModemIntfType` value. The candidate-string report records modem identifiers, not an extracted CPEFS configuration.

The three branch workflows for commit `9d386bd70cfab7ddb13a63f058e7ae315bf4024a` completed successfully:

- [Transport Core validation #127](https://github.com/toufik01072002/7Ktel/actions/runs/50188298065)
- [CPEFS configuration extraction #17](https://github.com/toufik01072002/7Ktel/actions/runs/50188298076)
- [Alpine build #371](https://github.com/toufik01072002/7Ktel/actions/runs/50188298123)

## What remains unresolved

The exact Android 11 RIL loads modem configuration from:

`/mnt/vendor/cpefs/%s/%s/cp.xml`

The A205W's selected `ModemIntfType` therefore depends on the actual device CPEFS configuration. The CP and CSC firmware archives inspected above do not contain the mounted CPEFS partition image or a usable `cp.xml`.

The next required evidence is the exact device's `cp.xml` from CPEFS, acquired read-only with the owner's explicit authorization. Do not infer it from the PIT, modem strings, another A20 variant, or the Eureka DTS. Do not write to CPEFS.

## 7Ktel data-controller safety gate

Until the exact `ModemIntfType`, selected userspace IO channel, and modem response semantics are proven:

1. Keep `ktel_data_backend_available()` false.
2. Keep mobile-data enable/disable fail-closed.
3. Do not transmit the RIL `0x1d0d` setting request.
4. Do not assume that finding `/dev/umts_ipc0` proves the RIL uses `DevIoctlIoChannel`.
5. Do not report a live 4G data session based only on IPC writes or a network interface appearing.

The successful CI runs validate the repository build and static evidence workflow. They do not validate live modem activation or a working 4G data session.
