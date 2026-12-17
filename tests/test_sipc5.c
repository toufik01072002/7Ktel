#include "7ktel/sipc5.h"

#include <assert.h>
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

struct capture {
    unsigned int count;
    uint8_t channel;
    uint8_t data[64];
    size_t len;
};

static int capture_message(uint8_t channel, const uint8_t *data,
                           size_t len, void *userdata)
{
    struct capture *c = userdata;
    assert(len <= sizeof(c->data));
    ++c->count;
    c->channel = channel;
    c->len = len;
    if (len)
        memcpy(c->data, data, len);
    return 0;
}

static void test_parser(void)
{
    const uint8_t basic[] = { 0xF8, 0x01, 0x07, 0x00 };
    const uint8_t padded[] = { 0xFC, 0x0A, 0x07, 0x00 };
    const uint8_t multi[] = { 0xFB, 0x01, 0x06, 0x00, 0x85 };
    const uint8_t extended[] = { 0xFA, 0x02, 0x08, 0x00, 0x00, 0x00 };
    struct ktel_sipc5_header h;

    assert(ktel_sipc5_parse_header(basic, sizeof(basic), &h) == 0);
    assert(h.channel == 1 && h.header_len == 4 && h.frame_len == 7);
    assert(h.padded_len == 7);
    assert(ktel_sipc5_parse_header(padded, sizeof(padded), &h) == 0);
    assert(h.has_padding && h.padded_len == 8);
    assert(ktel_sipc5_parse_header(multi, sizeof(multi), &h) == 0);
    assert(h.multi_frame && h.header_len == 5 && h.frame_len == 6);
    assert(h.control == 0x85);
    assert(ktel_sipc5_parse_header(extended, sizeof(extended), &h) == 0);
    assert(h.extended_length && h.header_len == 6 && h.frame_len == 8);
}

static void test_fragmented_stream(void)
{
    const uint8_t frame[] = { 0xF8, 0x01, 0x07, 0x00, 'A', 'B', 'C' };
    struct ktel_sipc5_decoder *d = ktel_sipc5_decoder_create();
    struct capture c = {0};
    assert(d);
    assert(ktel_sipc5_decoder_feed(d, frame, 2, capture_message, &c) == 2);
    assert(c.count == 0);
    assert(ktel_sipc5_decoder_feed(d, frame + 2, 3, capture_message, &c) == 3);
    assert(c.count == 0);
    assert(ktel_sipc5_decoder_feed(d, frame + 5, 2, capture_message, &c) == 2);
    assert(c.count == 1 && c.channel == 1 && c.len == 3);
    assert(memcmp(c.data, "ABC", 3) == 0);
    ktel_sipc5_decoder_destroy(d);
}

static void test_multi_reassembly(void)
{
    const uint8_t first[] = { 0xFB, 0xEB, 0x06, 0x00, 0x85, 'A' };
    const uint8_t last[]  = { 0xFB, 0xEB, 0x06, 0x00, 0x05, 'B' };
    struct ktel_sipc5_decoder *d = ktel_sipc5_decoder_create();
    struct capture c = {0};
    assert(d);
    assert(ktel_sipc5_decoder_feed(d, first, sizeof(first), capture_message, &c) == (int)sizeof(first));
    assert(c.count == 0);
    assert(ktel_sipc5_decoder_feed(d, last, sizeof(last), capture_message, &c) == (int)sizeof(last));
    assert(c.count == 1 && c.channel == 235 && c.len == 2);
    assert(memcmp(c.data, "AB", 2) == 0);
    ktel_sipc5_decoder_destroy(d);
}

static void test_padding_and_multiple_frames(void)
{
    const uint8_t stream[] = {
        0xFC, 0x01, 0x05, 0x00, 'X', 0, 0, 0,
        0xF8, 0x02, 0x05, 0x00, 'Y'
    };
    struct ktel_sipc5_decoder *d = ktel_sipc5_decoder_create();
    struct capture c = {0};
    assert(d);
    assert(ktel_sipc5_decoder_feed(d, stream, sizeof(stream), capture_message, &c) == (int)sizeof(stream));
    assert(c.count == 2 && c.channel == 2 && c.len == 1 && c.data[0] == 'Y');
    ktel_sipc5_decoder_destroy(d);
}

static void test_rejections(void)
{
    const uint8_t bad[] = { 0x00, 0x01, 0x04, 0x00 };
    const uint8_t too_large[] = { 0xFA, 0x01, 0x01, 0x00, 0x01, 0x00 };
    struct ktel_sipc5_decoder *d = ktel_sipc5_decoder_create();
    struct capture c = {0};
    struct ktel_sipc5_header h;
    assert(d);
    assert(ktel_sipc5_parse_header(bad, sizeof(bad), &h) == -EPROTO);
    assert(ktel_sipc5_decoder_feed(d, bad, sizeof(bad), capture_message, &c) == -EPROTO);
    assert(ktel_sipc5_decoder_feed(d, too_large, sizeof(too_large), capture_message, &c) == -EMSGSIZE);
    ktel_sipc5_decoder_destroy(d);
}

int main(void)
{
    test_parser();
    test_fragmented_stream();
    test_multi_reassembly();
    test_padding_and_multiple_frames();
    test_rejections();
    puts("SIPC5 stream decoder tests: PASS");
    return 0;
}
