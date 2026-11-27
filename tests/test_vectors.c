/* SPDX-License-Identifier: MIT */
#include "test.h"
#include "util.h"

int test_vectors(void)
{
    uint8_t data[8];
    char text[17];
    size_t length = 0;
    TEST_ASSERT(hex_decode("0011223344556677", data, sizeof(data), &length) == 0);
    TEST_ASSERT(length == 8);
    TEST_ASSERT_BYTES(data, (const uint8_t[]){0,0x11,0x22,0x33,0x44,0x55,0x66,0x77}, 8);
    hex_encode(data, 8, text);
    TEST_ASSERT(strcmp(text, "0011223344556677") == 0);
    TEST_ASSERT(hex_decode("0", data, sizeof(data), &length) != 0);
    TEST_ASSERT(hex_decode("zz", data, sizeof(data), &length) != 0);
    TEST_ASSERT(ct_equal(data, data, 8));
    {
        uint8_t other[8] = {0};
        TEST_ASSERT(!ct_equal(data, other, 8));
    }
    return 0;
}
