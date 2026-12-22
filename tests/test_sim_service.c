#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include "7ktel/sim_service.h"
#include "7ktel/event.h"

int main(void)
{
    struct ktel_event_bus *events = ktel_event_bus_create();
    struct ktel_sim_service service;
    struct ktel_event event;

    assert(events != NULL);
    assert(ktel_sim_service_init(&service, events) == 0);
    assert(strcmp(ktel_sim_service_source(&service), "offline") == 0);
    assert(ktel_sim_service_set_iccid(&service, "1234567890123456789") == -EACCES);
    assert(ktel_sim_service_set_status(&service, KTEL_SIM_READY) == 0);
    assert(strcmp(ktel_sim_service_source(&service), "local_control") == 0);
    assert(ktel_sim_service_state(&service)->status == KTEL_SIM_READY);
    assert(ktel_sim_service_set_iccid(&service, "1234567890123456789") == 0);
    assert(ktel_sim_service_set_imsi(&service, "12345678901234") == 0);
    assert(ktel_sim_service_set_authentication(
        &service, KTEL_SIM_AUTH_AUTHENTICATED) == 0);
    assert(ktel_sim_identity_has_iccid(
        ktel_sim_service_identity(&service)));
    assert(ktel_sim_identity_has_imsi(
        ktel_sim_service_identity(&service)));
    assert(ktel_sim_service_set_status(&service, KTEL_SIM_ABSENT) == 0);
    assert(!ktel_sim_identity_has_iccid(
        ktel_sim_service_identity(&service)));
    assert(!ktel_sim_identity_has_imsi(
        ktel_sim_service_identity(&service)));
    assert(ktel_sim_service_identity(&service)->authentication ==
           KTEL_SIM_AUTH_UNKNOWN);

    /* READY, ICCID, IMSI, auth, ABSENT and identity clear are evented. */
    assert(ktel_event_queued(events) == 6u);
    while (ktel_event_next(events, &event) == 0)
        ;
    assert(ktel_sim_service_set_status(&service, KTEL_SIM_UNKNOWN) == 0);
    assert(ktel_sim_service_set_imsi(&service, "12345678901234") == -EACCES);

    {
        struct ktel_sim_snapshot snapshot = {
            KTEL_SIM_READY,
            "1234567890123456789",
            "12345678901234",
            KTEL_SIM_AUTH_AUTHENTICATED
        };
        assert(ktel_sim_service_apply_backend_snapshot(&service,
                                                       &snapshot) == 0);
        assert(strcmp(ktel_sim_service_source(&service), "backend") == 0);
        assert(ktel_sim_service_state(&service)->status == KTEL_SIM_READY);
        assert(ktel_sim_identity_has_iccid(
            ktel_sim_service_identity(&service)));
        assert(ktel_sim_identity_has_imsi(
            ktel_sim_service_identity(&service)));

        snapshot.status = KTEL_SIM_ABSENT;
        snapshot.iccid = NULL;
        snapshot.imsi = NULL;
        snapshot.authentication = KTEL_SIM_AUTH_UNKNOWN;
        assert(ktel_sim_service_apply_backend_snapshot(&service,
                                                       &snapshot) == 0);
        assert(strcmp(ktel_sim_service_source(&service), "backend") == 0);
        assert(!ktel_sim_identity_has_iccid(
            ktel_sim_service_identity(&service)));

        snapshot.status = KTEL_SIM_NOT_READY;
        snapshot.iccid = "1234567890123456789";
        assert(ktel_sim_service_apply_backend_snapshot(&service,
                                                       &snapshot) == -EINVAL);
        assert(ktel_sim_service_state(&service)->status == KTEL_SIM_ABSENT);

        assert(ktel_sim_service_apply_physical_detect(&service, 1) == 0);
        assert(ktel_sim_service_state(&service)->status == KTEL_SIM_NOT_READY);
        assert(strcmp(ktel_sim_service_source(&service), "sysfs") == 0);
        assert(ktel_sim_service_apply_physical_detect(&service, 0) == 0);
        assert(ktel_sim_service_state(&service)->status == KTEL_SIM_ABSENT);
        assert(ktel_sim_service_apply_physical_detect(&service, 2) == -EINVAL);
        ktel_sim_service_backend_unavailable(&service);
        assert(strcmp(ktel_sim_service_source(&service), "offline") == 0);
        assert(ktel_sim_service_state(&service)->status == KTEL_SIM_UNKNOWN);
        assert(!ktel_sim_identity_has_imsi(
            ktel_sim_service_identity(&service)));
    }

    ktel_event_bus_destroy(events);
    puts("SIM service tests passed");
    return 0;
}
