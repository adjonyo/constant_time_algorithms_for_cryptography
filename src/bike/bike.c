#include <string.h>
#include <main/constants.h>

#include "bike.h"
#include "../utils/utils.h"

// number of bits used in the last word of a polynomial, and mask of these bits
#define BIKE_TOP_WORD_BIT_SIZE (BIKE_BLOCK_BIT_SIZE % 64u)
#define BIKE_TOP_WORD_MASK ((1ull << BIKE_TOP_WORD_BIT_SIZE) - 1ull)

// The compiler does not know the value of this variable at compile time,
// and, being volatile, it has to read it each time it is used.
static volatile uint64_t bike_optimization_blocker = 0;

// return
//  0xFFFFFFFFFFFFFFFF, if bit != 0
//  0x0000000000000000, if bit == 0
static uint64_t bike_mask_uint64_t(uint32_t bit) {
    uint64_t mask = utils_mask_uint32_t(bit);
    return mask | (mask << 32u);
}

// Arithmetic in GF(2)[x] / (x^r - 1)

// the coefficient of x^i is the bit (i mod 8) of the byte (i / 8); the bits of index >= r are ignored
uint8_t bike_polynomial_from_bytes(bike_polynomial_t *a, const uint8_t bytes[BIKE_BLOCK_BYTE_SIZE]) {
    for (uint16_t i = 0; i < BIKE_BLOCK_WORD_SIZE; ++i)
        a->words[i] = 0;
    for (uint16_t i = 0; i < BIKE_BLOCK_BYTE_SIZE; ++i)
        a->words[i / 8u] |= (uint64_t) bytes[i] << (8u * (i % 8u));
    a->words[BIKE_BLOCK_WORD_SIZE - 1u] &= BIKE_TOP_WORD_MASK;
    return SUCCESS;
}

uint8_t bike_polynomial_to_bytes(uint8_t bytes[BIKE_BLOCK_BYTE_SIZE], const bike_polynomial_t *a) {
    for (uint16_t i = 0; i < BIKE_BLOCK_BYTE_SIZE; ++i)
        bytes[i] = (uint8_t) (a->words[i / 8u] >> (8u * (i % 8u)));
    return SUCCESS;
}

// c = a + b
uint8_t bike_polynomial_add(bike_polynomial_t *c, const bike_polynomial_t *a, const bike_polynomial_t *b) {
    for (uint16_t i = 0; i < BIKE_BLOCK_WORD_SIZE; ++i)
        c->words[i] = a->words[i] ^ b->words[i];
    return SUCCESS;
}

// product = a * b in GF(2)[x]: product[0] holds the coefficients of x^0..x^63, product[1] the ones of x^64..x^126.
// Shift and add: for each bit of b, a * x^i is added or not with a mask.
// There is no table indexed by the bits of a or b, and no carry-less multiplication instruction.
uint8_t bike_word_multiply(uint64_t product[2], uint64_t a, uint64_t b) {
    // zero, but the compiler does not know it: the bits of b are hidden behind it, so that the compiler
    // cannot recognise that a mask is all zeros or all ones, and emit a branch
    uint64_t barrier = bike_optimization_blocker;
    uint64_t low = 0, high = 0, mask;

    for (uint8_t i = 0; i < 64; ++i) {
        mask = 0ull - (((b >> i) & 0x1ull) ^ barrier);
        low ^= (a << i) & mask;
        // a >> (64 - i), written with two shifts because a shift by 64 is not defined
        high ^= ((a >> 1u) >> (63u - i)) & mask;
    }
    product[0] = low;
    product[1] = high;
    return SUCCESS;
}

// same as bike_word_multiply, with a branch on each bit of b
// NOT CONSTANT TIME: the bits of b leak through the branch (taken or not) and through the number
// of additions executed, which is the weight of b.
uint8_t bike_word_multiply_not_constant_time(uint64_t product[2], uint64_t a, uint64_t b) {
    uint64_t low = 0, high = 0;

    for (uint8_t i = 0; i < 64; ++i) {
        if ((b >> i) & 0x1u) {
            low ^= a << i;
            if (i > 0)
                high ^= a >> (64u - i);
        }
    }
    product[0] = low;
    product[1] = high;
    return SUCCESS;
}

// number of words of the operands of the multiplication, padded with zeros to a power of two
#define BIKE_KARATSUBA_WORD_SIZE 256u

// c = a * b in GF(2)[x], where a and b have n words (n is a power of two) and c has 2n words.
// scratch has 4n words. The sequence of operations depends only on n.
static void bike_karatsuba(uint64_t *c, const uint64_t *a, const uint64_t *b, uint16_t n, uint64_t *scratch) {
    uint16_t half = n / 2u;
    uint64_t *sum_a = scratch, *sum_b = scratch + half, *middle = scratch + n, *next_scratch = scratch + 2u * n;

    if (n == 1) {
        bike_word_multiply(c, a[0], b[0]);
        return;
    }
    // a = a0 + a1 * X, b = b0 + b1 * X, with X = x^(64 * half)
    // c = a0 * b0 + ((a0 + a1) * (b0 + b1) - a0 * b0 - a1 * b1) * X + a1 * b1 * X^2
    bike_karatsuba(c, a, b, half, next_scratch);
    bike_karatsuba(c + n, a + half, b + half, half, next_scratch);
    for (uint16_t i = 0; i < half; ++i) {
        sum_a[i] = a[i] ^ a[i + half];
        sum_b[i] = b[i] ^ b[i + half];
    }
    bike_karatsuba(middle, sum_a, sum_b, half, next_scratch);
    for (uint16_t i = 0; i < n; ++i)
        middle[i] ^= c[i] ^ c[i + n];
    for (uint16_t i = 0; i < n; ++i)
        c[i + half] ^= middle[i];
}

// c = product mod (x^r - 1), where product has 2 * BIKE_BLOCK_WORD_SIZE words:
// the coefficient of x^(r + i) is added to the one of x^i (fixed shifts: naturally constant time)
static void bike_reduce(bike_polynomial_t *c, const uint64_t *product) {
    for (uint16_t i = 0; i < BIKE_BLOCK_WORD_SIZE; ++i) {
        c->words[i] = product[i]
                      ^ (product[i + BIKE_BLOCK_WORD_SIZE - 1u] >> BIKE_TOP_WORD_BIT_SIZE)
                      ^ (product[i + BIKE_BLOCK_WORD_SIZE] << (64u - BIKE_TOP_WORD_BIT_SIZE));
    }
    c->words[BIKE_BLOCK_WORD_SIZE - 1u] &= BIKE_TOP_WORD_MASK;
}

// c = a * b mod (x^r - 1)
// Both operands are treated as dense polynomials, even if one of them is sparse:
// the positions of the nonzero coefficients of a secret polynomial are never used as addresses.
uint8_t bike_polynomial_multiply(bike_polynomial_t *c, const bike_polynomial_t *a, const bike_polynomial_t *b) {
    uint64_t padded_a[BIKE_KARATSUBA_WORD_SIZE] = {0}, padded_b[BIKE_KARATSUBA_WORD_SIZE] = {0};
    uint64_t product[2u * BIKE_KARATSUBA_WORD_SIZE];
    uint64_t scratch[4u * BIKE_KARATSUBA_WORD_SIZE];

    memcpy(padded_a, a->words, sizeof(a->words));
    memcpy(padded_b, b->words, sizeof(b->words));
    bike_karatsuba(product, padded_a, padded_b, BIKE_KARATSUBA_WORD_SIZE, scratch);

    bike_reduce(c, product);

    utils_secure_zero(padded_a, sizeof(padded_a));
    utils_secure_zero(padded_b, sizeof(padded_b));
    utils_secure_zero(product, sizeof(product));
    utils_secure_zero(scratch, sizeof(scratch));
    return SUCCESS;
}

// destination = destination + source * x^shift, the coefficients which do not fit in destination being dropped
static void bike_add_shifted_not_constant_time(uint64_t *destination, uint16_t destination_len,
                                               const uint64_t *source, uint16_t source_len, uint32_t shift) {
    uint32_t word_shift = shift / 64u, bit_shift = shift % 64u;

    for (uint32_t i = 0; i < source_len && i + word_shift < destination_len; ++i) {
        destination[i + word_shift] ^= source[i] << bit_shift;
        if (bit_shift != 0 && i + word_shift + 1u < destination_len)
            destination[i + word_shift + 1u] ^= source[i] >> (64u - bit_shift);
    }
}

// same as bike_polynomial_multiply, written for a sparse first operand:
// b * x^i is added to the product for each nonzero coefficient x^i of a
// NOT CONSTANT TIME: the positions of the nonzero coefficients of a leak through the branch on each coefficient,
// through the number of additions (the weight of a), through the addresses written (word i / 64 of the product)
// and through the shift amount (i mod 64).
uint8_t bike_polynomial_multiply_not_constant_time(bike_polynomial_t *c, const bike_polynomial_t *a,
                                                   const bike_polynomial_t *b) {
    uint64_t product[2u * BIKE_BLOCK_WORD_SIZE] = {0};

    for (uint32_t i = 0; i < BIKE_BLOCK_BIT_SIZE; ++i) {
        if ((a->words[i / 64u] >> (i % 64u)) & 0x1u)
            bike_add_shifted_not_constant_time(product, 2u * BIKE_BLOCK_WORD_SIZE, b->words, BIKE_BLOCK_WORD_SIZE, i);
    }
    bike_reduce(c, product);
    utils_secure_zero(product, sizeof(product));
    return SUCCESS;
}

// c = a^(2^k) mod (x^r - 1); k is public
// Squaring is linear over GF(2): (sum a_i x^i)^(2^k) = sum a_i x^(i * 2^k mod r).
// It is a permutation of the coefficients which depends only on k and r:
// the positions read and written are public, only the bits moved are secret.
uint8_t bike_polynomial_k_square(bike_polynomial_t *c, const bike_polynomial_t *a, uint16_t k) {
    bike_polynomial_t result = {{0}};
    uint32_t step = 1, position = 0;
    uint64_t bit;

    // step = 2^k mod r (public)
    for (uint16_t i = 0; i < k; ++i)
        step = (2u * step) % BIKE_BLOCK_BIT_SIZE;

    for (uint16_t i = 0; i < BIKE_BLOCK_BIT_SIZE; ++i) {
        // position = i * 2^k mod r
        bit = (a->words[i / 64u] >> (i % 64u)) & 0x1ull;
        result.words[position / 64u] |= bit << (position % 64u);
        position += step;
        if (position >= BIKE_BLOCK_BIT_SIZE)
            position -= BIKE_BLOCK_BIT_SIZE;
    }
    *c = result;
    utils_secure_zero(&result, sizeof(result));
    return SUCCESS;
}

// c = a^-1 mod (x^r - 1), for a of odd weight (other than r)
// The group of the invertible elements has exponent 2^(r-1) - 1, so a^-1 = a^(2^(r-1) - 2) = (a^(2^(r-2) - 1))^2.
// The exponent 2^(r-2) - 1 is reached with the addition chain of Itoh and Tsujii, as in the inversion of BIKE
// (Drucker, Gueron, Kostic, "Fast polynomial inversion for post quantum QC-MDPC cryptography"):
//   a^(2^(m+n) - 1) = (a^(2^m - 1))^(2^n) * a^(2^n - 1).
// The chain depends only on r: the branches below are on the bits of the public constant r - 2.
uint8_t bike_polynomial_invert(bike_polynomial_t *c, const bike_polynomial_t *a) {
    const uint32_t exponent = BIKE_BLOCK_BIT_SIZE - 2u;
    // f = a^(2^(2^i) - 1), t = a^(2^m - 1) where m is made of the bits of r - 2 already processed
    bike_polynomial_t f = *a, t = *a, g;
    uint8_t t_is_set = FALSE;

    for (uint8_t i = 0; (exponent >> i) != 0; ++i) {
        if ((exponent >> i) & 0x1u) {
            if (t_is_set) {
                // m = m + 2^i
                bike_polynomial_k_square(&g, &t, (uint16_t) (1u << i));
                bike_polynomial_multiply(&t, &g, &f);
            } else {
                // m = 2^i
                t = f;
                t_is_set = TRUE;
            }
        }
        if ((exponent >> (i + 1u)) != 0) {
            // f = f^(2^(2^i)) * f = a^(2^(2^(i+1)) - 1)
            bike_polynomial_k_square(&g, &f, (uint16_t) (1u << i));
            bike_polynomial_multiply(&f, &g, &f);
        }
    }
    bike_polynomial_k_square(c, &t, 1);

    utils_secure_zero(&f, sizeof(f));
    utils_secure_zero(&t, sizeof(t));
    utils_secure_zero(&g, sizeof(g));
    return SUCCESS;
}

// number of words of the polynomials of the Euclidean algorithm, of degree <= r
#define BIKE_EUCLID_WORD_SIZE (BIKE_BLOCK_WORD_SIZE + 1u)

// return the degree of a polynomial of BIKE_EUCLID_WORD_SIZE words, and -1 for the zero polynomial
static int32_t bike_degree_not_constant_time(const uint64_t *a) {
    for (uint16_t i = BIKE_EUCLID_WORD_SIZE; i-- > 0;) {
        if (a[i] != 0) {
            uint8_t bit = 63;
            while ((a[i] >> bit) == 0)
                bit--;
            return (int32_t) (64u * i + bit);
        }
    }
    return -1;
}

// same as bike_polynomial_invert, with the extended Euclidean algorithm for binary polynomials
// (Hankerson, Menezes, Vanstone, Guide to Elliptic Curve Cryptography, Algorithm 2.48),
// applied to a and x^r - 1. Return FAILURE if a is not invertible.
// NOT CONSTANT TIME: the number of iterations, the swaps and the shift amounts depend on the degrees of the
// successive remainders, which are computed by scanning for the leading coefficient: the execution reveals
// the sequence of the quotients, hence a.
uint8_t bike_polynomial_invert_not_constant_time(bike_polynomial_t *c, const bike_polynomial_t *a) {
    // invariants: g1 * a = u and g2 * a = v modulo x^r - 1
    uint64_t buffers[4][BIKE_EUCLID_WORD_SIZE] = {{0}};
    uint64_t *u = buffers[0], *v = buffers[1], *g1 = buffers[2], *g2 = buffers[3], *swap;
    int32_t degree_u, degree_v = BIKE_BLOCK_BIT_SIZE, difference;
    uint8_t status;

    memcpy(u, a->words, sizeof(a->words));
    // v = x^r - 1
    v[0] = 1;
    v[BIKE_BLOCK_BIT_SIZE / 64u] |= 1ull << (BIKE_BLOCK_BIT_SIZE % 64u);
    g1[0] = 1;
    degree_u = bike_degree_not_constant_time(u);

    // until u = 1 (or u = 0, if a is not invertible)
    while (degree_u > 0) {
        difference = degree_u - degree_v;
        if (difference < 0) {
            swap = u, u = v, v = swap;
            swap = g1, g1 = g2, g2 = swap;
            degree_v = degree_u;
            difference = -difference;
        }
        // cancel the leading coefficient of u
        bike_add_shifted_not_constant_time(u, BIKE_EUCLID_WORD_SIZE, v, BIKE_EUCLID_WORD_SIZE, (uint32_t) difference);
        bike_add_shifted_not_constant_time(g1, BIKE_EUCLID_WORD_SIZE, g2, BIKE_EUCLID_WORD_SIZE, (uint32_t) difference);
        degree_u = bike_degree_not_constant_time(u);
    }
    status = (degree_u == 0) ? SUCCESS : FAILURE;

    // g1 has degree <= r: reduction modulo x^r - 1
    memcpy(c->words, g1, sizeof(c->words));
    c->words[0] ^= c->words[BIKE_BLOCK_WORD_SIZE - 1u] >> BIKE_TOP_WORD_BIT_SIZE;
    c->words[BIKE_BLOCK_WORD_SIZE - 1u] &= BIKE_TOP_WORD_MASK;

    utils_secure_zero(buffers, sizeof(buffers));
    return status;
}

// return the number of nonzero coefficients of a
// The bits of each word are added in parallel: there is no table and no loop on the nonzero bits.
uint32_t bike_polynomial_weight(const bike_polynomial_t *a) {
    uint32_t weight = 0;
    uint64_t x;

    for (uint16_t i = 0; i < BIKE_BLOCK_WORD_SIZE; ++i) {
        x = a->words[i];
        // sums of 2 bits, then of 4 bits, of 8 bits, ...
        x = (x & 0x5555555555555555ull) + ((x >> 1u) & 0x5555555555555555ull);
        x = (x & 0x3333333333333333ull) + ((x >> 2u) & 0x3333333333333333ull);
        x = (x + (x >> 4u)) & 0x0F0F0F0F0F0F0F0Full;
        x += x >> 8u;
        x += x >> 16u;
        x += x >> 32u;
        weight += (uint32_t) (x & 0x7Fu);
    }
    return weight;
}

// same as bike_polynomial_weight, counting one nonzero coefficient per iteration
// NOT CONSTANT TIME: the number of iterations of the inner loop is the weight of each word of a.
uint32_t bike_polynomial_weight_not_constant_time(const bike_polynomial_t *a) {
    uint32_t weight = 0;
    uint64_t x;

    for (uint16_t i = 0; i < BIKE_BLOCK_WORD_SIZE; ++i) {
        x = a->words[i];
        while (x != 0) {
            // clear the lowest nonzero bit
            x &= x - 1u;
            weight++;
        }
    }
    return weight;
}

// Sampling of words of fixed weight

// Algorithm 3 of the specification (WSHAKE256-PRF), without the initialisation of SHAKE256:
// write weight distinct indices of [0, length) from 4 * weight bytes squeezed from prf.
// There is no rejection: an index which is already in the list is replaced by i, which cannot be in the list
// because the indices already drawn are > i. The number of bytes consumed and the number of comparisons are fixed.
// As in the reference implementations, the 32-bit integers are consumed in the order i = weight - 1, ..., 0.
uint8_t bike_sample_indices(uint32_t *indices, uint16_t weight, uint32_t length, sha3_context_t *prf) {
    uint8_t random_bytes[4];
    uint32_t random, position, is_duplicate;

    for (uint16_t i = weight; i-- > 0;) {
        sha3_squeeze(prf, random_bytes, 4);
        random = (uint32_t) random_bytes[0] | ((uint32_t) random_bytes[1] << 8u)
                 | ((uint32_t) random_bytes[2] << 16u) | ((uint32_t) random_bytes[3] << 24u);
        // position = i + floor((length - i) * random / 2^32) is in [i, length): a multiplication and a shift
        // instead of a reduction modulo (length - i)
        position = i + (uint32_t) (((uint64_t) random * (length - i)) >> 32u);

        // full scan of the indices already drawn
        is_duplicate = 0;
        for (uint16_t j = (uint16_t) (i + 1u); j < weight; ++j)
            is_duplicate |= (uint32_t) utils_are_equal_uint32_t(position, indices[j]);
        indices[i] = utils_select_uint32_t(i, position, is_duplicate);
    }
    utils_secure_zero(random_bytes, sizeof(random_bytes));
    return SUCCESS;
}

// same as bike_sample_indices (same algorithm, same output), with an early exit and a branch
// NOT CONSTANT TIME: the scan of the indices already drawn stops at the first duplicate, so its length
// reveals whether, and where, the new position was already in the list; the replacement by i is a branch.
uint8_t bike_sample_indices_not_constant_time(uint32_t *indices, uint16_t weight, uint32_t length,
                                              sha3_context_t *prf) {
    uint8_t random_bytes[4];
    uint32_t random, position;

    for (uint16_t i = weight; i-- > 0;) {
        sha3_squeeze(prf, random_bytes, 4);
        random = (uint32_t) random_bytes[0] | ((uint32_t) random_bytes[1] << 8u)
                 | ((uint32_t) random_bytes[2] << 16u) | ((uint32_t) random_bytes[3] << 24u);
        position = i + (uint32_t) (((uint64_t) random * (length - i)) >> 32u);

        indices[i] = position;
        for (uint16_t j = (uint16_t) (i + 1u); j < weight; ++j) {
            if (indices[j] == position) {
                indices[i] = i;
                break;
            }
        }
    }
    return SUCCESS;
}

// return 2^position, for position < 64, without shifting by the secret value position:
// the shifts are by 1, 2, 4, 8, 16 and 32, each one selected by a bit of position
static uint64_t bike_one_hot_uint64_t(uint32_t position) {
    uint64_t result = 1, mask;

    for (uint8_t k = 0; k < 6; ++k) {
        mask = bike_mask_uint64_t((position >> k) & 0x1u);
        result ^= mask & (result ^ (result << (1u << k)));
    }
    return result;
}

// largest number of indices given to bike_polynomial_set_bits
#define BIKE_SET_BITS_MAX_INDICES BIKE_ERROR_WEIGHT

// a = sum of x^(indices[j] - offset), over the indices such that offset <= indices[j] < offset + r
// The indices are secret: each word of a is built by scanning all the indices,
// and no index is used as an address.
uint8_t bike_polynomial_set_bits(bike_polynomial_t *a, const uint32_t *indices, uint16_t indices_len, uint32_t offset) {
    uint32_t word_index[BIKE_SET_BITS_MAX_INDICES];
    uint64_t bit[BIKE_SET_BITS_MAX_INDICES];
    uint32_t position;
    uint64_t word;

    if (indices_len > BIKE_SET_BITS_MAX_INDICES)
        return FAILURE;

    for (uint16_t j = 0; j < indices_len; ++j) {
        // if indices[j] < offset, the subtraction wraps around and position is larger than r
        position = indices[j] - offset;
        word_index[j] = position >> 6u;
        // the bit is zero if the position is not in [0, r)
        bit[j] = bike_one_hot_uint64_t(position & 0x3Fu)
                 & bike_mask_uint64_t((uint32_t) utils_is_less_than_uint32_t(position, BIKE_BLOCK_BIT_SIZE));
    }
    for (uint16_t i = 0; i < BIKE_BLOCK_WORD_SIZE; ++i) {
        word = 0;
        for (uint16_t j = 0; j < indices_len; ++j)
            word |= bit[j] & bike_mask_uint64_t((uint32_t) utils_are_equal_uint32_t(i, word_index[j]));
        a->words[i] = word;
    }
    utils_secure_zero(word_index, sizeof(word_index));
    utils_secure_zero(bit, sizeof(bit));
    return SUCCESS;
}

// same as bike_polynomial_set_bits, writing each bit directly at its position
// NOT CONSTANT TIME: each index is used as a memory address (word position / 64) and as a shift amount
// (position mod 64), and the range check is a branch: the indices leak through the cache and the timing.
uint8_t bike_polynomial_set_bits_not_constant_time(bike_polynomial_t *a, const uint32_t *indices,
                                                   uint16_t indices_len, uint32_t offset) {
    uint32_t position;

    if (indices_len > BIKE_SET_BITS_MAX_INDICES)
        return FAILURE;

    memset(a, 0, sizeof(*a));
    for (uint16_t j = 0; j < indices_len; ++j) {
        if (indices[j] >= offset && indices[j] - offset < BIKE_BLOCK_BIT_SIZE) {
            position = indices[j] - offset;
            a->words[position / 64u] |= 1ull << (position % 64u);
        }
    }
    return SUCCESS;
}

// Hash functions

// size of the digest of SHA3-384
#define BIKE_DIGEST_BYTE_SIZE 48u

// erase the state of a sponge which absorbed secret data
static void bike_clean_context(sha3_context_t *context) {
    utils_secure_zero(context, sizeof(*context));
}

// (e0, e1) = H(message): the error of weight t
// The t indices are sampled in [0, 2r): the ones smaller than r give e0, the others give e1.
uint8_t bike_hash_h(bike_polynomial_t *e0, bike_polynomial_t *e1, const uint8_t message[BIKE_MESSAGE_BYTE_SIZE]) {
    sha3_context_t prf;
    uint32_t indices[BIKE_ERROR_WEIGHT];

    sha3_init(&prf, SHA3_SHAKE256_RATE);
    sha3_absorb(&prf, message, BIKE_MESSAGE_BYTE_SIZE);
    sha3_finalize(&prf, SHA3_DOMAIN_SHAKE);
    bike_sample_indices(indices, BIKE_ERROR_WEIGHT, 2u * BIKE_BLOCK_BIT_SIZE, &prf);

    bike_polynomial_set_bits(e0, indices, BIKE_ERROR_WEIGHT, 0);
    bike_polynomial_set_bits(e1, indices, BIKE_ERROR_WEIGHT, BIKE_BLOCK_BIT_SIZE);

    bike_clean_context(&prf);
    utils_secure_zero(indices, sizeof(indices));
    return SUCCESS;
}

// same as bike_hash_h, with the variable-time sampler and the direct writing of the bits
// NOT CONSTANT TIME: the positions of the error leak through bike_sample_indices_not_constant_time
// (length of the scans) and bike_polynomial_set_bits_not_constant_time (memory addresses).
uint8_t bike_hash_h_not_constant_time(bike_polynomial_t *e0, bike_polynomial_t *e1,
                                      const uint8_t message[BIKE_MESSAGE_BYTE_SIZE]) {
    sha3_context_t prf;
    uint32_t indices[BIKE_ERROR_WEIGHT];

    sha3_init(&prf, SHA3_SHAKE256_RATE);
    sha3_absorb(&prf, message, BIKE_MESSAGE_BYTE_SIZE);
    sha3_finalize(&prf, SHA3_DOMAIN_SHAKE);
    bike_sample_indices_not_constant_time(indices, BIKE_ERROR_WEIGHT, 2u * BIKE_BLOCK_BIT_SIZE, &prf);

    bike_polynomial_set_bits_not_constant_time(e0, indices, BIKE_ERROR_WEIGHT, 0);
    bike_polynomial_set_bits_not_constant_time(e1, indices, BIKE_ERROR_WEIGHT, BIKE_BLOCK_BIT_SIZE);

    bike_clean_context(&prf);
    utils_secure_zero(indices, sizeof(indices));
    return SUCCESS;
}

// output = L(e0, e1): the first l bits of SHA3-384(e0 || e1), each block being written on BIKE_BLOCK_BYTE_SIZE bytes
uint8_t bike_hash_l(uint8_t output[BIKE_MESSAGE_BYTE_SIZE], const bike_polynomial_t *e0, const bike_polynomial_t *e1) {
    sha3_context_t context;
    uint8_t bytes[BIKE_BLOCK_BYTE_SIZE];
    uint8_t digest[BIKE_DIGEST_BYTE_SIZE];

    sha3_init(&context, SHA3_384_RATE);
    bike_polynomial_to_bytes(bytes, e0);
    sha3_absorb(&context, bytes, BIKE_BLOCK_BYTE_SIZE);
    bike_polynomial_to_bytes(bytes, e1);
    sha3_absorb(&context, bytes, BIKE_BLOCK_BYTE_SIZE);
    sha3_finalize(&context, SHA3_DOMAIN_SHA3);
    sha3_squeeze(&context, digest, BIKE_DIGEST_BYTE_SIZE);
    memcpy(output, digest, BIKE_MESSAGE_BYTE_SIZE);

    bike_clean_context(&context);
    utils_secure_zero(bytes, sizeof(bytes));
    utils_secure_zero(digest, sizeof(digest));
    return SUCCESS;
}

// shared_secret = K(message, ciphertext): the first l bits of SHA3-384(message || c0 || c1)
uint8_t bike_hash_k(uint8_t shared_secret[BIKE_SHARED_SECRET_BYTE_SIZE],
                    const uint8_t message[BIKE_MESSAGE_BYTE_SIZE],
                    const uint8_t ciphertext[BIKE_CIPHERTEXT_BYTE_SIZE]) {
    sha3_context_t context;
    uint8_t digest[BIKE_DIGEST_BYTE_SIZE];

    sha3_init(&context, SHA3_384_RATE);
    sha3_absorb(&context, message, BIKE_MESSAGE_BYTE_SIZE);
    sha3_absorb(&context, ciphertext, BIKE_CIPHERTEXT_BYTE_SIZE);
    sha3_finalize(&context, SHA3_DOMAIN_SHA3);
    sha3_squeeze(&context, digest, BIKE_DIGEST_BYTE_SIZE);
    memcpy(shared_secret, digest, BIKE_SHARED_SECRET_BYTE_SIZE);

    bike_clean_context(&context);
    utils_secure_zero(digest, sizeof(digest));
    return SUCCESS;
}

// Decoder

// threshold(S) = max(floor(0.0069722 * S + 13.530), 36) = max(floor((69722 * S + 135300000) / 10^7), 36)
#define BIKE_THRESHOLD_SLOPE 69722ull
#define BIKE_THRESHOLD_CONSTANT 135300000ull
#define BIKE_THRESHOLD_DENOMINATOR 10000000ull
// floor(2^44 / 10^7) + 1
#define BIKE_THRESHOLD_MULTIPLIER 1759219ull
#define BIKE_THRESHOLD_SHIFT 44u

// return max(floor(0.0069722 * syndrome_weight + 13.530), 36), for syndrome_weight < 2^14, without any division
// The weight of the syndrome is secret (it depends on the error and on the secret key).
uint32_t bike_decoder_threshold(uint32_t syndrome_weight) {
    // fixed-point value of the affine function, smaller than 2^30
    uint64_t threshold = BIKE_THRESHOLD_SLOPE * syndrome_weight + BIKE_THRESHOLD_CONSTANT;

    // the division by the constant 10^7 is replaced by a multiplication and a shift:
    // the result is exact for all the weights smaller than 2^14 (checked exhaustively in the tests)
    threshold = (threshold * BIKE_THRESHOLD_MULTIPLIER) >> BIKE_THRESHOLD_SHIFT;

    // masked maximum
    return utils_select_uint32_t(BIKE_DECODER_THRESHOLD_MINIMUM, (uint32_t) threshold,
                                 (uint32_t) utils_is_less_than_uint32_t((uint32_t) threshold,
                                                                        BIKE_DECODER_THRESHOLD_MINIMUM));
}

// same as bike_decoder_threshold, but using the division operator and a branch
// NOT CONSTANT TIME: the division may be compiled as a division instruction whose execution time depends
// on the (secret) numerator, and the maximum is a branch. This function is only used as a reference in the tests.
uint32_t bike_decoder_threshold_not_constant_time(uint32_t syndrome_weight) {
    uint64_t threshold = (BIKE_THRESHOLD_SLOPE * syndrome_weight + BIKE_THRESHOLD_CONSTANT) / BIKE_THRESHOLD_DENOMINATOR;

    if (threshold < BIKE_DECODER_THRESHOLD_MINIMUM)
        return BIKE_DECODER_THRESHOLD_MINIMUM;
    return (uint32_t) threshold;
}

// the counters are at most d = 71: they are stored on 7 bits
#define BIKE_COUNTER_BIT_SIZE 7u
// number of words of two consecutive copies of the syndrome (2r bits)
#define BIKE_DOUBLE_WORD_SIZE (2u * BIKE_BLOCK_WORD_SIZE)
// the rotation amounts are smaller than r < 2^14
#define BIKE_ROTATION_BIT_SIZE 14u
// number of extra words kept for the shifts by less than 64 bits
#define BIKE_ROTATION_MARGIN 8u

// bit-sliced counters: the bit j of slices[b] is the bit b of the counter of the position j
typedef struct {
    uint64_t slices[BIKE_COUNTER_BIT_SIZE][BIKE_BLOCK_WORD_SIZE];
} bike_counters_t;

// doubled = syndrome + x^r * syndrome, as a polynomial of degree < 2r
static void bike_duplicate(uint64_t doubled[BIKE_DOUBLE_WORD_SIZE], const bike_polynomial_t *syndrome) {
    for (uint16_t i = 0; i < BIKE_DOUBLE_WORD_SIZE; ++i)
        doubled[i] = 0;
    for (uint16_t i = 0; i < BIKE_BLOCK_WORD_SIZE; ++i) {
        doubled[i] ^= syndrome->words[i];
        doubled[i + BIKE_BLOCK_WORD_SIZE - 1u] ^= syndrome->words[i] << BIKE_TOP_WORD_BIT_SIZE;
        doubled[i + BIKE_BLOCK_WORD_SIZE] ^= syndrome->words[i] >> (64u - BIKE_TOP_WORD_BIT_SIZE);
    }
}

// The coefficient of x^j of rotated is the coefficient of x^(j + amount mod r) of the syndrome,
// where doubled contains two copies of the syndrome and amount < r is secret (a position of the secret key).
// The 2r bits are shifted to the right by amount with a barrel shifter: for each bit of amount,
// a shift by a fixed power of two is computed and then kept or discarded with a mask.
// So there is neither a shift by a secret amount nor a memory access at a secret offset.
static void bike_rotate(uint64_t rotated[BIKE_BLOCK_WORD_SIZE], const uint64_t doubled[BIKE_DOUBLE_WORD_SIZE],
                        uint32_t amount) {
    uint64_t buffer[BIKE_DOUBLE_WORD_SIZE];
    uint64_t mask, shifted;
    uint16_t offset, len;
    uint8_t shift;

    memcpy(buffer, doubled, sizeof(buffer));

    // Shifts by whole words: 2^(k-6) words for the bit k of amount, from the largest to the smallest.
    // Only the first r bits of the result are used, so the number of words to process decreases (publicly):
    // after the shift by offset words, the remaining shifts are smaller than offset words,
    // plus BIKE_ROTATION_MARGIN words for the shifts by bits.
    for (uint8_t k = BIKE_ROTATION_BIT_SIZE; k-- > 6;) {
        offset = (uint16_t) (1u << (k - 6u));
        mask = bike_mask_uint64_t((amount >> k) & 0x1u);
        len = (uint16_t) (BIKE_BLOCK_WORD_SIZE + BIKE_ROTATION_MARGIN + offset);
        for (uint16_t i = 0; i < len && i < BIKE_DOUBLE_WORD_SIZE; ++i) {
            shifted = (i + offset < BIKE_DOUBLE_WORD_SIZE) ? buffer[i + offset] : 0;
            buffer[i] ^= mask & (buffer[i] ^ shifted);
        }
    }
    // shifts by 32, 16, 8, 4, 2 and 1 bits: each one needs one more word than it produces
    len = BIKE_BLOCK_WORD_SIZE + BIKE_ROTATION_MARGIN;
    for (uint8_t k = 6; k-- > 0;) {
        shift = (uint8_t) (1u << k);
        mask = bike_mask_uint64_t((amount >> k) & 0x1u);
        len--;
        for (uint16_t i = 0; i < len; ++i) {
            shifted = (buffer[i] >> shift) | (buffer[i + 1u] << (64u - shift));
            buffer[i] ^= mask & (buffer[i] ^ shifted);
        }
    }
    memcpy(rotated, buffer, BIKE_BLOCK_WORD_SIZE * sizeof(uint64_t));
    rotated[BIKE_BLOCK_WORD_SIZE - 1u] &= BIKE_TOP_WORD_MASK;
    utils_secure_zero(buffer, sizeof(buffer));
}

// Compute the counters (numbers of unsatisfied parity checks) of the r positions of one block:
// the counter of j is the number of indices k of the block such that the coefficient j + k of the syndrome is 1.
// For each index, the syndrome is rotated and added to all the counters at once, the counters being bit-sliced:
// the same operations are executed whatever the syndrome and the indices are.
static void bike_decoder_counters(bike_counters_t *counters, const bike_polynomial_t *syndrome,
                                  const uint32_t indices[BIKE_BLOCK_WEIGHT]) {
    uint64_t doubled[BIKE_DOUBLE_WORD_SIZE];
    uint64_t rotated[BIKE_BLOCK_WORD_SIZE];
    uint64_t carry;

    bike_duplicate(doubled, syndrome);
    memset(counters, 0, sizeof(*counters));
    for (uint16_t j = 0; j < BIKE_BLOCK_WEIGHT; ++j) {
        bike_rotate(rotated, doubled, indices[j]);
        // add one bit to each counter: ripple of half adders through the slices
        for (uint8_t b = 0; b < BIKE_COUNTER_BIT_SIZE; ++b) {
            for (uint16_t i = 0; i < BIKE_BLOCK_WORD_SIZE; ++i) {
                carry = counters->slices[b][i] & rotated[i];
                counters->slices[b][i] ^= rotated[i];
                rotated[i] = carry;
            }
        }
    }
    utils_secure_zero(doubled, sizeof(doubled));
    utils_secure_zero(rotated, sizeof(rotated));
}

// the coefficient of x^j of flags is 1 if and only if the counter of j is >= threshold (threshold < 128)
// The threshold is secret: it is subtracted from all the counters, bit by bit,
// and the last borrow tells whether the counter is smaller than the threshold.
static void bike_decoder_compare(bike_polynomial_t *flags, const bike_counters_t *counters, uint32_t threshold) {
    uint64_t threshold_bit[BIKE_COUNTER_BIT_SIZE];
    uint64_t a, b, borrow;

    for (uint8_t s = 0; s < BIKE_COUNTER_BIT_SIZE; ++s)
        threshold_bit[s] = bike_mask_uint64_t((threshold >> s) & 0x1u);

    for (uint16_t i = 0; i < BIKE_BLOCK_WORD_SIZE; ++i) {
        borrow = 0;
        for (uint8_t s = 0; s < BIKE_COUNTER_BIT_SIZE; ++s) {
            a = counters->slices[s][i];
            b = threshold_bit[s];
            // borrow of a - b - borrow
            borrow = (~a & b) | (~(a ^ b) & borrow);
        }
        flags->words[i] = ~borrow;
    }
    flags->words[BIKE_BLOCK_WORD_SIZE - 1u] &= BIKE_TOP_WORD_MASK;
    utils_secure_zero(threshold_bit, sizeof(threshold_bit));
}

// The counter of the position j is the number of indices k such that the coefficient of x^(j + k mod r)
// of the syndrome is nonzero (number of unsatisfied parity checks).
// The coefficient of x^j of flags is 1 if and only if the counter of j is >= threshold (threshold < 128).
uint8_t bike_decoder_counters_at_least(bike_polynomial_t *flags, const bike_polynomial_t *syndrome,
                                       const uint32_t indices[BIKE_BLOCK_WEIGHT], uint32_t threshold) {
    bike_counters_t counters;

    bike_decoder_counters(&counters, syndrome, indices);
    bike_decoder_compare(flags, &counters, threshold);
    utils_secure_zero(&counters, sizeof(counters));
    return SUCCESS;
}

// return the counter of the position j: one coefficient of the syndrome is read for each index
static uint32_t bike_decoder_counter_not_constant_time(const bike_polynomial_t *syndrome,
                                                       const uint32_t indices[BIKE_BLOCK_WEIGHT], uint32_t j) {
    uint32_t counter = 0, position;

    for (uint16_t k = 0; k < BIKE_BLOCK_WEIGHT; ++k) {
        position = (j + indices[k]) % BIKE_BLOCK_BIT_SIZE;
        counter += (uint32_t) ((syndrome->words[position / 64u] >> (position % 64u)) & 0x1u);
    }
    return counter;
}

// same as bike_decoder_counters_at_least, one position at a time
// NOT CONSTANT TIME: the secret indices are used as memory addresses (the coefficient j + index of the syndrome
// is read), as shift amounts and as operands of a modular reduction, and each flag is set with a branch
// on the comparison of the counter with the threshold.
uint8_t bike_decoder_counters_at_least_not_constant_time(bike_polynomial_t *flags, const bike_polynomial_t *syndrome,
                                                         const uint32_t indices[BIKE_BLOCK_WEIGHT],
                                                         uint32_t threshold) {
    memset(flags, 0, sizeof(*flags));
    for (uint32_t j = 0; j < BIKE_BLOCK_BIT_SIZE; ++j) {
        if (bike_decoder_counter_not_constant_time(syndrome, indices, j) >= threshold)
            flags->words[j / 64u] |= 1ull << (j % 64u);
    }
    return SUCCESS;
}

// current_syndrome = syndrome + e0 * h0 + e1 * h1
static void bike_decoder_update_syndrome(bike_polynomial_t *current_syndrome, const bike_polynomial_t *syndrome,
                                         const bike_polynomial_t *e0, const bike_polynomial_t *e1,
                                         const bike_polynomial_t *h0, const bike_polynomial_t *h1) {
    bike_polynomial_t product;

    bike_polynomial_multiply(&product, e0, h0);
    bike_polynomial_add(current_syndrome, syndrome, &product);
    bike_polynomial_multiply(&product, e1, h1);
    bike_polynomial_add(current_syndrome, current_syndrome, &product);
    utils_secure_zero(&product, sizeof(product));
}

// Black-Gray-Flip decoder (Algorithm 1 of the specification):
// find (e0, e1) such that e0 * h0 + e1 * h1 = syndrome. If the decoder fails, then (e0, e1) = (0, 0).
// The number of iterations is fixed: there is no early exit when the syndrome becomes zero, and all the positions
// are processed in the same way, the flips being masks added to the error.
// The only branch is on the iteration number, which is public.
uint8_t bike_decode(bike_polynomial_t *e0, bike_polynomial_t *e1, const bike_polynomial_t *syndrome,
                    const bike_polynomial_t *h0, const bike_polynomial_t *h1,
                    const uint32_t h0_indices[BIKE_BLOCK_WEIGHT], const uint32_t h1_indices[BIKE_BLOCK_WEIGHT]) {
    bike_polynomial_t *e[2] = {e0, e1};
    const uint32_t *indices[2] = {h0_indices, h1_indices};
    bike_polynomial_t current_syndrome = *syndrome, black[2], gray[2], flags;
    const bike_polynomial_t *positions;
    bike_counters_t counters;
    uint32_t threshold;
    uint64_t accumulator = 0, mask;

    memset(e0, 0, sizeof(*e0));
    memset(e1, 0, sizeof(*e1));

    for (uint8_t iteration = 0; iteration < BIKE_DECODER_ITERATIONS; ++iteration) {
        threshold = bike_decoder_threshold(bike_polynomial_weight(&current_syndrome));
        for (uint8_t block = 0; block < 2; ++block) {
            bike_decoder_counters(&counters, &current_syndrome, indices[block]);
            // black: counter >= threshold, these positions are flipped
            bike_decoder_compare(&black[block], &counters, threshold);
            // gray: threshold - tau <= counter < threshold
            bike_decoder_compare(&flags, &counters, threshold - BIKE_DECODER_GRAY_GAP);
            for (uint16_t i = 0; i < BIKE_BLOCK_WORD_SIZE; ++i) {
                gray[block].words[i] = flags.words[i] & ~black[block].words[i];
                e[block]->words[i] ^= black[block].words[i];
            }
        }
        bike_decoder_update_syndrome(&current_syndrome, syndrome, e0, e1, h0, h1);

        if (iteration == 0) {
            // two masked iterations: flip again the black, then the gray, positions whose counter is high
            for (uint8_t step = 0; step < 2; ++step) {
                // the step number is public
                positions = (step == 0) ? black : gray;
                for (uint8_t block = 0; block < 2; ++block) {
                    bike_decoder_counters_at_least(&flags, &current_syndrome, indices[block],
                                                   BIKE_DECODER_MASKED_THRESHOLD);
                    for (uint16_t i = 0; i < BIKE_BLOCK_WORD_SIZE; ++i)
                        e[block]->words[i] ^= flags.words[i] & positions[block].words[i];
                }
                bike_decoder_update_syndrome(&current_syndrome, syndrome, e0, e1, h0, h1);
            }
        }
    }

    // failure if the final syndrome is not zero: the error is replaced by (0, 0) with a mask
    for (uint16_t i = 0; i < BIKE_BLOCK_WORD_SIZE; ++i)
        accumulator |= current_syndrome.words[i];
    mask = bike_mask_uint64_t((uint32_t) utils_is_zero_uint32_t((uint32_t) (accumulator | (accumulator >> 32u))));
    for (uint16_t i = 0; i < BIKE_BLOCK_WORD_SIZE; ++i) {
        e0->words[i] &= mask;
        e1->words[i] &= mask;
    }

    utils_secure_zero(&current_syndrome, sizeof(current_syndrome));
    utils_secure_zero(black, sizeof(black));
    utils_secure_zero(gray, sizeof(gray));
    utils_secure_zero(&flags, sizeof(flags));
    utils_secure_zero(&counters, sizeof(counters));
    return SUCCESS;
}

static uint8_t bike_get_bit_not_constant_time(const bike_polynomial_t *a, uint32_t j) {
    return (uint8_t) ((a->words[j / 64u] >> (j % 64u)) & 0x1u);
}

// flip the coefficient j of one block of the error, and add the column j of this block to the syndrome
static void bike_decoder_flip_not_constant_time(bike_polynomial_t *e, bike_polynomial_t *syndrome,
                                                const uint32_t indices[BIKE_BLOCK_WEIGHT], uint32_t j) {
    uint32_t position;

    e->words[j / 64u] ^= 1ull << (j % 64u);
    for (uint16_t k = 0; k < BIKE_BLOCK_WEIGHT; ++k) {
        position = (j + indices[k]) % BIKE_BLOCK_BIT_SIZE;
        syndrome->words[position / 64u] ^= 1ull << (position % 64u);
    }
}

// same as bike_decode (Algorithm 1 of the specification), as it is usually written:
// one integer counter per position, flips applied position by position, syndrome updated at each flip,
// and exit as soon as the syndrome is zero. h0 and h1 are not used (the indices are enough).
// NOT CONSTANT TIME: the number of iterations executed reveals how fast the error was found; each comparison of
// a counter with the threshold is a branch, and each flip costs an update of the syndrome, so the timing reveals
// the number and the positions of the flips, i.e. the error; the secret indices are used as memory addresses.
uint8_t bike_decode_not_constant_time(bike_polynomial_t *e0, bike_polynomial_t *e1, const bike_polynomial_t *syndrome,
                                      const bike_polynomial_t *h0, const bike_polynomial_t *h1,
                                      const uint32_t h0_indices[BIKE_BLOCK_WEIGHT],
                                      const uint32_t h1_indices[BIKE_BLOCK_WEIGHT]) {
    bike_polynomial_t *e[2] = {e0, e1};
    const uint32_t *indices[2] = {h0_indices, h1_indices};
    // the counters of one pass are all computed from current_syndrome, the flips are accumulated in next_syndrome
    bike_polynomial_t current_syndrome = *syndrome, next_syndrome, black[2], gray[2];
    const bike_polynomial_t *positions;
    uint32_t weight, threshold, counter;

    (void) h0;
    (void) h1;
    memset(e0, 0, sizeof(*e0));
    memset(e1, 0, sizeof(*e1));

    for (uint8_t iteration = 0; iteration < BIKE_DECODER_ITERATIONS; ++iteration) {
        weight = bike_polynomial_weight_not_constant_time(&current_syndrome);
        // early exit: the error is found
        if (weight == 0)
            break;
        threshold = bike_decoder_threshold_not_constant_time(weight);

        memset(black, 0, sizeof(black));
        memset(gray, 0, sizeof(gray));
        next_syndrome = current_syndrome;
        for (uint8_t block = 0; block < 2; ++block) {
            for (uint32_t j = 0; j < BIKE_BLOCK_BIT_SIZE; ++j) {
                counter = bike_decoder_counter_not_constant_time(&current_syndrome, indices[block], j);
                if (counter >= threshold) {
                    bike_decoder_flip_not_constant_time(e[block], &next_syndrome, indices[block], j);
                    black[block].words[j / 64u] |= 1ull << (j % 64u);
                } else if (counter >= threshold - BIKE_DECODER_GRAY_GAP) {
                    gray[block].words[j / 64u] |= 1ull << (j % 64u);
                }
            }
        }
        current_syndrome = next_syndrome;

        if (iteration == 0) {
            for (uint8_t step = 0; step < 2; ++step) {
                positions = (step == 0) ? black : gray;
                for (uint8_t block = 0; block < 2; ++block) {
                    for (uint32_t j = 0; j < BIKE_BLOCK_BIT_SIZE; ++j) {
                        // the counters are computed only for the black (or gray) positions
                        if (bike_get_bit_not_constant_time(&positions[block], j)
                            && bike_decoder_counter_not_constant_time(&current_syndrome, indices[block], j)
                               >= BIKE_DECODER_MASKED_THRESHOLD)
                            bike_decoder_flip_not_constant_time(e[block], &next_syndrome, indices[block], j);
                    }
                }
                current_syndrome = next_syndrome;
            }
        }
    }

    // failure if the final syndrome is not zero
    if (bike_polynomial_weight_not_constant_time(&current_syndrome) != 0) {
        memset(e0, 0, sizeof(*e0));
        memset(e1, 0, sizeof(*e1));
    }

    utils_secure_zero(&current_syndrome, sizeof(current_syndrome));
    utils_secure_zero(&next_syndrome, sizeof(next_syndrome));
    utils_secure_zero(black, sizeof(black));
    utils_secure_zero(gray, sizeof(gray));
    return SUCCESS;
}

// Key encapsulation mechanism

// offsets of the fields of the secret key
#define BIKE_SECRET_KEY_INDICES_BYTE_SIZE (4u * BIKE_BLOCK_WEIGHT)
#define BIKE_SECRET_KEY_H0_OFFSET (2u * BIKE_SECRET_KEY_INDICES_BYTE_SIZE)
#define BIKE_SECRET_KEY_H1_OFFSET (BIKE_SECRET_KEY_H0_OFFSET + BIKE_BLOCK_BYTE_SIZE)
#define BIKE_SECRET_KEY_H_OFFSET (BIKE_SECRET_KEY_H1_OFFSET + BIKE_BLOCK_BYTE_SIZE)
#define BIKE_SECRET_KEY_SIGMA_OFFSET (BIKE_SECRET_KEY_H_OFFSET + BIKE_BLOCK_BYTE_SIZE)

static void bike_indices_to_bytes(uint8_t *bytes, const uint32_t indices[BIKE_BLOCK_WEIGHT]) {
    for (uint16_t j = 0; j < BIKE_BLOCK_WEIGHT; ++j) {
        for (uint8_t k = 0; k < 4; ++k)
            bytes[4u * j + k] = (uint8_t) (indices[j] >> (8u * k));
    }
}

static void bike_indices_from_bytes(uint32_t indices[BIKE_BLOCK_WEIGHT], const uint8_t *bytes) {
    for (uint16_t j = 0; j < BIKE_BLOCK_WEIGHT; ++j) {
        indices[j] = 0;
        for (uint8_t k = 0; k < 4; ++k)
            indices[j] |= (uint32_t) bytes[4u * j + k] << (8u * k);
    }
}

// secret key = indices of h0 || indices of h1 || h0 || h1 || h || sigma (fixed copies: naturally constant time)
static void bike_secret_key_to_bytes(uint8_t secret_key[BIKE_SECRET_KEY_BYTE_SIZE],
                                     const uint32_t h0_indices[BIKE_BLOCK_WEIGHT],
                                     const uint32_t h1_indices[BIKE_BLOCK_WEIGHT],
                                     const bike_polynomial_t *h0, const bike_polynomial_t *h1,
                                     const bike_polynomial_t *h, const uint8_t sigma[BIKE_MESSAGE_BYTE_SIZE]) {
    bike_indices_to_bytes(secret_key, h0_indices);
    bike_indices_to_bytes(secret_key + BIKE_SECRET_KEY_INDICES_BYTE_SIZE, h1_indices);
    bike_polynomial_to_bytes(secret_key + BIKE_SECRET_KEY_H0_OFFSET, h0);
    bike_polynomial_to_bytes(secret_key + BIKE_SECRET_KEY_H1_OFFSET, h1);
    bike_polynomial_to_bytes(secret_key + BIKE_SECRET_KEY_H_OFFSET, h);
    memcpy(secret_key + BIKE_SECRET_KEY_SIGMA_OFFSET, sigma, BIKE_MESSAGE_BYTE_SIZE);
}

// (h0, h1) is derived from seed, and sigma is the value returned by the decapsulation of an invalid ciphertext.
// h0 and h1 have odd weight d, so h0 is always invertible: there is no rejection.
uint8_t bike_keygen(uint8_t public_key[BIKE_PUBLIC_KEY_BYTE_SIZE], uint8_t secret_key[BIKE_SECRET_KEY_BYTE_SIZE],
                    const uint8_t seed[BIKE_SEED_BYTE_SIZE], const uint8_t sigma[BIKE_MESSAGE_BYTE_SIZE]) {
    sha3_context_t prf;
    uint32_t h0_indices[BIKE_BLOCK_WEIGHT], h1_indices[BIKE_BLOCK_WEIGHT];
    bike_polynomial_t h0, h1, h0_inverse, h;

    // the positions of h0, then the ones of h1, come from the same SHAKE256 stream
    sha3_init(&prf, SHA3_SHAKE256_RATE);
    sha3_absorb(&prf, seed, BIKE_SEED_BYTE_SIZE);
    sha3_finalize(&prf, SHA3_DOMAIN_SHAKE);
    bike_sample_indices(h0_indices, BIKE_BLOCK_WEIGHT, BIKE_BLOCK_BIT_SIZE, &prf);
    bike_sample_indices(h1_indices, BIKE_BLOCK_WEIGHT, BIKE_BLOCK_BIT_SIZE, &prf);
    bike_polynomial_set_bits(&h0, h0_indices, BIKE_BLOCK_WEIGHT, 0);
    bike_polynomial_set_bits(&h1, h1_indices, BIKE_BLOCK_WEIGHT, 0);

    // h = h1 * h0^-1
    bike_polynomial_invert(&h0_inverse, &h0);
    bike_polynomial_multiply(&h, &h1, &h0_inverse);

    bike_secret_key_to_bytes(secret_key, h0_indices, h1_indices, &h0, &h1, &h, sigma);
    bike_polynomial_to_bytes(public_key, &h);

    bike_clean_context(&prf);
    utils_secure_zero(h0_indices, sizeof(h0_indices));
    utils_secure_zero(h1_indices, sizeof(h1_indices));
    utils_secure_zero(&h0, sizeof(h0));
    utils_secure_zero(&h1, sizeof(h1));
    utils_secure_zero(&h0_inverse, sizeof(h0_inverse));
    return SUCCESS;
}

// message is the random value m of the specification: (e0, e1) = H(m), c = (e0 + e1 * h, m xor L(e0, e1)), K = K(m, c)
uint8_t bike_encapsulate(uint8_t ciphertext[BIKE_CIPHERTEXT_BYTE_SIZE],
                         uint8_t shared_secret[BIKE_SHARED_SECRET_BYTE_SIZE],
                         const uint8_t public_key[BIKE_PUBLIC_KEY_BYTE_SIZE],
                         const uint8_t message[BIKE_MESSAGE_BYTE_SIZE]) {
    bike_polynomial_t h, e0, e1, c0;
    uint8_t mask[BIKE_MESSAGE_BYTE_SIZE];

    bike_polynomial_from_bytes(&h, public_key);
    bike_hash_h(&e0, &e1, message);

    // c0 = e0 + e1 * h: the sparse secret e1 is multiplied as a dense polynomial
    bike_polynomial_multiply(&c0, &e1, &h);
    bike_polynomial_add(&c0, &c0, &e0);
    bike_polynomial_to_bytes(ciphertext, &c0);

    // c1 = m xor L(e0, e1)
    bike_hash_l(mask, &e0, &e1);
    for (uint8_t i = 0; i < BIKE_MESSAGE_BYTE_SIZE; ++i)
        ciphertext[BIKE_BLOCK_BYTE_SIZE + i] = message[i] ^ mask[i];

    bike_hash_k(shared_secret, message, ciphertext);

    utils_secure_zero(&e0, sizeof(e0));
    utils_secure_zero(&e1, sizeof(e1));
    utils_secure_zero(mask, sizeof(mask));
    return SUCCESS;
}

// e' = decoder(c0 * h0), m' = c1 xor L(e'); if e' = H(m') then K = K(m', c) else K = K(sigma, c).
// Nothing reveals which of the two cases happened (implicit rejection).
uint8_t bike_decapsulate(uint8_t shared_secret[BIKE_SHARED_SECRET_BYTE_SIZE],
                         const uint8_t ciphertext[BIKE_CIPHERTEXT_BYTE_SIZE],
                         const uint8_t secret_key[BIKE_SECRET_KEY_BYTE_SIZE]) {
    uint32_t h0_indices[BIKE_BLOCK_WEIGHT], h1_indices[BIKE_BLOCK_WEIGHT];
    bike_polynomial_t h0, h1, c0, syndrome, e0, e1, expected_e0, expected_e1;
    uint8_t message[BIKE_MESSAGE_BYTE_SIZE];
    uint64_t difference = 0;
    uint8_t is_different;

    bike_indices_from_bytes(h0_indices, secret_key);
    bike_indices_from_bytes(h1_indices, secret_key + BIKE_SECRET_KEY_INDICES_BYTE_SIZE);
    bike_polynomial_from_bytes(&h0, secret_key + BIKE_SECRET_KEY_H0_OFFSET);
    bike_polynomial_from_bytes(&h1, secret_key + BIKE_SECRET_KEY_H1_OFFSET);
    bike_polynomial_from_bytes(&c0, ciphertext);

    // syndrome = c0 * h0 = e0 * h0 + e1 * h1
    bike_polynomial_multiply(&syndrome, &c0, &h0);
    bike_decode(&e0, &e1, &syndrome, &h0, &h1, h0_indices, h1_indices);

    // m' = c1 xor L(e')
    bike_hash_l(message, &e0, &e1);
    for (uint8_t i = 0; i < BIKE_MESSAGE_BYTE_SIZE; ++i)
        message[i] ^= ciphertext[BIKE_BLOCK_BYTE_SIZE + i];

    // comparison of e' and H(m') without any early exit
    bike_hash_h(&expected_e0, &expected_e1, message);
    for (uint16_t i = 0; i < BIKE_BLOCK_WORD_SIZE; ++i)
        difference |= (e0.words[i] ^ expected_e0.words[i]) | (e1.words[i] ^ expected_e1.words[i]);
    is_different = (uint8_t) (0x1u ^ (uint8_t) utils_is_zero_uint32_t((uint32_t) (difference | (difference >> 32u))));

    // if e' != H(m') then m' = sigma
    utils_conditional_copy(message, secret_key + BIKE_SECRET_KEY_SIGMA_OFFSET, BIKE_MESSAGE_BYTE_SIZE, is_different);
    bike_hash_k(shared_secret, message, ciphertext);

    utils_secure_zero(h0_indices, sizeof(h0_indices));
    utils_secure_zero(h1_indices, sizeof(h1_indices));
    utils_secure_zero(&h0, sizeof(h0));
    utils_secure_zero(&h1, sizeof(h1));
    utils_secure_zero(&syndrome, sizeof(syndrome));
    utils_secure_zero(&e0, sizeof(e0));
    utils_secure_zero(&e1, sizeof(e1));
    utils_secure_zero(&expected_e0, sizeof(expected_e0));
    utils_secure_zero(&expected_e1, sizeof(expected_e1));
    utils_secure_zero(message, sizeof(message));
    return SUCCESS;
}

// Variable-time key encapsulation mechanism: same flows, same outputs, with the variable-time building blocks

// same as bike_keygen
// NOT CONSTANT TIME: the positions of the coefficients of h0 and h1 leak through the sampler (length of the scans),
// the direct writing of the bits (memory addresses), the Euclidean inversion of h0 (number of iterations, shifts)
// and the sparse multiplication by h1 (one addition per position).
uint8_t bike_keygen_not_constant_time(uint8_t public_key[BIKE_PUBLIC_KEY_BYTE_SIZE],
                                      uint8_t secret_key[BIKE_SECRET_KEY_BYTE_SIZE],
                                      const uint8_t seed[BIKE_SEED_BYTE_SIZE],
                                      const uint8_t sigma[BIKE_MESSAGE_BYTE_SIZE]) {
    sha3_context_t prf;
    uint32_t h0_indices[BIKE_BLOCK_WEIGHT], h1_indices[BIKE_BLOCK_WEIGHT];
    bike_polynomial_t h0, h1, h0_inverse, h;
    uint8_t status;

    sha3_init(&prf, SHA3_SHAKE256_RATE);
    sha3_absorb(&prf, seed, BIKE_SEED_BYTE_SIZE);
    sha3_finalize(&prf, SHA3_DOMAIN_SHAKE);
    bike_sample_indices_not_constant_time(h0_indices, BIKE_BLOCK_WEIGHT, BIKE_BLOCK_BIT_SIZE, &prf);
    bike_sample_indices_not_constant_time(h1_indices, BIKE_BLOCK_WEIGHT, BIKE_BLOCK_BIT_SIZE, &prf);
    bike_polynomial_set_bits_not_constant_time(&h0, h0_indices, BIKE_BLOCK_WEIGHT, 0);
    bike_polynomial_set_bits_not_constant_time(&h1, h1_indices, BIKE_BLOCK_WEIGHT, 0);

    // h = h1 * h0^-1 (h0 has odd weight: the inversion cannot fail)
    status = bike_polynomial_invert_not_constant_time(&h0_inverse, &h0);
    bike_polynomial_multiply_not_constant_time(&h, &h1, &h0_inverse);

    bike_secret_key_to_bytes(secret_key, h0_indices, h1_indices, &h0, &h1, &h, sigma);
    bike_polynomial_to_bytes(public_key, &h);

    bike_clean_context(&prf);
    utils_secure_zero(h0_indices, sizeof(h0_indices));
    utils_secure_zero(h1_indices, sizeof(h1_indices));
    utils_secure_zero(&h0, sizeof(h0));
    utils_secure_zero(&h1, sizeof(h1));
    utils_secure_zero(&h0_inverse, sizeof(h0_inverse));
    return status;
}

// same as bike_encapsulate
// NOT CONSTANT TIME: the positions of the error (e0, e1), which is the secret of the sender, leak through
// bike_hash_h_not_constant_time and through the sparse multiplication by e1 (one addition per position).
uint8_t bike_encapsulate_not_constant_time(uint8_t ciphertext[BIKE_CIPHERTEXT_BYTE_SIZE],
                                           uint8_t shared_secret[BIKE_SHARED_SECRET_BYTE_SIZE],
                                           const uint8_t public_key[BIKE_PUBLIC_KEY_BYTE_SIZE],
                                           const uint8_t message[BIKE_MESSAGE_BYTE_SIZE]) {
    bike_polynomial_t h, e0, e1, c0;
    uint8_t mask[BIKE_MESSAGE_BYTE_SIZE];

    bike_polynomial_from_bytes(&h, public_key);
    bike_hash_h_not_constant_time(&e0, &e1, message);

    // c0 = e0 + e1 * h
    bike_polynomial_multiply_not_constant_time(&c0, &e1, &h);
    bike_polynomial_add(&c0, &c0, &e0);
    bike_polynomial_to_bytes(ciphertext, &c0);

    // c1 = m xor L(e0, e1)
    bike_hash_l(mask, &e0, &e1);
    for (uint8_t i = 0; i < BIKE_MESSAGE_BYTE_SIZE; ++i)
        ciphertext[BIKE_BLOCK_BYTE_SIZE + i] = message[i] ^ mask[i];

    bike_hash_k(shared_secret, message, ciphertext);

    utils_secure_zero(&e0, sizeof(e0));
    utils_secure_zero(&e1, sizeof(e1));
    utils_secure_zero(mask, sizeof(mask));
    return SUCCESS;
}

// same as bike_decapsulate
// NOT CONSTANT TIME: h0 leaks through the sparse multiplication c0 * h0; the error and the secret key leak through
// bike_decode_not_constant_time and bike_hash_h_not_constant_time; memcmp stops at the first difference, and the
// branch which follows reveals whether the ciphertext was accepted (K(m', c)) or rejected (K(sigma, c)),
// which is the information an attacker needs to learn about decoding failures.
uint8_t bike_decapsulate_not_constant_time(uint8_t shared_secret[BIKE_SHARED_SECRET_BYTE_SIZE],
                                           const uint8_t ciphertext[BIKE_CIPHERTEXT_BYTE_SIZE],
                                           const uint8_t secret_key[BIKE_SECRET_KEY_BYTE_SIZE]) {
    uint32_t h0_indices[BIKE_BLOCK_WEIGHT], h1_indices[BIKE_BLOCK_WEIGHT];
    bike_polynomial_t h0, h1, c0, syndrome, e0, e1, expected_e0, expected_e1;
    uint8_t message[BIKE_MESSAGE_BYTE_SIZE];

    bike_indices_from_bytes(h0_indices, secret_key);
    bike_indices_from_bytes(h1_indices, secret_key + BIKE_SECRET_KEY_INDICES_BYTE_SIZE);
    bike_polynomial_from_bytes(&h0, secret_key + BIKE_SECRET_KEY_H0_OFFSET);
    bike_polynomial_from_bytes(&h1, secret_key + BIKE_SECRET_KEY_H1_OFFSET);
    bike_polynomial_from_bytes(&c0, ciphertext);

    // syndrome = h0 * c0, one addition per nonzero coefficient of h0
    bike_polynomial_multiply_not_constant_time(&syndrome, &h0, &c0);
    bike_decode_not_constant_time(&e0, &e1, &syndrome, &h0, &h1, h0_indices, h1_indices);

    // m' = c1 xor L(e')
    bike_hash_l(message, &e0, &e1);
    for (uint8_t i = 0; i < BIKE_MESSAGE_BYTE_SIZE; ++i)
        message[i] ^= ciphertext[BIKE_BLOCK_BYTE_SIZE + i];

    bike_hash_h_not_constant_time(&expected_e0, &expected_e1, message);
    if (memcmp(&e0, &expected_e0, sizeof(e0)) == 0 && memcmp(&e1, &expected_e1, sizeof(e1)) == 0)
        bike_hash_k(shared_secret, message, ciphertext);
    else
        bike_hash_k(shared_secret, secret_key + BIKE_SECRET_KEY_SIGMA_OFFSET, ciphertext);

    utils_secure_zero(h0_indices, sizeof(h0_indices));
    utils_secure_zero(h1_indices, sizeof(h1_indices));
    utils_secure_zero(&h0, sizeof(h0));
    utils_secure_zero(&h1, sizeof(h1));
    utils_secure_zero(&syndrome, sizeof(syndrome));
    utils_secure_zero(&e0, sizeof(e0));
    utils_secure_zero(&e1, sizeof(e1));
    utils_secure_zero(&expected_e0, sizeof(expected_e0));
    utils_secure_zero(&expected_e1, sizeof(expected_e1));
    utils_secure_zero(message, sizeof(message));
    return SUCCESS;
}
