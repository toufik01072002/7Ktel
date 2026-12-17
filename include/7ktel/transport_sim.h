#ifndef KTEL_TRANSPORT_SIM_H
#define KTEL_TRANSPORT_SIM_H

#include <stddef.h>
#include <stdint.h>
#include "7ktel/transport.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct ktel_transport_sim ktel_transport_sim_t;

/* Creates an in-memory backend. Each queue has the supplied frame capacity. */
ktel_transport_result_t ktel_transport_sim_create(
    size_t queue_capacity,
    ktel_transport_sim_t **out_sim,
    ktel_transport_backend_t *out_backend);

/* Inject a synthetic modem-to-host frame into the RX queue. */
ktel_transport_result_t ktel_transport_sim_inject_rx(
    ktel_transport_sim_t *sim, const uint8_t *frame, size_t length);

/* Remove one host-to-modem frame from the TX queue for test inspection. */
ktel_transport_result_t ktel_transport_sim_take_tx(
    ktel_transport_sim_t *sim, uint8_t *buffer, size_t capacity,
    size_t *out_length);

/* Configure one-shot failures for deterministic error-path tests. */
void ktel_transport_sim_fail_next_start(ktel_transport_sim_t *sim);
void ktel_transport_sim_fail_next_send(ktel_transport_sim_t *sim);
void ktel_transport_sim_fail_next_receive(ktel_transport_sim_t *sim);

size_t ktel_transport_sim_tx_depth(const ktel_transport_sim_t *sim);
size_t ktel_transport_sim_rx_depth(const ktel_transport_sim_t *sim);

#ifdef __cplusplus
}
#endif

#endif
