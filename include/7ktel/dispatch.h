#ifndef SEVENKTEL_DISPATCH_H
#define SEVENKTEL_DISPATCH_H

#include <stddef.h>
#include "7ktel/router.h"

typedef void (*ktel_route_handler_fn)(
    const struct ktel_route_message *message, void *context);

struct ktel_dispatcher;

struct ktel_dispatcher *ktel_dispatcher_create(struct ktel_router *router);
void ktel_dispatcher_destroy(struct ktel_dispatcher *dispatcher);

/* Register one consumer for a route. A NULL handler unregisters it. */
int ktel_dispatcher_register(struct ktel_dispatcher *dispatcher,
                             enum ktel_route_class route,
                             ktel_route_handler_fn handler, void *context);

/* Dispatches one queued message. -ENXIO means no consumer is registered. */
int ktel_dispatcher_dispatch_one(struct ktel_dispatcher *dispatcher,
                                 enum ktel_route_class route);
int ktel_dispatcher_is_registered(const struct ktel_dispatcher *dispatcher,
                                  enum ktel_route_class route);
size_t ktel_dispatcher_delivered(const struct ktel_dispatcher *dispatcher,
                                 enum ktel_route_class route);

#endif
