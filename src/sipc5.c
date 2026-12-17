#include "7ktel/sipc5.h"

#include <errno.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define SIPC5_START_MASK 0xF8u
#define SIPC5_PADDING_EXIST 0x04u
#define SIPC5_EXT_FIELD_EXIST 0x02u
#define SIPC5_MULTI_FRAME_CFG 0x03u

struct multi_message {
    uint8_t *data;
    size_t len;
    uint8_t channel;
    bool active;
};

struct ktel_sipc5_decoder {
    uint8_t *stream;
    size_t stream_len;
    size_t stream_cap;
    struct multi_message multi[KT_SIPC5_MULTI_IDS];
};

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
    parsed.multi_frame = (data[0] & 0x03u) == SIPC5_MULTI_FRAME_CFG;
    parsed.extended_length =
        (data[0] & SIPC5_EXT_FIELD_EXIST) != 0 && !parsed.multi_frame;
    parsed.control = 0;
    parsed.header_len = parsed.multi_frame ? 5u :
                        parsed.extended_length ? 6u : 4u;

    if (available < parsed.header_len)
        return -EMSGSIZE;

    parsed.channel = data[1];
    parsed.frame_len = parsed.extended_length ?
                       read_le32(data + 2) : read_le16(data + 2);
    if (parsed.multi_frame)
        parsed.control = data[4];

    if (parsed.frame_len < parsed.header_len)
        return -EPROTO;
    if (parsed.frame_len > KT_SIPC5_MAX_FRAME)
        return -EMSGSIZE;

    padding = parsed.has_padding ?
        ((8u - ((size_t)parsed.frame_len & 7u)) & 7u) : 0u;
    parsed.padded_len = (size_t)parsed.frame_len + padding;
    *out = parsed;
    return 0;
}

static void clear_multi(struct multi_message *m)
{
    free(m->data);
    memset(m, 0, sizeof(*m));
}

struct ktel_sipc5_decoder *ktel_sipc5_decoder_create(void)
{
    return calloc(1, sizeof(struct ktel_sipc5_decoder));
}

void ktel_sipc5_decoder_reset(struct ktel_sipc5_decoder *d)
{
    size_t i;
    if (!d)
        return;
    d->stream_len = 0;
    for (i = 0; i < KT_SIPC5_MULTI_IDS; ++i)
        clear_multi(&d->multi[i]);
}

void ktel_sipc5_decoder_destroy(struct ktel_sipc5_decoder *d)
{
    if (!d)
        return;
    ktel_sipc5_decoder_reset(d);
    free(d->stream);
    free(d);
}

static int append_multi(struct multi_message *m, uint8_t channel,
                        const uint8_t *payload, size_t payload_len)
{
    uint8_t *next;
    if (m->active && m->channel != channel)
        return -EPROTO;
    if (payload_len > KT_SIPC5_MAX_MESSAGE - m->len)
        return -EMSGSIZE;
    if (payload_len) {
        next = realloc(m->data, m->len + payload_len);
        if (!next)
            return -ENOMEM;
        m->data = next;
        memcpy(m->data + m->len, payload, payload_len);
        m->len += payload_len;
    }
    m->channel = channel;
    m->active = true;
    return 0;
}

static int process_frame(struct ktel_sipc5_decoder *d,
                         const uint8_t *frame,
                         const struct ktel_sipc5_header *h,
                         ktel_sipc5_message_fn callback, void *userdata)
{
    const uint8_t *payload = frame + h->header_len;
    size_t payload_len = h->frame_len - h->header_len;

    if (!h->multi_frame)
        return callback ? callback(h->channel, payload, payload_len,
                                   userdata) : 0;

    {
        unsigned int id = h->control & 0x7fu;
        bool more = (h->control & 0x80u) != 0;
        struct multi_message *m = &d->multi[id];
        int ret = append_multi(m, h->channel, payload, payload_len);
        if (ret < 0) {
            clear_multi(m);
            return ret;
        }
        if (!more) {
            ret = callback ? callback(m->channel, m->data, m->len,
                                      userdata) : 0;
            clear_multi(m);
            return ret;
        }
    }
    return 0;
}

static int reserve_stream(struct ktel_sipc5_decoder *d, size_t extra)
{
    size_t need = d->stream_len + extra;
    size_t cap;
    uint8_t *next;

    if (need < d->stream_len || need > KT_SIPC5_MAX_FRAME * 2u)
        return -EMSGSIZE;
    if (need <= d->stream_cap)
        return 0;
    cap = d->stream_cap ? d->stream_cap : 256u;
    while (cap < need) {
        if (cap > KT_SIPC5_MAX_FRAME)
            cap = KT_SIPC5_MAX_FRAME * 2u;
        else
            cap *= 2u;
    }
    next = realloc(d->stream, cap);
    if (!next)
        return -ENOMEM;
    d->stream = next;
    d->stream_cap = cap;
    return 0;
}

int ktel_sipc5_decoder_feed(struct ktel_sipc5_decoder *d,
                            const uint8_t *data, size_t len,
                            ktel_sipc5_message_fn callback, void *userdata)
{
    size_t offset = 0;

    if (!d || (!data && len) || !callback)
        return -EINVAL;

    while (offset < len || d->stream_len) {
        struct ktel_sipc5_header h;
        size_t available;
        int ret;

        if (offset < len) {
            size_t take = len - offset;
            ret = reserve_stream(d, take);
            if (ret < 0) {
                ktel_sipc5_decoder_reset(d);
                return ret;
            }
            memcpy(d->stream + d->stream_len, data + offset, take);
            d->stream_len += take;
            offset += take;
        }

        ret = ktel_sipc5_parse_header(d->stream, d->stream_len, &h);
        if (ret == -EMSGSIZE) {
            size_t header_need = d->stream_len ?
                ((d->stream[0] & 0x03u) == SIPC5_MULTI_FRAME_CFG ? 5u :
                 (d->stream[0] & SIPC5_EXT_FIELD_EXIST) ? 6u : 4u) : 1u;
            if (d->stream_len >= header_need ||
                d->stream_len > KT_SIPC5_MAX_FRAME) {
                ktel_sipc5_decoder_reset(d);
                return -EMSGSIZE;
            }
            break;
        }
        if (ret < 0) {
            ktel_sipc5_decoder_reset(d);
            return ret;
        }
        if (d->stream_len < h.padded_len)
            break;

        ret = process_frame(d, d->stream, &h, callback, userdata);
        if (ret < 0) {
            ktel_sipc5_decoder_reset(d);
            return ret;
        }

        available = d->stream_len - h.padded_len;
        memmove(d->stream, d->stream + h.padded_len, available);
        d->stream_len = available;
        if (!d->stream_len && offset == len)
            break;
    }
    return (int)len;
}
