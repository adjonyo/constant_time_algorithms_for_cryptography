#include "reading.h"

// A private scalar k (32 bytes, little endian) is accepted when its top bit is clear
// and when it is neither 0 nor 1.
uint8_t ex_scalar_is_valid(const uint8_t k[32]) {
    uint8_t upper = 0;
    for (int i = 1; i < 32; i++) {
        upper |= k[i];
    }
    return (k[31] & 0x80) == 0 && (upper != 0 || k[0] > 1);
}
