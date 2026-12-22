#include <stdint.h>
#include <string.h>
#include "7ktel/sms_pdu.h"

static const char hex[] = "0123456789ABCDEF";

static int utf8_next(const unsigned char **p, uint32_t *cp)
{
    const unsigned char *s = *p;
    if (*s < 0x80) { *cp = *s++; *p = s; return 0; }
    if ((*s & 0xe0) == 0xc0 && s[1] != 0 &&
        (s[1] & 0xc0) == 0x80) {
        *cp = ((uint32_t)(s[0] & 0x1f) << 6) | (s[1] & 0x3f);
        if (*cp < 0x80) return -1;
        *p = s + 2; return 0;
    }
    if ((*s & 0xf0) == 0xe0 && s[1] != 0 && s[2] != 0 &&
        (s[1] & 0xc0) == 0x80 && (s[2] & 0xc0) == 0x80) {
        *cp = ((uint32_t)(s[0] & 0x0f) << 12) |
              ((uint32_t)(s[1] & 0x3f) << 6) | (s[2] & 0x3f);
        if (*cp < 0x800 || (*cp >= 0xd800 && *cp <= 0xdfff)) return -1;
        *p = s + 3; return 0;
    }
    if ((*s & 0xf8) == 0xf0 && s[1] != 0 && s[2] != 0 && s[3] != 0 &&
        (s[1] & 0xc0) == 0x80 && (s[2] & 0xc0) == 0x80 &&
        (s[3] & 0xc0) == 0x80) {
        *cp = ((uint32_t)(s[0] & 7) << 18) |
              ((uint32_t)(s[1] & 0x3f) << 12) |
              ((uint32_t)(s[2] & 0x3f) << 6) | (s[3] & 0x3f);
        if (*cp < 0x10000 || *cp > 0x10ffff) return -1;
        *p = s + 4; return 0;
    }
    return -1;
}

static void put_byte(unsigned char *p, size_t *n, unsigned char v)
{
    p[(*n)++] = v;
}

int ktel_sms_build_submit_ucs2(const char *number, const char *text,
                               char *output, size_t output_size,
                               size_t *pdu_octets)
{
    unsigned char pdu[180];
    unsigned char digits[20];
    uint16_t units[70];
    size_t nd = 0, nu = 0, n = 0, i;
    const char *q;
    const unsigned char *u;
    uint32_t cp;

    if (!number || !text || !output || !pdu_octets) return -1;
    q = number;
    if (*q == '+') ++q;
    while (*q) {
        if (*q < '0' || *q > '9' || nd == sizeof(digits)) return -1;
        digits[nd++] = (unsigned char)(*q++ - '0');
    }
    if (!nd) return -1;

    u = (const unsigned char *)text;
    while (*u) {
        if (utf8_next(&u, &cp) != 0 || cp == 0) return -1;
        if (cp <= 0xffff) {
            if (nu >= 70) return -1;
            units[nu++] = (uint16_t)cp;
        } else {
            if (nu > 68) return -1;
            cp -= 0x10000;
            units[nu++] = (uint16_t)(0xd800 + (cp >> 10));
            units[nu++] = (uint16_t)(0xdc00 + (cp & 0x3ff));
        }
    }
    if (!nu) return -1;

    put_byte(pdu, &n, 0x00); /* SMSC supplied by modem */
    put_byte(pdu, &n, 0x01); /* SMS-SUBMIT */
    put_byte(pdu, &n, 0x00); /* message reference */
    put_byte(pdu, &n, (unsigned char)nd);
    put_byte(pdu, &n, *number == '+' ? 0x91 : 0x81);
    for (i = 0; i < nd; i += 2) {
        unsigned char lo = digits[i];
        unsigned char hi = i + 1 < nd ? digits[i + 1] : 0x0f;
        put_byte(pdu, &n, (unsigned char)(lo | (hi << 4)));
    }
    put_byte(pdu, &n, 0x00); /* PID */
    put_byte(pdu, &n, 0x08); /* UCS-2 */
    put_byte(pdu, &n, (unsigned char)(nu * 2));
    for (i = 0; i < nu; ++i) {
        put_byte(pdu, &n, (unsigned char)(units[i] >> 8));
        put_byte(pdu, &n, (unsigned char)units[i]);
    }
    if (output_size < n * 2 + 1) return -1;
    for (i = 0; i < n; ++i) {
        output[i * 2] = hex[pdu[i] >> 4];
        output[i * 2 + 1] = hex[pdu[i] & 15];
    }
    output[n * 2] = '\0';
    *pdu_octets = n;
    return 0;
}
