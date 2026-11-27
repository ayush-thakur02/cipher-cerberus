/* SPDX-License-Identifier: MIT */
#include "util.h"

static int nibble(char character)
{
    if (character >= '0' && character <= '9') {
        return character - '0';
    }
    if (character >= 'a' && character <= 'f') {
        return character - 'a' + 10;
    }
    if (character >= 'A' && character <= 'F') {
        return character - 'A' + 10;
    }
    return -1;
}

int hex_decode(const char *text, uint8_t *output, size_t capacity, size_t *length)
{
    size_t text_length;
    if (text == NULL || output == NULL) {
        return -1;
    }
    text_length = 0;
    while (text[text_length] != '\0') {
        ++text_length;
    }
    if (text_length % 2u != 0 || text_length / 2u > capacity) {
        return -1;
    }
    for (size_t index = 0; index < text_length / 2u; ++index) {
        int high = nibble(text[index * 2u]);
        int low = nibble(text[index * 2u + 1u]);
        if (high < 0 || low < 0) {
            return -1;
        }
        output[index] = (uint8_t)((high << 4) | low);
    }
    if (length != NULL) {
        *length = text_length / 2u;
    }
    return 0;
}

void hex_encode(const uint8_t *data, size_t length, char *text)
{
    static const char digits[] = "0123456789abcdef";
    for (size_t index = 0; index < length; ++index) {
        text[index * 2u] = digits[data[index] >> 4u];
        text[index * 2u + 1u] = digits[data[index] & 0x0fu];
    }
    text[length * 2u] = '\0';
}

int ct_equal(const uint8_t *left, const uint8_t *right, size_t length)
{
    uint8_t difference = 0;
    for (size_t index = 0; index < length; ++index) {
        difference |= (uint8_t)(left[index] ^ right[index]);
    }
    return difference == 0;
}
