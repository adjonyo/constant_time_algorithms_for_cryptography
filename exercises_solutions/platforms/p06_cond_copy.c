#include <stdint.h>

#define EX_P06_WORDS 8

// An integer of 256 bits, least significant word first.
typedef struct {
    uint32_t value[EX_P06_WORDS];
} ex_p06_element_t;

// p = 2^256 - 2^224 + 2^192 + 2^96 - 1
static const ex_p06_element_t ex_p06_modulus = {
    {0xffffffffu, 0xffffffffu, 0xffffffffu, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000001u, 0xffffffffu}
};

// c = a + b, as 256-bit integers, the carry is returned
uint32_t ex_p06_add_words(ex_p06_element_t *c, const ex_p06_element_t *a, const ex_p06_element_t *b) {
    uint64_t accumulator = 0;

    for (uint8_t i = 0; i < EX_P06_WORDS; ++i) {
        accumulator += (uint64_t) a->value[i] + b->value[i];
        c->value[i] = (uint32_t) accumulator;
        accumulator >>= 32;
    }
    return (uint32_t) accumulator;
}

// c = a - b, as 256-bit integers, the borrow is returned
uint32_t ex_p06_sub_words(ex_p06_element_t *c, const ex_p06_element_t *a, const ex_p06_element_t *b) {
    uint64_t accumulator;
    uint32_t borrow = 0;

    for (uint8_t i = 0; i < EX_P06_WORDS; ++i) {
        accumulator = (uint64_t) a->value[i] - b->value[i] - borrow;
        c->value[i] = (uint32_t) accumulator;
        borrow = (uint32_t) (accumulator >> 63u);
    }
    return borrow;
}

// The compiler does not know the value of this variable, and has to read it each time it is used.
static volatile uint32_t ex_p06_blocker = 0;

// Solution of P6: the bit goes through a value barrier before it becomes a mask, as in prime_field_mask
// of the library. The compiler cannot prove any more that the mask is all zeros or all ones.
// if bit != 0 then b = a
void ex_p06_conditional_copy(ex_p06_element_t *b, const ex_p06_element_t *a, uint32_t bit) {
    uint32_t is_non_zero = (bit | (0u - bit)) >> 31u;
    uint32_t mask = 0u - (is_non_zero ^ ex_p06_blocker);    // 0xFFFFFFFF if bit != 0, 0 otherwise

    for (uint8_t i = 0; i < EX_P06_WORDS; ++i) {
        b->value[i] ^= mask & (a->value[i] ^ b->value[i]);
    }
}

// c = a - b mod p, for a and b in [0, p): a and b are secret
void ex_p06_sub_mod(ex_p06_element_t *c, const ex_p06_element_t *a, const ex_p06_element_t *b) {
    ex_p06_element_t difference, difference_plus_p;
    uint32_t borrow;

    borrow = ex_p06_sub_words(&difference, a, b);
    ex_p06_add_words(&difference_plus_p, &difference, &ex_p06_modulus);
    // a < b if and only if the subtraction borrowed
    *c = difference;
    ex_p06_conditional_copy(c, &difference_plus_p, borrow);
}
