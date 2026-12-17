#include "7ktel/router.h"

#include <errno.h>
#include <stdlib.h>
#include <string.h>

struct queue_node {
    struct queue_node *next;
    uint8_t channel;
    uint8_t *payload;
    size_t payload_len;
};

struct route_queue {
    struct queue_node *head;
    struct queue_node *tail;
    size_t messages;
    size_t bytes;
};

struct ktel_router {
    struct route_queue queues[KTEL_ROUTE_CLASS_COUNT];
};

int ktel_route_classify(uint8_t channel, enum ktel_route_class *out)
{
    enum ktel_route_class route;

    if (!out || channel == 0 || channel == 5 || channel == 6 ||
        channel == 27 || channel == 255)
        return -EINVAL;

    if (channel >= 235 && channel <= 244)
        route = KTEL_ROUTE_FMT;
    else if (channel >= 245 && channel <= 254)
        route = KTEL_ROUTE_RFS;
    else if (channel >= 10 && channel <= 24)
        route = KTEL_ROUTE_DATA;
    else if (channel >= 215 && channel <= 224)
        route = KTEL_ROUTE_BOOT;
    else if (channel >= 225 && channel <= 234)
        route = KTEL_ROUTE_DUMP;
    else
        route = KTEL_ROUTE_MISC;

    *out = route;
    return 0;
}

struct ktel_router *ktel_router_create(void)
{
    return calloc(1, sizeof(struct ktel_router));
}

void ktel_route_message_release(struct ktel_route_message *message)
{
    if (!message)
        return;
    free(message->payload);
    memset(message, 0, sizeof(*message));
}

void ktel_router_destroy(struct ktel_router *router)
{
    size_t i;

    if (!router)
        return;
    for (i = 0; i < KTEL_ROUTE_CLASS_COUNT; ++i) {
        struct queue_node *node = router->queues[i].head;
        while (node) {
            struct queue_node *next = node->next;
            free(node->payload);
            free(node);
            node = next;
        }
    }
    free(router);
}

int ktel_router_push(struct ktel_router *router, uint8_t channel,
                     const uint8_t *payload, size_t payload_len)
{
    enum ktel_route_class route;
    struct route_queue *queue;
    struct queue_node *node;
    int ret;

    if (!router || (!payload && payload_len))
        return -EINVAL;
    if (payload_len > KT_ROUTE_MAX_PAYLOAD)
        return -EMSGSIZE;

    ret = ktel_route_classify(channel, &route);
    if (ret < 0)
        return ret;

    queue = &router->queues[route];
    if (queue->messages >= KT_ROUTE_QUEUE_MAX_MESSAGES ||
        payload_len > KT_ROUTE_QUEUE_MAX_BYTES - queue->bytes)
        return -ENOBUFS;

    node = calloc(1, sizeof(*node));
    if (!node)
        return -ENOMEM;
    if (payload_len) {
        node->payload = malloc(payload_len);
        if (!node->payload) {
            free(node);
            return -ENOMEM;
        }
        memcpy(node->payload, payload, payload_len);
    }

    node->channel = channel;
    node->payload_len = payload_len;
    if (queue->tail)
        queue->tail->next = node;
    else
        queue->head = node;
    queue->tail = node;
    queue->messages++;
    queue->bytes += payload_len;
    return 0;
}

int ktel_router_pop(struct ktel_router *router,
                    enum ktel_route_class route,
                    struct ktel_route_message *out)
{
    struct route_queue *queue;
    struct queue_node *node;

    if (!router || !out || route < 0 || route >= KTEL_ROUTE_CLASS_COUNT)
        return -EINVAL;
    queue = &router->queues[route];
    node = queue->head;
    if (!node)
        return -EAGAIN;

    queue->head = node->next;
    if (!queue->head)
        queue->tail = NULL;
    queue->messages--;
    queue->bytes -= node->payload_len;

    out->route = route;
    out->channel = node->channel;
    out->payload = node->payload;
    out->payload_len = node->payload_len;
    free(node);
    return 0;
}

size_t ktel_router_queued_messages(const struct ktel_router *router,
                                   enum ktel_route_class route)
{
    if (!router || route < 0 || route >= KTEL_ROUTE_CLASS_COUNT)
        return 0;
    return router->queues[route].messages;
}

size_t ktel_router_queued_bytes(const struct ktel_router *router,
                                enum ktel_route_class route)
{
    if (!router || route < 0 || route >= KTEL_ROUTE_CLASS_COUNT)
        return 0;
    return router->queues[route].bytes;
}
