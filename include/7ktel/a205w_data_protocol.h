#ifndef SEVENKTEL_A205W_DATA_PROTOCOL_H
#define SEVENKTEL_A205W_DATA_PROTOCOL_H

#include <stdbool.h>
#include <stdint.h>

/*
 * Byte serializers recovered from the exact SM-A205W A205WVLSCCWD1
 * vendor/lib64/libsec-ril.so. These functions only build payloads;
 * they do not open or write modem devices.
 */
int ktel_a205w_encode_data_call_establish(bool enabled, uint8_t out[8]);
int ktel_a205w_encode_mobile_data_setting(bool first, bool second,
                                          uint8_t out[9]);

#endif
