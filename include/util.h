/* SPDX-License-Identifier: MIT */
#ifndef CIPHER_CERBERUS_UTIL_H
#define CIPHER_CERBERUS_UTIL_H

#include <stddef.h>
#include <stdint.h>

int hex_decode(const char *text, uint8_t *output, size_t capacity, size_t *length);
void hex_encode(const uint8_t *data, size_t length, char *text);
int ct_equal(const uint8_t *left, const uint8_t *right, size_t length);

#endif /* CIPHER_CERBERUS_UTIL_H */
