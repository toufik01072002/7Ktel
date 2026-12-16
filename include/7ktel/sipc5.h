#ifndef SEVENKTEL_SIPC5_H
#define SEVENKTEL_SIPC5_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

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

#endif
