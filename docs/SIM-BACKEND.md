# SIM backend snapshot interface

7Ktel exposes a trusted in-process C interface for a future hardware backend:

`ktel_sim_service_apply_backend_snapshot()`

The caller supplies one validated snapshot containing the SIM status and,
when the status is READY, optional ICCID/IMSI values and authentication state.
The service validates the status and authentication enums and rejects identity
or authentication data for every non-READY state. Existing SIM model setters
validate identifier lengths and decimal digits.

A successful snapshot is marked with source `backend`. The existing local
control API is marked `local_control`; a newly initialized service reports
`offline`.

This is only an ingestion boundary. No backend is implemented or started by
this change. It does not open `/dev/umts_ipc0`, `/dev/umts_ipc1`,
`/dev/umts_rfs0`, or any other modem interface. It does not perform modem
I/O, PIN/PUK operations, modem power control, or authentication exchanges.

The service and event bus are synchronous and not thread-safe. A future
backend must serialize calls into the service. Event publication can fail
when the bounded event queue is full; as with the existing evented model
setters, a state mutation may already have occurred when publication fails.
The backend must treat a nonzero return as an incomplete event-delivery
result and reconcile from a fresh snapshot rather than blindly retrying
individual identity fields.
