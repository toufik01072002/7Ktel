#include "7ktel/radio_sipc.h"

#include <errno.h>
#include <string.h>

#define KTEL_FMT_HEADER_SIZE 7u
#define KTEL_IPC_GROUP_NET 0x08u
#define KTEL_IPC_NET_SERVING_NETWORK 0x03u
#define KTEL_IPC_NET_REGIST 0x05u

#define KTEL_NET_ACT_GPRS 0x02u
#define KTEL_NET_ACT_EDGE 0x03u
#define KTEL_NET_ACT_UMTS 0x04u

#define KTEL_NET_REG_NONE 0x01u
#define KTEL_NET_REG_HOME 0x02u
#define KTEL_NET_REG_SEARCHING 0x03u
#define KTEL_NET_REG_EMERGENCY 0x04u
#define KTEL_NET_REG_UNKNOWN 0x05u
#define KTEL_NET_REG_ROAMING 0x06u

static uint16_t read_le16(const uint8_t *p)
{
    return (uint16_t)p[0] | ((uint16_t)p[1] << 8);
}

static enum ktel_radio_technology map_technology(uint8_t act)
{
    switch (act) {
    case KTEL_NET_ACT_GPRS: return KTEL_RAT_GPRS;
    case KTEL_NET_ACT_EDGE: return KTEL_RAT_EDGE;
    case KTEL_NET_ACT_UMTS: return KTEL_RAT_UMTS;
    default: return KTEL_RAT_UNKNOWN;
    }
}

static enum ktel_network_registration map_registration(uint8_t status)
{
    switch (status) {
    case KTEL_NET_REG_NONE:
    case KTEL_NET_REG_EMERGENCY:
        return KTEL_REG_NOT_REGISTERED;
    case KTEL_NET_REG_HOME:
        return KTEL_REG_REGISTERED;
    case KTEL_NET_REG_SEARCHING:
        return KTEL_REG_SEARCHING;
    case KTEL_NET_REG_ROAMING:
        return KTEL_REG_ROAMING;
    default:
        return KTEL_REG_UNKNOWN;
    }
}

static int valid_plmn(const uint8_t *plmn)
{
    size_t i;
    int digit = 0;

    for (i = 0; i < KTEL_RADIO_PLMN_MAX; ++i) {
        if (plmn[i] >= '0' && plmn[i] <= '9')
            digit++;
        else if (plmn[i] != '#')
            return 0;
    }
    return digit >= 5;
}

int ktel_radio_sipc_decode_fmt(const uint8_t *data, size_t len,
                               struct ktel_radio_snapshot *state)
{
    uint16_t message_len;
    uint16_t command;
    const uint8_t *payload;
    size_t payload_len;
    int changed = 0;

    if (!data || !state)
        return -EINVAL;
    if (len < KTEL_FMT_HEADER_SIZE)
        return -EMSGSIZE;

    message_len = read_le16(data);
    if (message_len != len || message_len < KTEL_FMT_HEADER_SIZE)
        return -EPROTO;

    command = (uint16_t)(((uint16_t)data[4] << 8) | data[5]);
    if ((command >> 8) != KTEL_IPC_GROUP_NET)
        return 0;

    payload = data + KTEL_FMT_HEADER_SIZE;
    payload_len = len - KTEL_FMT_HEADER_SIZE;

    switch (command & 0xffu) {
    case KTEL_IPC_NET_REGIST:
        if (payload_len < 11u)
            return -EMSGSIZE;
        {
            enum ktel_network_registration registration =
                map_registration(payload[2]);
            enum ktel_radio_technology technology =
                map_technology(payload[0]);

            if (!state->registration_valid ||
                state->registration != registration) {
                state->registration = registration;
                state->registration_valid = 1;
                changed = 1;
            }
            if (technology != KTEL_RAT_UNKNOWN &&
                (!state->technology_valid ||
                 state->technology != technology)) {
                state->technology = technology;
                state->technology_valid = 1;
                changed = 1;
            }
        }
        break;

    case KTEL_IPC_NET_SERVING_NETWORK:
        if (payload_len < 11u)
            return -EMSGSIZE;
        if (!valid_plmn(payload + 3))
            return -EPROTO;
        if (!state->plmn_valid ||
            memcmp(state->plmn, payload + 3, KTEL_RADIO_PLMN_MAX) != 0) {
            memcpy(state->plmn, payload + 3, KTEL_RADIO_PLMN_MAX);
            state->plmn[KTEL_RADIO_PLMN_MAX] = '\0';
            state->plmn_valid = 1;
            changed = 1;
        }
        break;

    default:
        return 0;
    }

    if (changed)
        state->sequence++;
    return 1;
}
