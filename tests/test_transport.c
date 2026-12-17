#include "7ktel/transport.h"
#include "7ktel/transport_sim.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static void test_lifecycle_and_binary_frames(void)
{
    ktel_transport_sim_t *sim = NULL;
    ktel_transport_backend_t backend;
    ktel_transport_t *transport = NULL;
    const uint8_t tx[] = {0x00, 0x01, 0x7e, 0xff, 0x00};
    uint8_t buffer[16] = {0};
    size_t length = 99;

    assert(ktel_transport_sim_create(2, &sim, &backend) == KTEL_TRANSPORT_OK);
    assert(ktel_transport_create(&backend, &transport) == KTEL_TRANSPORT_OK);
    assert(ktel_transport_get_state(transport) == KTEL_TRANSPORT_STATE_CREATED);
    assert(ktel_transport_send(transport, tx, sizeof(tx)) == KTEL_TRANSPORT_NOT_READY);
    assert(ktel_transport_receive(transport, buffer, sizeof(buffer), &length) == KTEL_TRANSPORT_NOT_READY);
    assert(length == 0);
    assert(ktel_transport_start(transport) == KTEL_TRANSPORT_OK);
    assert(ktel_transport_start(transport) == KTEL_TRANSPORT_OK);
    assert(ktel_transport_send(transport, tx, sizeof(tx)) == KTEL_TRANSPORT_OK);
    assert(ktel_transport_sim_tx_depth(sim) == 1);
    assert(ktel_transport_sim_take_tx(sim, buffer, sizeof(buffer), &length) == KTEL_TRANSPORT_OK);
    assert(length == sizeof(tx));
    assert(memcmp(buffer, tx, sizeof(tx)) == 0);

    assert(ktel_transport_sim_inject_rx(sim, tx, sizeof(tx)) == KTEL_TRANSPORT_OK);
    assert(ktel_transport_receive(transport, buffer, 2, &length) == KTEL_TRANSPORT_BUFFER_TOO_SMALL);
    assert(length == 0);
    assert(ktel_transport_sim_rx_depth(sim) == 1);
    assert(ktel_transport_receive(transport, buffer, sizeof(buffer), &length) == KTEL_TRANSPORT_OK);
    assert(length == sizeof(tx));
    assert(memcmp(buffer, tx, sizeof(tx)) == 0);
    assert(ktel_transport_receive(transport, buffer, sizeof(buffer), &length) == KTEL_TRANSPORT_AGAIN);
    assert(length == 0);

    ktel_transport_stop(transport);
    ktel_transport_stop(transport);
    assert(ktel_transport_get_state(transport) == KTEL_TRANSPORT_STATE_STOPPED);
    assert(ktel_transport_send(transport, tx, sizeof(tx)) == KTEL_TRANSPORT_NOT_READY);
    assert(ktel_transport_receive(transport, buffer, sizeof(buffer), &length) == KTEL_TRANSPORT_NOT_READY);
    ktel_transport_destroy(transport);
}

static void test_capacity_and_invalid_api(void)
{
    ktel_transport_sim_t *sim = NULL;
    ktel_transport_backend_t backend;
    ktel_transport_t *transport = NULL;
    const uint8_t frame[] = {1, 2, 3};
    uint8_t out[8];
    size_t length = 0;
    ktel_transport_backend_t bad;

    memset(&bad, 0, sizeof(bad));
    bad.api_version = KTEL_TRANSPORT_API_VERSION + 1;
    assert(ktel_transport_create(&bad, &transport) == KTEL_TRANSPORT_INVALID);
    assert(transport == NULL);
    assert(ktel_transport_sim_create(1, &sim, &backend) == KTEL_TRANSPORT_OK);
    assert(ktel_transport_create(&backend, &transport) == KTEL_TRANSPORT_OK);

    assert(ktel_transport_sim_inject_rx(sim, frame, sizeof(frame)) == KTEL_TRANSPORT_OK);
    assert(ktel_transport_sim_inject_rx(sim, frame, sizeof(frame)) == KTEL_TRANSPORT_AGAIN);
    assert(ktel_transport_start(transport) == KTEL_TRANSPORT_OK);
    assert(ktel_transport_send(transport, frame, sizeof(frame)) == KTEL_TRANSPORT_OK);
    assert(ktel_transport_send(transport, frame, sizeof(frame)) == KTEL_TRANSPORT_AGAIN);
    assert(ktel_transport_sim_tx_depth(sim) == 1);
    assert(ktel_transport_sim_take_tx(sim, out, sizeof(out), &length) == KTEL_TRANSPORT_OK);
    assert(length == sizeof(frame));
    assert(memcmp(out, frame, sizeof(frame)) == 0);

    assert(ktel_transport_send(transport, frame, 0) == KTEL_TRANSPORT_INVALID);
    assert(ktel_transport_send(transport, NULL, sizeof(frame)) == KTEL_TRANSPORT_INVALID);
    assert(ktel_transport_receive(transport, out, sizeof(out), NULL) == KTEL_TRANSPORT_INVALID);
    assert(ktel_transport_receive(transport, out, sizeof(out), &length) == KTEL_TRANSPORT_OK);
    assert(length == sizeof(frame));
    ktel_transport_destroy(transport);
}

static void test_backend_failures(void)
{
    ktel_transport_sim_t *sim = NULL;
    ktel_transport_backend_t backend;
    ktel_transport_t *transport = NULL;
    const uint8_t frame[] = {0xaa};
    uint8_t out[4];
    size_t length = 0;

    assert(ktel_transport_sim_create(2, &sim, &backend) == KTEL_TRANSPORT_OK);
    ktel_transport_sim_fail_next_start(sim);
    assert(ktel_transport_create(&backend, &transport) == KTEL_TRANSPORT_OK);
    assert(ktel_transport_start(transport) == KTEL_TRANSPORT_IO_ERROR);
    assert(ktel_transport_get_state(transport) == KTEL_TRANSPORT_STATE_FAILED);
    assert(ktel_transport_start(transport) == KTEL_TRANSPORT_NOT_READY);
    ktel_transport_stop(transport);
    assert(ktel_transport_get_state(transport) == KTEL_TRANSPORT_STATE_FAILED);
    ktel_transport_destroy(transport);

    assert(ktel_transport_sim_create(2, &sim, &backend) == KTEL_TRANSPORT_OK);
    assert(ktel_transport_create(&backend, &transport) == KTEL_TRANSPORT_OK);
    assert(ktel_transport_start(transport) == KTEL_TRANSPORT_OK);
    ktel_transport_sim_fail_next_send(sim);
    assert(ktel_transport_send(transport, frame, sizeof(frame)) == KTEL_TRANSPORT_IO_ERROR);
    ktel_transport_sim_fail_next_receive(sim);
    assert(ktel_transport_receive(transport, out, sizeof(out), &length) == KTEL_TRANSPORT_IO_ERROR);
    assert(length == 0);
    ktel_transport_destroy(transport);
}

static void test_result_strings(void)
{
    assert(strcmp(
        ktel_transport_result_string(KTEL_TRANSPORT_BUFFER_TOO_SMALL),
        "buffer-too-small"
    ) == 0);
}

int main(void)
{
    test_lifecycle_and_binary_frames();
    test_capacity_and_invalid_api();
    test_backend_failures();
    test_result_strings();
    puts("transport tests: ok");
    return 0;
}
