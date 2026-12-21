#include "platforms.h"

// The subtraction of p06_cond_copy.c with arrays of words as arguments, for the entry points of the toolchain
// (which describe the arguments of a target as arrays and scalars).
void ex_p06_sub_mod_words(uint32_t c[8], const uint32_t a[8], const uint32_t b[8]) {
    ex_p06_element_t x, y, z;
    for (uint32_t i = 0; i < 8; i++) {
        x.value[i] = a[i];
        y.value[i] = b[i];
    }
    ex_p06_sub_mod(&z, &x, &y);
    for (uint32_t i = 0; i < 8; i++) {
        c[i] = z.value[i];
    }
}
