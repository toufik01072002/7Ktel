#include "7ktel/transport.h"

#include <stdlib.h>

struct ktel_transport {
    ktel_transport_backend_t backend;
    ktel_transport_state_t state;
};

ktel_transport_result_t ktel_transport_create(
    const ktel_transport_backend_t *backend,
    ktel_transport_t **out_transport)
{
    ktel_transport_t *transport;

    if (out_transport == NULL)
        return KTEL_TRANSPORT_INVALID;
    *out_transport = NULL;

    if (backend == NULL || backend->api_version != KTEL_TRANSPORT_API_VERSION ||
        backend->start == NULL || backend->stop == NULL ||
        backend->write_frame == NULL || backend->read_frame == NULL ||
        backend->destroy == NULL)
        return KTEL_TRANSPORT_INVALID;

    transport = calloc(1, sizeof(*transport));
    if (transport == NULL)
        return KTEL_TRANSPORT_NO_MEMORY;

    transport->backend = *backend;
    transport->state = KTEL_TRANSPORT_STATE_CREATED;
    *out_transport = transport;
    return KTEL_TRANSPORT_OK;
}

ktel_transport_result_t ktel_transport_start(ktel_transport_t *transport)
{
    ktel_transport_result_t result;

    if (transport == NULL)
        return KTEL_TRANSPORT_INVALID;
    if (transport->state == KTEL_TRANSPORT_STATE_STARTED)
        return KTEL_TRANSPORT_OK;
    if (transport->state != KTEL_TRANSPORT_STATE_CREATED)
        return KTEL_TRANSPORT_NOT_READY;

    result = transport->backend.start(transport->backend.context);
    transport->state = result == KTEL_TRANSPORT_OK
        ? KTEL_TRANSPORT_STATE_STARTED : KTEL_TRANSPORT_STATE_FAILED;
    return result;
}

void ktel_transport_stop(ktel_transport_t *transport)
{
    if (transport == NULL)
        return;
    if (transport->state == KTEL_TRANSPORT_STATE_STARTED) {
        transport->backend.stop(transport->backend.context);
        transport->state = KTEL_TRANSPORT_STATE_STOPPED;
    } else if (transport->state == KTEL_TRANSPORT_STATE_CREATED) {
        transport->state = KTEL_TRANSPORT_STATE_STOPPED;
    }
}

void ktel_transport_destroy(ktel_transport_t *transport)
{
    if (transport == NULL)
        return;
    ktel_transport_stop(transport);
    transport->backend.destroy(transport->backend.context);
    free(transport);
}

ktel_transport_result_t ktel_transport_send(
    ktel_transport_t *transport, const uint8_t *frame, size_t length)
{
    if (transport == NULL || frame == NULL || length == 0)
        return KTEL_TRANSPORT_INVALID;
    if (transport->state != KTEL_TRANSPORT_STATE_STARTED)
        return KTEL_TRANSPORT_NOT_READY;
    return transport->backend.write_frame(
        transport->backend.context, frame, length);
}

ktel_transport_result_t ktel_transport_receive(
    ktel_transport_t *transport, uint8_t *buffer, size_t capacity,
    size_t *out_length)
{
    if (out_length == NULL)
        return KTEL_TRANSPORT_INVALID;
    *out_length = 0;
    if (transport == NULL || buffer == NULL || capacity == 0)
        return KTEL_TRANSPORT_INVALID;
    if (transport->state != KTEL_TRANSPORT_STATE_STARTED)
        return KTEL_TRANSPORT_NOT_READY;
    return transport->backend.read_frame(
        transport->backend.context, buffer, capacity, out_length);
}

ktel_transport_state_t ktel_transport_get_state(
    const ktel_transport_t *transport)
{
    return transport == NULL ? KTEL_TRANSPORT_STATE_FAILED : transport->state;
}

const char *ktel_transport_result_string(ktel_transport_result_t result)
{
    switch (result) {
    case KTEL_TRANSPORT_OK: return "ok";
    case KTEL_TRANSPORT_AGAIN: return "again";
    case KTEL_TRANSPORT_TIMEOUT: return "timeout";
    case KTEL_TRANSPORT_INVALID: return "invalid";
    case KTEL_TRANSPORT_NOT_READY: return "not-ready";
    case KTEL_TRANSPORT_CLOSED: return "closed";
    case KTEL_TRANSPORT_IO_ERROR: return "io-error";
    case KTEL_TRANSPORT_NO_MEMORY: return "no-memory";
    case KTEL_TRANSPORT_BUFFER_TOO_SMALL: return "buffer-too-small";
    default: return "unknown";
    }
}
