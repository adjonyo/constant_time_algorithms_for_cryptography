// =============================================
// ==    Classification: TII CONFIDENTIAL     ==
// =============================================


#include "utils.h"

// byte array comparison

int8_t constant_time_memcmp(const void * in_a, const void * in_b, uint16_t len)
{
    uint16_t i;
    const volatile unsigned char *a = in_a;
    const volatile unsigned char *b = in_b;
    unsigned char ret = 0;

    for(i = 0; i < len; ++i)
        ret = ret | (unsigned char) (a[i] ^ b[i]);

    return ret;
}

// conditional assignment


// if j-th bit of a is not 0 then b = b + c
int8_t utils_conditional_assignment(uint8_t a, uint8_t b, uint8_t c, uint8_t j) {
    if ((uint8_t) (a >> j) & 0x1u)
        b = b + c;
    return b;
}
int8_t utils_constant_time_conditional_assignment(uint8_t a, uint8_t b, uint8_t c, uint8_t j) {
    uint8_t mask;
    mask = -((uint8_t) (a >> j) & 1u); // all ones
    b = (uint8_t) ( b + (uint8_t) (c & mask));
    return b;
}

// is zero

// TODO: add test and improve function (possibly rename the file)
int8_t utils_is_zero_uint16_t(uint16_t a) {
    uint8_t result = 0;
    for (uint8_t i = 0; i < 16; ++i) {
        result = result | ((uint8_t) (a >> i) & 0x1u);
    }
    return 0x1u - result;
}

// is greater then

// return
//  1, if a >  b
//  0, if a <= b
int8_t utils_is_greater_than_uint8_t(uint8_t a, uint8_t b) {
    return ((int16_t) ((int16_t) (b - a) >> 8u)) & 0x1u;
}

int8_t utils_is_greater_than_uint16_t(uint16_t a, uint16_t b) {
    return ((int32_t) ((int32_t) (b - a) >> 16u)) & 0x1u;
}
