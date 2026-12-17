#ifndef SEVENKTEL_SIPC5_H
#define SEVENKTEL_SIPC5_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define KT_SIPC5_MAX_FRAME 65536u
#define KT_SIPC5_MAX_MESSAGE (1024u * 1024u)
#define KT_SIPC5_MULTI_IDS 128u

struct ktel_sipc5_header {
    uint8_t config;
    uint8_t channel;
    uint8_t header_len;
    uint8_t control;
    bool has_padding;
    bool multi_frame;
    bool extended_length;
    uint32_t frame_len;
    size_t padded_len;
};

/* Parses metadata only; it never performs I/O. Returns 0 or a negative errno. */
int ktel_sipc5_parse_header(const uint8_t *data, size_t available,
                            struct ktel_sipc5_header *out);

struct ktel_sipc5_decoder;

/* Called once per complete logical message. Payload is valid only during callback. */
typedef int (*ktel_sipc5_message_fn)(uint8_t channel,
                                     const uint8_t *payload,
                                     size_t payload_len,
                                     void *userdata);

struct ktel_sipc5_decoder *ktel_sipc5_decoder_create(void);
void ktel_sipc5_decoder_destroy(struct ktel_sipc5_decoder *decoder);
void ktel_sipc5_decoder_reset(struct ktel_sipc5_decoder *decoder);

/*
 * Feed arbitrary stream fragments. Complete basic frames are delivered directly;
 * multi-frame fragments are accumulated by their 7-bit ID until MORE is clear.
 * Returns bytes consumed (always len) or a negative errno. On malformed input,
 * the stream buffer is reset; incomplete input is retained for the next call.
 */
int ktel_sipc5_decoder_feed(struct ktel_sipc5_decoder *decoder,
                            const uint8_t *data, size_t len,
                            ktel_sipc5_message_fn callback, void *userdata);

#endif
