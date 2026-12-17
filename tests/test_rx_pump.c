#include <assert.h>
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "7ktel/rx_pump.h"

struct fake_link { int starts; int stops; };
static int fake_start(void *p) { ((struct fake_link *)p)->starts++; return 0; }
static int fake_stop(void *p) { ((struct fake_link *)p)->stops++; return 0; }

struct fake_reader {
    const uint8_t *data;
    size_t length;
    int result;
    int calls;
};
static ssize_t fake_read(void *p, uint8_t *buffer, size_t capacity)
{
    struct fake_reader *r = p;
    r->calls++;
    if (r->result) return r->result;
    if (!r->length) return 0;
    if (r->length > capacity) return -EMSGSIZE;
    memcpy(buffer, r->data, r->length);
    return (ssize_t)r->length;
}

int main(void)
{
    struct fake_link backend = {0};
    const struct ktel_link_ops ops = {.start=fake_start,.stop=fake_stop};
    const uint8_t frame[] = {0xF8,235,7,0,0x11,0x22,0x33};
    struct fake_reader reader = {frame,sizeof(frame),0,0};
    struct ktel_rx_pump_stats stats;
    struct ktel_link *link = ktel_link_create(&ops,&backend);
    struct ktel_router *router = ktel_router_create();
    struct ktel_sipc5_rx *rx;
    struct ktel_session *session;
    struct ktel_rx_pump *pump;
    struct ktel_route_message msg = {0};

    assert(link && router);
    rx = ktel_sipc5_rx_create(router);
    assert(rx);
    session = ktel_session_create(link,rx);
    assert(session);
    pump = ktel_rx_pump_create(session,fake_read,&reader);
    assert(pump);
    assert(ktel_rx_pump_once(pump,sizeof(frame)) == -ENETDOWN);
    assert(ktel_session_start(session) == 0);
    assert(ktel_rx_pump_once(pump,sizeof(frame)) == (int)sizeof(frame));
    assert(ktel_router_queued_messages(router,KTEL_ROUTE_FMT) == 1);
    assert(ktel_router_pop(router,KTEL_ROUTE_FMT,&msg) == 0);
    assert(msg.channel == 235 && msg.payload_len == 3);
    ktel_route_message_release(&msg);
    reader.result = -EAGAIN;
    assert(ktel_rx_pump_once(pump,sizeof(frame)) == -EAGAIN);
    reader.result = 0;
    reader.length = 0;
    assert(ktel_rx_pump_once(pump,sizeof(frame)) == -ENODATA);
    assert(ktel_rx_pump_get_stats(pump,&stats) == 0);
    assert(stats.read_calls == 4);
    assert(stats.bytes_read == sizeof(frame));
    assert(stats.read_errors == 1);
    assert(stats.end_of_stream == 1);
    assert(ktel_session_stop(session) == 0);
    ktel_rx_pump_destroy(pump);
    ktel_session_destroy(session);
    ktel_sipc5_rx_destroy(rx);
    ktel_router_destroy(router);
    ktel_link_destroy(link);
    puts("RX pump tests passed");
    return 0;
}
