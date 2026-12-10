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
