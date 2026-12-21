#include "toolchain.h"
#include "../common/toy.h"

// out = H(H(... H(key) ...)), the hash being applied a public number of times (a key-stretching function).
void ex_iterated_hash(uint8_t out[16], const uint8_t key[16], uint32_t iterations) {
    uint8_t buffer[16];
    for (int i = 0; i < 16; i++) {
        buffer[i] = key[i];
    }
    for (uint32_t i = 0; i < iterations; i++) {
        ex_toy_hash(buffer, buffer, 16);
    }
    for (int i = 0; i < 16; i++) {
        out[i] = buffer[i];
    }
}
