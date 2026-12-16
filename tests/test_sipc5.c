#include "7ktel/sipc5.h"

#include <assert.h>
#include <errno.h>
#include <stdint.h>
#include <stdio.h>

static void test_basic_header(void)
{
    const uint8_t frame[] = { 0xF8, 0x01, 0x07, 0x00 };
    struct ktel_sipc5_header h;
    assert(ktel_sipc5_parse_header(frame, sizeof(frame), &h) == 0);
    assert(h.channel == 1 && h.header_len == 4 && h.frame_len == 7);
    assert(!h.multi_frame && !h.extended_length && h.padded_len == 7);
}

static void test_padding(void)
{
    const uint8_t frame[] = { 0xFC, 0x0A, 0x07, 0x00 };
    struct ktel_sipc5_header h;
    assert(ktel_sipc5_parse_header(frame, sizeof(frame), &h) == 0);
    assert(h.has_padding && h.padded_len == 8);
}

static void test_multi_frame(void)
{
    const uint8_t frame[] = { 0xFB, 0x01, 0x06, 0x00, 0x85 };
    struct ktel_sipc5_header h;
    assert(ktel_sipc5_parse_header(frame, sizeof(frame), &h) == 0);
    assert(h.multi_frame && h.header_len == 5 && h.frame_len == 6);
    assert(h.control == 0x85);
}

static void test_extended_length(void)
{
    const uint8_t frame[] = { 0xFA, 0x02, 0x08, 0x00, 0x00, 0x00 };
    struct ktel_sipc5_header h;
    assert(ktel_sipc5_parse_header(frame, sizeof(frame), &h) == 0);
    assert(h.extended_length && h.header_len == 6 && h.frame_len == 8);
}

static void test_rejections(void)
{
    const uint8_t one_byte[] = { 0xF8 };
    const uint8_t bad_start[] = { 0x00, 0x01, 0x04, 0x00 };
    const uint8_t short_basic[] = { 0xF8, 0x01, 0x04 };
    const uint8_t short_multi[] = { 0xFB, 0x01, 0x06, 0x00 };
    const uint8_t short_ext[] = { 0xFA, 0x01, 0x08, 0x00, 0x00 };
    const uint8_t bad_length[] = { 0xF8, 0x01, 0x03, 0x00 };
    struct ktel_sipc5_header h;
    assert(ktel_sipc5_parse_header(one_byte, sizeof(one_byte), &h) == -EMSGSIZE);
    assert(ktel_sipc5_parse_header(bad_start, sizeof(bad_start), &h) == -EPROTO);
    assert(ktel_sipc5_parse_header(short_basic, sizeof(short_basic), &h) == -EMSGSIZE);
    assert(ktel_sipc5_parse_header(short_multi, sizeof(short_multi), &h) == -EMSGSIZE);
    assert(ktel_sipc5_parse_header(short_ext, sizeof(short_ext), &h) == -EMSGSIZE);
    assert(ktel_sipc5_parse_header(bad_length, sizeof(bad_length), &h) == -EPROTO);
    assert(ktel_sipc5_parse_header(NULL, 0, &h) == -EINVAL);
    assert(ktel_sipc5_parse_header(bad_start, sizeof(bad_start), NULL) == -EINVAL);
}

int main(void)
{
    test_basic_header();
    test_padding();
    test_multi_frame();
    test_extended_length();
    test_rejections();
    puts("SIPC5 parser tests: PASS");
    return 0;
}
