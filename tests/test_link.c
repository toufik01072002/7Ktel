#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include "7ktel/link.h"

struct fake_backend {
    int start_result;
    int stop_result;
    unsigned int starts;
    unsigned int stops;
};

static int fake_start(void *context)
{
    struct fake_backend *b = context;
    b->starts++;
    return b->start_result;
}

static int fake_stop(void *context)
{
    struct fake_backend *b = context;
    b->stops++;
    return b->stop_result;
}

int main(void)
{
    struct fake_backend backend = {0};
    struct ktel_link_ops ops = {fake_start, fake_stop};
    struct ktel_link_stats stats;
    struct ktel_link *link = ktel_link_create(&ops, &backend);

    assert(link != NULL);
    assert(ktel_link_get_state(link) == KTEL_LINK_DOWN);
    assert(ktel_link_start(link) == 0);
    assert(ktel_link_get_state(link) == KTEL_LINK_UP);
    assert(ktel_link_start(link) == -EALREADY);
    assert(ktel_link_stop(link) == 0);
    assert(ktel_link_get_state(link) == KTEL_LINK_DOWN);
    assert(backend.starts == 1 && backend.stops == 1);

    backend.start_result = -EIO;
    assert(ktel_link_start(link) == -EIO);
    assert(ktel_link_get_state(link) == KTEL_LINK_FAILED);
    assert(ktel_link_stop(link) == 0);
    assert(ktel_link_get_state(link) == KTEL_LINK_DOWN);

    assert(ktel_link_get_stats(link, &stats) == 0);
    assert(stats.starts == 1 && stats.stops == 2);
    assert(stats.start_failures == 1 && stats.stop_failures == 0);
    assert(ktel_link_start(NULL) == -EINVAL);

    ktel_link_destroy(link);
    puts("link lifecycle tests passed");
    return 0;
}
