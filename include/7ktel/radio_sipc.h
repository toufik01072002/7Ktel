#ifndef SEVENKTEL_RADIO_SIPC_H
#define SEVENKTEL_RADIO_SIPC_H

#include <stddef.h>
#include <stdint.h>
#include "7ktel/data_state.h"

#define KTEL_RADIO_PLMN_MAX 6u

struct ktel_radio_snapshot {
    enum ktel_network_registration registration;
    enum ktel_radio_technology technology;
    char plmn[KTEL_RADIO_PLMN_MAX + 1u];
    char operator_name[64];
    unsigned int signal_percent;
    int operator_name_valid;
    int signal_valid;
    int registration_valid;
    int technology_valid;
    int plmn_valid;
    uint64_t sequence;
};

/*
 * Decode one Samsung FMT message carried inside a SIPC5 FMT-channel payload.
 * Supports IPC_NET_REGIST and IPC_NET_SERVING_NETWORK response/indication
 * payloads. It never performs device I/O or sends modem commands.
 *
 * Returns 1 when a supported radio field was updated, 0 for another command,
 * or a negative errno value for malformed or unsupported data.
 */
int ktel_radio_sipc_decode_fmt(const uint8_t *data, size_t len,
                               struct ktel_radio_snapshot *state);

#endif
