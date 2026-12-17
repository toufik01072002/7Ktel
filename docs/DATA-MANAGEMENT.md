# Linux mobile-network interface telemetry

The daemon's `data-status` request refreshes a read-only collector backed by
`/sys/class/net`. It checks only `rmnet0` through `rmnet7`, reads each
candidate's `operstate`, `flags`, `carrier`, `statistics/rx_bytes`,
and `statistics/tx_bytes`, and selects the first candidate whose counters
can be read safely. For point-to-point interfaces whose `operstate` is
`unknown`, the collector uses the kernel `IFF_UP` flag together with
`IFF_LOWER_UP` or the sysfs carrier value to classify the interface. The UI
uses the same flags/carrier fallback so it does not display a false unknown
state for a linked `rmnet` interface.

This is Linux interface telemetry only. It does **not** prove SIM readiness,
network registration, LTE/NR radio technology, an active modem packet session,
an IP address, or Internet reachability. Those fields remain `unknown` until
a verified modem backend supplies them. An interface being `up` is not a
claim that 4G is connected.

The collector performs no writes, does not change routes or DNS, and never
opens `/dev/umts_ipc0` or `/dev/umts_ipc1`. Missing interfaces or unreadable
statistics result in an unknown interface state and zeroed counters rather
than fabricated values.

Unit tests use a temporary sysfs-shaped directory; they do not require modem
hardware.


## Address collection

When an `rmnet` interface is selected, the daemon also reads its assigned
IPv4 and IPv6 addresses through the operating system interface-address table
(`getifaddrs`). Empty strings mean no address of that family was observed.
Addresses are interface metadata only; they do not prove DNS or Internet
reachability, LTE registration, or an active modem packet session. Collection
is read-only and limited to the selected `rmnet0`–`rmnet7` interface.


## First installation test on Alpine (Galaxy A20)

The CI artifact `7ktel-alpine-aarch64` is built on an AArch64 Alpine 3.24
runner. Download the artifact from the matching successful **Alpine build**
workflow run. Verify its SHA256 checksum before extracting it.

Install runtime dependencies first:

```sh
apk add --no-cache sdl2 sdl2_ttf font-dejavu
```

Extract the archive as root from its top-level filesystem layout:

```sh
tar -xzf 7ktel-alpine-aarch64.tar.gz -C /
```

Create the dedicated group and add the interactive login to it (replace
`LOGIN` with the existing Alpine account):

```sh
addgroup -S 7ktel
adduser LOGIN 7ktel
```

Log out and back in so the supplementary group takes effect. Then enable and
start the daemon:

```sh
rc-update add 7ktel-modemd default
rc-service 7ktel-modemd start
7ktelctl status
```

For a first safe check, verify the daemon version and read-only data status:

```sh
7ktelctl version
7ktelctl data-status
7ktelctl apn-status
```

Start the graphical UI only after the display stack is available:

```sh
7ktel-ui
```

The first test validates installation, daemon startup, local API, and UI
launch. It does not enable LTE or send modem commands. SIM registration,
radio technology, and packet session remain unknown until the verified
Exynos transport backend is implemented.
