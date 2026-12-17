#ifndef SEVENKTEL_SIPC5_RX_H
#define SEVENKTEL_SIPC5_RX_H

#include <stddef.h>
#include <stdint.h>
#include "7ktel/router.h"

struct ktel_sipc5_rx;

struct ktel_sipc5_rx_stats {
    uint64_t bytes_in;
    uint64_t messages_decoded;
    uint64_t messages_routed;
    uint64_t decode_errors;
    uint64_t route_errors;
};

/* Pure userspace receive pipeline. It accepts bytes supplied by its caller. */
struct ktel_sipc5_rx *ktel_sipc5_rx_create(struct ktel_router *router);
void ktel_sipc5_rx_destroy(struct ktel_sipc5_rx *rx);
void ktel_sipc5_rx_reset(struct ktel_sipc5_rx *rx);
int ktel_sipc5_rx_feed(struct ktel_sipc5_rx *rx,
                       const uint8_t *data, size_t len);
int ktel_sipc5_rx_get_stats(const struct ktel_sipc5_rx *rx,
                            struct ktel_sipc5_rx_stats *out);

#endif
