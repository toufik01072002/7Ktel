#include <errno.h>
#include <stddef.h>
#include "7ktel/sim_service.h"
#include "7ktel/event.h"

int ktel_sim_service_init(struct ktel_sim_service *service,
                          struct ktel_event_bus *events)
{
    if (!service || !events)
        return -EINVAL;
    ktel_sim_state_init(&service->state);
    ktel_sim_identity_init(&service->identity);
    service->events = events;
    service->source = KTEL_SIM_SOURCE_OFFLINE;
    return 0;
}

int ktel_sim_service_set_status(struct ktel_sim_service *service,
                                enum ktel_sim_status status)
{
    int rc;
    if (!service || !service->events)
        return -EINVAL;
    rc = ktel_sim_state_set_evented(&service->state, status,
                                    service->events);
    if (rc != 0)
        return rc;
    service->source = KTEL_SIM_SOURCE_LOCAL_CONTROL;
    if (status != KTEL_SIM_READY)
        return ktel_sim_identity_clear_evented(&service->identity,
                                               service->events);
    return 0;
}

static int require_ready(const struct ktel_sim_service *service)
{
    if (!service || !service->events)
        return -EINVAL;
    if (service->state.status != KTEL_SIM_READY)
        return -EACCES;
    return 0;
}

int ktel_sim_service_set_iccid(struct ktel_sim_service *service,
                               const char *iccid)
{
    int rc = require_ready(service);
    if (rc != 0)
        return rc;
    return ktel_sim_identity_set_iccid_evented(&service->identity, iccid,
                                               service->events);
}

int ktel_sim_service_set_imsi(struct ktel_sim_service *service,
                              const char *imsi)
{
    int rc = require_ready(service);
    if (rc != 0)
        return rc;
    return ktel_sim_identity_set_imsi_evented(&service->identity, imsi,
                                              service->events);
}

int ktel_sim_service_set_authentication(
    struct ktel_sim_service *service,
    enum ktel_sim_authentication authentication)
{
    int rc = require_ready(service);
    if (rc != 0)
        return rc;
    return ktel_sim_identity_set_authentication_evented(
        &service->identity, authentication, service->events);
}

const struct ktel_sim_state *ktel_sim_service_state(
    const struct ktel_sim_service *service)
{
    return service ? &service->state : NULL;
}

const struct ktel_sim_identity *ktel_sim_service_identity(
    const struct ktel_sim_service *service)
{
    return service ? &service->identity : NULL;
}

int ktel_sim_service_apply_physical_detect(struct ktel_sim_service *service,
                                                    int value)
{
    enum ktel_sim_status status;
    int rc;

    if (!service || !service->events || (value != 0 && value != 1))
        return -EINVAL;

    /* On the SM-A205W, the user's live observation confirmed value 1
     * while the SIM was physically inserted. Presence is not readiness:
     * the card remains NOT_READY until a real SIM application backend exists.
     */
    status = value == 1 ? KTEL_SIM_NOT_READY : KTEL_SIM_ABSENT;
    rc = ktel_sim_state_set_evented(&service->state, status, service->events);
    if (rc != 0)
        return rc;
    rc = ktel_sim_identity_clear_evented(&service->identity, service->events);
    if (rc != 0)
        return rc;
    service->source = KTEL_SIM_SOURCE_SYSFS;
    return 0;
}

void ktel_sim_service_backend_unavailable(struct ktel_sim_service *service)
{
    if (!service || !service->events)
        return;
    (void)ktel_sim_state_set_evented(&service->state, KTEL_SIM_UNKNOWN,
                                     service->events);
    (void)ktel_sim_identity_clear_evented(&service->identity, service->events);
    service->source = KTEL_SIM_SOURCE_OFFLINE;
}

int ktel_sim_service_apply_backend_snapshot(
    struct ktel_sim_service *service,
    const struct ktel_sim_snapshot *snapshot)
{
    int rc;

    if (!service || !service->events || !snapshot)
        return -EINVAL;
    if (snapshot->status < KTEL_SIM_UNKNOWN ||
        snapshot->status >= KTEL_SIM_STATUS_COUNT)
        return -EINVAL;
    if (snapshot->status == KTEL_SIM_READY) {
        if (snapshot->authentication < KTEL_SIM_AUTH_UNKNOWN ||
            snapshot->authentication >= KTEL_SIM_AUTH_COUNT)
            return -EINVAL;
    } else if ((snapshot->iccid && snapshot->iccid[0] != '\0') ||
               (snapshot->imsi && snapshot->imsi[0] != '\0') ||
               snapshot->authentication != KTEL_SIM_AUTH_UNKNOWN) {
        return -EINVAL;
    }

    rc = ktel_sim_state_set_evented(&service->state, snapshot->status,
                                    service->events);
    if (rc != 0)
        return rc;

    rc = ktel_sim_identity_clear_evented(&service->identity, service->events);
    if (rc != 0)
        return rc;

    if (snapshot->status == KTEL_SIM_READY) {
        if (snapshot->iccid && snapshot->iccid[0] != '\0') {
            rc = ktel_sim_identity_set_iccid_evented(
                &service->identity, snapshot->iccid, service->events);
            if (rc != 0)
                return rc;
        }
        if (snapshot->imsi && snapshot->imsi[0] != '\0') {
            rc = ktel_sim_identity_set_imsi_evented(
                &service->identity, snapshot->imsi, service->events);
            if (rc != 0)
                return rc;
        }
        rc = ktel_sim_identity_set_authentication_evented(
            &service->identity, snapshot->authentication, service->events);
        if (rc != 0)
            return rc;
    }

    service->source = KTEL_SIM_SOURCE_BACKEND;
    return 0;
}

const char *ktel_sim_service_source(const struct ktel_sim_service *service)
{
    if (!service || !service->events)
        return "unavailable";
    switch (service->source) {
    case KTEL_SIM_SOURCE_OFFLINE:
        return "offline";
    case KTEL_SIM_SOURCE_LOCAL_CONTROL:
        return "local_control";
    case KTEL_SIM_SOURCE_BACKEND:
        return "backend";
    case KTEL_SIM_SOURCE_SYSFS:
        return "sysfs";
    default:
        return "unavailable";
    }
}
