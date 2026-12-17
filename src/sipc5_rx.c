#include "7ktel/sipc5_rx.h"

#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include "7ktel/sipc5.h"

struct ktel_sipc5_rx {
    struct ktel_router *router;
    struct ktel_sipc5_decoder *decoder;
    struct ktel_sipc5_rx_stats stats;
};

static int route_message(uint8_t channel, const uint8_t *payload,
                         size_t payload_len, void *userdata)
{
    struct ktel_sipc5_rx *rx = userdata;
    int rc;

    rx->stats.messages_decoded++;
    rc = ktel_router_push(rx->router, channel, payload, payload_len);
    if (rc < 0) {
        rx->stats.route_errors++;
        return rc;
    }
    rx->stats.messages_routed++;
    return 0;
}

struct ktel_sipc5_rx *ktel_sipc5_rx_create(struct ktel_router *router)
{
    struct ktel_sipc5_rx *rx;

    if (!router)
        return NULL;
    rx = calloc(1, sizeof(*rx));
    if (!rx)
        return NULL;
    rx->decoder = ktel_sipc5_decoder_create();
    if (!rx->decoder) {
        free(rx);
        return NULL;
    }
    rx->router = router;
    return rx;
}

void ktel_sipc5_rx_destroy(struct ktel_sipc5_rx *rx)
{
    if (!rx)
        return;
    ktel_sipc5_decoder_destroy(rx->decoder);
    free(rx);
}

void ktel_sipc5_rx_reset(struct ktel_sipc5_rx *rx)
{
    if (!rx)
        return;
    ktel_sipc5_decoder_reset(rx->decoder);
}

int ktel_sipc5_rx_feed(struct ktel_sipc5_rx *rx,
                       const uint8_t *data, size_t len)
{
    int rc;

    if (!rx || (!data && len))
        return -EINVAL;
    if (len > UINT64_MAX - rx->stats.bytes_in)
        return -EOVERFLOW;
    rx->stats.bytes_in += len;
    rc = ktel_sipc5_decoder_feed(rx->decoder, data, len,
                                 route_message, rx);
    if (rc < 0)
        rx->stats.decode_errors++;
    return rc;
}

int ktel_sipc5_rx_get_stats(const struct ktel_sipc5_rx *rx,
                            struct ktel_sipc5_rx_stats *out)
{
    if (!rx || !out)
        return -EINVAL;
    *out = rx->stats;
    return 0;
}
