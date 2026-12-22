#include "7ktel/dispatch.h"
#include "7ktel/radio_sipc.h"
#include "7ktel/sipc5.h"
#include "7ktel/sipc5_rx.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static void radio_handler(const struct ktel_route_message *message,
                          void *context)
{
    struct ktel_radio_snapshot *snapshot = context;
    assert(message != NULL);
    assert(message->route == KTEL_ROUTE_FMT);
    assert(ktel_radio_sipc_decode_fmt(message->payload,
                                      message->payload_len,
                                      snapshot) >= 0);
}

static size_t make_fmt(uint8_t command, const uint8_t *payload,
                       size_t payload_len, uint8_t *out, size_t capacity)
{
    uint8_t fmt[64] = {0};
    size_t fmt_len = 7u + payload_len;
    size_t wire_len = 0;

    assert(fmt_len <= sizeof(fmt));
    fmt[0] = (uint8_t)(fmt_len & 0xffu);
    fmt[1] = (uint8_t)(fmt_len >> 8);
    fmt[4] = 0x08;
    fmt[5] = command;
    if (payload_len)
        memcpy(fmt + 7, payload, payload_len);
    assert(ktel_sipc5_encode_frame(235, fmt, fmt_len, 0,
                                   out, capacity, &wire_len) == 0);
    return wire_len;
}

int main(void)
{
    struct ktel_router *router = ktel_router_create();
    struct ktel_dispatcher *dispatcher;
    struct ktel_sipc5_rx *rx;
    struct ktel_sipc5_rx_stats stats;
    struct ktel_radio_snapshot snapshot = {0};
    uint8_t registration[11] = {0};
    uint8_t serving[11] = {0};
    uint8_t stream[128];
    size_t first_len;
    size_t second_len;
    size_t total_len;

    assert(router != NULL);
    dispatcher = ktel_dispatcher_create(router);
    assert(dispatcher != NULL);
    rx = ktel_sipc5_rx_create(router);
    assert(rx != NULL);
    assert(ktel_dispatcher_register(dispatcher, KTEL_ROUTE_FMT,
                                    radio_handler, &snapshot) == 0);

    registration[0] = 0x04; /* UMTS */
    registration[2] = 0x02; /* registered at home */
    serving[3] = '3';
    serving[4] = '1';
    serving[5] = '0';
    serving[6] = '2';
    serving[7] = '6';
    serving[8] = '0';

    first_len = make_fmt(0x05, registration, sizeof(registration),
                         stream, sizeof(stream));
    second_len = make_fmt(0x03, serving, sizeof(serving),
                          stream + first_len, sizeof(stream) - first_len);
    total_len = first_len + second_len;

    /* Exercise stream reassembly when the first SIPC5 header is split. */
    assert(ktel_sipc5_rx_feed(rx, stream, 3) == 3);
    assert(ktel_router_queued_messages(router, KTEL_ROUTE_FMT) == 0);
    assert(ktel_sipc5_rx_feed(rx, stream + 3, total_len - 3) ==
           (int)(total_len - 3));
    assert(ktel_router_queued_messages(router, KTEL_ROUTE_FMT) == 2);

    assert(ktel_dispatcher_dispatch_one(dispatcher, KTEL_ROUTE_FMT) == 0);
    assert(snapshot.registration_valid);
    assert(snapshot.registration == KTEL_REG_REGISTERED);
    assert(snapshot.technology_valid);
    assert(snapshot.technology == KTEL_RAT_UMTS);
    assert(ktel_dispatcher_dispatch_one(dispatcher, KTEL_ROUTE_FMT) == 0);
    assert(snapshot.plmn_valid);
    assert(strcmp(snapshot.plmn, "310260") == 0);
    assert(snapshot.sequence == 2);
    assert(ktel_dispatcher_delivered(dispatcher, KTEL_ROUTE_FMT) == 2);

    assert(ktel_sipc5_rx_get_stats(rx, &stats) == 0);
    assert(stats.bytes_in == total_len);
    assert(stats.messages_decoded == 2);
    assert(stats.messages_routed == 2);
    assert(stats.decode_errors == 0);
    assert(stats.route_errors == 0);

    ktel_sipc5_rx_destroy(rx);
    ktel_dispatcher_destroy(dispatcher);
    ktel_router_destroy(router);
    puts("SIPC5-to-radio fragmented pipeline tests: PASS");
    return 0;
}
