#ifndef KTEL_TRANSPORT_H
#define KTEL_TRANSPORT_H

/*
 * 7Ktel Transport Core API v1.
 *
 * This API moves opaque byte frames between the daemon and a transport
 * backend. It deliberately knows nothing about SIPC5 fields, SBD descriptors,
 * shared-memory layout, device nodes, or modem commands.
 *
 * No function in this interface opens or discovers a device.
 */

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define KTEL_TRANSPORT_API_VERSION 1u

typedef struct ktel_transport ktel_transport_t;

typedef enum {
    KTEL_TRANSPORT_OK = 0,
    KTEL_TRANSPORT_AGAIN,
    KTEL_TRANSPORT_TIMEOUT,
    KTEL_TRANSPORT_INVALID,
    KTEL_TRANSPORT_NOT_READY,
    KTEL_TRANSPORT_CLOSED,
    KTEL_TRANSPORT_IO_ERROR,
    KTEL_TRANSPORT_NO_MEMORY,
    KTEL_TRANSPORT_BUFFER_TOO_SMALL
} ktel_transport_result_t;

typedef enum {
    KTEL_TRANSPORT_STATE_CREATED = 0,
    KTEL_TRANSPORT_STATE_STARTED,
    KTEL_TRANSPORT_STATE_STOPPED,
    KTEL_TRANSPORT_STATE_FAILED
} ktel_transport_state_t;

/*
 * Concurrency contract:
 * - A transport instance has one owning execution context.
 * - All calls involving the same instance must be serialized by that owner.
 * - Concurrent calls, including send/receive versus stop/destroy, are not
 *   supported. The caller must ensure no call is in flight before destroy.
 * - Backend callbacks are invoked synchronously and must not re-enter the
 *   public API on the same transport instance.
 * - This API does not create threads or provide internal locking.
 *
 * Backend contract:
 * - start/stop must be safe to call according to the state rules in the API
 *   document.
 * - write_frame consumes/copies the bytes before returning KTEL_TRANSPORT_OK.
 * - read_frame writes at most capacity bytes and sets *out_length.
 * - read_frame returns AGAIN when no complete frame is available.
 * - read_frame returns BUFFER_TOO_SMALL without consuming the pending frame.
 * - backend implementations must not retain caller-owned buffers.
 *
 * This vtable is for the daemon/backend boundary. Feature modules should use
 * the public ktel_transport_* functions, not call backend methods directly.
 */
typedef struct {
    uint32_t api_version;
    void *context;
    ktel_transport_result_t (*start)(void *context);
    void (*stop)(void *context);
    ktel_transport_result_t (*write_frame)(
        void *context, const uint8_t *data, size_t length);
    ktel_transport_result_t (*read_frame)(
        void *context, uint8_t *buffer, size_t capacity, size_t *out_length);
    void (*destroy)(void *context);
} ktel_transport_backend_t;

/* Create a transport wrapper around a caller-owned backend descriptor.
 * On success, ownership of backend.context transfers to the wrapper and its
 * destroy callback is invoked by ktel_transport_destroy().
 */
ktel_transport_result_t ktel_transport_create(
    const ktel_transport_backend_t *backend,
    ktel_transport_t **out_transport);

ktel_transport_result_t ktel_transport_start(ktel_transport_t *transport);
void ktel_transport_stop(ktel_transport_t *transport);
void ktel_transport_destroy(ktel_transport_t *transport);

ktel_transport_result_t ktel_transport_send(
    ktel_transport_t *transport, const uint8_t *frame, size_t length);

ktel_transport_result_t ktel_transport_receive(
    ktel_transport_t *transport,
    uint8_t *buffer,
    size_t capacity,
    size_t *out_length);

ktel_transport_state_t ktel_transport_get_state(
    const ktel_transport_t *transport);

const char *ktel_transport_result_string(ktel_transport_result_t result);

#ifdef __cplusplus
}
#endif

#endif /* KTEL_TRANSPORT_H */
