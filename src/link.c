#include "7ktel/link.h"

#include <errno.h>
#include <stdlib.h>

struct ktel_link {
    struct ktel_link_ops ops;
    void *context;
    enum ktel_link_state state;
    struct ktel_link_stats stats;
};

struct ktel_link *ktel_link_create(const struct ktel_link_ops *ops,
                                   void *context)
{
    struct ktel_link *link;

    if (!ops || !ops->start || !ops->stop)
        return NULL;
    link = calloc(1, sizeof(*link));
    if (!link)
        return NULL;
    link->ops = *ops;
    link->context = context;
    link->state = KTEL_LINK_DOWN;
    return link;
}

void ktel_link_destroy(struct ktel_link *link)
{
    if (!link)
        return;
    /* Never invoke backend code implicitly during destruction. */
    free(link);
}

int ktel_link_start(struct ktel_link *link)
{
    int rc;

    if (!link)
        return -EINVAL;
    if (link->state == KTEL_LINK_UP)
        return -EALREADY;
    if (link->state != KTEL_LINK_DOWN)
        return -EBUSY;

    link->state = KTEL_LINK_STARTING;
    rc = link->ops.start(link->context);
    if (rc != 0) {
        link->state = KTEL_LINK_FAILED;
        link->stats.start_failures++;
        return rc < 0 ? rc : -EIO;
    }
    link->state = KTEL_LINK_UP;
    link->stats.starts++;
    return 0;
}

int ktel_link_stop(struct ktel_link *link)
{
    int rc;

    if (!link)
        return -EINVAL;
    if (link->state == KTEL_LINK_DOWN)
        return -EALREADY;
    if (link->state != KTEL_LINK_UP &&
        link->state != KTEL_LINK_FAILED)
        return -EBUSY;

    link->state = KTEL_LINK_STOPPING;
    rc = link->ops.stop(link->context);
    if (rc != 0) {
        link->state = KTEL_LINK_FAILED;
        link->stats.stop_failures++;
        return rc < 0 ? rc : -EIO;
    }
    link->state = KTEL_LINK_DOWN;
    link->stats.stops++;
    return 0;
}

enum ktel_link_state ktel_link_get_state(const struct ktel_link *link)
{
    return link ? link->state : KTEL_LINK_FAILED;
}

const char *ktel_link_state_name(enum ktel_link_state state)
{
    switch (state) {
    case KTEL_LINK_DOWN: return "down";
    case KTEL_LINK_STARTING: return "starting";
    case KTEL_LINK_UP: return "up";
    case KTEL_LINK_STOPPING: return "stopping";
    case KTEL_LINK_FAILED: return "failed";
    default: return "invalid";
    }
}

int ktel_link_get_stats(const struct ktel_link *link,
                        struct ktel_link_stats *out)
{
    if (!link || !out)
        return -EINVAL;
    *out = link->stats;
    return 0;
}
