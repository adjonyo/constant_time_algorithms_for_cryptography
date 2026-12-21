#include "reading.h"
#include "../common/toy.h"

// Decapsulation of a toy key encapsulation mechanism.
//   secret key  sk = s (16 bytes) || z (16 bytes)
//   ciphertext  ct = c1 (16 bytes) || c2 (16 bytes), with c1 = m XOR s and c2 = H(m)
//   message     m: 15 random bytes followed by the byte 0x80
// Returns 0 and writes the shared key H(m || c1) on success, a negative value on failure.
int8_t ex_toy_kem_decaps(uint8_t key[16], const uint8_t sk[32], const uint8_t ct[32]) {
    uint8_t m[32], check[16];
    uint8_t difference = 0;

    for (int i = 0; i < 16; i++) {
        m[i] = ct[i] ^ sk[i];
        m[16 + i] = ct[i];
    }
    if (m[15] != 0x80) {
        return -1;                                  // the decrypted message is not well formed
    }
    ex_toy_hash(check, m, 16);
    for (int i = 0; i < 16; i++) {
        difference |= check[i] ^ ct[16 + i];
    }
    if (difference != 0) {
        return -2;                                  // the ciphertext is not the encryption of m
    }
    ex_toy_hash(key, m, 32);
    return 0;
}
