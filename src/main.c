/* SPDX-License-Identifier: MIT */
#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "aes.h"
#include "gcm.h"
#include "util.h"

static void usage(void)
{
    (void)printf(
        "cipher-cerberus - educational AES-GCM\n"
        "\n"
        "USAGE:\n"
        "  cipher-cerberus encrypt --key HEX --iv HEX [--aad HEX] --in HEX\n"
        "  cipher-cerberus decrypt --key HEX --iv HEX [--aad HEX] --in HEX --tag HEX\n"
        "  cipher-cerberus bench [--iterations N]\n"
        "  cipher-cerberus help\n"
        "\n"
        "Key lengths: 16, 24, or 32 bytes (AES-128/192/256).\n"
        "This tool is educational and is not hardened against side channels.\n");
}

static const char *argument(int argc, char **argv, const char *name)
{
    for (int index = 1; index + 1 < argc; ++index) {
        if (strcmp(argv[index], name) == 0) {
            return argv[index + 1];
        }
    }
    return NULL;
}

static int parse_key(const char *text, uint8_t key[32], size_t *key_bits)
{
    size_t length = 0;
    if (hex_decode(text, key, 32, &length) != 0) {
        return -1;
    }
    if (length == 16) {
        *key_bits = 128;
    } else if (length == 24) {
        *key_bits = 192;
    } else if (length == 32) {
        *key_bits = 256;
    } else {
        return -1;
    }
    return 0;
}

static double now_ms(void)
{
    struct timespec value;
    (void)clock_gettime(CLOCK_MONOTONIC, &value);
    return (double)value.tv_sec * 1000.0 + (double)value.tv_nsec / 1.0e6;
}

static int command_bench(int argc, char **argv)
{
    const char *iterations_text = argument(argc, argv, "--iterations");
    uint32_t iterations =
        iterations_text != NULL ? (uint32_t)strtoul(iterations_text, NULL, 10) : 100000;
    uint8_t key[16] = {0};
    uint8_t input[16] = {0};
    uint8_t output[16];
    AesContext context;
    double start;
    double aes_ms;
    double gcm_ms;
    uint8_t iv[12] = {0};
    uint8_t buffer[1024] = {0};
    uint8_t cipher[1024];
    uint8_t tag[16];
    if (iterations == 0 || aes_set_key(&context, key, 128) != 0) {
        return 1;
    }
    start = now_ms();
    for (uint32_t index = 0; index < iterations; ++index) {
        aes_encrypt_block(&context, input, output);
        input[0] = output[0];
    }
    aes_ms = now_ms() - start;
    start = now_ms();
    for (uint32_t index = 0; index < 1000; ++index) {
        if (gcm_encrypt(key, 128, iv, sizeof(iv), NULL, 0, buffer,
                        sizeof(buffer), cipher, tag) != 0) {
            return 1;
        }
    }
    (void)printf("operation,iterations,median_ms,throughput_mb_s\n");
    (void)printf("aes128_block,%u,%.4f,%.2f\n", iterations, aes_ms,
                 (double)iterations * 16.0 / (aes_ms * 1000.0));
    gcm_ms = now_ms() - start;
    (void)printf("gcm_1k,1000,%.4f,%.2f\n", gcm_ms,
                 1000.0 * 1024.0 / (gcm_ms * 1000.0));
    return 0;
}

int main(int argc, char **argv)
{
    if (argc < 2) {
        usage();
        return 1;
    }
    if (strcmp(argv[1], "help") == 0 || strcmp(argv[1], "--help") == 0) {
        usage();
        return 0;
    }
    if (strcmp(argv[1], "bench") == 0) {
        return command_bench(argc, argv);
    }
    const char *key_hex = argument(argc, argv, "--key");
    const char *iv_hex = argument(argc, argv, "--iv");
    const char *aad_hex = argument(argc, argv, "--aad");
    const char *input_hex = argument(argc, argv, "--in");
    const char *tag_hex = argument(argc, argv, "--tag");
    uint8_t key[32];
    uint8_t iv[256];
    uint8_t aad[512];
    uint8_t input[4096];
    uint8_t output[4096];
    uint8_t tag[16];
    uint8_t given_tag[16];
    size_t key_bits = 0;
    size_t iv_len = 0;
    size_t aad_len = 0;
    size_t input_len = 0;
    size_t tag_len = 0;
    char encoded[8193];

    if (key_hex == NULL || iv_hex == NULL || input_hex == NULL ||
        parse_key(key_hex, key, &key_bits) != 0 ||
        hex_decode(iv_hex, iv, sizeof(iv), &iv_len) != 0 || iv_len == 0 ||
        (aad_hex != NULL &&
         hex_decode(aad_hex, aad, sizeof(aad), &aad_len) != 0) ||
        hex_decode(input_hex, input, sizeof(input), &input_len) != 0) {
        (void)fprintf(stderr, "error: invalid hex input or key length\n");
        return 1;
    }
    if (strcmp(argv[1], "encrypt") == 0) {
        if (gcm_encrypt(key, key_bits, iv, iv_len, aad, aad_len, input,
                        input_len, output, tag) != 0) {
            (void)fprintf(stderr, "error: encryption failed\n");
            return 1;
        }
        hex_encode(output, input_len, encoded);
        (void)printf("ciphertext=%s\n", encoded);
        hex_encode(tag, sizeof(tag), encoded);
        (void)printf("tag=%s\n", encoded);
        return 0;
    }
    if (strcmp(argv[1], "decrypt") == 0) {
        if (tag_hex == NULL ||
            hex_decode(tag_hex, given_tag, sizeof(given_tag), &tag_len) != 0 ||
            tag_len != 16) {
            (void)fprintf(stderr, "error: tag must be 16 bytes of hex\n");
            return 1;
        }
        if (gcm_decrypt(key, key_bits, iv, iv_len, aad, aad_len, input,
                        input_len, output, given_tag) != 0) {
            (void)fprintf(stderr, "error: authentication failed\n");
            return 1;
        }
        hex_encode(output, input_len, encoded);
        (void)printf("plaintext=%s\n", encoded);
        return 0;
    }
    (void)fprintf(stderr, "error: unknown command %s\n", argv[1]);
    usage();
    return 1;
}
