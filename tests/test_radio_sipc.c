#include "7ktel/radio_sipc.h"

#include <assert.h>
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static void put_le16(uint8_t *p, uint16_t value)
{
    p[0] = (uint8_t)value;
    p[1] = (uint8_t)(value >> 8);
}

static void test_registration(void)
{
    uint8_t frame[18] = {0};
    struct ktel_radio_snapshot state = {0};

    put_le16(frame, sizeof(frame));
    frame[4] = 0x08;
    frame[5] = 0x05;
    frame[6] = 0x02;
    frame[7] = 0x04; /* UMTS */
    frame[8] = 0x03; /* GPRS domain */
    frame[9] = 0x02; /* registered at home */

    assert(ktel_radio_sipc_decode_fmt(frame, sizeof(frame), &state) == 1);
    assert(state.registration_valid);
    assert(state.registration == KTEL_REG_REGISTERED);
    assert(state.technology_valid);
    assert(state.technology == KTEL_RAT_UMTS);
    assert(state.sequence == 1);

    frame[9] = 0x06; /* roaming */
    assert(ktel_radio_sipc_decode_fmt(frame, sizeof(frame), &state) == 1);
    assert(state.registration == KTEL_REG_ROAMING);
    assert(state.sequence == 2);
}

static void test_serving_network(void)
{
    uint8_t frame[18] = {0};
    struct ktel_radio_snapshot state = {0};

    put_le16(frame, sizeof(frame));
    frame[4] = 0x08;
    frame[5] = 0x03;
    frame[6] = 0x02;
    memcpy(frame + 10, "310260", 6);

    assert(ktel_radio_sipc_decode_fmt(frame, sizeof(frame), &state) == 1);
    assert(state.plmn_valid);
    assert(strcmp(state.plmn, "310260") == 0);
    assert(state.sequence == 1);
    assert(ktel_radio_sipc_decode_fmt(frame, sizeof(frame), &state) == 1);
    assert(state.sequence == 1);
}

static void test_validation(void)
{
    uint8_t frame[7] = {0};
    struct ktel_radio_snapshot state = {0};

    assert(ktel_radio_sipc_decode_fmt(NULL, 0, &state) == -EINVAL);
    assert(ktel_radio_sipc_decode_fmt(frame, sizeof(frame), &state) == -EPROTO);
    put_le16(frame, 7);
    frame[4] = 0x08;
    frame[5] = 0x05;
    assert(ktel_radio_sipc_decode_fmt(frame, sizeof(frame), &state) == -EMSGSIZE);
}

static void test_other_group(void)
{
    uint8_t frame[7] = {0};
    struct ktel_radio_snapshot state = {0};

    put_le16(frame, sizeof(frame));
    frame[4] = 0x0a;
    frame[5] = 0x02;
    assert(ktel_radio_sipc_decode_fmt(frame, sizeof(frame), &state) == 0);
    assert(state.sequence == 0);
}

int main(void)
{
    test_registration();
    test_serving_network();
    test_validation();
    test_other_group();
    puts("SIPC radio decoder tests: PASS");
    return 0;
}
