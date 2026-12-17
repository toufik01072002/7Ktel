#include <assert.h>
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "7ktel/tx_pump.h"

struct fake_writer {
    uint8_t output[64];
    size_t used;
    size_t max_chunk;
    int fail_after;
    int calls;
};
static ssize_t fake_write(void *p, const uint8_t *data, size_t length)
{
    struct fake_writer *w=p;
    size_t n=length;
    w->calls++;
    if (w->fail_after && w->calls >= w->fail_after) return -EAGAIN;
    if (n > w->max_chunk) n=w->max_chunk;
    if (n > sizeof(w->output)-w->used) return -ENOSPC;
    memcpy(w->output+w->used,data,n);
    w->used+=n;
    return (ssize_t)n;
}
int main(void)
{
    const uint8_t frame[]={0xF8,235,7,0,0x11,0x22,0x33};
    struct fake_writer writer={.max_chunk=2};
    struct ktel_tx_pump_stats stats;
    struct ktel_tx_pump *pump=ktel_tx_pump_create(fake_write,&writer);
    assert(pump);
    assert(ktel_tx_pump_send(pump,frame,sizeof(frame))==(int)sizeof(frame));
    assert(writer.used==sizeof(frame));
    assert(memcmp(writer.output,frame,sizeof(frame))==0);
    assert(ktel_tx_pump_get_stats(pump,&stats)==0);
    assert(stats.frames_submitted==1);
    assert(stats.bytes_submitted==sizeof(frame));
    assert(stats.write_calls==4);
    assert(stats.partial_writes==3);
    writer.calls=0;
    writer.used=0;
    writer.fail_after=2;
    assert(ktel_tx_pump_send(pump,frame,sizeof(frame))==-EAGAIN);
    assert(ktel_tx_pump_send(pump,NULL,sizeof(frame))==-EINVAL);
    assert(ktel_tx_pump_send(pump,frame,0)==-EINVAL);
    assert(ktel_tx_pump_send(pump,frame,KTEL_TX_PUMP_MAX_FRAME+1U)==-EMSGSIZE);
    writer.fail_after=0;
    writer.max_chunk=sizeof(writer.output);
    writer.calls=0;
    writer.used=0;
    assert(ktel_tx_pump_send(pump,frame,sizeof(frame))==(int)sizeof(frame));
    ktel_tx_pump_destroy(pump);
    puts("TX pump tests passed");
    return 0;
}
