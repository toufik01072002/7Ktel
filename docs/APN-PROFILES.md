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
