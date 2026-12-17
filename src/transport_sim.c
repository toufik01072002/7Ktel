#include "7ktel/transport_sim.h"

#include <stdlib.h>
#include <string.h>

struct sim_frame {
    uint8_t *data;
    size_t length;
};

struct frame_queue {
    struct sim_frame *frames;
    size_t capacity;
    size_t head;
    size_t count;
};

struct ktel_transport_sim {
    struct frame_queue tx;
    struct frame_queue rx;
    int started;
    int fail_start;
    int fail_send;
    int fail_receive;
};

static void queue_clear(struct frame_queue *queue)
{
    size_t i;
    for (i = 0; i < queue->capacity; ++i)
        free(queue->frames[i].data);
    free(queue->frames);
    memset(queue, 0, sizeof(*queue));
}

static ktel_transport_result_t queue_init(
    struct frame_queue *queue, size_t capacity)
{
    if (capacity == 0 || capacity > SIZE_MAX / sizeof(*queue->frames))
        return KTEL_TRANSPORT_INVALID;
    queue->frames = calloc(capacity, sizeof(*queue->frames));
    if (queue->frames == NULL)
        return KTEL_TRANSPORT_NO_MEMORY;
    queue->capacity = capacity;
    return KTEL_TRANSPORT_OK;
}

static ktel_transport_result_t queue_push(
    struct frame_queue *queue, const uint8_t *data, size_t length)
{
    size_t tail;
    uint8_t *copy;

    if (data == NULL || length == 0)
        return KTEL_TRANSPORT_INVALID;
    if (queue->count == queue->capacity)
        return KTEL_TRANSPORT_AGAIN;
    copy = malloc(length);
    if (copy == NULL)
        return KTEL_TRANSPORT_NO_MEMORY;
    memcpy(copy, data, length);
    tail = (queue->head + queue->count) % queue->capacity;
    queue->frames[tail].data = copy;
    queue->frames[tail].length = length;
    queue->count++;
    return KTEL_TRANSPORT_OK;
}

static ktel_transport_result_t queue_pop(
    struct frame_queue *queue, uint8_t *buffer, size_t capacity,
    size_t *out_length)
{
    struct sim_frame *frame;

    *out_length = 0;
    if (queue->count == 0)
        return KTEL_TRANSPORT_AGAIN;
    frame = &queue->frames[queue->head];
    if (capacity < frame->length)
        return KTEL_TRANSPORT_BUFFER_TOO_SMALL;
    memcpy(buffer, frame->data, frame->length);
    *out_length = frame->length;
    free(frame->data);
    frame->data = NULL;
    frame->length = 0;
    queue->head = (queue->head + 1) % queue->capacity;
    queue->count--;
    return KTEL_TRANSPORT_OK;
}

static ktel_transport_result_t sim_start(void *context)
{
    ktel_transport_sim_t *sim = context;
    if (sim->fail_start) {
        sim->fail_start = 0;
        return KTEL_TRANSPORT_IO_ERROR;
    }
    sim->started = 1;
    return KTEL_TRANSPORT_OK;
}

static void sim_stop(void *context)
{
    ((ktel_transport_sim_t *)context)->started = 0;
}

static ktel_transport_result_t sim_write(
    void *context, const uint8_t *data, size_t length)
{
    ktel_transport_sim_t *sim = context;
    if (!sim->started)
        return KTEL_TRANSPORT_CLOSED;
    if (sim->fail_send) {
        sim->fail_send = 0;
        return KTEL_TRANSPORT_IO_ERROR;
    }
    return queue_push(&sim->tx, data, length);
}

static ktel_transport_result_t sim_read(
    void *context, uint8_t *buffer, size_t capacity, size_t *out_length)
{
    ktel_transport_sim_t *sim = context;
    if (!sim->started)
        return KTEL_TRANSPORT_CLOSED;
    if (sim->fail_receive) {
        sim->fail_receive = 0;
        *out_length = 0;
        return KTEL_TRANSPORT_IO_ERROR;
    }
    return queue_pop(&sim->rx, buffer, capacity, out_length);
}

static void sim_destroy(void *context)
{
    ktel_transport_sim_t *sim = context;
    if (sim == NULL)
        return;
    queue_clear(&sim->tx);
    queue_clear(&sim->rx);
    free(sim);
}

ktel_transport_result_t ktel_transport_sim_create(
    size_t queue_capacity, ktel_transport_sim_t **out_sim,
    ktel_transport_backend_t *out_backend)
{
    ktel_transport_sim_t *sim;
    ktel_transport_result_t result;

    if (out_sim == NULL || out_backend == NULL || queue_capacity == 0)
        return KTEL_TRANSPORT_INVALID;
    *out_sim = NULL;
    memset(out_backend, 0, sizeof(*out_backend));

    sim = calloc(1, sizeof(*sim));
    if (sim == NULL)
        return KTEL_TRANSPORT_NO_MEMORY;
    result = queue_init(&sim->tx, queue_capacity);
    if (result != KTEL_TRANSPORT_OK) {
        free(sim);
        return result;
    }
    result = queue_init(&sim->rx, queue_capacity);
    if (result != KTEL_TRANSPORT_OK) {
        queue_clear(&sim->tx);
        free(sim);
        return result;
    }

    out_backend->api_version = KTEL_TRANSPORT_API_VERSION;
    out_backend->context = sim;
    out_backend->start = sim_start;
    out_backend->stop = sim_stop;
    out_backend->write_frame = sim_write;
    out_backend->read_frame = sim_read;
    out_backend->destroy = sim_destroy;
    *out_sim = sim;
    return KTEL_TRANSPORT_OK;
}

ktel_transport_result_t ktel_transport_sim_inject_rx(
    ktel_transport_sim_t *sim, const uint8_t *frame, size_t length)
{
    if (sim == NULL)
        return KTEL_TRANSPORT_INVALID;
    return queue_push(&sim->rx, frame, length);
}

ktel_transport_result_t ktel_transport_sim_take_tx(
    ktel_transport_sim_t *sim, uint8_t *buffer, size_t capacity,
    size_t *out_length)
{
    if (out_length == NULL)
        return KTEL_TRANSPORT_INVALID;
    *out_length = 0;
    if (sim == NULL || buffer == NULL || capacity == 0)
        return KTEL_TRANSPORT_INVALID;
    return queue_pop(&sim->tx, buffer, capacity, out_length);
}

void ktel_transport_sim_fail_next_start(ktel_transport_sim_t *sim)
{
    if (sim != NULL) sim->fail_start = 1;
}

void ktel_transport_sim_fail_next_send(ktel_transport_sim_t *sim)
{
    if (sim != NULL) sim->fail_send = 1;
}

void ktel_transport_sim_fail_next_receive(ktel_transport_sim_t *sim)
{
    if (sim != NULL) sim->fail_receive = 1;
}

size_t ktel_transport_sim_tx_depth(const ktel_transport_sim_t *sim)
{
    return sim == NULL ? 0 : sim->tx.count;
}

size_t ktel_transport_sim_rx_depth(const ktel_transport_sim_t *sim)
{
    return sim == NULL ? 0 : sim->rx.count;
}
