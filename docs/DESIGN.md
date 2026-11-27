# cipher-cerberus design notes

## 1. AES state

AES operates on a 16-byte state in column-major order:

```text
state[r + 4c] = input[r + 4c]
```

Encryption:

```text
AddRoundKey(round 0)
for round 1..Nr-1:
    SubBytes; ShiftRows; MixColumns; AddRoundKey(round)
SubBytes; ShiftRows; AddRoundKey(Nr)
```

Decryption applies the inverse operations in reverse order.

## 2. Key expansion

The key is interpreted as 32-bit big-endian words. `Nk` is 4, 6, or 8 words and `Nr` is
10, 12, or 14. For each new word:

```text
if i % Nk == 0: temp = SubWord(RotWord(temp)) xor Rcon[i/Nk]
elif Nk > 6 and i % Nk == 4: temp = SubWord(temp)
word[i] = word[i-Nk] xor temp
```

Round keys are stored as bytes for direct AddRoundKey XORs.

## 3. AES-NI

`aesni.S` implements encryption with `aesenc` and `aesenclast` using the software-expanded
round keys. `aesni_available` checks CPUID leaf 1, ECX bit 25. Key expansion, decryption,
and GCM remain software.

Memory operands are loaded with `movdqu` because `AesContext` has no explicit 16-byte
alignment guarantee.

## 4. GHASH

GCM multiplies two 128-bit field elements MSB-first using the polynomial
`x^128 + x^7 + x^2 + x + 1`:

```text
for each bit of X from MSB:
    if bit: Z ^= V
    if V & 1: V = (V >> 1) xor 0xe1...
    else: V >>= 1
```

GHASH updates `Y = (Y xor block) * H` for each 16-byte block. Inputs are zero-padded and a
final length block contains `len(AAD)*8` and `len(C)*8` as big-endian 64-bit integers.

## 5. J0 and CTR

For a 12-byte IV:

```text
J0 = IV || 00 00 00 01
```

Otherwise `J0 = GHASH(IV || pad || 0^64 || len(IV)*8)`.

Counter mode increments the low 32 bits of the counter big-endian, encrypts the counter,
and XORs the keystream with the message. The tag is:

```text
T = AES_K(J0) xor GHASH(AAD || C || lengths)
```

## 6. Verification

The decrypt path computes the expected tag over the received ciphertext and compares it
with `ct_equal`, which accumulates XOR differences without early exit. Only after a
successful tag check does it decrypt.

## 7. Scope

- AES-128/192/256 block operations.
- GCM with arbitrary IV length and additional data in memory.
- No streaming API, no hardware GHASH, no AES-NI decryption.
- The implementation is not hardened against cache-timing attacks from S-box lookups.
