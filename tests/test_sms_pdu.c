#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "7ktel/sms_pdu.h"

int main(void)
{
    char pdu[361];
    size_t octets = 0;
    assert(ktel_sms_build_submit_ucs2("+213555123456", "Salut", pdu,
                                      sizeof(pdu), &octets) == 0);
    assert(octets == 24);
    assert(strstr(pdu, "0C91125355214365") != NULL);
    assert(strstr(pdu, "080A00530061006C00750074") != NULL);
    assert(ktel_sms_build_submit_ucs2("123", "é", pdu, sizeof(pdu),
                                      &octets) == 0);
    assert(strstr(pdu, "0802") != NULL);
    assert(ktel_sms_build_submit_ucs2("12x", "test", pdu, sizeof(pdu),
                                      &octets) != 0);
    assert(ktel_sms_build_submit_ucs2("123", "", pdu, sizeof(pdu),
                                      &octets) != 0);
    assert(ktel_sms_build_submit_ucs2("123", "x", pdu, 4,
                                      &octets) != 0);
    puts("SMS PDU tests: PASS");
    return 0;
}
