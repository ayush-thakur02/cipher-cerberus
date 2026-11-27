# cipher-cerberus safety notes

## Do not use this for real data

This code is written for education and portfolio review. It has not been audited. It is
not constant-time: the AES software path uses table lookups indexed by secret data, which
can leak through cache timing. It provides no key management, randomness, nonce
generation, protocol framing, or misuse resistance.

Use a maintained, audited library for any real encryption: OpenSSL, libsodium, BoringSSL,
or the operating system crypto API.

## Correct use in this project

- The CLI accepts explicit hex keys, IVs, AAD, and messages.
- The IV must be unique for every encryption under a given key. Reusing an IV with GCM
  leaks plaintext relationships and can break authenticity.
- Keys are passed on the command line in demos, which is visible to other local users via
  process listings and shell history. Do not use real keys that way.
- The implementation does not wipe key material from memory.

## Intended boundaries

- Local experiments with published test vectors.
- Comparing a software AES/GCM path with an AES-NI block encryption path.
- Studying the structure of GHASH, J0, CTR, and tag verification.
- Not a replacement for a TLS, file-encryption, password, or messaging library.

## Defensive security

The project is educational and defensive. It does not implement attacks, exfiltration,
or credential handling. Do not use it to process data you are not authorized to handle.

## Reporting

If you find a correctness or safety issue in the educational code, document it in an issue
with a minimal test vector. Do not use it to protect production secrets.
