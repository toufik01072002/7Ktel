# APN profile core and storage

The APN module validates a profile and persists one daemon-owned profile.
The parent directory must already exist, be owned by the daemon effective UID,
and have no group/other permissions (normally mode 0700). Profile files are
written atomically with mode 0600 and loaded only when they are regular files,
owned by the daemon UID, private, and not symlinks.

Credentials are plaintext protected by filesystem permissions, not encrypted.
The daemon must never log them or include them in status responses. Deployment
should create /etc/7ktel as a private root-owned directory and store the profile
at /etc/7ktel/apn-profile. Never commit real credentials to source control.

This storage module does not access SIM/modem/IPC devices, send modem commands,
activate a packet-data session, or configure network interfaces, routes, or DNS.
LTE activation remains blocked until the real modem transport and packet-data
protocol are independently verified.


The daemon exposes `7KTEL/1 apn-status` as a read-only profile query. It
reports `absent`, `unavailable`, or `ready`; a ready response contains only the
profile name, APN, and authentication mode. Username and password are cleared
from the in-memory profile before the response is sent and are never returned.
The profile path defaults to `/etc/7ktel/apn-profile` and can be overridden
with `--apn-profile` using an absolute path for controlled deployments/tests.
This API reports configuration only: it does not register on a network or
activate mobile data.


The daemon also accepts a privileged, bounded multiline `7KTEL/1 apn-save`
request. Its fields are profile name, APN, authentication mode, username, and
password, each on its own line, followed by a line containing only a dot.
The request is accepted only over the protected Unix socket, whose parent directory and socket are restricted to root and the dedicated `7ktel` group,
validated with the APN profile rules, and written through the atomic private
store. The response confirms only whether saving succeeded; it never echoes
the profile or credentials. Saving a profile does not activate mobile data.
