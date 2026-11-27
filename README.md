# cipher-cerberus

Educational AES-128/192/256 and AES-GCM implemented from scratch in C11, with a
software block cipher, an optional AES-NI encryption path, hex utilities, known-answer
tests, and a small CLI.

**This is a learning implementation. Do not use it to protect real secrets.** See
[`docs/SAFETY.md`](docs/SAFETY.md).

## Why this exists

Cryptographic primitives are usually hidden behind a library. This project makes the
AES round function, key schedule, GCM GHASH, counter mode, and tag comparison explicit:

- AES-128/192/256 key expansion and encryption/decryption;
- AES-NI `aesenc`/`aesenclast` encryption when the CPU supports it;
- GHASH over GF(2^128), J0 derivation, CTR mode, and 128-bit tag verification;
- strict hex parsing, constant-time tag comparison;
- CLI encryption/decryption and benchmarks;
- FIPS-197 and GCM vectors checked in.

## Design overview

```text
AES key expansion -> round keys
AES block encrypt/decrypt (software) or AES-NI encrypt (hardware path)

GCM:
  H = AES_K(0^128)
  J0 = IV || 0^31 || 1           (12-byte IV)
     = GHASH(IV || pad || len(IV)) otherwise
  C = CTR(AES_K, inc32(J0), P)
  T = AES_K(J0) xor GHASH(AAD || C || lengths)
```

The GCM implementation follows the NIST specification and checks a 128-bit tag with a
constant-time XOR-accumulate comparison. AES-NI is used only for encryption; decryption
uses the software inverse cipher.

## Build

Requirements: C11 compiler, GNU make, x86_64 for the AES-NI assembly object. The software
path is portable C.

```bash
make
make test
make bench
```

Analysis targets: `make asan`, `make ubsan`, `make valgrind`.

### Docker

```bash
docker build -t cipher-cerberus .
docker run --rm cipher-cerberus help
```

## Usage

```bash
# Encrypt a message (key, IV, AAD, and message are hex)
bin/cipher-cerberus encrypt \
  --key 000102030405060708090a0b0c0d0e0f \
  --iv 000000000000000000000000 \
  --aad feedface \
  --in 00112233445566778899aabbccddeeff

# Decrypt with the emitted tag
bin/cipher-cerberus decrypt \
  --key 000102030405060708090a0b0c0d0e0f \
  --iv 000000000000000000000000 \
  --aad feedface \
  --in CIPHERTEXT_HEX \
  --tag TAG_HEX

# Benchmark AES blocks and 1 KiB GCM messages
bin/cipher-cerberus bench --iterations 100000
```

Example output is **illustrative** and was not produced by running the code:

```text
ciphertext=...
tag=...
plaintext=00112233445566778899aabbccddeeff
```

## Tests

`make test` runs:

- AES-128/192/256 FIPS-197 known-answer vectors, decrypt round-trips, invalid key sizes;
- AES-NI comparison when CPUID reports support;
- GCM empty-plaintext and 16-byte zero vectors, tag tampering rejection, invalid IV/key;
- hex encode/decode and constant-time compare behavior.

KAT files live under `tests/vectors/`. Tests were authored but not executed in the
authoring environment; no pass claim is made.

## Benchmarks

```bash
make bench
```

The benchmark times AES-128 block encryption and 1 KiB GCM encryption and reports
operations/megabytes per second. Results depend on hardware and compiler flags; no numbers
are checked in.

## Limitations and safety

- Educational code; not audited, not constant-time beyond the tag comparison, and not
  resistant to cache/timing side channels.
- No secure key storage, RNG, IV generation, key derivation, or protocol design.
- GCM nonce reuse is catastrophic; the caller must supply unique IVs.
- AES-NI path covers encryption only; decryption uses table-based software code.
- No support for streaming GCM, additional data lengths beyond memory buffers, or
  authenticated encryption formats such as AES-GCM-SIV.
- Do not use for production data. Prefer a maintained library such as OpenSSL,
  libsodium, or a platform crypto API.

## Future work

- AES-NI decryption and a constant-time bitsliced software implementation.
- Streaming GCM with incremental GHASH.
- Wycheproof-style negative test coverage.
- Constant-time table-free AES and side-channel testing.
- Secure RNG/nonce helpers for demonstrations.

## Project status

Initial implementation. Source, tests, benchmarks, documentation, and container files were
authored without building or executing the project. CI compiles and tests on push. All
example output is illustrative.

## License

MIT. See [LICENSE](LICENSE).
