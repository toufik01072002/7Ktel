#ifndef SEVENKTEL_SMS_PDU_H
#define SEVENKTEL_SMS_PDU_H

#include <stddef.h>

/* Build one SMS-SUBMIT TPDU using UCS-2 (DCS 0x08).
 * number accepts optional leading + and 1..20 decimal digits.
 * text is UTF-8; one segment only (up to 70 UTF-16 code units).
 * output receives hexadecimal characters and a trailing NUL.
 * Returns 0 on success, -1 on invalid input or insufficient output space.
 */
int ktel_sms_build_submit_ucs2(const char *number, const char *text,
                               char *output, size_t output_size,
                               size_t *pdu_octets);

#endif
