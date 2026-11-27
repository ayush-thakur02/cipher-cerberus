/* SPDX-License-Identifier: MIT */
#ifndef CIPHER_CERBERUS_GCM_H
#define CIPHER_CERBERUS_GCM_H

#include <stddef.h>
#include <stdint.h>

#define GCM_TAG_SIZE 16

int gcm_encrypt(const uint8_t *key, size_t key_bits, const uint8_t *iv,
                size_t iv_len, const uint8_t *aad, size_t aad_len,
                const uint8_t *plaintext, size_t length, uint8_t *ciphertext,
                uint8_t tag[GCM_TAG_SIZE]);
int gcm_decrypt(const uint8_t *key, size_t key_bits, const uint8_t *iv,
                size_t iv_len, const uint8_t *aad, size_t aad_len,
                const uint8_t *ciphertext, size_t length, uint8_t *plaintext,
                const uint8_t tag[GCM_TAG_SIZE]);

#endif /* CIPHER_CERBERUS_GCM_H */
