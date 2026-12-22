#ifndef SEVENKTEL_OFONO_BACKEND_H
#define SEVENKTEL_OFONO_BACKEND_H

#include "7ktel/sim.h"
#include "7ktel/data_state.h"

struct ktel_sim_service;
struct ktel_radio_snapshot;

struct ktel_ofono_backend {
    void *connection;
    char modem_path[128];
    long next_retry;
};

enum ktel_sim_status ktel_ofono_map_sim_status(
    int present, const char *pin_required, const char *imsi);

enum ktel_network_registration ktel_ofono_map_registration(const char *status);
enum ktel_radio_technology ktel_ofono_map_technology(const char *technology);

int ktel_ofono_backend_refresh(struct ktel_ofono_backend *backend,
                               struct ktel_sim_service *sim_service,
                               struct ktel_radio_snapshot *radio);
void ktel_ofono_backend_cleanup(struct ktel_ofono_backend *backend);

#endif
