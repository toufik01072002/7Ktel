# Linux mobile-network interface telemetry

The daemon's `data-status` request refreshes a read-only collector backed by
`/sys/class/net`. It checks only `rmnet0` through `rmnet7`, reads each
candidate's `operstate`, `statistics/rx_bytes`, and `statistics/tx_bytes`,
and selects the first candidate whose three values can be read safely.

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
