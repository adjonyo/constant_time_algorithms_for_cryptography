#include <stdio.h>
#include <main/constants.h>

#include "prime_field.h"

// Print functions

void prime_field_print_element(const prime_field_element_t *a) {
    printf("0x");
    for (int8_t i = PRIME_FIELD_NUMBER_OF_WORDS - 1; i >= 0; --i)
        printf("%08x ", a->value[i]);
}

// Functions common to all the primes

// c = a + b, as 256-bit integers, the carry is returned
uint32_t prime_field_add_words(prime_field_element_t *c, const prime_field_element_t *a, const prime_field_element_t *b) {
    uint64_t accumulator = 0;

    for (uint8_t i = 0; i < PRIME_FIELD_NUMBER_OF_WORDS; ++i) {
        accumulator += (uint64_t) a->value[i] + b->value[i];
        c->value[i] = (uint32_t) accumulator;
        accumulator >>= PRIME_FIELD_UNDERLYING_TYPE_BIT_SIZE;
    }
    return (uint32_t) accumulator;
}

// c = a - b, as 256-bit integers, the borrow is returned
uint32_t prime_field_sub_words(prime_field_element_t *c, const prime_field_element_t *a, const prime_field_element_t *b) {
    uint64_t accumulator;
    uint32_t borrow = 0;

    for (uint8_t i = 0; i < PRIME_FIELD_NUMBER_OF_WORDS; ++i) {
        accumulator = (uint64_t) a->value[i] - b->value[i] - borrow;
        c->value[i] = (uint32_t) accumulator;
        // the subtraction wrapped around if and only if the upper half is not zero
        borrow = (uint32_t) (accumulator >> 63u);
    }
    return borrow;
}


// A compiler which sees that a mask is all zeros or all ones may turn the masked operations which use it back
// into a branch on the secret bit (Apple Clang 21 does it at -O3 for the conditional copy which ends the
// subtraction modulo p). Reading a volatile variable, always zero, hides the value of the bit from the compiler.
static volatile uint32_t prime_field_optimization_blocker = 0;

// 0xFFFFFFFF if bit != 0, 0 otherwise
static uint32_t prime_field_mask(uint32_t bit) {
    uint32_t is_non_zero = (bit | (0u - bit)) >> 31u;
    return 0u - (is_non_zero ^ prime_field_optimization_blocker);
}
// if bit != 0 then b = a
uint8_t prime_field_conditional_copy(prime_field_element_t *b, const prime_field_element_t *a, uint32_t bit) {
    uint32_t mask = prime_field_mask(bit);

    for (uint8_t i = 0; i < PRIME_FIELD_NUMBER_OF_WORDS; ++i)
        b->value[i] ^= mask & (a->value[i] ^ b->value[i]);
    return SUCCESS;
}

// if bit != 0 then (a, b) = (b, a)
uint8_t prime_field_conditional_swap(prime_field_element_t *a, prime_field_element_t *b, uint32_t bit) {
    uint32_t mask = prime_field_mask(bit);
    uint32_t tmp;

    for (uint8_t i = 0; i < PRIME_FIELD_NUMBER_OF_WORDS; ++i) {
        tmp = mask & (a->value[i] ^ b->value[i]);
        a->value[i] ^= tmp;
        b->value[i] ^= tmp;
    }
    return SUCCESS;
}

// return 1 if a is 0, 0 otherwise
uint8_t prime_field_is_zero(const prime_field_element_t *a) {
    uint32_t accumulator = 0;

    for (uint8_t i = 0; i < PRIME_FIELD_NUMBER_OF_WORDS; ++i)
        accumulator |= a->value[i];
    return (uint8_t) (0x1u ^ ((accumulator | (0u - accumulator)) >> 31u));
}

// return 1 if a = b, 0 otherwise
uint8_t prime_field_are_equal(const prime_field_element_t *a, const prime_field_element_t *b) {
    uint32_t accumulator = 0;

    for (uint8_t i = 0; i < PRIME_FIELD_NUMBER_OF_WORDS; ++i)
        accumulator |= a->value[i] ^ b->value[i];
    return (uint8_t) (0x1u ^ ((accumulator | (0u - accumulator)) >> 31u));
}

// little-endian bytes to element
uint8_t prime_field_from_bytes(prime_field_element_t *a, const uint8_t bytes[PRIME_FIELD_ELEMENT_BYTE_SIZE]) {
    for (uint8_t i = 0; i < PRIME_FIELD_NUMBER_OF_WORDS; ++i) {
        a->value[i] = (uint32_t) bytes[4 * i]
                      | ((uint32_t) bytes[4 * i + 1] << 8u)
                      | ((uint32_t) bytes[4 * i + 2] << 16u)
                      | ((uint32_t) bytes[4 * i + 3] << 24u);
    }
    return SUCCESS;
}

// element to little-endian bytes
uint8_t prime_field_to_bytes(uint8_t bytes[PRIME_FIELD_ELEMENT_BYTE_SIZE], const prime_field_element_t *a) {
    for (uint8_t i = 0; i < PRIME_FIELD_NUMBER_OF_WORDS; ++i) {
        bytes[4 * i] = (uint8_t) a->value[i];
        bytes[4 * i + 1] = (uint8_t) (a->value[i] >> 8u);
        bytes[4 * i + 2] = (uint8_t) (a->value[i] >> 16u);
        bytes[4 * i + 3] = (uint8_t) (a->value[i] >> 24u);
    }
    return SUCCESS;
}

// c = a^exponent, where the exponent is PUBLIC.
// Since the exponent is public, branching on its bits does not leak anything.
// multiply computes a product in the chosen field, both operands being in [0, 2^256).
static void prime_field_public_exponentiation(prime_field_element_t *c, const prime_field_element_t *a,
                                              const prime_field_element_t *one,
                                              const prime_field_element_t *public_exponent,
                                              uint8_t (*multiply)(prime_field_element_t *,
                                                                  const prime_field_element_t *,
                                                                  const prime_field_element_t *)) {
    prime_field_element_t result = *one;

    for (int16_t i = 8 * PRIME_FIELD_ELEMENT_BYTE_SIZE - 1; i >= 0; --i) {
        multiply(&result, &result, &result);
        if ((public_exponent->value[i / 32] >> (i % 32)) & 0x1u)
            multiply(&result, &result, a);
    }
    *c = result;
}

// Generic prime: Montgomery arithmetic

// p = 2^256 - 2^224 + 2^192 + 2^96 - 1
static const prime_field_element_t prime_field_p256_modulus = {
        {0xffffffffu, 0xffffffffu, 0xffffffffu, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000001u, 0xffffffffu}
};

// p - 2
static const prime_field_element_t prime_field_p256_modulus_minus_two = {
        {0xfffffffdu, 0xffffffffu, 0xffffffffu, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000001u, 0xffffffffu}
};

// R^2 mod p, with R = 2^256
static const prime_field_element_t prime_field_p256_r_squared = {
        {0x00000003u, 0x00000000u, 0xffffffffu, 0xfffffffbu, 0xfffffffeu, 0xffffffffu, 0xfffffffdu, 0x00000004u}
};

// -p^(-1) mod 2^32
#define PRIME_FIELD_P256_MINUS_INVERSE_OF_MODULUS 0x00000001u

// c = a + b mod p
uint8_t prime_field_p256_add(prime_field_element_t *c, const prime_field_element_t *a, const prime_field_element_t *b) {
    prime_field_element_t sum, sum_minus_p;
    uint32_t carry, borrow;

    carry = prime_field_add_words(&sum, a, b);
    borrow = prime_field_sub_words(&sum_minus_p, &sum, &prime_field_p256_modulus);
    // sum >= p if and only if the addition overflowed or the subtraction did not borrow
    *c = sum;
    prime_field_conditional_copy(c, &sum_minus_p, carry | (0x1u ^ borrow));
    return SUCCESS;
}

// c = a - b mod p
uint8_t prime_field_p256_sub(prime_field_element_t *c, const prime_field_element_t *a, const prime_field_element_t *b) {
    prime_field_element_t difference, difference_plus_p;
    uint32_t borrow;

    borrow = prime_field_sub_words(&difference, a, b);
    prime_field_add_words(&difference_plus_p, &difference, &prime_field_p256_modulus);
    // a < b if and only if the subtraction borrowed
    *c = difference;
    prime_field_conditional_copy(c, &difference_plus_p, borrow);
    return SUCCESS;
}

// c = a * b * 2^(-256) mod p
// Coarsely Integrated Operand Scanning (CIOS) Montgomery multiplication
uint8_t prime_field_p256_montgomery_mul(prime_field_element_t *c, const prime_field_element_t *a, const prime_field_element_t *b) {
    uint32_t t[PRIME_FIELD_NUMBER_OF_WORDS + 2] = {0};
    prime_field_element_t result, result_minus_p;
    uint64_t accumulator;
    uint32_t carry, m, borrow;

    for (uint8_t i = 0; i < PRIME_FIELD_NUMBER_OF_WORDS; ++i) {
        // t = t + a * b[i]
        carry = 0;
        for (uint8_t j = 0; j < PRIME_FIELD_NUMBER_OF_WORDS; ++j) {
            accumulator = (uint64_t) a->value[j] * b->value[i] + t[j] + carry;
            t[j] = (uint32_t) accumulator;
            carry = (uint32_t) (accumulator >> 32u);
        }
        accumulator = (uint64_t) t[PRIME_FIELD_NUMBER_OF_WORDS] + carry;
        t[PRIME_FIELD_NUMBER_OF_WORDS] = (uint32_t) accumulator;
        t[PRIME_FIELD_NUMBER_OF_WORDS + 1] = (uint32_t) (accumulator >> 32u);

        // t = (t + m * p) / 2^32, where m is chosen so that the division is exact
        m = t[0] * PRIME_FIELD_P256_MINUS_INVERSE_OF_MODULUS;
        accumulator = (uint64_t) m * prime_field_p256_modulus.value[0] + t[0];
        carry = (uint32_t) (accumulator >> 32u);
        for (uint8_t j = 1; j < PRIME_FIELD_NUMBER_OF_WORDS; ++j) {
            accumulator = (uint64_t) m * prime_field_p256_modulus.value[j] + t[j] + carry;
            t[j - 1] = (uint32_t) accumulator;
            carry = (uint32_t) (accumulator >> 32u);
        }
        accumulator = (uint64_t) t[PRIME_FIELD_NUMBER_OF_WORDS] + carry;
        t[PRIME_FIELD_NUMBER_OF_WORDS - 1] = (uint32_t) accumulator;
        t[PRIME_FIELD_NUMBER_OF_WORDS] = t[PRIME_FIELD_NUMBER_OF_WORDS + 1] + (uint32_t) (accumulator >> 32u);
    }

    // t < 2p: final conditional subtraction
    for (uint8_t i = 0; i < PRIME_FIELD_NUMBER_OF_WORDS; ++i)
        result.value[i] = t[i];
    borrow = prime_field_sub_words(&result_minus_p, &result, &prime_field_p256_modulus);
    prime_field_conditional_copy(&result, &result_minus_p, t[PRIME_FIELD_NUMBER_OF_WORDS] | (0x1u ^ borrow));
    *c = result;

    return SUCCESS;
}

// c = a * 2^256 mod p
uint8_t prime_field_p256_to_montgomery(prime_field_element_t *c, const prime_field_element_t *a) {
    return prime_field_p256_montgomery_mul(c, a, &prime_field_p256_r_squared);
}

// c = a * 2^(-256) mod p
uint8_t prime_field_p256_from_montgomery(prime_field_element_t *c, const prime_field_element_t *a) {
    const prime_field_element_t one = {{1, 0, 0, 0, 0, 0, 0, 0}};

    return prime_field_p256_montgomery_mul(c, a, &one);
}

// c = a * b mod p
uint8_t prime_field_p256_mul(prime_field_element_t *c, const prime_field_element_t *a, const prime_field_element_t *b) {
    prime_field_element_t tmp;

    // tmp = a * b * R^(-1), c = tmp * R^2 * R^(-1) = a * b
    prime_field_p256_montgomery_mul(&tmp, a, b);
    prime_field_p256_montgomery_mul(c, &tmp, &prime_field_p256_r_squared);
    return SUCCESS;
}

// c = a^(-1) mod p = a^(p-2) mod p (the inverse of 0 is 0)
uint8_t prime_field_p256_inv(prime_field_element_t *c, const prime_field_element_t *a) {
    prime_field_element_t a_montgomery, one_montgomery, result;
    const prime_field_element_t one = {{1, 0, 0, 0, 0, 0, 0, 0}};

    prime_field_p256_to_montgomery(&a_montgomery, a);
    prime_field_p256_to_montgomery(&one_montgomery, &one);
    prime_field_public_exponentiation(&result, &a_montgomery, &one_montgomery,
                                      &prime_field_p256_modulus_minus_two, prime_field_p256_montgomery_mul);
    prime_field_p256_from_montgomery(c, &result);
    return SUCCESS;
}

// Special prime: p = 2^255 - 19

static const prime_field_element_t prime_field_25519_modulus = {
        {0xffffffedu, 0xffffffffu, 0xffffffffu, 0xffffffffu, 0xffffffffu, 0xffffffffu, 0xffffffffu, 0x7fffffffu}
};

// p - 2
static const prime_field_element_t prime_field_25519_modulus_minus_two = {
        {0xffffffebu, 0xffffffffu, 0xffffffffu, 0xffffffffu, 0xffffffffu, 0xffffffffu, 0xffffffffu, 0x7fffffffu}
};

// 2^256 = 2 * 2^255 = 2 * 19 = 38 mod p
#define PRIME_FIELD_25519_TWO_TO_THE_256 38u

// c = a + small, as 256-bit integers, the carry is returned
static uint32_t prime_field_add_small(prime_field_element_t *c, const prime_field_element_t *a, uint32_t small) {
    uint64_t accumulator = small;

    for (uint8_t i = 0; i < PRIME_FIELD_NUMBER_OF_WORDS; ++i) {
        accumulator += a->value[i];
        c->value[i] = (uint32_t) accumulator;
        accumulator >>= 32u;
    }
    return (uint32_t) accumulator;
}

// c = a - small, as 256-bit integers, the borrow is returned
static uint32_t prime_field_sub_small(prime_field_element_t *c, const prime_field_element_t *a, uint32_t small) {
    uint64_t accumulator;
    uint32_t borrow = small;

    for (uint8_t i = 0; i < PRIME_FIELD_NUMBER_OF_WORDS; ++i) {
        accumulator = (uint64_t) a->value[i] - borrow;
        c->value[i] = (uint32_t) accumulator;
        borrow = (uint32_t) (accumulator >> 63u);
    }
    return borrow;
}

// c = a + b mod p
uint8_t prime_field_25519_add(prime_field_element_t *c, const prime_field_element_t *a, const prime_field_element_t *b) {
    uint32_t carry;

    // a + b = carry * 2^256 + c = carry * 38 + c mod p
    carry = prime_field_add_words(c, a, b);
    carry = prime_field_add_small(c, c, PRIME_FIELD_25519_TWO_TO_THE_256 * carry);
    // if there is a second carry, then c < 38, and a third carry is impossible
    prime_field_add_small(c, c, PRIME_FIELD_25519_TWO_TO_THE_256 * carry);
    return SUCCESS;
}

// c = a - b mod p
uint8_t prime_field_25519_sub(prime_field_element_t *c, const prime_field_element_t *a, const prime_field_element_t *b) {
    uint32_t borrow;

    // a - b = c - borrow * 2^256 = c - borrow * 38 mod p
    borrow = prime_field_sub_words(c, a, b);
    borrow = prime_field_sub_small(c, c, PRIME_FIELD_25519_TWO_TO_THE_256 * borrow);
    // if there is a second borrow, then c >= 2^256 - 38, and a third borrow is impossible
    prime_field_sub_small(c, c, PRIME_FIELD_25519_TWO_TO_THE_256 * borrow);
    return SUCCESS;
}

// c = a * b mod p
uint8_t prime_field_25519_mul(prime_field_element_t *c, const prime_field_element_t *a, const prime_field_element_t *b) {
    uint32_t product[2 * PRIME_FIELD_NUMBER_OF_WORDS] = {0};
    prime_field_element_t result;
    uint64_t accumulator;
    uint32_t carry;

    // schoolbook multiplication: product = a * b, a 512-bit integer
    for (uint8_t i = 0; i < PRIME_FIELD_NUMBER_OF_WORDS; ++i) {
        carry = 0;
        for (uint8_t j = 0; j < PRIME_FIELD_NUMBER_OF_WORDS; ++j) {
            accumulator = (uint64_t) a->value[j] * b->value[i] + product[i + j] + carry;
            product[i + j] = (uint32_t) accumulator;
            carry = (uint32_t) (accumulator >> 32u);
        }
        product[i + PRIME_FIELD_NUMBER_OF_WORDS] = carry;
    }

    // reduction: high * 2^256 + low = high * 38 + low mod p
    accumulator = 0;
    for (uint8_t i = 0; i < PRIME_FIELD_NUMBER_OF_WORDS; ++i) {
        accumulator += (uint64_t) product[i + PRIME_FIELD_NUMBER_OF_WORDS] * PRIME_FIELD_25519_TWO_TO_THE_256 + product[i];
        result.value[i] = (uint32_t) accumulator;
        accumulator >>= 32u;
    }
    // the carry is at most 38: fold it again, twice
    carry = prime_field_add_small(&result, &result, PRIME_FIELD_25519_TWO_TO_THE_256 * (uint32_t) accumulator);
    prime_field_add_small(&result, &result, PRIME_FIELD_25519_TWO_TO_THE_256 * carry);
    *c = result;

    return SUCCESS;
}

// c = a mod p, with c in [0, p)
uint8_t prime_field_25519_reduce(prime_field_element_t *c, const prime_field_element_t *a) {
    prime_field_element_t result = *a, result_minus_p;
    uint32_t borrow;

    // a < 2^256 = 2p + 38: at most two subtractions of p are needed
    for (uint8_t i = 0; i < 2; ++i) {
        borrow = prime_field_sub_words(&result_minus_p, &result, &prime_field_25519_modulus);
        prime_field_conditional_copy(&result, &result_minus_p, 0x1u ^ borrow);
    }
    *c = result;
    return SUCCESS;
}

// c = a^(-1) mod p = a^(p-2) mod p (the inverse of 0 is 0)
uint8_t prime_field_25519_inv(prime_field_element_t *c, const prime_field_element_t *a) {
    const prime_field_element_t one = {{1, 0, 0, 0, 0, 0, 0, 0}};

    prime_field_public_exponentiation(c, a, &one, &prime_field_25519_modulus_minus_two, prime_field_25519_mul);
    return SUCCESS;
}

// Elliptic curve scalar multiplication

// the field operations used by the Montgomery ladder: the constant-time ones, or their variable-time counterparts
typedef struct {
    uint8_t (*add)(prime_field_element_t *, const prime_field_element_t *, const prime_field_element_t *);
    uint8_t (*sub)(prime_field_element_t *, const prime_field_element_t *, const prime_field_element_t *);
    uint8_t (*mul)(prime_field_element_t *, const prime_field_element_t *, const prime_field_element_t *);
    uint8_t (*reduce)(prime_field_element_t *, const prime_field_element_t *);
    uint8_t (*conditional_swap)(prime_field_element_t *, prime_field_element_t *, uint32_t);
} prime_field_ladder_operations_t;

// The X25519 function of RFC 7748: Montgomery ladder on the curve y^2 = x^3 + 486662 x^2 + x.
// The scalar is secret: the ladder executes the same field operations for each of its bits,
// and the only dependency on the bit is the conditional swap.
static void prime_field_x25519_ladder(uint8_t output[PRIME_FIELD_ELEMENT_BYTE_SIZE],
                                      const uint8_t scalar[PRIME_FIELD_ELEMENT_BYTE_SIZE],
                                      const uint8_t u_coordinate[PRIME_FIELD_ELEMENT_BYTE_SIZE],
                                      const prime_field_ladder_operations_t *field) {
    const prime_field_element_t a24 = {{121665, 0, 0, 0, 0, 0, 0, 0}};
    prime_field_element_t k, x1, x2 = {{1}}, z2 = {{0}}, x3, z3 = {{1}};
    prime_field_element_t a, aa, b, bb, e, c, d, da, cb, tmp;
    uint32_t swap = 0, bit;

    // decode the scalar: clear the 3 lowest bits and the highest bit, set the second highest bit
    prime_field_from_bytes(&k, scalar);
    k.value[0] &= 0xfffffff8u;
    k.value[7] &= 0x7fffffffu;
    k.value[7] |= 0x40000000u;

    // decode the u-coordinate: the highest bit is ignored
    prime_field_from_bytes(&x1, u_coordinate);
    x1.value[7] &= 0x7fffffffu;
    x3 = x1;

    for (int16_t t = 254; t >= 0; --t) {
        bit = (k.value[t / 32] >> (t % 32)) & 0x1u;
        swap ^= bit;
        field->conditional_swap(&x2, &x3, swap);
        field->conditional_swap(&z2, &z3, swap);
        swap = bit;

        field->add(&a, &x2, &z2);
        field->mul(&aa, &a, &a);
        field->sub(&b, &x2, &z2);
        field->mul(&bb, &b, &b);
        field->sub(&e, &aa, &bb);
        field->add(&c, &x3, &z3);
        field->sub(&d, &x3, &z3);
        field->mul(&da, &d, &a);
        field->mul(&cb, &c, &b);

        field->add(&tmp, &da, &cb);
        field->mul(&x3, &tmp, &tmp);
        field->sub(&tmp, &da, &cb);
        field->mul(&tmp, &tmp, &tmp);
        field->mul(&z3, &x1, &tmp);
        field->mul(&x2, &aa, &bb);
        field->mul(&tmp, &a24, &e);
        field->add(&tmp, &aa, &tmp);
        field->mul(&z2, &e, &tmp);
    }
    field->conditional_swap(&x2, &x3, swap);
    field->conditional_swap(&z2, &z3, swap);

    // output = x2 / z2: the exponent p - 2 of the inversion is public
    x3 = (prime_field_element_t) {{1, 0, 0, 0, 0, 0, 0, 0}};
    prime_field_public_exponentiation(&z2, &z2, &x3, &prime_field_25519_modulus_minus_two, field->mul);
    field->mul(&x2, &x2, &z2);
    field->reduce(&x2, &x2);
    prime_field_to_bytes(output, &x2);
}

uint8_t prime_field_x25519(uint8_t output[PRIME_FIELD_ELEMENT_BYTE_SIZE],
                           const uint8_t scalar[PRIME_FIELD_ELEMENT_BYTE_SIZE],
                           const uint8_t u_coordinate[PRIME_FIELD_ELEMENT_BYTE_SIZE]) {
    const prime_field_ladder_operations_t field = {
            prime_field_25519_add, prime_field_25519_sub, prime_field_25519_mul,
            prime_field_25519_reduce, prime_field_conditional_swap
    };

    prime_field_x25519_ladder(output, scalar, u_coordinate, &field);
    return SUCCESS;
}

// Exponentiation with a secret exponent

// c = a^exponent mod 2^255 - 19, for a secret exponent of 256 bits
// The multiplication by a is always computed, and its result is kept or discarded with a mask:
// the sequence of field operations does not depend on the exponent.
uint8_t prime_field_25519_pow(prime_field_element_t *c, const prime_field_element_t *a, const prime_field_element_t *exponent) {
    prime_field_element_t result = {{1, 0, 0, 0, 0, 0, 0, 0}}, product;

    for (int16_t i = 8 * PRIME_FIELD_ELEMENT_BYTE_SIZE - 1; i >= 0; --i) {
        prime_field_25519_mul(&result, &result, &result);
        prime_field_25519_mul(&product, &result, a);
        prime_field_conditional_copy(&result, &product, (exponent->value[i / 32] >> (i % 32)) & 0x1u);
    }
    *c = result;
    return SUCCESS;
}

// Variable-time counterparts

static uint16_t prime_field_operation_count = 0;

uint16_t prime_field_not_constant_time_operation_count(void) {
    return prime_field_operation_count;
}

// return 1 if a < b, as 256-bit integers
// NOT CONSTANT TIME: the comparison starts from the most significant word and stops at the first difference.
uint8_t prime_field_is_less_than_not_constant_time(const prime_field_element_t *a, const prime_field_element_t *b) {
    for (int8_t i = PRIME_FIELD_NUMBER_OF_WORDS - 1; i >= 0; --i) {
        if (a->value[i] < b->value[i])
            return 1;
        if (a->value[i] > b->value[i])
            return 0;
    }
    return 0;
}

// NOT CONSTANT TIME: branch on the secret bit.
uint8_t prime_field_conditional_copy_not_constant_time(prime_field_element_t *b, const prime_field_element_t *a, uint32_t bit) {
    if (bit)
        *b = *a;
    return SUCCESS;
}

// NOT CONSTANT TIME: branch on the secret bit.
uint8_t prime_field_conditional_swap_not_constant_time(prime_field_element_t *a, prime_field_element_t *b, uint32_t bit) {
    prime_field_element_t tmp;

    if (bit) {
        tmp = *a;
        *a = *b;
        *b = tmp;
    }
    return SUCCESS;
}

// NOT CONSTANT TIME: the loop stops at the first word which is not zero.
uint8_t prime_field_is_zero_not_constant_time(const prime_field_element_t *a) {
    for (uint8_t i = 0; i < PRIME_FIELD_NUMBER_OF_WORDS; ++i) {
        if (a->value[i] != 0)
            return 0;
    }
    return 1;
}

// NOT CONSTANT TIME: the loop stops at the first word which differs.
uint8_t prime_field_are_equal_not_constant_time(const prime_field_element_t *a, const prime_field_element_t *b) {
    for (uint8_t i = 0; i < PRIME_FIELD_NUMBER_OF_WORDS; ++i) {
        if (a->value[i] != b->value[i])
            return 0;
    }
    return 1;
}

// c = a + b mod p
// NOT CONSTANT TIME: branch on the comparison of the sum with p; the subtraction is executed or not.
// The execution time reveals whether a + b >= p.
uint8_t prime_field_p256_add_not_constant_time(prime_field_element_t *c, const prime_field_element_t *a, const prime_field_element_t *b) {
    uint32_t carry = prime_field_add_words(c, a, b);

    if (carry || !prime_field_is_less_than_not_constant_time(c, &prime_field_p256_modulus))
        prime_field_sub_words(c, c, &prime_field_p256_modulus);
    return SUCCESS;
}

// c = a - b mod p
// NOT CONSTANT TIME: branch on the borrow; the addition of p is executed or not.
uint8_t prime_field_p256_sub_not_constant_time(prime_field_element_t *c, const prime_field_element_t *a, const prime_field_element_t *b) {
    uint32_t borrow = prime_field_sub_words(c, a, b);

    if (borrow)
        prime_field_add_words(c, c, &prime_field_p256_modulus);
    return SUCCESS;
}

// c = a * b * 2^(-256) mod p
// NOT CONSTANT TIME: the final subtraction of p is executed only when the result is not smaller than p.
// This "extra reduction" depends on the operands, and it is the basis of classical timing attacks on RSA.
uint8_t prime_field_p256_montgomery_mul_not_constant_time(prime_field_element_t *c, const prime_field_element_t *a, const prime_field_element_t *b) {
    uint32_t t[PRIME_FIELD_NUMBER_OF_WORDS + 2] = {0};
    prime_field_element_t result;
    uint64_t accumulator;
    uint32_t carry, m;

    prime_field_operation_count = 0;
    for (uint8_t i = 0; i < PRIME_FIELD_NUMBER_OF_WORDS; ++i) {
        carry = 0;
        for (uint8_t j = 0; j < PRIME_FIELD_NUMBER_OF_WORDS; ++j) {
            accumulator = (uint64_t) a->value[j] * b->value[i] + t[j] + carry;
            t[j] = (uint32_t) accumulator;
            carry = (uint32_t) (accumulator >> 32u);
        }
        accumulator = (uint64_t) t[PRIME_FIELD_NUMBER_OF_WORDS] + carry;
        t[PRIME_FIELD_NUMBER_OF_WORDS] = (uint32_t) accumulator;
        t[PRIME_FIELD_NUMBER_OF_WORDS + 1] = (uint32_t) (accumulator >> 32u);

        m = t[0] * PRIME_FIELD_P256_MINUS_INVERSE_OF_MODULUS;
        accumulator = (uint64_t) m * prime_field_p256_modulus.value[0] + t[0];
        carry = (uint32_t) (accumulator >> 32u);
        for (uint8_t j = 1; j < PRIME_FIELD_NUMBER_OF_WORDS; ++j) {
            accumulator = (uint64_t) m * prime_field_p256_modulus.value[j] + t[j] + carry;
            t[j - 1] = (uint32_t) accumulator;
            carry = (uint32_t) (accumulator >> 32u);
        }
        accumulator = (uint64_t) t[PRIME_FIELD_NUMBER_OF_WORDS] + carry;
        t[PRIME_FIELD_NUMBER_OF_WORDS - 1] = (uint32_t) accumulator;
        t[PRIME_FIELD_NUMBER_OF_WORDS] = t[PRIME_FIELD_NUMBER_OF_WORDS + 1] + (uint32_t) (accumulator >> 32u);
    }

    for (uint8_t i = 0; i < PRIME_FIELD_NUMBER_OF_WORDS; ++i)
        result.value[i] = t[i];
    // final subtraction, only if needed
    if (t[PRIME_FIELD_NUMBER_OF_WORDS] || !prime_field_is_less_than_not_constant_time(&result, &prime_field_p256_modulus)) {
        prime_field_sub_words(&result, &result, &prime_field_p256_modulus);
        prime_field_operation_count = 1;
    }
    *c = result;
    return SUCCESS;
}

// NOT CONSTANT TIME: see prime_field_p256_montgomery_mul_not_constant_time.
uint8_t prime_field_p256_mul_not_constant_time(prime_field_element_t *c, const prime_field_element_t *a, const prime_field_element_t *b) {
    prime_field_element_t tmp;

    prime_field_p256_montgomery_mul_not_constant_time(&tmp, a, b);
    prime_field_p256_montgomery_mul_not_constant_time(c, &tmp, &prime_field_p256_r_squared);
    return SUCCESS;
}

// c = a + b mod 2^255 - 19 (weak reduction)
// NOT CONSTANT TIME: the carry is folded "while there is one": the number of iterations depends on the operands.
uint8_t prime_field_25519_add_not_constant_time(prime_field_element_t *c, const prime_field_element_t *a, const prime_field_element_t *b) {
    uint32_t carry = prime_field_add_words(c, a, b);

    while (carry)
        carry = prime_field_add_small(c, c, PRIME_FIELD_25519_TWO_TO_THE_256 * carry);
    return SUCCESS;
}

// c = a - b mod 2^255 - 19 (weak reduction)
// NOT CONSTANT TIME: the borrow is folded "while there is one".
uint8_t prime_field_25519_sub_not_constant_time(prime_field_element_t *c, const prime_field_element_t *a, const prime_field_element_t *b) {
    uint32_t borrow = prime_field_sub_words(c, a, b);

    while (borrow)
        borrow = prime_field_sub_small(c, c, PRIME_FIELD_25519_TWO_TO_THE_256 * borrow);
    return SUCCESS;
}

// c = a * b mod 2^255 - 19 (weak reduction)
// NOT CONSTANT TIME: the high part is folded "while there is a carry".
uint8_t prime_field_25519_mul_not_constant_time(prime_field_element_t *c, const prime_field_element_t *a, const prime_field_element_t *b) {
    uint32_t product[2 * PRIME_FIELD_NUMBER_OF_WORDS] = {0};
    prime_field_element_t result;
    uint64_t accumulator;
    uint32_t carry;

    for (uint8_t i = 0; i < PRIME_FIELD_NUMBER_OF_WORDS; ++i) {
        carry = 0;
        for (uint8_t j = 0; j < PRIME_FIELD_NUMBER_OF_WORDS; ++j) {
            accumulator = (uint64_t) a->value[j] * b->value[i] + product[i + j] + carry;
            product[i + j] = (uint32_t) accumulator;
            carry = (uint32_t) (accumulator >> 32u);
        }
        product[i + PRIME_FIELD_NUMBER_OF_WORDS] = carry;
    }

    accumulator = 0;
    for (uint8_t i = 0; i < PRIME_FIELD_NUMBER_OF_WORDS; ++i) {
        accumulator += (uint64_t) product[i + PRIME_FIELD_NUMBER_OF_WORDS] * PRIME_FIELD_25519_TWO_TO_THE_256 + product[i];
        result.value[i] = (uint32_t) accumulator;
        accumulator >>= 32u;
    }
    carry = (uint32_t) accumulator;
    while (carry)
        carry = prime_field_add_small(&result, &result, PRIME_FIELD_25519_TWO_TO_THE_256 * carry);
    *c = result;
    return SUCCESS;
}

// c = a mod p, with c in [0, p)
// NOT CONSTANT TIME: p is subtracted "while the value is not smaller than p":
// the number of subtractions (0, 1 or 2), and the early exit of the comparison, depend on the value.
uint8_t prime_field_25519_reduce_not_constant_time(prime_field_element_t *c, const prime_field_element_t *a) {
    prime_field_element_t result = *a;

    prime_field_operation_count = 0;
    while (!prime_field_is_less_than_not_constant_time(&result, &prime_field_25519_modulus)) {
        prime_field_sub_words(&result, &result, &prime_field_25519_modulus);
        prime_field_operation_count++;
    }
    *c = result;
    return SUCCESS;
}

// c = a^exponent mod 2^255 - 19: square and multiply
// NOT CONSTANT TIME: branch on each bit of the secret exponent; the multiplication is executed only for the bits equal to 1.
uint8_t prime_field_25519_pow_not_constant_time(prime_field_element_t *c, const prime_field_element_t *a, const prime_field_element_t *exponent) {
    prime_field_element_t result = {{1, 0, 0, 0, 0, 0, 0, 0}};

    prime_field_operation_count = 0;
    for (int16_t i = 8 * PRIME_FIELD_ELEMENT_BYTE_SIZE - 1; i >= 0; --i) {
        prime_field_25519_mul(&result, &result, &result);
        if ((exponent->value[i / 32] >> (i % 32)) & 0x1u) {
            prime_field_25519_mul(&result, &result, a);
            prime_field_operation_count++;
        }
    }
    *c = result;
    return SUCCESS;
}

// NOT CONSTANT TIME: the ladder itself is the same, but each of its steps leaks:
// the swap is a branch on a bit of the secret scalar, and the field operations are the variable-time ones.
uint8_t prime_field_x25519_not_constant_time(uint8_t output[PRIME_FIELD_ELEMENT_BYTE_SIZE],
                                             const uint8_t scalar[PRIME_FIELD_ELEMENT_BYTE_SIZE],
                                             const uint8_t u_coordinate[PRIME_FIELD_ELEMENT_BYTE_SIZE]) {
    const prime_field_ladder_operations_t field = {
            prime_field_25519_add_not_constant_time, prime_field_25519_sub_not_constant_time,
            prime_field_25519_mul_not_constant_time, prime_field_25519_reduce_not_constant_time,
            prime_field_conditional_swap_not_constant_time
    };

    prime_field_x25519_ladder(output, scalar, u_coordinate, &field);
    return SUCCESS;
}

// Constant-time gcd and modular inversion with division steps
// (D. J. Bernstein and B.-Y. Yang, "Fast constant-time gcd computation and modular inversion", TCHES 2019)
//
// For an odd integer f, an integer g and an integer delta, a division step is
//     divstep(delta, f, g) = (1 - delta, g, (g - f) / 2)             if delta > 0 and g is odd,
//                            (1 + delta, f, (g + (g mod 2) f) / 2)   otherwise.
// f stays odd, gcd(f, g) does not change, and after enough steps g = 0 and f = +gcd or -gcd.
// The number of steps which is enough depends only on the size of the inputs: for f and g below 2^d with d >= 46,
// it is floor((49 d + 57) / 17) (Theorem 11.2 of the paper), i.e. 741 steps for d = 256.
// The steps are therefore executed a fixed number of times, and each step is computed with masks.

#define PRIME_FIELD_DIVSTEPS 741u
// the steps are also executed in batches of 30: 25 batches are 750 steps (the extra steps do nothing, since g = 0)
#define PRIME_FIELD_DIVSTEPS_BATCH_SIZE 30u
#define PRIME_FIELD_DIVSTEPS_BATCHES 25u
#define PRIME_FIELD_WIDE_NUMBER_OF_WORDS 10u

// a signed integer of 320 bits in two's complement, least significant word first:
// f and g can be negative, and they are multiplied by numbers of 31 bits in the batched version
typedef struct {
    uint32_t value[PRIME_FIELD_WIDE_NUMBER_OF_WORDS];
} prime_field_wide_t;

static void prime_field_wide_from_element(prime_field_wide_t *w, const prime_field_element_t *a) {
    for (uint8_t i = 0; i < PRIME_FIELD_NUMBER_OF_WORDS; ++i)
        w->value[i] = a->value[i];
    for (uint8_t i = PRIME_FIELD_NUMBER_OF_WORDS; i < PRIME_FIELD_WIDE_NUMBER_OF_WORDS; ++i)
        w->value[i] = 0;
}

// c = a + (b & mask), where mask is all zeros or all ones
static void prime_field_wide_add_masked(prime_field_wide_t *c, const prime_field_wide_t *a, const prime_field_wide_t *b,
                                        uint32_t mask) {
    uint64_t accumulator = 0;
    for (uint8_t i = 0; i < PRIME_FIELD_WIDE_NUMBER_OF_WORDS; ++i) {
        accumulator += (uint64_t) a->value[i] + (b->value[i] & mask);
        c->value[i] = (uint32_t) accumulator;
        accumulator >>= 32u;
    }
}

// a = -a if mask is all ones, a is unchanged if mask is zero: -a = (a xor mask) + (mask & 1)
static void prime_field_wide_conditional_negate(prime_field_wide_t *a, uint32_t mask) {
    uint64_t accumulator = mask & 0x1u;
    for (uint8_t i = 0; i < PRIME_FIELD_WIDE_NUMBER_OF_WORDS; ++i) {
        accumulator += (uint64_t) (a->value[i] ^ mask);
        a->value[i] = (uint32_t) accumulator;
        accumulator >>= 32u;
    }
}

static void prime_field_wide_conditional_swap(prime_field_wide_t *a, prime_field_wide_t *b, uint32_t mask) {
    uint32_t difference;
    for (uint8_t i = 0; i < PRIME_FIELD_WIDE_NUMBER_OF_WORDS; ++i) {
        difference = mask & (a->value[i] ^ b->value[i]);
        a->value[i] ^= difference;
        b->value[i] ^= difference;
    }
}

// a = a / 2^shift, for 0 < shift < 32 (arithmetic shift: the sign is kept)
static void prime_field_wide_shift_right(prime_field_wide_t *a, uint8_t shift) {
    uint32_t sign = 0u - (a->value[PRIME_FIELD_WIDE_NUMBER_OF_WORDS - 1] >> 31u);
    for (uint8_t i = 0; i < PRIME_FIELD_WIDE_NUMBER_OF_WORDS - 1; ++i)
        a->value[i] = (a->value[i] >> shift) | (a->value[i + 1] << (32u - shift));
    a->value[PRIME_FIELD_WIDE_NUMBER_OF_WORDS - 1] =
            (a->value[PRIME_FIELD_WIDE_NUMBER_OF_WORDS - 1] >> shift) | (sign << (32u - shift));
}

// c = a * factor, for a signed factor with |factor| <= 2^30.
// In two's complement the product by |factor| can be computed as if a were unsigned, modulo 2^320
static void prime_field_wide_mul_small(prime_field_wide_t *c, const prime_field_wide_t *a, int32_t factor) {
    uint32_t sign = 0u - ((uint32_t) factor >> 31u);
    uint32_t magnitude = ((uint32_t) factor ^ sign) - sign;
    uint64_t accumulator = 0;
    for (uint8_t i = 0; i < PRIME_FIELD_WIDE_NUMBER_OF_WORDS; ++i) {
        accumulator += (uint64_t) a->value[i] * magnitude;
        c->value[i] = (uint32_t) accumulator;
        accumulator >>= 32u;
    }
    prime_field_wide_conditional_negate(c, sign);
}

// 1 if delta > 0, 0 otherwise, for |delta| < 2^31
static uint32_t prime_field_is_positive(int32_t delta) {
    return (0u - (uint32_t) delta) >> 31u;
}

// c = -a mod m, for a in [0, m)
static void prime_field_neg_mod(prime_field_element_t *c, const prime_field_element_t *a, const prime_field_element_t *m) {
    prime_field_element_t zero = {{0}}, difference, difference_plus_m;
    uint32_t borrow = prime_field_sub_words(&difference, &zero, a);
    prime_field_add_words(&difference_plus_m, &difference, m);
    prime_field_conditional_copy(&difference, &difference_plus_m, borrow);
    *c = difference;
}

// c = (a + (b & mask)) / 2 mod m, for a and b in [0, m) and m odd
static void prime_field_add_masked_half_mod(prime_field_element_t *c, const prime_field_element_t *a,
                                            const prime_field_element_t *b, uint32_t mask, const prime_field_element_t *m) {
    prime_field_element_t masked, sum, sum_minus_m;
    uint32_t carry, borrow, is_odd;
    for (uint8_t i = 0; i < PRIME_FIELD_NUMBER_OF_WORDS; ++i)
        masked.value[i] = b->value[i] & mask;
    // sum = a + b mod m
    carry = prime_field_add_words(&sum, a, &masked);
    borrow = prime_field_sub_words(&sum_minus_m, &sum, m);
    prime_field_conditional_copy(&sum, &sum_minus_m, carry | (0x1u ^ borrow));
    // an odd value is made even by adding m, which does not change its class, then the 257-bit value is halved
    is_odd = prime_field_mask(sum.value[0] & 0x1u);
    for (uint8_t i = 0; i < PRIME_FIELD_NUMBER_OF_WORDS; ++i)
        masked.value[i] = m->value[i] & is_odd;
    carry = prime_field_add_words(&sum, &sum, &masked);
    for (uint8_t i = 0; i < PRIME_FIELD_NUMBER_OF_WORDS - 1; ++i)
        c->value[i] = (sum.value[i] >> 1u) | (sum.value[i + 1] << 31u);
    c->value[PRIME_FIELD_NUMBER_OF_WORDS - 1] = (sum.value[PRIME_FIELD_NUMBER_OF_WORDS - 1] >> 1u) | (carry << 31u);
}

// c = |f|, the low 256 bits of the absolute value of f
static void prime_field_wide_absolute_value(prime_field_element_t *c, const prime_field_wide_t *f) {
    prime_field_wide_t t = *f;
    prime_field_wide_conditional_negate(&t, 0u - (t.value[PRIME_FIELD_WIDE_NUMBER_OF_WORDS - 1] >> 31u));
    for (uint8_t i = 0; i < PRIME_FIELD_NUMBER_OF_WORDS; ++i)
        c->value[i] = t.value[i];
}

// c = gcd(a, b), for an odd a (if a is even the result is not the gcd).
// 741 division steps, each made of the same operations: nothing depends on a and b
uint8_t prime_field_gcd(prime_field_element_t *c, const prime_field_element_t *a, const prime_field_element_t *b) {
    prime_field_wide_t f, g;
    uint32_t swap, g_is_odd;
    int32_t delta = 1;

    prime_field_wide_from_element(&f, a);
    prime_field_wide_from_element(&g, b);
    for (uint16_t i = 0; i < PRIME_FIELD_DIVSTEPS; ++i) {
        g_is_odd = prime_field_mask(g.value[0] & 0x1u);
        swap = prime_field_mask(prime_field_is_positive(delta)) & g_is_odd;
        // if delta > 0 and g is odd: (delta, f, g) = (-delta, g, -f)
        delta = (int32_t) (((uint32_t) delta ^ swap) - swap);
        prime_field_wide_conditional_swap(&f, &g, swap);
        prime_field_wide_conditional_negate(&g, swap);
        // (delta, g) = (1 + delta, (g + (g mod 2) f) / 2)
        prime_field_wide_add_masked(&g, &g, &f, g_is_odd);
        prime_field_wide_shift_right(&g, 1);
        delta += 1;
    }
    prime_field_wide_absolute_value(c, &f);
    return SUCCESS;
}

// c = a^(-1) mod m, for an odd m and a in [0, m) coprime to m. The inverse of 0 is 0.
// Next to (f, g), which start at (m, a), the steps maintain d and e in [0, m) such that
//     d * a = f mod m    and    e * a = g mod m.
// At the end g = 0 and f = 1 or -1: the inverse is d or -d.
// The value a is secret, the modulus is public.
uint8_t prime_field_divsteps_inv(prime_field_element_t *c, const prime_field_element_t *a, const prime_field_element_t *m) {
    prime_field_wide_t f, g;
    prime_field_element_t d = {{0}}, e = {{1, 0, 0, 0, 0, 0, 0, 0}}, negated;
    uint32_t swap, g_is_odd;
    int32_t delta = 1;

    prime_field_wide_from_element(&f, m);
    prime_field_wide_from_element(&g, a);
    for (uint16_t i = 0; i < PRIME_FIELD_DIVSTEPS; ++i) {
        g_is_odd = prime_field_mask(g.value[0] & 0x1u);
        swap = prime_field_mask(prime_field_is_positive(delta)) & g_is_odd;
        // if delta > 0 and g is odd: (delta, f, g) = (-delta, g, -f) and (d, e) = (e, -d)
        delta = (int32_t) (((uint32_t) delta ^ swap) - swap);
        prime_field_wide_conditional_swap(&f, &g, swap);
        prime_field_wide_conditional_negate(&g, swap);
        prime_field_conditional_swap(&d, &e, swap & 0x1u);
        prime_field_neg_mod(&negated, &e, m);
        prime_field_conditional_copy(&e, &negated, swap & 0x1u);
        // (delta, g) = (1 + delta, (g + (g mod 2) f) / 2) and e = (e + (g mod 2) d) / 2
        prime_field_wide_add_masked(&g, &g, &f, g_is_odd);
        prime_field_wide_shift_right(&g, 1);
        prime_field_add_masked_half_mod(&e, &e, &d, g_is_odd, m);
        delta += 1;
    }
    // the inverse is d if f = 1, and -d if f = -1
    prime_field_neg_mod(&negated, &d, m);
    prime_field_conditional_copy(&d, &negated, f.value[PRIME_FIELD_WIDE_NUMBER_OF_WORDS - 1] >> 31u);
    *c = d;
    return SUCCESS;
}

// 30 division steps computed on the low words of f and g only (Section 10 of the paper).
// A division step depends on the lowest bit of g, and 30 steps on the 30 lowest bits of f and g.
// The steps are recorded in a matrix (u, v, q, r), such that for the complete f and g
//     2^30 * f_new = u * f + v * g    and    2^30 * g_new = q * f + r * g,
// with |u| + |v| <= 2^30 and |q| + |r| <= 2^30. Return the new value of delta.
static int32_t prime_field_divsteps_batch(int32_t matrix[4], int32_t delta, uint32_t f, uint32_t g) {
    uint32_t u = 1, v = 0, q = 0, r = 1, swap, g_is_odd, t;

    for (uint8_t i = 0; i < PRIME_FIELD_DIVSTEPS_BATCH_SIZE; ++i) {
        g_is_odd = prime_field_mask(g & 0x1u);
        swap = prime_field_mask(prime_field_is_positive(delta)) & g_is_odd;
        // if delta > 0 and g is odd: (delta, f, g) = (-delta, g, -f), and the same on the rows of the matrix
        delta = (int32_t) (((uint32_t) delta ^ swap) - swap);
        t = swap & (f ^ g); f ^= t; g ^= t; g = (g ^ swap) - swap;
        t = swap & (u ^ q); u ^= t; q ^= t; q = (q ^ swap) - swap;
        t = swap & (v ^ r); v ^= t; r ^= t; r = (r ^ swap) - swap;
        // g = (g + (g mod 2) f) / 2: instead of halving the row of g, the row of f is doubled
        g += f & g_is_odd;
        q += u & g_is_odd;
        r += v & g_is_odd;
        g >>= 1u;
        u <<= 1u;
        v <<= 1u;
        delta += 1;
    }
    matrix[0] = (int32_t) u;
    matrix[1] = (int32_t) v;
    matrix[2] = (int32_t) q;
    matrix[3] = (int32_t) r;
    return delta;
}

// c = (x * a + y * b) / 2^30, an exact division
static void prime_field_wide_combine(prime_field_wide_t *c, const prime_field_wide_t *a, int32_t x,
                                     const prime_field_wide_t *b, int32_t y) {
    prime_field_wide_t s, t;
    prime_field_wide_mul_small(&s, a, x);
    prime_field_wide_mul_small(&t, b, y);
    prime_field_wide_add_masked(c, &s, &t, 0xFFFFFFFFu);
    prime_field_wide_shift_right(c, PRIME_FIELD_DIVSTEPS_BATCH_SIZE);
}

// c = (x * a + y * b) / 2^30 mod m, with c in [0, m), for a and b in [0, m) and |x| + |y| <= 2^30.
// The division is made exact by adding the multiple k * m of m which cancels the 30 low bits
// (as in a Montgomery reduction): k = -(x * a + y * b) / m mod 2^30
static void prime_field_combine_mod(prime_field_element_t *c, const prime_field_element_t *a, int32_t x,
                                    const prime_field_element_t *b, int32_t y, const prime_field_wide_t *m,
                                    uint32_t m_inverse) {
    prime_field_wide_t s, t, wide;
    uint32_t k, borrow_free;

    prime_field_wide_from_element(&wide, a);
    prime_field_wide_mul_small(&s, &wide, x);
    prime_field_wide_from_element(&wide, b);
    prime_field_wide_mul_small(&t, &wide, y);
    prime_field_wide_add_masked(&s, &s, &t, 0xFFFFFFFFu);
    k = (0u - s.value[0] * m_inverse) & ((1u << PRIME_FIELD_DIVSTEPS_BATCH_SIZE) - 1u);
    prime_field_wide_mul_small(&t, m, (int32_t) k);
    prime_field_wide_add_masked(&s, &s, &t, 0xFFFFFFFFu);
    prime_field_wide_shift_right(&s, PRIME_FIELD_DIVSTEPS_BATCH_SIZE);
    // s is in (-m, 2m): add m if it is negative, then subtract m if it is not smaller than m
    prime_field_wide_add_masked(&s, &s, m, 0u - (s.value[PRIME_FIELD_WIDE_NUMBER_OF_WORDS - 1] >> 31u));
    t = *m;
    prime_field_wide_conditional_negate(&t, 0xFFFFFFFFu);
    prime_field_wide_add_masked(&t, &s, &t, 0xFFFFFFFFu);
    borrow_free = 0x1u ^ (t.value[PRIME_FIELD_WIDE_NUMBER_OF_WORDS - 1] >> 31u);
    prime_field_wide_conditional_swap(&s, &t, prime_field_mask(borrow_free));
    for (uint8_t i = 0; i < PRIME_FIELD_NUMBER_OF_WORDS; ++i)
        c->value[i] = s.value[i];
}

// c = a^(-1) mod m, as prime_field_divsteps_inv, with the division steps executed in batches of 30:
// the steps of a batch are computed on single words, and the 256-bit values are updated once per batch.
// This is what makes the method fast (the paper uses batches of 62 steps on 64-bit words)
uint8_t prime_field_jump_divsteps_inv(prime_field_element_t *c, const prime_field_element_t *a, const prime_field_element_t *m) {
    prime_field_wide_t f, g, new_f, modulus;
    prime_field_element_t d = {{0}}, e = {{1, 0, 0, 0, 0, 0, 0, 0}}, new_d, negated;
    int32_t matrix[4], delta = 1;
    uint32_t m_inverse = m->value[0];

    // inverse of the (public) modulus modulo 2^32, by Newton iteration: each step doubles the number of correct bits
    for (uint8_t i = 0; i < 5; ++i)
        m_inverse *= 2u - m->value[0] * m_inverse;

    prime_field_wide_from_element(&modulus, m);
    f = modulus;
    prime_field_wide_from_element(&g, a);
    for (uint8_t i = 0; i < PRIME_FIELD_DIVSTEPS_BATCHES; ++i) {
        delta = prime_field_divsteps_batch(matrix, delta, f.value[0], g.value[0]);
        prime_field_wide_combine(&new_f, &f, matrix[0], &g, matrix[1]);
        prime_field_wide_combine(&g, &f, matrix[2], &g, matrix[3]);
        f = new_f;
        prime_field_combine_mod(&new_d, &d, matrix[0], &e, matrix[1], &modulus, m_inverse);
        prime_field_combine_mod(&e, &d, matrix[2], &e, matrix[3], &modulus, m_inverse);
        d = new_d;
    }
    prime_field_neg_mod(&negated, &d, m);
    prime_field_conditional_copy(&d, &negated, f.value[PRIME_FIELD_WIDE_NUMBER_OF_WORDS - 1] >> 31u);
    *c = d;
    return SUCCESS;
}

// c = a^(-1) mod p, for p = 2^256 - 2^224 + 2^192 + 2^96 - 1 and a in [0, p) (the inverse of 0 is 0)
uint8_t prime_field_p256_divsteps_inv(prime_field_element_t *c, const prime_field_element_t *a) {
    return prime_field_jump_divsteps_inv(c, a, &prime_field_p256_modulus);
}

// c = a^(-1) mod p, for p = 2^255 - 19 and a in [0, 2^256): c is in [0, p) (the inverse of 0 is 0)
uint8_t prime_field_25519_divsteps_inv(prime_field_element_t *c, const prime_field_element_t *a) {
    prime_field_element_t reduced;
    prime_field_25519_reduce(&reduced, a);
    return prime_field_jump_divsteps_inv(c, &reduced, &prime_field_25519_modulus);
}

// Variable-time counterparts of the gcd and of the inversion

static uint8_t prime_field_wide_is_non_zero_not_constant_time(const prime_field_wide_t *a) {
    for (uint8_t i = 0; i < PRIME_FIELD_WIDE_NUMBER_OF_WORDS; ++i)
        if (a->value[i] != 0)
            return 1;
    return 0;
}

// NOT CONSTANT TIME: the division steps are executed until g = 0, and each step branches on delta and on the parity of g. The number of steps and the sequence of the branches depend on a and b.
uint8_t prime_field_gcd_not_constant_time(prime_field_element_t *c, const prime_field_element_t *a, const prime_field_element_t *b) {
    prime_field_wide_t f, g, t;
    int32_t delta = 1;

    prime_field_wide_from_element(&f, a);
    prime_field_wide_from_element(&g, b);
    prime_field_operation_count = 0;
    while (prime_field_wide_is_non_zero_not_constant_time(&g)) {
        if (delta > 0 && (g.value[0] & 0x1u)) {
            delta = -delta;
            t = f;
            f = g;
            g = t;
            prime_field_wide_conditional_negate(&g, 0xFFFFFFFFu);
        }
        if (g.value[0] & 0x1u)
            prime_field_wide_add_masked(&g, &g, &f, 0xFFFFFFFFu);
        prime_field_wide_shift_right(&g, 1);
        delta += 1;
        ++prime_field_operation_count;
    }
    prime_field_wide_absolute_value(c, &f);
    return SUCCESS;
}

// NOT CONSTANT TIME: the division steps are executed until g = 0, and each step branches on delta and on the parity of g. The number of steps and the sequence of the branches depend on the secret a.
uint8_t prime_field_divsteps_inv_not_constant_time(prime_field_element_t *c, const prime_field_element_t *a,
                                                   const prime_field_element_t *m) {
    prime_field_wide_t f, g, t;
    prime_field_element_t d = {{0}}, e = {{1, 0, 0, 0, 0, 0, 0, 0}}, swapped;
    int32_t delta = 1;

    prime_field_wide_from_element(&f, m);
    prime_field_wide_from_element(&g, a);
    prime_field_operation_count = 0;
    while (prime_field_wide_is_non_zero_not_constant_time(&g)) {
        if (delta > 0 && (g.value[0] & 0x1u)) {
            delta = -delta;
            t = f;
            f = g;
            g = t;
            prime_field_wide_conditional_negate(&g, 0xFFFFFFFFu);
            swapped = d;
            d = e;
            prime_field_neg_mod(&e, &swapped, m);
        }
        if (g.value[0] & 0x1u) {
            prime_field_wide_add_masked(&g, &g, &f, 0xFFFFFFFFu);
            prime_field_add_masked_half_mod(&e, &e, &d, 0xFFFFFFFFu, m);
        } else {
            prime_field_add_masked_half_mod(&e, &e, &d, 0, m);
        }
        prime_field_wide_shift_right(&g, 1);
        delta += 1;
        ++prime_field_operation_count;
    }
    if (f.value[PRIME_FIELD_WIDE_NUMBER_OF_WORDS - 1] >> 31u)
        prime_field_neg_mod(&d, &d, m);
    *c = d;
    return SUCCESS;
}

// NOT CONSTANT TIME: see prime_field_divsteps_inv_not_constant_time.
uint8_t prime_field_jump_divsteps_inv_not_constant_time(prime_field_element_t *c, const prime_field_element_t *a,
                                                        const prime_field_element_t *m) {
    return prime_field_divsteps_inv_not_constant_time(c, a, m);
}

// NOT CONSTANT TIME: see prime_field_divsteps_inv_not_constant_time.
uint8_t prime_field_p256_divsteps_inv_not_constant_time(prime_field_element_t *c, const prime_field_element_t *a) {
    return prime_field_divsteps_inv_not_constant_time(c, a, &prime_field_p256_modulus);
}

// NOT CONSTANT TIME: see prime_field_divsteps_inv_not_constant_time and prime_field_25519_reduce_not_constant_time.
uint8_t prime_field_25519_divsteps_inv_not_constant_time(prime_field_element_t *c, const prime_field_element_t *a) {
    prime_field_element_t reduced;
    prime_field_25519_reduce_not_constant_time(&reduced, a);
    return prime_field_divsteps_inv_not_constant_time(c, &reduced, &prime_field_25519_modulus);
}

// Conditional move and swap hardened against power analysis
// (D. Santos and M. Scott, "Side-channel safe conditional moves and swaps", ePrint 2025/935)
//
// The masked conditional move b ^= mask & (a ^ b) is constant time, but it turns the secret bit into a word of
// 32 zeros or 32 ones, and when the bit is 0 it writes back to memory the value which was already there.
// The power consumed by a register or a memory cell depends on the number of its bits which change:
// both facts can be seen in a single power or electromagnetic trace.
// Here the move is computed arithmetically, b = (1 - bit) b + bit a, with a blinding value r added to the two
// multipliers and removed afterwards:
//     b = ((1 - bit) + r) b + (bit + r) a - r (a + b)        (modulo 2^32, word by word).
// - The secret bit only changes the lowest bit of the two multipliers: r is even, so there is no carry.
// - The value is written in two steps through a volatile pointer: the compiler has to perform both writes, the
//   first one never writes back the old value, and the blinding cannot be simplified away.
// - (1 - bit) + r is computed as (~bit) & (r + 1), which the compiler cannot recognise as a selection.
// - r changes at each call (a counter, not a random number: no generator is needed). The counter is shared
//   between threads without protection: a race changes r, which does not change the result.
// - The functions must not be inlined, so that the compiler does not learn that bit is 0 or 1.
// The result is the same as the one of prime_field_conditional_copy. What these functions add is not
// measured by the constant-time tests of this library, which see timing only: see the paper for the power traces.
#define PRIME_FIELD_BLINDING_INCREMENT 0x5aa5a55au

__attribute__((noinline))
uint8_t prime_field_conditional_copy_blinded(prime_field_element_t *b, const prime_field_element_t *a, uint32_t bit) {
    static uint32_t counter = 0;
    volatile uint32_t *destination = b->value;
    uint32_t r, c0, c1, s, t, aux;

    // one bit: 1 if bit != 0
    bit = (bit | (0u - bit)) >> 31u;
    counter += PRIME_FIELD_BLINDING_INCREMENT;
    r = counter;
    c0 = (~bit) & (r + 1u);
    c1 = bit + r;
    for (uint8_t i = 0; i < PRIME_FIELD_NUMBER_OF_WORDS; ++i) {
        t = destination[i];
        s = a->value[i];
        destination[i] = aux = c0 * t + c1 * s;
        destination[i] = aux - r * (t + s);
    }
    return SUCCESS;
}

__attribute__((noinline))
uint8_t prime_field_conditional_swap_blinded(prime_field_element_t *a, prime_field_element_t *b, uint32_t bit) {
    static uint32_t counter = 0;
    volatile uint32_t *first = a->value, *second = b->value;
    uint32_t r, c0, c1, s, t, v, aux;

    bit = (bit | (0u - bit)) >> 31u;
    counter += PRIME_FIELD_BLINDING_INCREMENT;
    r = counter;
    c0 = (~bit) & (r + 1u);
    c1 = bit + r;
    for (uint8_t i = 0; i < PRIME_FIELD_NUMBER_OF_WORDS; ++i) {
        t = first[i];
        s = second[i];
        v = r * (t + s);
        first[i] = aux = c0 * t + c1 * s;
        first[i] = aux - v;
        second[i] = aux = c0 * s + c1 * t;
        second[i] = aux - v;
    }
    return SUCCESS;
}

// The X25519 function, with the blinded conditional swap in the Montgomery ladder
uint8_t prime_field_x25519_blinded(uint8_t output[PRIME_FIELD_ELEMENT_BYTE_SIZE],
                                   const uint8_t scalar[PRIME_FIELD_ELEMENT_BYTE_SIZE],
                                   const uint8_t u_coordinate[PRIME_FIELD_ELEMENT_BYTE_SIZE]) {
    const prime_field_ladder_operations_t field = {
            prime_field_25519_add, prime_field_25519_sub, prime_field_25519_mul,
            prime_field_25519_reduce, prime_field_conditional_swap_blinded
    };

    prime_field_x25519_ladder(output, scalar, u_coordinate, &field);
    return SUCCESS;
}
