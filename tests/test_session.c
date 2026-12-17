#include <assert.h>
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include "7ktel/session.h"
struct fake_link { int starts; int stops; int start_result; int stop_result; };
static int fake_start(void *p) { struct fake_link *f=p; f->starts++; return f->start_result; }
static int fake_stop(void *p) { struct fake_link *f=p; f->stops++; return f->stop_result; }
int main(void)
{
    struct fake_link fake = {0};
    const struct ktel_link_ops ops = {.start=fake_start,.stop=fake_stop};
    struct ktel_link *link = ktel_link_create(&ops,&fake);
    struct ktel_router *router = ktel_router_create();
    struct ktel_sipc5_rx *rx;
    struct ktel_session *session;
    struct ktel_session_stats stats;
    struct ktel_route_message msg = {0};
    const uint8_t frame[] = {0xF8,235,7,0,0x11,0x22,0x33};
    assert(link && router);
    rx=ktel_sipc5_rx_create(router);
    assert(rx);
    session=ktel_session_create(link,rx);
    assert(session);
    assert(ktel_session_feed(session,frame,sizeof(frame)) == -ENETDOWN);
    assert(ktel_session_start(session) == 0);
    assert(fake.starts == 1);
    assert(ktel_session_start(session) == -EALREADY);
    assert(ktel_session_feed(session,frame,2) == 2);
    assert(ktel_session_feed(session,frame+2,sizeof(frame)-2) == (int)(sizeof(frame)-2));
    assert(ktel_router_queued_messages(router,KTEL_ROUTE_FMT) == 1);
    assert(ktel_router_pop(router,KTEL_ROUTE_FMT,&msg) == 0);
    assert(msg.channel == 235 && msg.payload_len == 3);
    ktel_route_message_release(&msg);
    assert(ktel_session_stop(session) == 0);
    assert(fake.stops == 1);
    assert(ktel_session_feed(session,frame,sizeof(frame)) == -ENETDOWN);
    assert(ktel_session_get_stats(session,&stats) == 0);
    assert(stats.feed_calls == 2);
    assert(stats.feed_bytes == sizeof(frame));
    assert(stats.rejected_feeds == 2);
    ktel_session_destroy(session);
    ktel_sipc5_rx_destroy(rx);
    ktel_router_destroy(router);
    ktel_link_destroy(link);
    puts("Session tests passed");
    return 0;
}
