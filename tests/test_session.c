#include <assert.h>
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "7ktel/session.h"

struct fake_link { int starts; int stops; int start_result; int stop_result; };
struct fake_writer { uint8_t data[64]; size_t length; int calls; };
struct large_writer { uint8_t *data; size_t capacity; size_t length; int calls; };

static int fake_start(void *p) { struct fake_link *f=p; f->starts++; return f->start_result; }
static int fake_stop(void *p) { struct fake_link *f=p; f->stops++; return f->stop_result; }
static ssize_t fake_write(void *p, const uint8_t *data, size_t length)
{
    struct fake_writer *w=p;
    if (length > sizeof(w->data)) return -EMSGSIZE;
    memcpy(w->data, data, length);
    w->length=length;
    w->calls++;
    return (ssize_t)length;
}


static ssize_t large_write(void *p, const uint8_t *data, size_t length)
{
    struct large_writer *w=p;
    if (length > w->capacity - w->length) return -ENOSPC;
    memcpy(w->data + w->length, data, length);
    w->length += length;
    w->calls++;
    return (ssize_t)length;
}

int main(void)
{
    struct fake_link fake = {0};
    struct fake_writer writer = {0};
    struct large_writer big = {0};
    struct ktel_tx_pump *big_tx;
    uint8_t *big_payload;
    size_t big_wire_len;
    const struct ktel_link_ops ops = {.start=fake_start,.stop=fake_stop};
    struct ktel_link *link = ktel_link_create(&ops,&fake);
    struct ktel_router *router = ktel_router_create();
    struct ktel_sipc5_rx *rx;
    struct ktel_session *session;
    struct ktel_tx_pump *tx;
    struct ktel_session_stats stats;
    struct ktel_route_message msg = {0};
    const uint8_t frame[] = {0xF8,235,7,0,0x11,0x22,0x33};
    const uint8_t logical[] = {'7','K','t','e','l','!'};
    assert(link && router);
    rx=ktel_sipc5_rx_create(router);
    assert(rx);
    session=ktel_session_create(link,rx);
    assert(session);
    tx=ktel_tx_pump_create(fake_write,&writer);
    assert(tx);
    big.capacity = 71000;
    big.data = malloc(big.capacity);
    big_payload = malloc(70000);
    assert(big.data && big_payload);
    for (size_t i = 0; i < 70000; ++i) big_payload[i] = (uint8_t)(i * 13u);
    big_tx = ktel_tx_pump_create(large_write, &big);
    assert(big_tx);

    assert(ktel_session_feed(session,frame,sizeof(frame)) == -ENETDOWN);
    assert(ktel_session_send(session,tx,frame,sizeof(frame)) == -ENETDOWN);
    assert(writer.calls == 0);
    assert(ktel_session_start(session) == 0);
    assert(fake.starts == 1);
    assert(ktel_session_start(session) == -EALREADY);
    assert(ktel_session_feed(session,frame,2) == 2);
    assert(ktel_session_feed(session,frame+2,sizeof(frame)-2) == (int)(sizeof(frame)-2));
    assert(ktel_router_queued_messages(router,KTEL_ROUTE_FMT) == 1);
    assert(ktel_router_pop(router,KTEL_ROUTE_FMT,&msg) == 0);
    assert(msg.channel == 235 && msg.payload_len == 3);
    ktel_route_message_release(&msg);

    assert(ktel_session_send(session,tx,frame,sizeof(frame)) == (int)sizeof(frame));
    assert(writer.calls == 1);
    assert(writer.length == sizeof(frame));
    assert(memcmp(writer.data,frame,sizeof(frame)) == 0);
    assert(ktel_session_send_message(session,tx,235,3,logical,sizeof(logical),0) == 10);
    assert(writer.calls == 2 && writer.length == 10);
    assert(writer.data[0] == 0xF8 && writer.data[1] == 235);
    assert(memcmp(writer.data + 4,logical,sizeof(logical)) == 0);
    big_wire_len = 70000u + 10u;
    assert(ktel_session_send_message(session,big_tx,10,37,big_payload,70000,0) == (int)big_wire_len);
    assert(big.length == big_wire_len && big.calls == 1);
    assert(big.data[0] == 0xFB && big.data[1] == 10);
    assert((big.data[4] & 0x80u) != 0);
    assert(big.data[65535] == 0xFB && big.data[65536] == 10);
    assert((big.data[65539] & 0x80u) == 0);

    assert(ktel_session_stop(session) == 0);
    assert(fake.stops == 1);
    assert(ktel_session_feed(session,frame,sizeof(frame)) == -ENETDOWN);
    assert(ktel_session_send(session,tx,frame,sizeof(frame)) == -ENETDOWN);
    assert(writer.calls == 2);
    assert(ktel_session_get_stats(session,&stats) == 0);
    assert(stats.feed_calls == 2);
    assert(stats.feed_bytes == sizeof(frame));
    assert(stats.rejected_feeds == 2);
    assert(stats.send_calls == 3);
    assert(stats.send_bytes == sizeof(frame) + 10 + big_wire_len);
    assert(stats.rejected_sends == 2);

    ktel_tx_pump_destroy(big_tx);
    free(big_payload);
    free(big.data);
    ktel_tx_pump_destroy(tx);
    ktel_session_destroy(session);
    ktel_sipc5_rx_destroy(rx);
    ktel_router_destroy(router);
    ktel_link_destroy(link);
    puts("Session tests passed");
    return 0;
}
