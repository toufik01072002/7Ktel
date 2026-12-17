#ifndef SEVENKTEL_LINK_H
#define SEVENKTEL_LINK_H

#include <stdint.h>

enum ktel_link_state {
    KTEL_LINK_DOWN = 0,
    KTEL_LINK_STARTING,
    KTEL_LINK_UP,
    KTEL_LINK_STOPPING,
    KTEL_LINK_FAILED
};

/*
 * Transport adapter contract. Implementations own their private resources.
 * This layer deliberately knows no device paths, ioctls, or transport format.
 */
struct ktel_link_ops {
    int (*start)(void *context);
    int (*stop)(void *context);
};

struct ktel_link;

struct ktel_link_stats {
    uint64_t starts;
    uint64_t stops;
    uint64_t start_failures;
    uint64_t stop_failures;
};

struct ktel_link *ktel_link_create(const struct ktel_link_ops *ops,
                                   void *context);
void ktel_link_destroy(struct ktel_link *link);
int ktel_link_start(struct ktel_link *link);
int ktel_link_stop(struct ktel_link *link);
enum ktel_link_state ktel_link_get_state(const struct ktel_link *link);
const char *ktel_link_state_name(enum ktel_link_state state);
int ktel_link_get_stats(const struct ktel_link *link,
                        struct ktel_link_stats *out);

#endif
