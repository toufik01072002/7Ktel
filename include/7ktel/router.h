#ifndef SEVENKTEL_ROUTER_H
#define SEVENKTEL_ROUTER_H

#include <stddef.h>
#include <stdint.h>

#define KT_ROUTE_QUEUE_MAX_MESSAGES 64u
#define KT_ROUTE_QUEUE_MAX_BYTES (256u * 1024u)
#define KT_ROUTE_MAX_PAYLOAD (64u * 1024u)

enum ktel_route_class {
    KTEL_ROUTE_FMT = 0,
    KTEL_ROUTE_RFS,
    KTEL_ROUTE_DATA,
    KTEL_ROUTE_BOOT,
    KTEL_ROUTE_DUMP,
    KTEL_ROUTE_MISC,
    KTEL_ROUTE_CLASS_COUNT
};

struct ktel_route_message {
    enum ktel_route_class route;
    uint8_t channel;
    uint8_t *payload;
    size_t payload_len;
};

struct ktel_router;

/* Maps Eureka R24U SIPC5 channel ranges; reserved/invalid IDs return -1. */
int ktel_route_classify(uint8_t channel, enum ktel_route_class *out);

struct ktel_router *ktel_router_create(void);
void ktel_router_destroy(struct ktel_router *router);

/* Copies a message into its class queue; full queues return -ENOBUFS. */
int ktel_router_push(struct ktel_router *router, uint8_t channel,
                     const uint8_t *payload, size_t payload_len);

/* Transfers payload ownership to out; empty queues return -EAGAIN. */
int ktel_router_pop(struct ktel_router *router,
                    enum ktel_route_class route,
                    struct ktel_route_message *out);
void ktel_route_message_release(struct ktel_route_message *message);
size_t ktel_router_queued_messages(const struct ktel_router *router,
                                   enum ktel_route_class route);
size_t ktel_router_queued_bytes(const struct ktel_router *router,
                                enum ktel_route_class route);

#endif
