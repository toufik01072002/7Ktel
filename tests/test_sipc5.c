#include "7ktel/sipc5.h"

#include <assert.h>
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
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


static void test_encoder_basic_and_roundtrip(void)
{
    const uint8_t payload[] = {'7','K','t','e','l'};
    uint8_t wire[64];
    size_t wire_len = 0;
    struct ktel_sipc5_decoder *d;
    struct capture c = {0};
    assert(ktel_sipc5_encode_frame(235, payload, sizeof(payload), 0,
                                   wire, sizeof(wire), &wire_len) == 0);
    assert(wire_len == 9);
    assert(wire[0] == 0xF8 && wire[1] == 235);
    assert(wire[2] == 9 && wire[3] == 0);
    d = ktel_sipc5_decoder_create();
    assert(d);
    assert(ktel_sipc5_decoder_feed(d, wire, wire_len, capture_message, &c) == (int)wire_len);
    assert(c.count == 1 && c.channel == 235 && c.len == sizeof(payload));
    assert(memcmp(c.data, payload, sizeof(payload)) == 0);
    ktel_sipc5_decoder_destroy(d);
}

static void test_encoder_padding_and_extended(void)
{
    uint8_t payload[65530];
    uint8_t *wire = malloc(65550);
    size_t wire_len = 0;
    struct ktel_sipc5_header h;
    assert(wire);
    memset(payload, 0xA5, sizeof(payload));
    assert(ktel_sipc5_encode_frame(10, payload, 5, KTEL_SIPC5_ENCODE_PADDING,
                                   wire, 64, &wire_len) == 0);
    assert(wire_len == 16 && wire[0] == 0xFC);
    assert(wire[9] == 0 && wire[10] == 0 && wire[11] == 0 && wire[12] == 0 && wire[13] == 0 && wire[14] == 0 && wire[15] == 0);
    assert(ktel_sipc5_parse_header(wire, wire_len, &h) == 0);
    assert(h.frame_len == 9 && h.padded_len == 16);
    assert(ktel_sipc5_encode_frame(10, payload, 65530,
                                   KTEL_SIPC5_ENCODE_EXTENDED,
                                   wire, 65550, &wire_len) == 0);
    assert(wire_len == 65536);
    assert(wire[0] == 0xFA);
    assert(ktel_sipc5_parse_header(wire, 6, &h) == 0);
    assert(h.extended_length && h.frame_len == 65536);
    free(wire);
}

static void test_encoder_errors(void)
{
    uint8_t out[8];
    size_t out_len = 99;
    assert(ktel_sipc5_encode_frame(1, NULL, 1, 0, out, sizeof(out), &out_len) == -EINVAL);
    assert(ktel_sipc5_encode_frame(1, NULL, 0, 0, out, 3, &out_len) == -ENOSPC);
    assert(ktel_sipc5_encode_frame(1, NULL, 0, 0x80, out, sizeof(out), &out_len) == -EINVAL);
}


struct large_capture {
    unsigned int count;
    uint8_t channel;
    const uint8_t *expected;
    size_t expected_len;
};

static int capture_large(uint8_t channel, const uint8_t *data,
                         size_t len, void *userdata)
{
    struct large_capture *c = userdata;
    assert(channel == c->channel);
    assert(len == c->expected_len);
    assert(memcmp(data, c->expected, len) == 0);
    c->count++;
    return 0;
}

static void test_multi_encoder_roundtrip(void)
{
    const size_t payload_len = 70000;
    const size_t wire_capacity = 71000;
    uint8_t *payload = malloc(payload_len);
    uint8_t *wire = malloc(wire_capacity);
    size_t wire_len = 0;
    size_t offset = 0;
    struct ktel_sipc5_decoder *d = ktel_sipc5_decoder_create();
    struct large_capture c = {0};
    assert(payload && wire && d);
    for (size_t i = 0; i < payload_len; ++i)
        payload[i] = (uint8_t)(i * 17u);
    c.channel = 10;
    c.expected = payload;
    c.expected_len = payload_len;
    assert(ktel_sipc5_encode_multi_message(c.channel, 37, payload,
              payload_len, KTEL_SIPC5_ENCODE_PADDING,
              wire, wire_capacity, &wire_len) == 0);
    while (offset < wire_len) {
        size_t chunk = wire_len - offset;
        if (chunk > 32768) chunk = 32768;
        assert(ktel_sipc5_decoder_feed(d, wire + offset, chunk,
                                       capture_large, &c) == (int)chunk);
        offset += chunk;
    }
    assert(c.count == 1);
    ktel_sipc5_decoder_destroy(d);
    free(wire);
    free(payload);
}

static void test_multi_encoder_validation(void)
{
    uint8_t out[32];
    size_t out_len = 123;
    const uint8_t data[] = {'x'};
    assert(ktel_sipc5_encode_multi_message(1, 128, data, sizeof(data), 0,
                                           out, sizeof(out), &out_len) == -EINVAL);
    assert(ktel_sipc5_encode_multi_message(1, 1, data, sizeof(data), 0x02,
                                           out, sizeof(out), &out_len) == -EINVAL);
    assert(ktel_sipc5_encode_multi_message(1, 1, data, sizeof(data), 0,
                                           out, 4, &out_len) == -ENOSPC);
}

int main(void)
{
    test_multi_encoder_roundtrip();
    test_multi_encoder_validation();
    test_encoder_basic_and_roundtrip();
    test_encoder_padding_and_extended();
    test_encoder_errors();
    test_parser();
    test_fragmented_stream();
    test_multi_reassembly();
    test_padding_and_multiple_frames();
    test_rejections();
    puts("SIPC5 stream decoder tests: PASS");
    return 0;
}
