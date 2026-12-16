#include "7ktel/sipc5.h"

#include <errno.h>
#include <stdint.h>

#define SIPC5_START_MASK 0xF8u
#define SIPC5_PADDING_EXIST 0x04u
#define SIPC5_EXT_FIELD_EXIST 0x02u
#define SIPC5_MULTI_FRAME_CFG 0x03u

static uint16_t read_le16(const uint8_t *p)
{
    return (uint16_t)p[0] | ((uint16_t)p[1] << 8);
}

static uint32_t read_le32(const uint8_t *p)
{
    return (uint32_t)p[0] |
           ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) |
           ((uint32_t)p[3] << 24);
}

int ktel_sipc5_parse_header(const uint8_t *data, size_t available,
                            struct ktel_sipc5_header *out)
{
    struct ktel_sipc5_header parsed;
    size_t padding;

    if (!data || !out)
        return -EINVAL;
    if (available < 1)
        return -EMSGSIZE;
    if ((data[0] & SIPC5_START_MASK) != SIPC5_START_MASK)
        return -EPROTO;

    parsed.config = data[0];
    parsed.has_padding = (data[0] & SIPC5_PADDING_EXIST) != 0;
    parsed.extended_length =
        (data[0] & SIPC5_EXT_FIELD_EXIST) != 0 &&
        (data[0] & 0x03u) != SIPC5_MULTI_FRAME_CFG;
    parsed.multi_frame =
        (data[0] & 0x03u) == SIPC5_MULTI_FRAME_CFG;
    parsed.control = 0;

    if (parsed.multi_frame)
        parsed.header_len = 5;
    else if (parsed.extended_length)
        parsed.header_len = 6;
    else
        parsed.header_len = 4;

    if (available < parsed.header_len)
        return -EMSGSIZE;

    parsed.channel = data[1];

    if (parsed.extended_length)
        parsed.frame_len = read_le32(data + 2);
    else
        parsed.frame_len = read_le16(data + 2);

    if (parsed.multi_frame)
        parsed.control = data[4];

    if (parsed.frame_len < parsed.header_len)
        return -EPROTO;

    padding = parsed.has_padding
        ? ((8u - ((size_t)parsed.frame_len & 7u)) & 7u)
        : 0u;
    if ((size_t)parsed.frame_len > SIZE_MAX - padding)
        return -EOVERFLOW;
    parsed.padded_len = (size_t)parsed.frame_len + padding;

    *out = parsed;
    return 0;
}
