# Implementation status

## Milestone 0.1.0 — read-only discovery

Implemented:
- Alpine/musl-compatible C command-line utility.
- Reads MIF Device Tree properties when exposed by the running kernel.
- Checks modem device-node presence without opening those nodes.
- Reports rmnet operstate, carrier, packet counters and assigned IP addresses.
- Does not alter Android networking or Alpine network configuration.
- CI build and smoke-test workflow.

Not implemented:
- SIPC5/SBD transport.
- RIL command protocol or request engine.
- SIM/PIN/PUK operations.
- Network registration and operator queries.
- SMS, USSD, voice call control or call audio.
- Mobile data activation or route/DNS management.

## Required next source-validation work

The exact driver source for the Eureka R24U branch must be located and reviewed for:
- SIPC5 header construction and parsing.
- SBD ring-buffer transport and ownership.
- I/O device channel IDs and formats.
- open/read/write/ioctl semantics for the registered misc devices.
- modem state and power/boot ownership.
- the matching RIL implementation and command dialect.

No live modem write or competing RIL client should be implemented before this review.
