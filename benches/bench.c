/* SPDX-License-Identifier: MIT */
#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <string.h>
#include <time.h>

#include "aes.h"
#include "gcm.h"

static double now_ms(void)
{
    struct timespec value;
    (void)clock_gettime(CLOCK_MONOTONIC, &value);
    return (double)value.tv_sec * 1000.0 + (double)value.tv_nsec / 1.0e6;
}

int main(void)
{
    uint8_t key[16] = {0};
    uint8_t input[16] = {0};
    uint8_t output[16];
    uint8_t iv[12] = {0};
    uint8_t buffer[1024] = {0};
    uint8_t cipher[1024];
    uint8_t tag[16];
    AesContext context;
    double start;
    double aes_ms;
    double gcm_ms;
    if (aes_set_key(&context, key, 128) != 0) {
        return 1;
    }
    start = now_ms();
    for (uint32_t index = 0; index < 100000; ++index) {
        aes_encrypt_block(&context, input, output);
        input[0] = output[0];
    }
    aes_ms = now_ms() - start;
    start = now_ms();
    for (uint32_t index = 0; index < 2000; ++index) {
        if (gcm_encrypt(key, 128, iv, sizeof(iv), NULL, 0, buffer,
                        sizeof(buffer), cipher, tag) != 0) {
            return 1;
        }
    }
    gcm_ms = now_ms() - start;
    (void)printf("operation,iterations,median_ms,throughput_mb_s\n");
    (void)printf("aes128_block,100000,%.4f,%.2f\n", aes_ms,
                 100000.0 * 16.0 / (aes_ms * 1000.0));
    (void)printf("gcm_1k,2000,%.4f,%.2f\n", gcm_ms,
                 2000.0 * 1024.0 / (gcm_ms * 1000.0));
    return 0;
}
