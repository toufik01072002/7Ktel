#include <errno.h>
#include "7ktel/sms_service.h"
#include "7ktel/sms_pdu.h"

int ktel_sms_service_prepare(const char *number, const char *text,
                             char *pdu_hex, size_t capacity,
                             size_t *pdu_octets)
{
    return ktel_sms_build_submit_ucs2(number, text, pdu_hex, capacity,
                                      pdu_octets);
}

int ktel_sms_service_send(struct ktel_sms_service *service,
                          const char *number, const char *text,
                          size_t *pdu_octets)
{
    char pdu[KTEL_SMS_PDU_HEX_CAPACITY];
    size_t octets = 0;
    int rc;

    if (!service || !number || !text || !pdu_octets)
        return -EINVAL;
    if (!service->send)
        return -ENOTSUP;

    rc = ktel_sms_service_prepare(number, text, pdu, sizeof(pdu), &octets);
    if (rc != 0)
        return -EINVAL;

    rc = service->send(service->context, pdu, octets);
    if (rc == 0)
        *pdu_octets = octets;
    return rc;
}
