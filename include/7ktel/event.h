#ifndef SEVENKTEL_EVENT_H
#define SEVENKTEL_EVENT_H
#include <stddef.h>
#include <stdint.h>
#include "7ktel/sim.h"
#define KTEL_EVENT_QUEUE_CAPACITY 32u
enum ktel_event_type { KTEL_EVENT_SIM_STATUS=0, KTEL_EVENT_SIM_AUTHENTICATION, KTEL_EVENT_SIM_IDENTITY_CHANGED, KTEL_EVENT_TYPE_COUNT };
struct ktel_event { enum ktel_event_type type; uint64_t sequence; enum ktel_sim_status sim_status; enum ktel_sim_authentication authentication; };
struct ktel_event_bus;
struct ktel_event_bus *ktel_event_bus_create(void);
void ktel_event_bus_destroy(struct ktel_event_bus *bus);
int ktel_event_publish(struct ktel_event_bus *bus,const struct ktel_event *event);
int ktel_event_next(struct ktel_event_bus *bus,struct ktel_event *event);
size_t ktel_event_queued(const struct ktel_event_bus *bus);
size_t ktel_event_dropped(const struct ktel_event_bus *bus);
const char *ktel_event_type_name(enum ktel_event_type type);
#endif
