#include "reading.h"
#include "../common/toy.h"

// Key derivation of a Diffie-Hellman key exchange: the shared secret is a big-endian integer of 32 bytes,
// and the protocol says that its leading zero bytes are removed before it is hashed.
void ex_kdf(uint8_t key[16], const uint8_t shared_secret[32]) {
    uint16_t start = 0;
    while (start < 31 && shared_secret[start] == 0) {
        start++;
    }
    ex_toy_hash(key, shared_secret + start, (uint16_t) (32 - start));
}
