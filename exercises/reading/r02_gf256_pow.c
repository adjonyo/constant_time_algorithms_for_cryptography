#include "reading.h"

// a^e in GF(2^8), by the square-and-multiply method. The exponent e is a private key;
// ex_gf256_multiply is the multiplication of the field.
uint8_t ex_gf256_pow(uint8_t a, uint8_t e) {
    uint8_t r = 1;
    for (int i = 7; i >= 0; i--) {
        r = ex_gf256_multiply(r, r);
        if ((e >> i) & 1) {
            r = ex_gf256_multiply(r, a);
        }
    }
    return r;
}
