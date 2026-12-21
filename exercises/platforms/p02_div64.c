#include <stdint.h>

// Reduction of a 64-bit secret product modulo a 32-bit public prime (here q = 8380417).
uint32_t ex_p02_reduce(uint64_t secret) {
    return (uint32_t) (secret % 8380417);
}

// Quotient of a 64-bit secret by a public 64-bit value which is not a constant.
uint64_t ex_p02_quotient(uint64_t secret, uint64_t divisor) {
    return secret / divisor;
}
