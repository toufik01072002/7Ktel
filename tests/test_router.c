#include "7ktel/router.h"

#include <assert.h>
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static void test_channel_ranges(void)
{
    enum ktel_route_class route;

    assert(ktel_route_classify(235, &route) == 0 && route == KTEL_ROUTE_FMT);
    assert(ktel_route_classify(244, &route) == 0 && route == KTEL_ROUTE_FMT);
    assert(ktel_route_classify(245, &route) == 0 && route == KTEL_ROUTE_RFS);
    assert(ktel_route_classify(254, &route) == 0 && route == KTEL_ROUTE_RFS);
    assert(ktel_route_classify(10, &route) == 0 && route == KTEL_ROUTE_DATA);
    assert(ktel_route_classify(24, &route) == 0 && route == KTEL_ROUTE_DATA);
    assert(ktel_route_classify(215, &route) == 0 && route == KTEL_ROUTE_BOOT);
    assert(ktel_route_classify(224, &route) == 0 && route == KTEL_ROUTE_BOOT);
    assert(ktel_route_classify(225, &route) == 0 && route == KTEL_ROUTE_DUMP);
    assert(ktel_route_classify(234, &route) == 0 && route == KTEL_ROUTE_DUMP);
    assert(ktel_route_classify(1, &route) == 0 && route == KTEL_ROUTE_MISC);
    assert(ktel_route_classify(30, &route) == 0 && route == KTEL_ROUTE_MISC);
    assert(ktel_route_classify(0, &route) == -EINVAL);
    assert(ktel_route_classify(5, &route) == -EINVAL);
    assert(ktel_route_classify(6, &route) == -EINVAL);
    assert(ktel_route_classify(27, &route) == -EINVAL);
    assert(ktel_route_classify(255, &route) == -EINVAL);
}

static void test_queue_isolation_and_fifo(void)
{
    struct ktel_router *router = ktel_router_create();
    struct ktel_route_message message = {0};
    const uint8_t fmt[] = { 'F', 'M', 'T' };
    const uint8_t rfs[] = { 'R', 'F', 'S' };
    const uint8_t data[] = { 'I', 'P' };

    assert(router);
    assert(ktel_router_push(router, 235, fmt, sizeof(fmt)) == 0);
    assert(ktel_router_push(router, 245, rfs, sizeof(rfs)) == 0);
    assert(ktel_router_push(router, 10, data, sizeof(data)) == 0);
    assert(ktel_router_queued_messages(router, KTEL_ROUTE_FMT) == 1);
    assert(ktel_router_queued_messages(router, KTEL_ROUTE_RFS) == 1);
    assert(ktel_router_queued_messages(router, KTEL_ROUTE_DATA) == 1);

    assert(ktel_router_pop(router, KTEL_ROUTE_RFS, &message) == 0);
    assert(message.channel == 245 && message.payload_len == 3);
    assert(memcmp(message.payload, "RFS", 3) == 0);
    ktel_route_message_release(&message);

    assert(ktel_router_pop(router, KTEL_ROUTE_FMT, &message) == 0);
    assert(message.channel == 235 && memcmp(message.payload, "FMT", 3) == 0);
    ktel_route_message_release(&message);

    assert(ktel_router_pop(router, KTEL_ROUTE_DATA, &message) == 0);
    assert(message.channel == 10 && memcmp(message.payload, "IP", 2) == 0);
    ktel_route_message_release(&message);
    assert(ktel_router_pop(router, KTEL_ROUTE_DATA, &message) == -EAGAIN);
    ktel_router_destroy(router);
}

static void test_full_queue_does_not_overwrite(void)
{
    struct ktel_router *router = ktel_router_create();
    struct ktel_route_message message = {0};
    uint8_t payload = 0x5a;
    unsigned int i;

    assert(router);
    for (i = 0; i < KTEL_ROUTE_QUEUE_MAX_MESSAGES; ++i)
        assert(ktel_router_push(router, 235, &payload, 1) == 0);
    assert(ktel_router_push(router, 235, &payload, 1) == -ENOBUFS);
    assert(ktel_router_queued_messages(router, KTEL_ROUTE_FMT) ==
           KTEL_ROUTE_QUEUE_MAX_MESSAGES);
    assert(ktel_router_pop(router, KTEL_ROUTE_FMT, &message) == 0);
    assert(message.payload_len == 1 && message.payload[0] == payload);
    ktel_route_message_release(&message);
    assert(ktel_router_push(router, 235, &payload, 1) == 0);
    ktel_router_destroy(router);
}

static void test_byte_limit_and_bad_input(void)
{
    struct ktel_router *router = ktel_router_create();
    uint8_t payload[KT_ROUTE_MAX_PAYLOAD];
    assert(router);
    memset(payload, 0xa5, sizeof(payload));
    assert(ktel_router_push(router, 235, payload, sizeof(payload)) == 0);
    assert(ktel_router_push(router, 236, payload, sizeof(payload)) == 0);
    assert(ktel_router_push(router, 237, payload, sizeof(payload)) == 0);
    assert(ktel_router_push(router, 238, payload, sizeof(payload)) == 0);
    assert(ktel_router_push(router, 239, payload, sizeof(payload)) == -ENOBUFS);
    assert(ktel_router_push(router, 235, NULL, 1) == -EINVAL);
    assert(ktel_router_push(router, 235, payload, sizeof(payload) + 1u) == -EMSGSIZE);
    assert(ktel_router_push(router, 0, payload, 1) == -EINVAL);
    assert(ktel_router_queued_bytes(router, KTEL_ROUTE_FMT) ==
           KT_ROUTE_QUEUE_MAX_BYTES);
    ktel_router_destroy(router);
}

int main(void)
{
    test_channel_ranges();
    test_queue_isolation_and_fifo();
    test_full_queue_does_not_overwrite();
    test_byte_limit_and_bad_input();
    puts("7Ktel router tests: PASS");
    return 0;
}
