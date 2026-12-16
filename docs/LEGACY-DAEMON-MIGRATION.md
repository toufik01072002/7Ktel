# Legacy telephony daemon migration

## Observed Alpine runtime (2026-12-16)

The target device is running Alpine Linux 3.24.4 natively on the Samsung
Galaxy A20 SM-A205W, with Eureka downstream kernel 4.4.302.

A read-only `/proc/<pid>/fd` audit observed:

- PID 3331, process name `a20-telephony-d`.
- Executable: `/usr/bin/a20-telephony-daemon`.
- Command line: `/usr/bin/a20-telephony-daemon`.
- Effective identity: UID 0, GID 0.
- Open descriptors:
  - FD 3: `/dev/umts_ipc0`
  - FD 4: `/dev/umts_rfs0`
  - FD 5: socket inode 1456
- No `umts_ipc1` descriptor was observed in this process.

The device nodes were observed as mode 0666, owner root:root:

- `/dev/umts_ipc0` (major 10, minor 122)
- `/dev/umts_ipc1` (major 10, minor 121)

These observations are a point-in-time audit, not proof that no other process
can open the nodes or that the legacy daemon implements any particular
telephony feature.

## Migration decision

The target steady state is one privileged modem transport owner:
`7ktel-modemd`. All 7Ktel feature services must use its protected local API.
No feature service may directly open IPC or RFS device nodes.

The existing `a20-telephony-daemon` must be treated as a legacy modem owner
until its implementation and service configuration are inspected. Do not
kill it, stop it, disable its OpenRC service, or change device permissions
during the discovery/build phase.

## Required discovery before handover

From the running Alpine system, inspect without signaling the process or
opening modem nodes:

1. Package ownership of `/usr/bin/a20-telephony-daemon` using
   `apk info -W /usr/bin/a20-telephony-daemon`.
2. OpenRC service definitions and runlevel links referencing
   `a20-telephony`.
3. The daemon's build/source repository and version.
4. Its local socket path and protocol, without sending requests to it.
5. Whether it uses any other device nodes, kernel interfaces, or network
   interfaces beyond the observed IPC0 and RFS0 descriptors.
6. Whether any other process has descriptors for IPC0, IPC1, or RFS0.

Do not dump environment variables or command-line secrets into logs.

## Safe handover sequence

1. Implement and test the 7Ktel daemon and local API in CI without opening
   hardware device nodes.
2. Add a preflight audit that detects existing holders of IPC0, IPC1, and
   RFS0. Fail closed when ownership cannot be established.
3. Validate the exact Eureka R24U driver semantics and required IPC/RFS
   protocol against the installed kernel source.
4. Prepare a reversible OpenRC transition plan; do not apply it automatically.
5. During an explicitly scheduled handover, stop the legacy service cleanly
   only after its service identity and shutdown behavior are understood.
6. Verify all old descriptors have disappeared.
7. Start `7ktel-modemd`, verify that it alone owns the required device nodes,
   then enable dependent 7Ktel modules through its local API.
8. Only after feature parity and recovery tests pass, disable the legacy
   service persistently.

## Safety invariants

- Never kill a process by PID alone as a migration mechanism.
- Never open and close IPC nodes as a probe; the kernel driver's open/release
  callbacks may have side effects.
- Never start a second transport owner alongside the legacy daemon.
- Never claim exclusive ownership based only on file permissions or a lock
  file. Verify actual process descriptors.
- Do not change the current 0666 device permissions until the correct
  device-manager/service mechanism and rollback are established.
- Do not disable unrelated network, audio, or OpenRC services.
- A CI build is not proof of hardware compatibility or successful handover.
