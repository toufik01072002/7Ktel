# Mobile data state model

The typed state model covers network registration, radio technology, packet-data
session and network interface state, plus interface name and byte counters.
Invalid enum values and unsafe interface names are rejected. The sequence
increments only when a state value changes.

The daemon exposes `7KTEL/1 data-status`. At this stage all values deliberately
start as `unknown`, both sources are `offline`, and `hardware_access` is false.
This is an API/state-model milestone, not proof of network registration or LTE.

The UI reads registration, technology and session from this API. Its existing
interface/counter display remains a separate local sysfs observation; it does
not prove a modem packet-data session. A future collector must use verified
modem, netlink or sysfs evidence before any activation control is implemented.
