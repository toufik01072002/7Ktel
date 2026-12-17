#include "7ktel/dispatch.h"

#include <errno.h>
#include <stdlib.h>
#include <string.h>

struct route_consumer {
    ktel_route_handler_fn handler;
    void *context;
    size_t delivered;
};

struct ktel_dispatcher {
    struct ktel_router *router;
    struct route_consumer consumers[KTEL_ROUTE_CLASS_COUNT];
};

static int valid_route(enum ktel_route_class route)
{
    return route >= 0 && route < KTEL_ROUTE_CLASS_COUNT;
}

struct ktel_dispatcher *ktel_dispatcher_create(struct ktel_router *router)
{
    struct ktel_dispatcher *dispatcher;
    if (!router)
        return NULL;
    dispatcher = calloc(1, sizeof(*dispatcher));
    if (dispatcher)
        dispatcher->router = router;
    return dispatcher;
}

void ktel_dispatcher_destroy(struct ktel_dispatcher *dispatcher)
{
    free(dispatcher);
}

int ktel_dispatcher_register(struct ktel_dispatcher *dispatcher,
                             enum ktel_route_class route,
                             ktel_route_handler_fn handler, void *context)
{
    if (!dispatcher || !valid_route(route))
        return -EINVAL;
    dispatcher->consumers[route].handler = handler;
    dispatcher->consumers[route].context = handler ? context : NULL;
    return 0;
}

int ktel_dispatcher_dispatch_one(struct ktel_dispatcher *dispatcher,
                                 enum ktel_route_class route)
{
    struct ktel_route_message message = {0};
    struct route_consumer *consumer;
    int ret;

    if (!dispatcher || !valid_route(route))
        return -EINVAL;
    consumer = &dispatcher->consumers[route];
    if (!consumer->handler)
        return -ENXIO;
    ret = ktel_router_pop(dispatcher->router, route, &message);
    if (ret < 0)
        return ret;
    consumer->handler(&message, consumer->context);
    consumer->delivered++;
    ktel_route_message_release(&message);
    return 0;
}

int ktel_dispatcher_is_registered(const struct ktel_dispatcher *dispatcher,
                                  enum ktel_route_class route)
{
    if (!dispatcher || !valid_route(route))
        return 0;
    return dispatcher->consumers[route].handler != NULL;
}

size_t ktel_dispatcher_delivered(const struct ktel_dispatcher *dispatcher,
                                 enum ktel_route_class route)
{
    if (!dispatcher || !valid_route(route))
        return 0;
    return dispatcher->consumers[route].delivered;
}
