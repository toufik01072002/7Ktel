#ifndef KTEL_TRANSPORT_H
#define KTEL_TRANSPORT_H
/*
 * 7Ktel Transport Core API v1. Opaque byte frames only: no SIPC5 fields,
 * SBD descriptors, shared-memory layout, device nodes, or modem commands.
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
 KTEL_TRANSPORT_OK = 0, KTEL_TRANSPORT_AGAIN, KTEL_TRANSPORT_TIMEOUT,
 KTEL_TRANSPORT_INVALID, KTEL_TRANSPORT_NOT_READY, KTEL_TRANSPORT_CLOSED,
 KTEL_TRANSPORT_IO_ERROR, KTEL_TRANSPORT_NO_MEMORY,
 KTEL_TRANSPORT_BUFFER_TOO_SMALL
} ktel_transport_result_t;
typedef enum {
 KTEL_TRANSPORT_STATE_CREATED = 0, KTEL_TRANSPORT_STATE_STARTED,
 KTEL_TRANSPORT_STATE_STOPPED, KTEL_TRANSPORT_STATE_FAILED
} ktel_transport_state_t;
/*
 * Concurrency: one owning execution context per instance; all calls on that
 * instance are serialized. No concurrent send/receive/stop/destroy. Backend
 * callbacks are synchronous and must not re-enter this API. No internal locks.
 *
 * Lifecycle: start either succeeds with all resources acquired, or rolls back
 * every resource acquired during that attempt before returning an error.
 * Failed start is terminal; start cannot be retried. stop is called only after
 * successful start. destroy releases backend context in every state and is
 * invoked exactly once by ktel_transport_destroy().
 *
 * Backend: write_frame copies/consumes bytes before returning OK. read_frame
 * writes at most capacity and sets out_length; AGAIN means no complete frame;
 * BUFFER_TOO_SMALL leaves the pending frame unconsumed. Do not retain caller
 * buffers. Feature modules use public functions, not backend methods.
 */
typedef struct {
 uint32_t api_version;
 void *context;
 ktel_transport_result_t (*start)(void *context);
 void (*stop)(void *context);
 ktel_transport_result_t (*write_frame)(void *context,const uint8_t *data,size_t length);
 ktel_transport_result_t (*read_frame)(void *context,uint8_t *buffer,size_t capacity,size_t *out_length);
 void (*destroy)(void *context);
} ktel_transport_backend_t;
/* On success ownership of backend.context transfers to wrapper. */
ktel_transport_result_t ktel_transport_create(const ktel_transport_backend_t *backend,ktel_transport_t **out_transport);
ktel_transport_result_t ktel_transport_start(ktel_transport_t *transport);
void ktel_transport_stop(ktel_transport_t *transport);
void ktel_transport_destroy(ktel_transport_t *transport);
ktel_transport_result_t ktel_transport_send(ktel_transport_t *transport,const uint8_t *frame,size_t length);
ktel_transport_result_t ktel_transport_receive(ktel_transport_t *transport,uint8_t *buffer,size_t capacity,size_t *out_length);
ktel_transport_state_t ktel_transport_get_state(const ktel_transport_t *transport);
const char *ktel_transport_result_string(ktel_transport_result_t result);
#ifdef __cplusplus
}
#endif
#endif
