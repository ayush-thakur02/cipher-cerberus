/* SPDX-License-Identifier: MIT */
#ifndef CIPHER_CERBERUS_AES_H
#define CIPHER_CERBERUS_AES_H

#include <stddef.h>
#include <stdint.h>

#define AES_BLOCK_SIZE 16
#define AES_MAX_ROUND_KEYS 240

typedef struct {
    uint8_t round_keys[AES_MAX_ROUND_KEYS];
    int rounds;
} AesContext;

int aes_set_key(AesContext *context, const uint8_t *key, size_t key_bits);
void aes_encrypt_block(const AesContext *context, const uint8_t input[16],
                       uint8_t output[16]);
void aes_decrypt_block(const AesContext *context, const uint8_t input[16],
                       uint8_t output[16]);

int aesni_available(void);
void aesni_encrypt_block(const uint8_t round_keys[AES_MAX_ROUND_KEYS],
                         int rounds, const uint8_t input[16], uint8_t output[16]);
int aes_encrypt_block_hw(const AesContext *context, const uint8_t input[16],
                         uint8_t output[16]);

#endif /* CIPHER_CERBERUS_AES_H */
