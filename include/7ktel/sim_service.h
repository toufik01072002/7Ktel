#ifndef SEVENKTEL_SIM_SERVICE_H
#define SEVENKTEL_SIM_SERVICE_H

#include "7ktel/sim.h"

struct ktel_event_bus;

enum ktel_sim_source {
    KTEL_SIM_SOURCE_OFFLINE = 0,
    KTEL_SIM_SOURCE_LOCAL_CONTROL,
    KTEL_SIM_SOURCE_BACKEND,
    KTEL_SIM_SOURCE_SYSFS
};

struct ktel_sim_snapshot {
    enum ktel_sim_status status;
    const char *iccid;
    const char *imsi;
    enum ktel_sim_authentication authentication;
};

/*
 * SIM service policy layer. It owns the SIM state and identity models but
 * borrows the event bus. It does not access modem hardware.
 */
struct ktel_sim_service {
    struct ktel_sim_state state;
    struct ktel_sim_identity identity;
    struct ktel_event_bus *events;
    enum ktel_sim_source source;
};

int ktel_sim_service_init(struct ktel_sim_service *service,
                          struct ktel_event_bus *events);
int ktel_sim_service_set_status(struct ktel_sim_service *service,
                                enum ktel_sim_status status);
int ktel_sim_service_set_iccid(struct ktel_sim_service *service,
                               const char *iccid);
int ktel_sim_service_set_imsi(struct ktel_sim_service *service,
                              const char *imsi);
int ktel_sim_service_set_authentication(
    struct ktel_sim_service *service,
    enum ktel_sim_authentication authentication);
const struct ktel_sim_state *ktel_sim_service_state(
    const struct ktel_sim_service *service);
const struct ktel_sim_identity *ktel_sim_service_identity(
    const struct ktel_sim_service *service);
void ktel_sim_service_backend_unavailable(struct ktel_sim_service *service);
/* A205W ds_detect: 1 means physically inserted; 0 means absent. */
int ktel_sim_service_apply_physical_detect(struct ktel_sim_service *service, int value);
int ktel_sim_service_apply_backend_snapshot(
    struct ktel_sim_service *service,
    const struct ktel_sim_snapshot *snapshot);
const char *ktel_sim_service_source(const struct ktel_sim_service *service);

#endif
