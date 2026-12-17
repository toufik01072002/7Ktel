#include "7ktel/dispatch.h"

#include <assert.h>
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

struct capture {
    unsigned int calls;
    uint8_t channel;
    size_t length;
    char payload[8];
};

static void capture_message(const struct ktel_route_message *message,
                            void *context)
{
    struct capture *capture = context;
    capture->calls++;
    capture->channel = message->channel;
    capture->length = message->payload_len;
    assert(message->payload_len <= sizeof(capture->payload));
    memcpy(capture->payload, message->payload, message->payload_len);
}

static void test_dispatch_registration_and_delivery(void)
{
    struct ktel_router *router = ktel_router_create();
    struct ktel_dispatcher *dispatcher;
    struct capture capture = {0};
    const uint8_t payload[] = {'S','I','M'};

    assert(router);
    dispatcher = ktel_dispatcher_create(router);
    assert(dispatcher);
    assert(ktel_router_push(router, 235, payload, sizeof(payload)) == 0);
    assert(ktel_dispatcher_dispatch_one(dispatcher, KTEL_ROUTE_FMT) == -ENXIO);
    assert(ktel_router_queued_messages(router, KTEL_ROUTE_FMT) == 1);
    assert(ktel_dispatcher_register(dispatcher, KTEL_ROUTE_FMT,
                                    capture_message, &capture) == 0);
    assert(ktel_dispatcher_is_registered(dispatcher, KTEL_ROUTE_FMT));
    assert(ktel_dispatcher_dispatch_one(dispatcher, KTEL_ROUTE_FMT) == 0);
    assert(capture.calls == 1 && capture.channel == 235);
    assert(capture.length == 3 && memcmp(capture.payload, "SIM", 3) == 0);
    assert(ktel_dispatcher_delivered(dispatcher, KTEL_ROUTE_FMT) == 1);
    assert(ktel_router_queued_messages(router, KTEL_ROUTE_FMT) == 0);
    assert(ktel_dispatcher_dispatch_one(dispatcher, KTEL_ROUTE_FMT) == -EAGAIN);
    assert(ktel_dispatcher_register(dispatcher, KTEL_ROUTE_FMT, NULL, NULL) == 0);
    assert(!ktel_dispatcher_is_registered(dispatcher, KTEL_ROUTE_FMT));
    ktel_dispatcher_destroy(dispatcher);
    ktel_router_destroy(router);
}

static void test_route_isolation(void)
{
    struct ktel_router *router = ktel_router_create();
    struct ktel_dispatcher *dispatcher;
    struct capture capture = {0};
    const uint8_t payload[] = {0x01,0x02};

    assert(router);
    dispatcher = ktel_dispatcher_create(router);
    assert(dispatcher);
    assert(ktel_router_push(router, 10, payload, sizeof(payload)) == 0);
    assert(ktel_dispatcher_register(dispatcher, KTEL_ROUTE_FMT,
                                    capture_message, &capture) == 0);
    assert(ktel_dispatcher_dispatch_one(dispatcher, KTEL_ROUTE_DATA) == -ENXIO);
    assert(ktel_router_queued_messages(router, KTEL_ROUTE_DATA) == 1);
    assert(capture.calls == 0);
    ktel_dispatcher_destroy(dispatcher);
    ktel_router_destroy(router);
}

int main(void)
{
    test_dispatch_registration_and_delivery();
    test_route_isolation();
    puts("7Ktel dispatcher tests: PASS");
    return 0;
}
