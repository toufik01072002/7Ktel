#include "7ktel/a205w_data_protocol.h"

#include <assert.h>
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

int main(void)
{
    static const uint8_t enable_expected[8] =
        {0x08, 0x00, 0x00, 0x00, 0x03, 0x02, 0x03, 0x01};
    static const uint8_t disable_expected[8] =
        {0x08, 0x00, 0x00, 0x00, 0x03, 0x02, 0x03, 0x02};
    static const uint8_t mobile_expected[9] =
        {0x09, 0x00, 0x00, 0x00, 0x0d, 0x1d, 0x03, 0x01, 0x00};
    uint8_t payload[9];

    assert(ktel_a205w_encode_data_call_establish(true, payload) == 0);
    assert(memcmp(payload, enable_expected, sizeof(enable_expected)) == 0);

    assert(ktel_a205w_encode_data_call_establish(false, payload) == 0);
    assert(memcmp(payload, disable_expected, sizeof(disable_expected)) == 0);

    assert(ktel_a205w_encode_mobile_data_setting(true, false, payload) == 0);
    assert(memcmp(payload, mobile_expected, sizeof(mobile_expected)) == 0);

    assert(ktel_a205w_encode_data_call_establish(true, NULL) == -EINVAL);
    assert(ktel_a205w_encode_mobile_data_setting(false, false, NULL) == -EINVAL);

    puts("A205W exact RIL payload codec: OK");
    return 0;
}
