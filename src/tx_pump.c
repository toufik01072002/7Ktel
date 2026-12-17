#include "7ktel/tx_pump.h"
#include <errno.h>
#include <limits.h>
#include <stdlib.h>

struct ktel_tx_pump {
    ktel_tx_write_fn write_fn;
    void *context;
    struct ktel_tx_pump_stats stats;
};

struct ktel_tx_pump *ktel_tx_pump_create(ktel_tx_write_fn write_fn,
                                         void *context)
{
    struct ktel_tx_pump *pump;
    if (!write_fn) return NULL;
    pump = calloc(1, sizeof(*pump));
    if (!pump) return NULL;
    pump->write_fn = write_fn;
    pump->context = context;
    return pump;
}

void ktel_tx_pump_destroy(struct ktel_tx_pump *pump)
{
    free(pump);
}

static int tx_pump_send_limit(struct ktel_tx_pump *pump,
                              const uint8_t *frame, size_t length,
                              size_t maximum)
{
    size_t offset = 0;
    unsigned int calls = 0;

    if (!pump || !frame || length == 0) return -EINVAL;
    if (length > maximum) return -EMSGSIZE;
    if (pump->stats.frames_submitted == UINT64_MAX ||
        (uint64_t)length > UINT64_MAX - pump->stats.bytes_submitted)
        return -EOVERFLOW;

    while (offset < length) {
        ssize_t n;
        size_t remaining = length - offset;
        if (calls++ >= KTEL_TX_PUMP_MAX_CALLS) return -ELOOP;
        if (pump->stats.write_calls == UINT64_MAX) return -EOVERFLOW;
        pump->stats.write_calls++;
        n = pump->write_fn(pump->context, frame + offset, remaining);
        if (n < 0) {
            if (pump->stats.write_errors != UINT64_MAX)
                pump->stats.write_errors++;
            return n < INT_MIN ? -EIO : (int)n;
        }
        if (n == 0) {
            if (pump->stats.write_errors != UINT64_MAX)
                pump->stats.write_errors++;
            return -EPIPE;
        }
        if ((size_t)n > remaining) {
            if (pump->stats.write_errors != UINT64_MAX)
                pump->stats.write_errors++;
            return -EOVERFLOW;
        }
        if ((size_t)n < remaining && pump->stats.partial_writes != UINT64_MAX)
            pump->stats.partial_writes++;
        offset += (size_t)n;
    }

    pump->stats.frames_submitted++;
    pump->stats.bytes_submitted += (uint64_t)length;
    return (int)length;
}

int ktel_tx_pump_send(struct ktel_tx_pump *pump,
                      const uint8_t *frame, size_t length)
{
    return tx_pump_send_limit(pump, frame, length, KTEL_TX_PUMP_MAX_FRAME);
}

int ktel_tx_pump_send_stream(struct ktel_tx_pump *pump,
                             const uint8_t *data, size_t length)
{
    return tx_pump_send_limit(pump, data, length, KTEL_TX_PUMP_MAX_STREAM);
}

int ktel_tx_pump_get_stats(const struct ktel_tx_pump *pump,
                           struct ktel_tx_pump_stats *out)
{
    if (!pump || !out) return -EINVAL;
    *out = pump->stats;
    return 0;
}
