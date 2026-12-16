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

## OpenRC and binary inspection (2026-12-16)

A further read-only inspection established:

- /etc/init.d/a20-telephony launches /usr/bin/a20-telephony-daemon in the background.
- Its pidfile is /run/a20-telephony.pid; stdout and stderr are directed to /var/log/a20-telephony.log.
- The service is linked into the default runlevel.
- Its start_pre() creates runtime/log/state directories, attempts setenforce 0, runs pkill -f a20-modem, runs killall rild, then sleeps for one second.
- The rc-service status check warned that OpenRC did not boot this system. Its reported status is therefore not reliable. Do not create /run/openrc/softlevel merely to suppress this warning.
- The daemon is an AArch64 PIE ELF executable, dynamically linked against musl. Its observed dependencies include /usr/lib/libsamsung-ipc.so.0, /usr/lib/libasound.so.2, /usr/lib/libcrypto.so.3, and /usr/local/lib/fix_faccessat.so.

### Consequences

The legacy OpenRC start hook has system-wide side effects and is not safe to reuse as a 7Ktel migration mechanism. In particular, it may disable SELinux and terminate processes by name, including rild. Do not invoke the legacy service's start/restart path during discovery, and do not copy its start_pre() behavior into 7Ktel.

The presence of libsamsung-ipc.so.0 is a lead for source and ABI investigation only. It does not establish that the library supports this device's s327ap modem, Eureka R24U SIPC5 transport, SIM, SMS, voice, USSD, or data features. Identify the exact library build, exported symbols, and daemon-to-library calls before considering reuse.

The OpenRC status warning does not contradict the observed running daemon and open file descriptors: the process may have been launched outside a currently functioning OpenRC supervision context. Do not infer service state from that status command.
