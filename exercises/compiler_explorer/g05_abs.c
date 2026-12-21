#include <stdint.h>

// Absolute value of a secret coefficient, written the natural way.
int32_t ex_g05_abs(int32_t x) {
    return x < 0 ? -x : x;
}

// The largest of two secret values.
uint32_t ex_g05_max(uint32_t a, uint32_t b) {
    return a > b ? a : b;
}

// Adds delta to the counter only when the secret bit is set.
void ex_g05_conditional_add(uint32_t *counter, uint32_t delta, uint32_t bit) {
    if (bit) {
        *counter += delta;
    }
}
