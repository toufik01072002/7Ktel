#ifndef SEVENKTEL_TX_PUMP_H
#define SEVENKTEL_TX_PUMP_H

#include <stddef.h>
#include <stdint.h>
#include <sys/types.h>
#include "7ktel/sipc5.h"

#define KTEL_TX_PUMP_MAX_FRAME 65536U
#define KTEL_TX_PUMP_MAX_CALLS 1024U
#define KTEL_TX_PUMP_MAX_STREAM (KT_SIPC5_MAX_MESSAGE + 204U)

struct ktel_tx_pump;

/* >0 bytes accepted, 0 no progress, <0 negative errno-style error. */
typedef ssize_t (*ktel_tx_write_fn)(void *context, const uint8_t *data,
                                    size_t length);

struct ktel_tx_pump_stats {
    uint64_t frames_submitted;
    uint64_t bytes_submitted;
    uint64_t write_calls;
    uint64_t partial_writes;
    uint64_t write_errors;
};

struct ktel_tx_pump *ktel_tx_pump_create(ktel_tx_write_fn write_fn,
                                         void *context);
void ktel_tx_pump_destroy(struct ktel_tx_pump *pump);
/* Sends one already-encoded frame; no SIPC5 header is constructed here. */
int ktel_tx_pump_send(struct ktel_tx_pump *pump,
                      const uint8_t *frame, size_t length);
/* Sends a bounded encoded byte stream, including multiple SIPC5 fragments. */
int ktel_tx_pump_send_stream(struct ktel_tx_pump *pump,
                             const uint8_t *data, size_t length);
int ktel_tx_pump_get_stats(const struct ktel_tx_pump *pump,
                           struct ktel_tx_pump_stats *out);

#endif
