/* SPDX-License-Identifier: MIT */
#include "gcm.h"
#include "test.h"
#include "util.h"

int test_gcm(void)
{
    uint8_t key[16] = {0};
    uint8_t iv[12] = {0};
    uint8_t plaintext[16] = {0};
    uint8_t ciphertext[16];
    uint8_t decrypted[16];
    uint8_t tag[16];
    uint8_t expected_cipher[16];
    uint8_t expected_tag[16];
    (void)hex_decode("0388dace60b6a392f328c2b971b2fe78", expected_cipher, 16, NULL);
    (void)hex_decode("ab6e47d42cec13bdf53a67b21257bddf", expected_tag, 16, NULL);
    TEST_ASSERT(gcm_encrypt(key, 128, iv, sizeof(iv), NULL, 0, plaintext,
                            sizeof(plaintext), ciphertext, tag) == 0);
    TEST_ASSERT_BYTES(ciphertext, expected_cipher, 16);
    TEST_ASSERT_BYTES(tag, expected_tag, 16);
    TEST_ASSERT(gcm_decrypt(key, 128, iv, sizeof(iv), NULL, 0, ciphertext,
                            sizeof(ciphertext), decrypted, tag) == 0);
    TEST_ASSERT_BYTES(decrypted, plaintext, 16);
    tag[0] ^= 1;
    TEST_ASSERT(gcm_decrypt(key, 128, iv, sizeof(iv), NULL, 0, ciphertext,
                            sizeof(ciphertext), decrypted, tag) != 0);

    {
        uint8_t empty_tag[16];
        uint8_t expected_empty[16];
        (void)hex_decode("58e2fccefa7e3061367f1d57a4e7455a", expected_empty, 16,
                         NULL);
        TEST_ASSERT(gcm_encrypt(key, 128, iv, sizeof(iv), NULL, 0, NULL, 0,
                                NULL, empty_tag) == 0);
        TEST_ASSERT_BYTES(empty_tag, expected_empty, 16);
    }
    TEST_ASSERT(gcm_encrypt(key, 128, iv, 0, NULL, 0, plaintext, 16, ciphertext,
                            tag) != 0);
    TEST_ASSERT(gcm_encrypt(key, 129, iv, 12, NULL, 0, plaintext, 16, ciphertext,
                            tag) != 0);
    return 0;
}
