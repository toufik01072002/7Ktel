# APN profile core

The first mobile-data milestone defines and validates APN profiles in memory.
A profile contains a display name, APN identifier, authentication mode, and
optional username/password for PAP or CHAP.

This module does not:
- persist profiles or credentials;
- read or write SIM, modem, or IPC devices;
- send modem commands or activate a packet-data session;
- configure rmnet, addresses, routes, or DNS.

Validation rejects control characters, malformed APN labels, oversized or
unterminated fields, and credentials supplied with authentication set to
`none`. Callers must clear credential buffers with
`ktel_apn_profile_clear_secrets()` when they are no longer needed.

The next milestone will add daemon-owned profile storage with restrictive
permissions and a typed local API. Credentials must never be committed to
GitHub or written to ordinary logs. LTE activation remains blocked until the
real modem transport and packet-data protocol are independently verified.
