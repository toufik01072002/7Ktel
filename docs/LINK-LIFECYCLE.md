# Transport link lifecycle

The `ktel_link` component defines a small lifecycle state machine for a
future transport adapter:

`down -> starting -> up -> stopping -> down`

A failed start or stop leaves the link in `failed`. A failed link may be
passed to the adapter's stop callback for cleanup; successful cleanup returns
it to `down`. Duplicate start/stop requests and invalid transitions are
rejected.

The adapter supplies only start/stop callbacks and an opaque context pointer.
The lifecycle manager does not know device paths, file descriptors, ioctls,
SIPC5 framing, or SBD shared-memory details. No adapter is included in this
change, and no hardware is accessed.

Destroying the manager does not implicitly call the adapter. The owner must
explicitly stop and clean up a started adapter before destroying the manager.
Calls are synchronous and must be serialized by the owner.
