/* SPDX-License-Identifier: MIT */
.section .text
.code64
.global aesni_encrypt_block
/* void aesni_encrypt_block(const uint8_t *round_keys, int rounds,
                            const uint8_t input[16], uint8_t output[16]) */
aesni_encrypt_block:
    movdqu (%rdx), %xmm0
    movdqu (%rdi), %xmm1
    pxor %xmm1, %xmm0
    lea 16(%rdi), %r8
    mov $1, %eax
1:
    cmpl %esi, %eax
    jge 2f
    movdqu (%r8), %xmm1
    aesenc %xmm1, %xmm0
    add $16, %r8
    incl %eax
    jmp 1b
2:
    movdqu (%r8), %xmm1
    aesenclast %xmm1, %xmm0
    movdqu %xmm0, (%rcx)
    ret

.section .note.GNU-stack, "", @progbits
