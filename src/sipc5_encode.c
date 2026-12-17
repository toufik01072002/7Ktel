#include "7ktel/sipc5.h"

#include <errno.h>
#include <string.h>

int ktel_sipc5_encode_frame(uint8_t channel, const uint8_t *payload,
                            size_t payload_len, unsigned int options,
                            uint8_t *out, size_t out_capacity,
                            size_t *out_len)
{
    size_t header_len;
    size_t frame_len;
    size_t padding;
    size_t wire_len;
    int extended;

    if ((!payload && payload_len) || !out || !out_len)
        return -EINVAL;
    if (options & ~(KTEL_SIPC5_ENCODE_PADDING | KTEL_SIPC5_ENCODE_EXTENDED))
        return -EINVAL;

    extended = (options & KTEL_SIPC5_ENCODE_EXTENDED) != 0;
    if (payload_len > KT_SIPC5_MAX_FRAME - 4u)
        return -EMSGSIZE;
    if (!extended && payload_len > UINT16_MAX - 4u)
        extended = 1;
    header_len = extended ? 6u : 4u;
    if (payload_len > KT_SIPC5_MAX_FRAME - header_len)
        return -EMSGSIZE;
    frame_len = header_len + payload_len;
    if (!extended && frame_len > UINT16_MAX)
        return -EMSGSIZE;
    if (frame_len > KT_SIPC5_MAX_FRAME)
        return -EMSGSIZE;

    padding = (options & KTEL_SIPC5_ENCODE_PADDING) ?
              ((8u - (frame_len & 7u)) & 7u) : 0u;
    wire_len = frame_len + padding;
    if (out_capacity < wire_len)
        return -ENOSPC;

    out[0] = (uint8_t)(0xF8u |
             ((options & KTEL_SIPC5_ENCODE_PADDING) ? 0x04u : 0u) |
             (extended ? 0x02u : 0u));
    out[1] = channel;
    if (extended) {
        out[2] = (uint8_t)(frame_len & 0xFFu);
        out[3] = (uint8_t)((frame_len >> 8) & 0xFFu);
        out[4] = (uint8_t)((frame_len >> 16) & 0xFFu);
        out[5] = (uint8_t)((frame_len >> 24) & 0xFFu);
    } else {
        out[2] = (uint8_t)(frame_len & 0xFFu);
        out[3] = (uint8_t)((frame_len >> 8) & 0xFFu);
    }
    if (payload_len)
        memcpy(out + header_len, payload, payload_len);
    if (padding)
        memset(out + frame_len, 0, padding);
    *out_len = wire_len;
    return 0;
}

/*
 * Multi-frame SIPC5 uses a 16-bit frame length and a 5-byte header.
 * Consequently each fragment carries at most UINT16_MAX - 5 bytes.
 */
int ktel_sipc5_encode_multi_message(uint8_t channel, uint8_t multi_id,
                                    const uint8_t *payload, size_t payload_len,
                                    unsigned int options, uint8_t *out,
                                    size_t out_capacity, size_t *out_len)
{
    const size_t max_payload = UINT16_MAX - 5u;
    size_t remaining;
    size_t total = 0;
    size_t offset = 0;
    size_t fragments;
    size_t i;

    if ((!payload && payload_len) || !out || !out_len)
        return -EINVAL;
    if (multi_id >= KT_SIPC5_MULTI_IDS)
        return -EINVAL;
    if (options & ~KTEL_SIPC5_ENCODE_PADDING)
        return -EINVAL;
    if (payload_len > KT_SIPC5_MAX_MESSAGE)
        return -EMSGSIZE;

    fragments = payload_len ? (payload_len + max_payload - 1u) / max_payload : 1u;
    remaining = payload_len;
    for (i = 0; i < fragments; ++i) {
        size_t part = remaining > max_payload ? max_payload : remaining;
        size_t frame_len = 5u + part;
        size_t padding = (options & KTEL_SIPC5_ENCODE_PADDING) ?
                         ((8u - (frame_len & 7u)) & 7u) : 0u;
        if (frame_len + padding > SIZE_MAX - total)
            return -EOVERFLOW;
        total += frame_len + padding;
        remaining -= part;
    }
    if (out_capacity < total)
        return -ENOSPC;

    remaining = payload_len;
    for (i = 0; i < fragments; ++i) {
        size_t part = remaining > max_payload ? max_payload : remaining;
        size_t frame_len = 5u + part;
        size_t padding = (options & KTEL_SIPC5_ENCODE_PADDING) ?
                         ((8u - (frame_len & 7u)) & 7u) : 0u;
        int more = i + 1u < fragments;
        out[offset] = (uint8_t)(0xFBu |
                      ((options & KTEL_SIPC5_ENCODE_PADDING) ? 0x04u : 0u));
        out[offset + 1u] = channel;
        out[offset + 2u] = (uint8_t)(frame_len & 0xFFu);
        out[offset + 3u] = (uint8_t)((frame_len >> 8) & 0xFFu);
        out[offset + 4u] = (uint8_t)(multi_id | (more ? 0x80u : 0u));
        if (part)
            memcpy(out + offset + 5u, payload + (payload_len - remaining), part);
        if (padding)
            memset(out + offset + frame_len, 0, padding);
        offset += frame_len + padding;
        remaining -= part;
    }

    *out_len = total;
    return 0;
}
