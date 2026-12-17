#include "7ktel/a205w_data_protocol.h"

#include <errno.h>

int ktel_a205w_encode_data_call_establish(bool enabled, uint8_t out[8])
{
    if (!out)
        return -EINVAL;

    /*
     * IpcProtocol41Data::IpcTxSetDataCallEstablish(bool)
     * Exact 8-byte buffer from A205WVLSCCWD1:
     * length=8, command=0x0203, type=3, state=(1 enabled / 2 disabled).
     */
    out[0] = 0x08;
    out[1] = 0x00;
    out[2] = 0x00;
    out[3] = 0x00;
    out[4] = 0x03;
    out[5] = 0x02;
    out[6] = 0x03;
    out[7] = enabled ? 0x01 : 0x02;
    return 0;
}

int ktel_a205w_encode_mobile_data_setting(bool first, bool second,
                                          uint8_t out[9])
{
    if (!out)
        return -EINVAL;

    /*
     * IpcProtocol41Data::IpcTxSetMobileDataSetting(bool, bool)
     * Exact 9-byte buffer from A205WVLSCCWD1. The semantics of the
     * two booleans are not yet mapped to the user-facing data toggle.
     */
    out[0] = 0x09;
    out[1] = 0x00;
    out[2] = 0x00;
    out[3] = 0x00;
    out[4] = 0x0d;
    out[5] = 0x1d;
    out[6] = 0x03;
    out[7] = first ? 0x01 : 0x00;
    out[8] = second ? 0x01 : 0x00;
    return 0;
}
