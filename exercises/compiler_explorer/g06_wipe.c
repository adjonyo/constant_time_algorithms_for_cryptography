#include <stdint.h>
#include <string.h>

// A toy derivation: the session key is the XOR of the master key and of a public nonce, folded on 32 bits.
// The copy of the key on the stack is cleaned before the function returns.
uint32_t ex_g06_derive(const uint8_t *master_key, const uint8_t *nonce) {
    uint8_t session_key[32];
    uint32_t tag = 0;
    for (uint32_t i = 0; i < 32; i++) {
        session_key[i] = master_key[i] ^ nonce[i];
    }
    for (uint32_t i = 0; i < 32; i++) {
        tag = (tag << 1 | tag >> 31) ^ session_key[i];
    }
    memset(session_key, 0, sizeof(session_key));
    return tag;
}

// The same function, with a cleaning which the compiler cannot remove.
uint32_t ex_g06_derive_wiped(const uint8_t *master_key, const uint8_t *nonce) {
    uint8_t session_key[32];
    uint32_t tag = 0;
    for (uint32_t i = 0; i < 32; i++) {
        session_key[i] = master_key[i] ^ nonce[i];
    }
    for (uint32_t i = 0; i < 32; i++) {
        tag = (tag << 1 | tag >> 31) ^ session_key[i];
    }
    volatile uint8_t *p = session_key;
    for (uint32_t i = 0; i < 32; i++) {
        p[i] = 0;
    }
    return tag;
}

// Compares two tags of 16 bytes, with an early exit.
int ex_g06_tags_differ(const uint8_t *a, const uint8_t *b) {
    for (uint32_t i = 0; i < 16; i++) {
        if (a[i] != b[i]) {
            return 1;
        }
    }
    return 0;
}

// A secret 64-bit value reduced modulo a public 64-bit modulus.
uint64_t ex_g06_mod64(uint64_t secret, uint64_t modulus) {
    return secret % modulus;
}
