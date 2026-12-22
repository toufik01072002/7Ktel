#ifndef SEVENKTEL_SMS_SERVICE_H
#define SEVENKTEL_SMS_SERVICE_H

#include <stddef.h>

#define KTEL_SMS_PDU_HEX_CAPACITY 361

typedef int (*ktel_sms_transport_send_fn)(void *context,
                                          const char *pdu_hex,
                                          size_t pdu_octets);

struct ktel_sms_service {
    ktel_sms_transport_send_fn send;
    void *context;
};

/* Prepare a PDU without accessing modem hardware. */
int ktel_sms_service_prepare(const char *number, const char *text,
                             char *pdu_hex, size_t capacity,
                             size_t *pdu_octets);

/* Submit only through an explicitly injected transport.
 * Returns -ENOTSUP when no transport has been registered.
 */
int ktel_sms_service_send(struct ktel_sms_service *service,
                          const char *number, const char *text,
                          size_t *pdu_octets);

#endif
