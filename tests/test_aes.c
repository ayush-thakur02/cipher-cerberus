/* SPDX-License-Identifier: MIT */
#include "aes.h"
#include "test.h"
#include "util.h"

int test_aes(void)
{
    static const char *keys[] = {
        "000102030405060708090a0b0c0d0e0f",
        "000102030405060708090a0b0c0d0e0f1011121314151617",
        "000102030405060708090a0b0c0d0e0f101112131415161718191a1b1c1d1e1f",
    };
    static const char *ciphertexts[] = {
        "69c4e0d86a7b0430d8cdb78070b4c55a",
        "dda97ca4864cdfe06eaf70a0ec0d7191",
        "8ea2b7ca516745bfeafc49904b496089",
    };
    static const size_t bits[] = {128, 192, 256};
    const uint8_t plaintext[16] = {
        0x00,0x11,0x22,0x33,0x44,0x55,0x66,0x77,
        0x88,0x99,0xaa,0xbb,0xcc,0xdd,0xee,0xff,
    };
    for (size_t index = 0; index < 3; ++index) {
        uint8_t key[32];
        uint8_t expected[16];
        uint8_t encrypted[16];
        uint8_t decrypted[16];
        size_t key_len = 0;
        AesContext context;
        TEST_ASSERT(hex_decode(keys[index], key, sizeof(key), &key_len) == 0);
        TEST_ASSERT(hex_decode(ciphertexts[index], expected, sizeof(expected),
                               NULL) == 0);
        TEST_ASSERT(aes_set_key(&context, key, bits[index]) == 0);
        aes_encrypt_block(&context, plaintext, encrypted);
        TEST_ASSERT_BYTES(encrypted, expected, 16);
        aes_decrypt_block(&context, encrypted, decrypted);
        TEST_ASSERT_BYTES(decrypted, plaintext, 16);
        if (aesni_available() && aes_encrypt_block_hw(&context, plaintext,
                                                      encrypted) == 0) {
            TEST_ASSERT_BYTES(encrypted, expected, 16);
        }
    }
    TEST_ASSERT(aes_set_key(NULL, plaintext, 128) != 0);
    {
        AesContext context;
        TEST_ASSERT(aes_set_key(&context, plaintext, 64) != 0);
    }
    return 0;
}
