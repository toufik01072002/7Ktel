#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include "7ktel/event.h"
struct ktel_event_bus { struct ktel_event events[KTEL_EVENT_QUEUE_CAPACITY]; size_t head; size_t count; size_t dropped; };
struct ktel_event_bus *ktel_event_bus_create(void){return calloc(1,sizeof(struct ktel_event_bus));}
void ktel_event_bus_destroy(struct ktel_event_bus *bus){if(bus){memset(bus,0,sizeof(*bus));free(bus);}}
int ktel_event_publish(struct ktel_event_bus *bus,const struct ktel_event *event){size_t tail;if(!bus||!event||event->type<KTEL_EVENT_SIM_STATUS||event->type>=KTEL_EVENT_TYPE_COUNT)return -EINVAL;if(bus->count==KTEL_EVENT_QUEUE_CAPACITY){++bus->dropped;return -ENOBUFS;}tail=(bus->head+bus->count)%KTEL_EVENT_QUEUE_CAPACITY;bus->events[tail]=*event;++bus->count;return 0;}
int ktel_event_next(struct ktel_event_bus *bus,struct ktel_event *event){if(!bus||!event)return -EINVAL;if(!bus->count)return -EAGAIN;*event=bus->events[bus->head];memset(&bus->events[bus->head],0,sizeof(bus->events[bus->head]));bus->head=(bus->head+1u)%KTEL_EVENT_QUEUE_CAPACITY;--bus->count;return 0;}
size_t ktel_event_queued(const struct ktel_event_bus *bus){return bus?bus->count:0;}
size_t ktel_event_dropped(const struct ktel_event_bus *bus){return bus?bus->dropped:0;}
const char *ktel_event_type_name(enum ktel_event_type type){switch(type){case KTEL_EVENT_SIM_STATUS:return "sim_status";case KTEL_EVENT_SIM_AUTHENTICATION:return "sim_authentication";case KTEL_EVENT_SIM_IDENTITY_CHANGED:return "sim_identity_changed";default:return "invalid";}}
