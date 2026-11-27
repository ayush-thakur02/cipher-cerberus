/* SPDX-License-Identifier: MIT */
#include "gcm.h"

#include <string.h>

#include "aes.h"
#include "util.h"

static void xor_block(uint8_t target[16], const uint8_t source[16])
{
    for (size_t index = 0; index < 16; ++index) {
        target[index] ^= source[index];
    }
}

/* Multiplication in GF(2^128) with the GCM polynomial, MSB-first. */
static void gf_mul(uint8_t result[16], const uint8_t left[16],
                   const uint8_t right[16])
{
    uint8_t value[16];
    uint8_t product[16];
    memcpy(value, right, sizeof(value));
    memset(product, 0, sizeof(product));
    for (size_t bit = 0; bit < 128; ++bit) {
        if ((left[bit / 8u] & (uint8_t)(0x80u >> (bit % 8u))) != 0) {
            xor_block(product, value);
        }
        uint8_t lsb = value[15] & 1u;
        for (int index = 15; index > 0; --index) {
            value[index] = (uint8_t)((value[index] >> 1u) |
                                     (uint8_t)(value[index - 1] << 7u));
        }
        value[0] >>= 1u;
        if (lsb) {
            value[0] ^= 0xe1u;
        }
    }
    memcpy(result, product, sizeof(product));
}

static void ghash_block(uint8_t y[16], const uint8_t h[16], const uint8_t block[16])
{
    xor_block(y, block);
    gf_mul(y, y, h);
}

static void ghash_data(uint8_t y[16], const uint8_t h[16], const uint8_t *data,
                       size_t length)
{
    while (length >= 16) {
        ghash_block(y, h, data);
        data += 16;
        length -= 16;
    }
    if (length > 0) {
        uint8_t padded[16] = {0};
        memcpy(padded, data, length);
        ghash_block(y, h, padded);
    }
}

static void put_be64(uint8_t output[8], uint64_t value)
{
    for (int index = 0; index < 8; ++index) {
        output[index] = (uint8_t)(value >> (56 - 8 * index));
    }
}

static void ghash_lengths(uint8_t y[16], const uint8_t h[16], uint64_t aad_bits,
                          uint64_t cipher_bits)
{
    uint8_t block[16] = {0};
    put_be64(block, aad_bits);
    put_be64(block + 8, cipher_bits);
    ghash_block(y, h, block);
}

static void increment32(uint8_t counter[16])
{
    for (int index = 15; index >= 12; --index) {
        counter[index] = (uint8_t)(counter[index] + 1u);
        if (counter[index] != 0) {
            break;
        }
    }
}

static void derive_j0(const uint8_t h[16], const uint8_t *iv, size_t iv_len,
                      uint8_t j0[16])
{
    if (iv_len == 12) {
        memcpy(j0, iv, 12);
        j0[12] = 0;
        j0[13] = 0;
        j0[14] = 0;
        j0[15] = 1;
        return;
    }
    uint8_t y[16] = {0};
    ghash_data(y, h, iv, iv_len);
    ghash_lengths(y, h, 0, (uint64_t)iv_len * 8u);
    memcpy(j0, y, 16);
}

static int make_tag(const uint8_t key[32], size_t key_bits, const uint8_t *iv,
                    size_t iv_len, const uint8_t *aad, size_t aad_len,
                    const uint8_t *ciphertext, size_t length, uint8_t tag[16])
{
    AesContext context;
    uint8_t zero[16] = {0};
    uint8_t h[16];
    uint8_t j0[16];
    uint8_t y[16] = {0};
    uint8_t mask[16];
    if (aes_set_key(&context, key, key_bits) != 0) {
        return -1;
    }
    aes_encrypt_block(&context, zero, h);
    derive_j0(h, iv, iv_len, j0);
    ghash_data(y, h, aad, aad_len);
    ghash_data(y, h, ciphertext, length);
    ghash_lengths(y, h, (uint64_t)aad_len * 8u, (uint64_t)length * 8u);
    aes_encrypt_block(&context, j0, mask);
    xor_block(mask, y);
    memcpy(tag, mask, 16);
    return 0;
}

static int crypt(const uint8_t key[32], size_t key_bits, const uint8_t *iv,
                 size_t iv_len, const uint8_t *aad, size_t aad_len,
                 const uint8_t *input, size_t length, uint8_t *output,
                 uint8_t tag[16])
{
    AesContext context;
    uint8_t zero[16] = {0};
    uint8_t h[16];
    uint8_t j0[16];
    uint8_t counter[16];
    uint8_t stream[16];
    if (key == NULL || iv == NULL || iv_len == 0 || (length > 0 && input == NULL) ||
        (length > 0 && output == NULL) || (aad_len > 0 && aad == NULL)) {
        return -1;
    }
    if (aes_set_key(&context, key, key_bits) != 0) {
        return -1;
    }
    aes_encrypt_block(&context, zero, h);
    derive_j0(h, iv, iv_len, j0);
    memcpy(counter, j0, 16);
    for (size_t offset = 0; offset < length; offset += 16) {
        uint8_t block[16];
        size_t chunk = length - offset < 16 ? length - offset : 16;
        increment32(counter);
        aes_encrypt_block(&context, counter, stream);
        memcpy(block, input + offset, chunk);
        for (size_t index = 0; index < chunk; ++index) {
            output[offset + index] = (uint8_t)(block[index] ^ stream[index]);
        }
    }
    return make_tag(key, key_bits, iv, iv_len, aad, aad_len, output, length, tag);
}

int gcm_encrypt(const uint8_t *key, size_t key_bits, const uint8_t *iv,
                size_t iv_len, const uint8_t *aad, size_t aad_len,
                const uint8_t *plaintext, size_t length, uint8_t *ciphertext,
                uint8_t tag[GCM_TAG_SIZE])
{
    return crypt(key, key_bits, iv, iv_len, aad, aad_len, plaintext, length,
                 ciphertext, tag);
}

int gcm_decrypt(const uint8_t *key, size_t key_bits, const uint8_t *iv,
                size_t iv_len, const uint8_t *aad, size_t aad_len,
                const uint8_t *ciphertext, size_t length, uint8_t *plaintext,
                const uint8_t tag[GCM_TAG_SIZE])
{
    uint8_t expected[16];
    if (key == NULL || iv == NULL || iv_len == 0 || tag == NULL ||
        (length > 0 && ciphertext == NULL) ||
        (length > 0 && plaintext == NULL) || (aad_len > 0 && aad == NULL)) {
        return -1;
    }
    if (make_tag(key, key_bits, iv, iv_len, aad, aad_len, ciphertext, length,
                 expected) != 0) {
        return -1;
    }
    if (!ct_equal(expected, tag, 16)) {
        return -1;
    }
    AesContext context;
    uint8_t zero[16] = {0};
    uint8_t h[16];
    uint8_t j0[16];
    uint8_t counter[16];
    uint8_t stream[16];
    if (aes_set_key(&context, key, key_bits) != 0) {
        return -1;
    }
    aes_encrypt_block(&context, zero, h);
    derive_j0(h, iv, iv_len, j0);
    memcpy(counter, j0, 16);
    for (size_t offset = 0; offset < length; offset += 16) {
        size_t chunk = length - offset < 16 ? length - offset : 16;
        increment32(counter);
        aes_encrypt_block(&context, counter, stream);
        for (size_t index = 0; index < chunk; ++index) {
            plaintext[offset + index] =
                (uint8_t)(ciphertext[offset + index] ^ stream[index]);
        }
    }
    return 0;
}
