#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include "7ktel/sms_service.h"

struct capture {
    unsigned calls;
    size_t octets;
    char pdu[KTEL_SMS_PDU_HEX_CAPACITY];
};

static int capture_send(void *context, const char *pdu, size_t octets)
{
    struct capture *c = context;
    ++c->calls;
    c->octets = octets;
    snprintf(c->pdu, sizeof(c->pdu), "%s", pdu);
    return 0;
}

int main(void)
{
    struct ktel_sms_service service = {0};
    struct capture capture = {0};
    char pdu[KTEL_SMS_PDU_HEX_CAPACITY];
    size_t octets = 0;

    assert(ktel_sms_service_prepare("+213555123456", "Test", pdu,
                                    sizeof(pdu), &octets) == 0);
    assert(octets > 0);
    assert(strstr(pdu, "0C91213555214365") != NULL);

    /* No injected transport: fail closed, without attempting hardware I/O. */
    assert(ktel_sms_service_send(&service, "+213555123456", "Test",
                                 &octets) == -ENOTSUP);

    service.send = capture_send;
    service.context = &capture;
    assert(ktel_sms_service_send(&service, "+213555123456", "Test",
                                 &octets) == 0);
    assert(capture.calls == 1);
    assert(capture.octets == octets);
    assert(strstr(capture.pdu, "0808") != NULL);

    puts("SMS service tests: PASS");
    return 0;
}
