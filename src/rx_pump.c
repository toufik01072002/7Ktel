#include "7ktel/rx_pump.h"
#include <errno.h>
#include <limits.h>
#include <stdlib.h>

struct ktel_rx_pump {
    struct ktel_session *session;
    ktel_rx_read_fn read_fn;
    void *context;
    struct ktel_rx_pump_stats stats;
};

struct ktel_rx_pump *ktel_rx_pump_create(struct ktel_session *session,
                                         ktel_rx_read_fn read_fn,
                                         void *context)
{
    struct ktel_rx_pump *pump;
    if (!session || !read_fn) return NULL;
    pump = calloc(1, sizeof(*pump));
    if (!pump) return NULL;
    pump->session = session;
    pump->read_fn = read_fn;
    pump->context = context;
    return pump;
}

void ktel_rx_pump_destroy(struct ktel_rx_pump *pump)
{
    free(pump);
}

int ktel_rx_pump_once(struct ktel_rx_pump *pump, size_t capacity)
{
    uint8_t buffer[KTEL_RX_PUMP_MAX_READ];
    ssize_t n;
    int rc;

    if (!pump || capacity == 0 || capacity > sizeof(buffer)) return -EINVAL;
    if (pump->stats.read_calls == UINT64_MAX) return -EOVERFLOW;
    pump->stats.read_calls++;
    n = pump->read_fn(pump->context, buffer, capacity);
    if (n == 0) {
        if (pump->stats.end_of_stream == UINT64_MAX) return -EOVERFLOW;
        pump->stats.end_of_stream++;
        return -ENODATA;
    }
    if (n < 0) {
        if (pump->stats.read_errors != UINT64_MAX) pump->stats.read_errors++;
        return n < INT_MIN ? -EIO : (int)n;
    }
    if ((size_t)n > capacity) {
        if (pump->stats.read_errors != UINT64_MAX) pump->stats.read_errors++;
        return -EOVERFLOW;
    }
    if ((uint64_t)n > UINT64_MAX - pump->stats.bytes_read) return -EOVERFLOW;
    pump->stats.bytes_read += (uint64_t)n;
    rc = ktel_session_feed(pump->session, buffer, (size_t)n);
    if (rc < 0) {
        if (pump->stats.feed_errors != UINT64_MAX) pump->stats.feed_errors++;
        return rc;
    }
    return rc;
}

int ktel_rx_pump_get_stats(const struct ktel_rx_pump *pump,
                           struct ktel_rx_pump_stats *out)
{
    if (!pump || !out) return -EINVAL;
    *out = pump->stats;
    return 0;
}
