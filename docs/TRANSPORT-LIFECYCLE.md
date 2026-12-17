# Transport Core lifecycle contract v1

## State transitions
- CREATED -> STARTED when backend start() succeeds.
- CREATED -> FAILED when backend start() fails.
- CREATED -> STOPPED when stopped before starting.
- STARTED -> STOPPED when backend stop() completes.
- STOPPED and FAILED are terminal in API v1.

A failed instance cannot be restarted. Destroy it and create a fresh backend
instance for another attempt.

## Backend start failure
The backend start() callback owns rollback of partial startup. If it acquires
resources and then returns an error, it must release every resource acquired
during that attempt before returning. The wrapper changes its state to FAILED
and does not call backend stop() for a failed start. stop() is reserved for a
successfully started backend.

## Destruction
After successful creation, backend.context ownership transfers to the wrapper.
ktel_transport_destroy():
1. Calls backend stop() only when state is STARTED.
2. Calls backend destroy() exactly once in CREATED, STARTED, STOPPED, or FAILED.
3. Releases the wrapper allocation.

The backend destroy() callback must be safe when startup never succeeded. It
releases all context-owned memory and any resources remaining after start()
rollback. The caller must ensure no operation is in flight before destruction.

## Error and retry policy
A failed start is terminal: do not retry, send, or receive on that wrapper.
Destroy it and create a fresh backend context. Send/receive errors do not
automatically change lifecycle state in v1; recovery remains the daemon's
responsibility until a future API revision defines fault/reconnect transitions.

## Scope
This is userspace resource ownership only. It does not specify modem power
sequencing, SBD shared-memory synchronization, cache maintenance, interrupts,
or device-node behavior.
