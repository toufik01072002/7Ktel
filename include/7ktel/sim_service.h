#ifndef SEVENKTEL_SIM_SERVICE_H
#define SEVENKTEL_SIM_SERVICE_H

#include "7ktel/sim.h"

struct ktel_event_bus;

/*
 * SIM service policy layer. It owns the SIM state and identity models but
 * borrows the event bus. It does not access modem hardware.
 */
struct ktel_sim_service {
    struct ktel_sim_state state;
    struct ktel_sim_identity identity;
    struct ktel_event_bus *events;
    int locally_controlled;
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
const char *ktel_sim_service_source(const struct ktel_sim_service *service);

#endif
