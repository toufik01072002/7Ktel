#ifndef SEVENKTEL_RX_PUMP_H
#define SEVENKTEL_RX_PUMP_H

#include <stddef.h>
#include <stdint.h>
#include <sys/types.h>
#include "7ktel/session.h"

#define KTEL_RX_PUMP_MAX_READ 4096U

struct ktel_rx_pump;

/*
 * Adapter callback contract:
 *   > 0: number of bytes copied into buffer
 *   = 0: end of stream
 *   < 0: negative errno-style error
 * The callback is supplied by the owner; this module performs no I/O.
 */
typedef ssize_t (*ktel_rx_read_fn)(void *context, uint8_t *buffer,
                                   size_t capacity);

struct ktel_rx_pump_stats {
    uint64_t read_calls;
    uint64_t bytes_read;
    uint64_t end_of_stream;
    uint64_t read_errors;
    uint64_t feed_errors;
};

struct ktel_rx_pump *ktel_rx_pump_create(struct ktel_session *session,
                                         ktel_rx_read_fn read_fn,
                                         void *context);
void ktel_rx_pump_destroy(struct ktel_rx_pump *pump);
int ktel_rx_pump_once(struct ktel_rx_pump *pump, size_t capacity);
int ktel_rx_pump_get_stats(const struct ktel_rx_pump *pump,
                           struct ktel_rx_pump_stats *out);

#endif
