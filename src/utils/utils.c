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

// masks and selection

// The compiler does not know the value of this variable at compile time,
// and, being volatile, it has to read it each time it is used.
static volatile uint32_t utils_optimization_blocker = 0;

// return a, hiding from the compiler the fact that the output is equal to the input
uint32_t utils_value_barrier_uint32_t(uint32_t a) {
    return a ^ utils_optimization_blocker;
}

// return
//  0xFFFFFFFF, if bit != 0
//  0x00000000, if bit == 0
uint32_t utils_mask_uint32_t(uint32_t bit) {
    // the most significant bit of (bit | -bit) is 1 if and only if bit != 0
    uint32_t is_non_zero = (bit | (0u - bit)) >> 31u;
    return 0u - utils_value_barrier_uint32_t(is_non_zero);
}

// return
//  a, if bit != 0
//  b, if bit == 0
uint32_t utils_select_uint32_t(uint32_t a, uint32_t b, uint32_t bit) {
    uint32_t mask = utils_mask_uint32_t(bit);
    return b ^ (mask & (a ^ b));
}

// comparison of 32-bit words

// return
//  1, if a == 0
//  0, if a != 0
int8_t utils_is_zero_uint32_t(uint32_t a) {
    return (int8_t) (0x1u ^ ((a | (0u - a)) >> 31u));
}

// return
//  1, if a == b
//  0, if a != b
int8_t utils_are_equal_uint32_t(uint32_t a, uint32_t b) {
    return utils_is_zero_uint32_t(a ^ b);
}

// return
//  1, if a <  b
//  0, if a >= b
int8_t utils_is_less_than_uint32_t(uint32_t a, uint32_t b) {
    // the most significant bit of the expression is the borrow of the subtraction a - b
    return (int8_t) ((a ^ ((a ^ b) | ((a - b) ^ b))) >> 31u);
}

// conditional copy and swap of byte arrays

// if bit != 0 then destination = source
void utils_conditional_copy(uint8_t *destination, const uint8_t *source, uint16_t len, uint8_t bit) {
    uint8_t mask = (uint8_t) utils_mask_uint32_t(bit);

    for (uint16_t i = 0; i < len; ++i)
        destination[i] ^= (uint8_t) (mask & (uint8_t) (destination[i] ^ source[i]));
}

// if bit != 0 then (a, b) = (b, a)
void utils_conditional_swap(uint8_t *a, uint8_t *b, uint16_t len, uint8_t bit) {
    uint8_t mask = (uint8_t) utils_mask_uint32_t(bit);
    uint8_t tmp;

    for (uint16_t i = 0; i < len; ++i) {
        tmp = (uint8_t) (mask & (uint8_t) (a[i] ^ b[i]));
        a[i] ^= tmp;
        b[i] ^= tmp;
    }
}

// lookup table

// return table[secret_index], reading all the entries of the table
uint8_t utils_lookup_uint8_t(const uint8_t *table, uint16_t table_len, uint16_t secret_index) {
    uint8_t result = 0;
    uint8_t mask;

    for (uint16_t i = 0; i < table_len; ++i) {
        mask = (uint8_t) (0u - (uint8_t) utils_are_equal_uint32_t(i, secret_index));
        result |= (uint8_t) (table[i] & mask);
    }
    return result;
}

// memory cleaning

// set len bytes of buffer to zero, in a way that the compiler is not allowed to remove
void utils_secure_zero(void *buffer, uint16_t len) {
    volatile unsigned char *p = buffer;

    for (uint16_t i = 0; i < len; ++i)
        p[i] = 0;
}
