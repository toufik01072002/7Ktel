#include <assert.h>
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include "7ktel/sipc5_rx.h"

int main(void)
{
    struct ktel_router *router = ktel_router_create();
    struct ktel_sipc5_rx *rx;
    struct ktel_sipc5_rx_stats stats;
    struct ktel_route_message msg = {0};
    const uint8_t frame[] = {0xF8, 235, 3, 0, 0x11, 0x22, 0x33};

    assert(router != NULL);
    rx = ktel_sipc5_rx_create(router);
    assert(rx != NULL);

    assert(ktel_sipc5_rx_feed(rx, frame, 2) == 2);
    assert(ktel_router_queued_messages(router, KTEL_ROUTE_FMT) == 0);
    assert(ktel_sipc5_rx_feed(rx, frame + 2, sizeof(frame) - 2) ==
           (int)(sizeof(frame) - 2));
    assert(ktel_router_queued_messages(router, KTEL_ROUTE_FMT) == 1);
    assert(ktel_router_pop(router, KTEL_ROUTE_FMT, &msg) == 0);
    assert(msg.channel == 235);
    assert(msg.payload_len == 3);
    assert(msg.payload[0] == 0x11 && msg.payload[2] == 0x33);
    ktel_route_message_release(&msg);

    assert(ktel_sipc5_rx_get_stats(rx, &stats) == 0);
    assert(stats.bytes_in == sizeof(frame));
    assert(stats.messages_decoded == 1);
    assert(stats.messages_routed == 1);
    assert(stats.decode_errors == 0);
    assert(stats.route_errors == 0);

    {
        const uint8_t invalid[] = {0x00, 0x00, 0x00, 0x00};
        assert(ktel_sipc5_rx_feed(rx, invalid, sizeof(invalid)) == -EPROTO);
    }
    assert(ktel_sipc5_rx_get_stats(rx, &stats) == 0);
    assert(stats.decode_errors == 1);

    ktel_sipc5_rx_destroy(rx);
    ktel_router_destroy(router);
    puts("SIPC5 RX tests passed");
    return 0;
}
