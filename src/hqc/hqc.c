#include <main/constants.h>
#include <string.h>

#include "hqc.h"
#include "../utils/utils.h"

// HQC-1 as described in the "HQC specifications v5.1" (2026-11-09) and implemented by the
// reference implementation v5.1.0 (https://gitlab.com/pqc-hqc/hqc). See hqc.h.
//
// What is secret: the seeds, the vectors x and y of the secret key, the vectors r1, r2 and e and the
// message m of the encryption (and of the re-encryption done by the decapsulation), and everything
// computed from them inside the decoder. What is public: the encapsulation key (h, s) and the ciphertext.

// Masks

// return
//  0xFFFFFFFFFFFFFFFF, if bit != 0
//  0x0000000000000000, if bit == 0
static uint64_t hqc_mask_uint64_t(uint32_t bit) {
    uint64_t mask = utils_mask_uint32_t(bit);

    return mask | (mask << 32u);
}

// GF(2^8)

// product in GF(2^8) = GF(2)[x] / (x^8 + x^4 + x^3 + x + 1).
// The usual implementations with tables of logarithms read the tables at secret addresses;
// here the product is a carryless multiplication written with masks, followed by a reduction by shifts.
uint8_t hqc_gf256_multiply(uint8_t a, uint8_t b) {
    uint32_t product = 0, high;

    // carryless multiplication: add (a * x^i) if the bit i of b is set
    for (uint8_t i = 0; i < 8; ++i)
        product ^= ((uint32_t) a << i) & utils_mask_uint32_t((uint32_t) (b >> i) & 0x1u);

    // reduction: the product has degree at most 14. Since x^8 = x^4 + x^3 + x + 1, the part of degree >= 8,
    // high * x^8, is replaced by high * (x^4 + x^3 + x + 1): only shifts and additions, the same for all the values.
    // After the first step the degree is at most 10, after the second one it is at most 7
    for (uint8_t i = 0; i < 2; ++i) {
        high = product >> 8u;
        product = (product & 0xFFu) ^ high ^ (high << 1u) ^ (high << 3u) ^ (high << 4u);
    }

    return (uint8_t) product;
}

// hqc_gf256_exp[i] = alpha^i, for 0 <= i < 510 (twice the period, so that the sum of two logarithms is a valid index)
static const uint8_t hqc_gf256_exp[510] = {
      1,   3,   5,  15,  17,  51,  85, 255,  26,  46, 114, 150, 161, 248,  19,  53,
     95, 225,  56,  72, 216, 115, 149, 164, 247,   2,   6,  10,  30,  34, 102, 170,
    229,  52,  92, 228,  55,  89, 235,  38, 106, 190, 217, 112, 144, 171, 230,  49,
     83, 245,   4,  12,  20,  60,  68, 204,  79, 209, 104, 184, 211, 110, 178, 205,
     76, 212, 103, 169, 224,  59,  77, 215,  98, 166, 241,   8,  24,  40, 120, 136,
    131, 158, 185, 208, 107, 189, 220, 127, 129, 152, 179, 206,  73, 219, 118, 154,
    181, 196,  87, 249,  16,  48,  80, 240,  11,  29,  39, 105, 187, 214,  97, 163,
    254,  25,  43, 125, 135, 146, 173, 236,  47, 113, 147, 174, 233,  32,  96, 160,
    251,  22,  58,  78, 210, 109, 183, 194,  93, 231,  50,  86, 250,  21,  63,  65,
    195,  94, 226,  61,  71, 201,  64, 192,  91, 237,  44, 116, 156, 191, 218, 117,
    159, 186, 213, 100, 172, 239,  42, 126, 130, 157, 188, 223, 122, 142, 137, 128,
    155, 182, 193,  88, 232,  35, 101, 175, 234,  37, 111, 177, 200,  67, 197,  84,
    252,  31,  33,  99, 165, 244,   7,   9,  27,  45, 119, 153, 176, 203,  70, 202,
     69, 207,  74, 222, 121, 139, 134, 145, 168, 227,  62,  66, 198,  81, 243,  14,
     18,  54,  90, 238,  41, 123, 141, 140, 143, 138, 133, 148, 167, 242,  13,  23,
     57,  75, 221, 124, 132, 151, 162, 253,  28,  36, 108, 180, 199,  82, 246,   1,
      3,   5,  15,  17,  51,  85, 255,  26,  46, 114, 150, 161, 248,  19,  53,  95,
    225,  56,  72, 216, 115, 149, 164, 247,   2,   6,  10,  30,  34, 102, 170, 229,
     52,  92, 228,  55,  89, 235,  38, 106, 190, 217, 112, 144, 171, 230,  49,  83,
    245,   4,  12,  20,  60,  68, 204,  79, 209, 104, 184, 211, 110, 178, 205,  76,
    212, 103, 169, 224,  59,  77, 215,  98, 166, 241,   8,  24,  40, 120, 136, 131,
    158, 185, 208, 107, 189, 220, 127, 129, 152, 179, 206,  73, 219, 118, 154, 181,
    196,  87, 249,  16,  48,  80, 240,  11,  29,  39, 105, 187, 214,  97, 163, 254,
     25,  43, 125, 135, 146, 173, 236,  47, 113, 147, 174, 233,  32,  96, 160, 251,
     22,  58,  78, 210, 109, 183, 194,  93, 231,  50,  86, 250,  21,  63,  65, 195,
     94, 226,  61,  71, 201,  64, 192,  91, 237,  44, 116, 156, 191, 218, 117, 159,
    186, 213, 100, 172, 239,  42, 126, 130, 157, 188, 223, 122, 142, 137, 128, 155,
    182, 193,  88, 232,  35, 101, 175, 234,  37, 111, 177, 200,  67, 197,  84, 252,
     31,  33,  99, 165, 244,   7,   9,  27,  45, 119, 153, 176, 203,  70, 202,  69,
    207,  74, 222, 121, 139, 134, 145, 168, 227,  62,  66, 198,  81, 243,  14,  18,
     54,  90, 238,  41, 123, 141, 140, 143, 138, 133, 148, 167, 242,  13,  23,  57,
     75, 221, 124, 132, 151, 162, 253,  28,  36, 108, 180, 199,  82, 246
};

// hqc_gf256_log[a] = i such that alpha^i = a, for a != 0 (the entry of 0 is not used)
static const uint8_t hqc_gf256_log[256] = {
      0,   0,  25,   1,  50,   2,  26, 198,  75, 199,  27, 104,  51, 238, 223,   3,
    100,   4, 224,  14,  52, 141, 129, 239,  76, 113,   8, 200, 248, 105,  28, 193,
    125, 194,  29, 181, 249, 185,  39, 106,  77, 228, 166, 114, 154, 201,   9, 120,
    101,  47, 138,   5,  33,  15, 225,  36,  18, 240, 130,  69,  53, 147, 218, 142,
    150, 143, 219, 189,  54, 208, 206, 148,  19,  92, 210, 241,  64,  70, 131,  56,
    102, 221, 253,  48, 191,   6, 139,  98, 179,  37, 226, 152,  34, 136, 145,  16,
    126, 110,  72, 195, 163, 182,  30,  66,  58, 107,  40,  84, 250, 133,  61, 186,
     43, 121,  10,  21, 155, 159,  94, 202,  78, 212, 172, 229, 243, 115, 167,  87,
    175,  88, 168,  80, 244, 234, 214, 116,  79, 174, 233, 213, 231, 230, 173, 232,
     44, 215, 117, 122, 235,  22,  11, 245,  89, 203,  95, 176, 156, 169,  81, 160,
    127,  12, 246, 111,  23, 196,  73, 236, 216,  67,  31,  45, 164, 118, 123, 183,
    204, 187,  62,  90, 251,  96, 177, 134,  59,  82, 161, 108, 170,  85,  41, 157,
    151, 178, 135, 144,  97, 190, 220, 252, 188, 149, 207, 205,  55,  63,  91, 209,
     83,  57, 132,  60,  65, 162, 109,  71,  20,  42, 158,  93,  86, 242, 211, 171,
     68,  17, 146, 217,  35,  32,  46, 137, 180, 124, 184,  38, 119, 153, 227, 165,
    103,  74, 237, 222, 197,  49, 254,  24,  13,  99, 140, 128, 192, 247, 112,   7
};

// product in GF(2^8), with the tables of logarithms and of powers of alpha: a * b = alpha^(log(a) + log(b)).
// This is how small fields are multiplied in most textbooks and reference implementations.
// NOT CONSTANT TIME: a and b are used as addresses in hqc_gf256_log, and the sum of their logarithms as an
// address in hqc_gf256_exp (cache timing); moreover the branch tells whether one of the operands is zero.
uint8_t hqc_gf256_multiply_not_constant_time(uint8_t a, uint8_t b) {
    if (a == 0 || b == 0)
        return 0;
    return hqc_gf256_exp[hqc_gf256_log[a] + hqc_gf256_log[b]];
}

// a^254 = a^(-1) if a != 0, and 0 if a = 0.
// The exponent is a constant: the sequence of squarings and multiplications does not depend on a.
uint8_t hqc_gf256_inverse(uint8_t a) {
    uint8_t a2, a3, a7, a15, result;

    a2 = hqc_gf256_multiply(a, a);
    a3 = hqc_gf256_multiply(a2, a);
    a7 = hqc_gf256_multiply(hqc_gf256_multiply(a3, a3), a);
    a15 = hqc_gf256_multiply(hqc_gf256_multiply(a7, a7), a);
    // a^127 = (a^15)^8 * a^7
    result = hqc_gf256_multiply(a15, a15);
    result = hqc_gf256_multiply(result, result);
    result = hqc_gf256_multiply(result, result);
    result = hqc_gf256_multiply(result, a7);
    // a^254
    return hqc_gf256_multiply(result, result);
}

// inverse in GF(2^8), with the tables: a^(-1) = alpha^(255 - log(a)). By convention the "inverse" of 0 is 0.
// NOT CONSTANT TIME: a and its logarithm are used as addresses in the tables (cache timing),
// and the branch tells whether a is zero.
uint8_t hqc_gf256_inverse_not_constant_time(uint8_t a) {
    if (a == 0)
        return 0;
    return hqc_gf256_exp[255 - hqc_gf256_log[a]];
}

// GF(2)[x] / (x^n - 1)

// result[0] + 2^64 * result[1] = a * b in GF(2)[x].
// No carryless multiplication instruction and no table: for each bit of a,
// a shifted copy of b is added through a mask.
uint8_t hqc_carryless_multiply_word(uint64_t result[2], uint64_t a, uint64_t b) {
    uint64_t mask;
    uint64_t low, high = 0;

    low = b & hqc_mask_uint64_t((uint32_t) (a & 0x1u));
    // the shift amounts are the loop counter, they are public
    for (uint8_t i = 1; i < 64; ++i) {
        mask = hqc_mask_uint64_t((uint32_t) ((a >> i) & 0x1u));
        low ^= (b << i) & mask;
        high ^= (b >> (64u - i)) & mask;
    }
    result[0] = low;
    result[1] = high;
    return SUCCESS;
}

// result[0] + 2^64 * result[1] = a * b in GF(2)[x], by the schoolbook algorithm: "if the bit i of a is set, add b * x^i".
// NOT CONSTANT TIME: there is one branch per bit of a. The number of additions is the weight of a,
// and the sequence of taken branches (visible to a branch predictor) is a itself.
uint8_t hqc_carryless_multiply_word_not_constant_time(uint64_t result[2], uint64_t a, uint64_t b) {
    uint64_t low = 0, high = 0;

    for (uint8_t i = 0; i < 64; ++i) {
        if ((a >> i) & 0x1u) {
            low ^= b << i;
            if (i > 0)
                high ^= b >> (64u - i);
        }
    }
    result[0] = low;
    result[1] = high;
    return SUCCESS;
}

// c = a + b
uint8_t hqc_vector_add(hqc_vector_t *c, const hqc_vector_t *a, const hqc_vector_t *b) {
    for (uint16_t i = 0; i < HQC_VECTOR_WORD_SIZE; ++i)
        c->words[i] = a->words[i] ^ b->words[i];
    return SUCCESS;
}

// below this number of words, the product is computed by the schoolbook algorithm
#define HQC_KARATSUBA_THRESHOLD 16u

// product[0 .. 2 * size) = a[0 .. size) * b[0 .. size) in GF(2)[x]: all the pairs of words are multiplied
static void hqc_multiply_schoolbook(uint64_t *product, const uint64_t *a, const uint64_t *b, uint16_t size) {
    uint64_t word_product[2];

    for (uint16_t i = 0; i < 2 * size; ++i)
        product[i] = 0;
    for (uint16_t i = 0; i < size; ++i) {
        for (uint16_t j = 0; j < size; ++j) {
            hqc_carryless_multiply_word(word_product, a[i], b[j]);
            product[i + j] ^= word_product[0];
            product[i + j + 1] ^= word_product[1];
        }
    }
    utils_secure_zero(word_product, sizeof(word_product));
}

// product[0 .. 2 * size) = a[0 .. size) * b[0 .. size) in GF(2)[x], by the algorithm of Karatsuba.
// The recursion only depends on the size, which is public: the same operations are done
// whatever the operands are, in particular whether they are sparse or not.
// scratch must contain 4 * (size / 2 + size / 4 + ...) words, rounded up at each level.
static void hqc_multiply_karatsuba(uint64_t *product, const uint64_t *a, const uint64_t *b, uint16_t size,
                                   uint64_t *scratch) {
    // a = a_low + x^(64 * low_size) * a_high, with high_size <= low_size
    uint16_t low_size = (uint16_t) ((size + 1u) / 2u);
    uint16_t high_size = (uint16_t) (size - low_size);
    uint64_t *a_sum = scratch;
    uint64_t *b_sum = scratch + low_size;
    uint64_t *middle = scratch + 2 * low_size;
    uint64_t *next_scratch = scratch + 4 * low_size;

    if (size <= HQC_KARATSUBA_THRESHOLD) {
        hqc_multiply_schoolbook(product, a, b, size);
        return;
    }

    // a_low + a_high and b_low + b_high
    for (uint16_t i = 0; i < high_size; ++i) {
        a_sum[i] = a[i] ^ a[low_size + i];
        b_sum[i] = b[i] ^ b[low_size + i];
    }
    for (uint16_t i = high_size; i < low_size; ++i) {
        a_sum[i] = a[i];
        b_sum[i] = b[i];
    }

    // a_low * b_low and a_high * b_high are written directly at their place in the product
    hqc_multiply_karatsuba(product, a, b, low_size, next_scratch);
    hqc_multiply_karatsuba(product + 2 * low_size, a + low_size, b + low_size, high_size, next_scratch);
    // middle = (a_low + a_high) * (b_low + b_high) + a_low * b_low + a_high * b_high
    hqc_multiply_karatsuba(middle, a_sum, b_sum, low_size, next_scratch);
    for (uint16_t i = 0; i < 2 * low_size; ++i)
        middle[i] ^= product[i];
    for (uint16_t i = 0; i < 2 * high_size; ++i)
        middle[i] ^= product[2 * low_size + i];
    for (uint16_t i = 0; i < 2 * low_size; ++i)
        product[low_size + i] ^= middle[i];
}

// c = product mod (x^n - 1), where product has 2 * HQC_VECTOR_WORD_SIZE words:
// the coefficient of x^(n + i) is added to the coefficient of x^i. A fixed sequence of shifts and additions.
static void hqc_reduce_product(hqc_vector_t *c, const uint64_t *product) {
    // n = 64 * 276 + 5
    const uint8_t shift = HQC_N % 64u;

    for (uint16_t i = 0; i < HQC_VECTOR_WORD_SIZE; ++i) {
        c->words[i] = product[i]
                      ^ (product[i + HQC_VECTOR_WORD_SIZE - 1] >> shift)
                      ^ (product[i + HQC_VECTOR_WORD_SIZE] << (64u - shift));
    }
    c->words[HQC_VECTOR_WORD_SIZE - 1] &= (1ull << shift) - 1u;
}

// c = a * b mod (x^n - 1).
// In HQC one of the operands is always sparse and secret (y, or r2). A multiplication that would loop over
// the positions of its nonzero coefficients, and shift the other operand by these positions, would use them
// as addresses. Here the sparse operand is handled as a dense one: the cost is higher, but the sequence of
// operations and of memory accesses is the same for all the operands.
uint8_t hqc_vector_multiply(hqc_vector_t *c, const hqc_vector_t *a, const hqc_vector_t *b) {
    uint64_t product[2 * HQC_VECTOR_WORD_SIZE];
    uint64_t scratch[HQC_KARATSUBA_SCRATCH_WORD_SIZE];

    hqc_multiply_karatsuba(product, a->words, b->words, HQC_VECTOR_WORD_SIZE, scratch);
    hqc_reduce_product(c, product);

    // utils_secure_zero takes a 16-bit length, which is enough for these buffers
    utils_secure_zero(product, sizeof(product));
    utils_secure_zero(scratch, sizeof(scratch));
    return SUCCESS;
}

// c = a * b mod (x^n - 1), by the "sparse times dense" algorithm: a is expected to be the sparse operand
// (the result is correct for any a), and for each of its nonzero coefficients x^position,
// a copy of b shifted by position is added to the product. With a of weight 67 or 76 instead of 17669 / 2,
// this is the natural way to take advantage of the sparsity, and the first implementations of HQC did it.
// NOT CONSTANT TIME: the positions of the nonzero coefficients of a, which are the secret key y (or r2), are used
// as word offsets (memory addresses: product[offset + j]) and as shift amounts; the loop also branches on
// every coefficient of a, and the number of additions is the weight of a.
uint8_t hqc_vector_multiply_not_constant_time(hqc_vector_t *c, const hqc_vector_t *a, const hqc_vector_t *b) {
    uint64_t product[2 * HQC_VECTOR_WORD_SIZE] = {0};
    uint16_t offset;
    uint8_t shift;

    for (uint16_t position = 0; position < HQC_N; ++position) {
        if (((a->words[position / 64u] >> (position % 64u)) & 0x1u) == 0)
            continue;
        // product += b * x^position
        offset = (uint16_t) (position / 64u);
        shift = (uint8_t) (position % 64u);
        for (uint16_t j = 0; j < HQC_VECTOR_WORD_SIZE; ++j) {
            product[offset + j] ^= b->words[j] << shift;
            if (shift != 0)
                product[offset + j + 1] ^= b->words[j] >> (64u - shift);
        }
    }
    hqc_reduce_product(c, product);
    return SUCCESS;
}

// read a vector of bit_size <= n bits (in little-endian order); the other bits are set to zero
uint8_t hqc_vector_from_bytes(hqc_vector_t *a, const uint8_t *bytes, uint16_t bit_size) {
    uint16_t byte_size = (uint16_t) ((bit_size + 7u) / 8u);

    if (bit_size > HQC_N)
        return FAILURE;
    for (uint16_t i = 0; i < HQC_VECTOR_WORD_SIZE; ++i)
        a->words[i] = 0;
    for (uint16_t i = 0; i < byte_size; ++i)
        a->words[i / 8u] |= (uint64_t) bytes[i] << (8u * (i % 8u));
    // the unused bits of the last byte are ignored
    if (bit_size % 64u != 0)
        a->words[bit_size / 64u] &= (1ull << (bit_size % 64u)) - 1u;
    return SUCCESS;
}

// write the first byte_size bytes of a vector (in little-endian order)
uint8_t hqc_vector_to_bytes(uint8_t *bytes, const hqc_vector_t *a, uint16_t byte_size) {
    if (byte_size > 8u * HQC_VECTOR_WORD_SIZE)
        return FAILURE;
    for (uint16_t i = 0; i < byte_size; ++i)
        bytes[i] = (uint8_t) (a->words[i / 8u] >> (8u * (i % 8u)));
    return SUCCESS;
}

// Sampling

// floor(2^32 / n)
#define HQC_BARRETT_MULTIPLIER 243079ull
// largest multiple of n below 2^24
#define HQC_REJECTION_THRESHOLD 16767881u

// return x mod n, for x < 2^24.
// x is secret (it becomes a position of the secret key): the operator % must not be used,
// since it may be compiled as a division instruction, whose duration depends on its operands.
uint32_t hqc_reduce_modulo_n(uint32_t x) {
    // Barrett reduction: quotient is floor(x / n) or floor(x / n) - 1
    uint32_t quotient = (uint32_t) (((uint64_t) x * HQC_BARRETT_MULTIPLIER) >> 32u);
    uint32_t remainder = x - quotient * HQC_N;

    // remainder is in [0, 2n): subtract n if remainder >= n
    remainder -= HQC_N & utils_mask_uint32_t(0x1u ^ (uint32_t) utils_is_less_than_uint32_t(remainder, HQC_N));
    return remainder;
}

// return x mod n, with the operator of the language.
// NOT CONSTANT TIME: depending on the compiler, on its options and on the processor, % may be compiled as a
// division instruction, whose duration depends on the value of its operands, here the secret x.
uint32_t hqc_reduce_modulo_n_not_constant_time(uint32_t x) {
    return x % HQC_N;
}

// set the bits of a whose positions are in support.
// The positions are secret: a->words[position / 64] |= 1 << (position % 64) would use them as addresses.
// Instead every word of the vector is compared with every position.
uint8_t hqc_vector_from_support(hqc_vector_t *a, const uint32_t *support, uint16_t weight) {
    uint32_t word_index[HQC_OMEGA_R];
    uint64_t bit[HQC_OMEGA_R];
    uint64_t word;

    if (weight > HQC_OMEGA_R)
        return FAILURE;
    for (uint16_t j = 0; j < weight; ++j) {
        word_index[j] = support[j] >> 6u;
        // bit[j] = 1 << (support[j] mod 64), computed without a shift by a secret amount:
        // for each bit k of the amount, the word is shifted by the constant 2^k, and the shift is kept or not
        bit[j] = 1;
        for (uint8_t k = 0; k < 6; ++k)
            bit[j] ^= (bit[j] ^ (bit[j] << (1u << k))) & hqc_mask_uint64_t((support[j] >> k) & 0x1u);
    }
    for (uint16_t i = 0; i < HQC_VECTOR_WORD_SIZE; ++i) {
        word = 0;
        for (uint16_t j = 0; j < weight; ++j)
            word |= bit[j] & hqc_mask_uint64_t((uint32_t) utils_are_equal_uint32_t(i, word_index[j]));
        a->words[i] = word;
    }
    utils_secure_zero(word_index, sizeof(word_index));
    utils_secure_zero(bit, sizeof(bit));
    return SUCCESS;
}

// set the bits of a whose positions are in support, by writing each bit where it belongs.
// NOT CONSTANT TIME: each secret position is used as a memory address (the word position / 64 is written,
// which is visible in the cache) and as a shift amount (position mod 64).
uint8_t hqc_vector_from_support_not_constant_time(hqc_vector_t *a, const uint32_t *support, uint16_t weight) {
    if (weight > HQC_OMEGA_R)
        return FAILURE;
    for (uint16_t i = 0; i < HQC_VECTOR_WORD_SIZE; ++i)
        a->words[i] = 0;
    for (uint16_t j = 0; j < weight; ++j)
        a->words[support[j] / 64u] |= 1ull << (support[j] % 64u);
    return SUCCESS;
}

// sample a uniform vector of the given weight (used for x and y in the key generation).
// Each candidate position is made of 3 bytes of the extendable output function. It is rejected if it is not
// below the largest multiple of n (so that the reduction modulo n is uniform), or if it is already in the support.
// The number of iterations of the loop is therefore variable. As explained in the specification, this is
// not a leak on the result: a rejected candidate is thrown away and replaced by fresh, independent, bytes,
// so that the number of rejections is independent of the positions that are finally accepted.
// On the other hand, the test itself is done without any branch or early exit on the value of the candidate:
// the candidate is always reduced, always compared with all the entries of the support and always written.
// The only thing that depends on secret data is the condition of the loop, i.e. the accept bit of each candidate:
// the number i of accepted positions is not used as a loop bound nor as an address (the comparisons and the
// write scan the whole array), so that a tool which tracks the secrets reports this branch and nothing else.
uint8_t hqc_sample_fixed_weight_with_rejection(hqc_vector_t *a, sha3_context_t *xof, uint16_t weight) {
    uint32_t support[HQC_OMEGA_R] = {0};
    uint8_t random_bytes[3];
    uint32_t candidate, accept, found;
    uint32_t i = 0;

    if (weight == 0 || weight > HQC_OMEGA_R)
        return FAILURE;
    while (i < weight) {
        sha3_squeeze(xof, random_bytes, 3);
        candidate = (uint32_t) random_bytes[0] | ((uint32_t) random_bytes[1] << 8u) | ((uint32_t) random_bytes[2] << 16u);
        accept = (uint32_t) utils_is_less_than_uint32_t(candidate, HQC_REJECTION_THRESHOLD);
        candidate = hqc_reduce_modulo_n(candidate);
        // is the candidate one of the i positions already accepted? The entries j >= i are not valid yet
        found = 0;
        for (uint32_t j = 0; j < weight; ++j)
            found |= (uint32_t) utils_are_equal_uint32_t(support[j], candidate) & (uint32_t) utils_is_less_than_uint32_t(j, i);
        accept &= found ^ 0x1u;
        // support[i] = candidate; a rejected candidate is overwritten by the next one
        for (uint32_t j = 0; j < weight; ++j)
            support[j] = utils_select_uint32_t(candidate, support[j], (uint32_t) utils_are_equal_uint32_t(j, i));
        i += accept;
    }
    hqc_vector_from_support(a, support, weight);

    utils_secure_zero(support, sizeof(support));
    utils_secure_zero(random_bytes, sizeof(random_bytes));
    return SUCCESS;
}

// same sampler (same output for the same extendable output function), written in the natural way:
// "draw a candidate; if it is too large or already there, draw another one".
// NOT CONSTANT TIME: in addition to the number of rejections, which the constant-time version also reveals,
// - the search of a duplicate stops at the first match, so its duration tells where the match is,
//   and the two reasons of a rejection (too large, duplicate) are distinguished by branches;
// - the candidate is reduced by % (possibly a division instruction, whose duration depends on the candidate);
// - the positions are written with hqc_vector_from_support_not_constant_time, which uses them as addresses.
uint8_t hqc_sample_fixed_weight_with_rejection_not_constant_time(hqc_vector_t *a, sha3_context_t *xof, uint16_t weight) {
    uint32_t support[HQC_OMEGA_R];
    uint8_t random_bytes[3];
    uint32_t candidate;
    uint8_t is_duplicate;
    uint16_t i = 0;

    if (weight == 0 || weight > HQC_OMEGA_R)
        return FAILURE;
    while (i < weight) {
        sha3_squeeze(xof, random_bytes, 3);
        candidate = (uint32_t) random_bytes[0] | ((uint32_t) random_bytes[1] << 8u) | ((uint32_t) random_bytes[2] << 16u);
        if (candidate >= HQC_REJECTION_THRESHOLD)
            continue;
        candidate = hqc_reduce_modulo_n_not_constant_time(candidate);
        is_duplicate = 0;
        for (uint16_t j = 0; j < i; ++j) {
            if (support[j] == candidate) {
                is_duplicate = 1;
                break;
            }
        }
        if (is_duplicate)
            continue;
        support[i] = candidate;
        ++i;
    }
    hqc_vector_from_support_not_constant_time(a, support, weight);
    return SUCCESS;
}

// sample a vector of the given weight (used for r1, r2 and e in the encryption, hence in the decapsulation,
// where a variable number of iterations would be observable for chosen ciphertexts).
// No rejection: exactly 4 * weight bytes are read. The i-th position is first drawn in [i, n), then,
// from the last one to the first one, a position which is equal to a later one is replaced by i,
// which cannot be in the support yet. The output is not exactly uniform (see the specification).
uint8_t hqc_sample_fixed_weight(hqc_vector_t *a, sha3_context_t *xof, uint16_t weight) {
    uint32_t support[HQC_OMEGA_R] = {0};
    uint8_t random_bytes[4 * HQC_OMEGA_R];
    uint32_t random, found;

    if (weight == 0 || weight > HQC_OMEGA_R)
        return FAILURE;
    sha3_squeeze(xof, random_bytes, 4u * weight);
    for (uint16_t i = 0; i < weight; ++i) {
        random = (uint32_t) random_bytes[4 * i] | ((uint32_t) random_bytes[4 * i + 1] << 8u)
                 | ((uint32_t) random_bytes[4 * i + 2] << 16u) | ((uint32_t) random_bytes[4 * i + 3] << 24u);
        // i + floor(random * (n - i) / 2^32) is in [i, n): a multiplication and a shift, no modular reduction
        support[i] = i + (uint32_t) (((uint64_t) random * (HQC_N - i)) >> 32u);
    }
    for (uint16_t i = (uint16_t) (weight - 1u); i-- > 0;) {
        // full scan: the comparison with all the later positions is always done
        found = 0;
        for (uint16_t j = (uint16_t) (i + 1u); j < weight; ++j)
            found |= (uint32_t) utils_are_equal_uint32_t(support[j], support[i]);
        support[i] = utils_select_uint32_t(i, support[i], found);
    }
    hqc_vector_from_support(a, support, weight);

    utils_secure_zero(support, sizeof(support));
    utils_secure_zero(random_bytes, sizeof(random_bytes));
    return SUCCESS;
}

// same algorithm (same output), written in the natural way.
// It is NOT the historical sampler of HQC: until 2022 the vectors r1, r2 and e were sampled with rejections, as
// x and y still are (hqc_sample_fixed_weight_with_rejection). The number of rejections depends on the seed theta,
// hence on the message m, and the decapsulation samples again from the decrypted message: its duration was a
// function of m, which led to a key recovery by timing (Guo, Hlauschek, Johansson, Lahr, Nilsson, Schroder,
// "Don't reject this: key-recovery timing attacks due to rejection-sampling in HQC and BIKE", TCHES 2022).
// The specification was changed to this algorithm, which has no rejection; it gives other vectors than the old
// one, so the two cannot be compared output by output. What remains to be done wrong is the following.
// NOT CONSTANT TIME: the search of a later position equal to support[i] stops at the first match and the
// replacement is done in a branch, so that the duration and the branches tell whether, and where, two positions
// collide; the positions are then written with hqc_vector_from_support_not_constant_time (addresses).
uint8_t hqc_sample_fixed_weight_not_constant_time(hqc_vector_t *a, sha3_context_t *xof, uint16_t weight) {
    uint32_t support[HQC_OMEGA_R];
    uint8_t random_bytes[4 * HQC_OMEGA_R];
    uint32_t random;

    if (weight == 0 || weight > HQC_OMEGA_R)
        return FAILURE;
    sha3_squeeze(xof, random_bytes, 4u * weight);
    for (uint16_t i = 0; i < weight; ++i) {
        random = (uint32_t) random_bytes[4 * i] | ((uint32_t) random_bytes[4 * i + 1] << 8u)
                 | ((uint32_t) random_bytes[4 * i + 2] << 16u) | ((uint32_t) random_bytes[4 * i + 3] << 24u);
        support[i] = i + (uint32_t) (((uint64_t) random * (HQC_N - i)) >> 32u);
    }
    for (uint16_t i = (uint16_t) (weight - 1u); i-- > 0;) {
        for (uint16_t j = (uint16_t) (i + 1u); j < weight; ++j) {
            if (support[j] == support[i]) {
                support[i] = i;
                break;
            }
        }
    }
    hqc_vector_from_support_not_constant_time(a, support, weight);
    return SUCCESS;
}

// Reed-Solomon code

#define HQC_REED_SOLOMON_REDUNDANCY (HQC_N1 - HQC_K)

// generator polynomial g(x) = (x - alpha) (x - alpha^2) ... (x - alpha^30), from the coefficient of x^0
static const uint8_t hqc_reed_solomon_generator[HQC_REED_SOLOMON_REDUNDANCY + 1] = {
    74, 81, 224, 114, 221, 115, 110, 88, 91, 151, 139, 151, 84, 184, 21, 242,
    97, 199, 87, 113, 104, 184, 197, 111, 89, 81, 156, 71, 128, 217, 1
};

// systematic encoding: the redundancy is the remainder of x^30 * message(x) by g(x),
// computed by a shift register. The message is secret: the multiplications are done by hqc_gf256_multiply.
uint8_t hqc_reed_solomon_encode(uint8_t codeword[HQC_N1], const uint8_t message[HQC_K]) {
    uint8_t gate;

    for (uint16_t i = 0; i < HQC_REED_SOLOMON_REDUNDANCY; ++i)
        codeword[i] = 0;
    for (uint16_t i = 0; i < HQC_K; ++i) {
        gate = message[HQC_K - 1 - i] ^ codeword[HQC_REED_SOLOMON_REDUNDANCY - 1];
        for (uint16_t k = HQC_REED_SOLOMON_REDUNDANCY - 1; k > 0; --k)
            codeword[k] = codeword[k - 1] ^ hqc_gf256_multiply(gate, hqc_reed_solomon_generator[k]);
        codeword[0] = hqc_gf256_multiply(gate, hqc_reed_solomon_generator[0]);
    }
    for (uint16_t i = 0; i < HQC_K; ++i)
        codeword[HQC_REED_SOLOMON_REDUNDANCY + i] = message[i];
    return SUCCESS;
}

// same shift register, with the multiplication by tables, and without the multiplications by zero.
// NOT CONSTANT TIME: the message and the content of the register are secret, and they are used as addresses in
// the tables of hqc_gf256_multiply_not_constant_time; the branch tells when the feedback is zero.
uint8_t hqc_reed_solomon_encode_not_constant_time(uint8_t codeword[HQC_N1], const uint8_t message[HQC_K]) {
    uint8_t gate;

    for (uint16_t i = 0; i < HQC_REED_SOLOMON_REDUNDANCY; ++i)
        codeword[i] = 0;
    for (uint16_t i = 0; i < HQC_K; ++i) {
        gate = message[HQC_K - 1 - i] ^ codeword[HQC_REED_SOLOMON_REDUNDANCY - 1];
        for (uint16_t k = HQC_REED_SOLOMON_REDUNDANCY - 1; k > 0; --k)
            codeword[k] = codeword[k - 1];
        codeword[0] = 0;
        if (gate != 0) {
            for (uint16_t k = 0; k < HQC_REED_SOLOMON_REDUNDANCY; ++k)
                codeword[k] ^= hqc_gf256_multiply_not_constant_time(gate, hqc_reed_solomon_generator[k]);
        }
    }
    for (uint16_t i = 0; i < HQC_K; ++i)
        codeword[HQC_REED_SOLOMON_REDUNDANCY + i] = message[i];
    return SUCCESS;
}

// value at the point x of the polynomial whose coefficients are given from the degree 0, by the rule of Horner
static uint8_t hqc_gf256_evaluate(const uint8_t *coefficients, uint16_t size, uint8_t x) {
    uint8_t value = coefficients[size - 1];

    for (uint16_t i = (uint16_t) (size - 1u); i-- > 0;)
        value = hqc_gf256_multiply(value, x) ^ coefficients[i];
    return value;
}

// same rule of Horner, with the multiplication by tables (the coefficients are used as addresses)
static uint8_t hqc_gf256_evaluate_not_constant_time(const uint8_t *coefficients, uint16_t size, uint8_t x) {
    uint8_t value = 0;

    for (uint16_t i = size; i-- > 0;)
        value = hqc_gf256_multiply_not_constant_time(value, x) ^ coefficients[i];
    return value;
}

// syndromes[i] = received(alpha^(i + 1)): all of them are zero if and only if received is a codeword
uint8_t hqc_reed_solomon_syndromes(uint8_t syndromes[2 * HQC_DELTA], const uint8_t received[HQC_N1]) {
    // the evaluation points are public
    uint8_t point = 1;

    for (uint16_t i = 0; i < 2 * HQC_DELTA; ++i) {
        point = hqc_gf256_multiply(point, HQC_GF256_ALPHA);
        syndromes[i] = hqc_gf256_evaluate(received, HQC_N1, point);
    }
    return SUCCESS;
}

// same evaluations, with the multiplication by tables.
// NOT CONSTANT TIME: the bytes of the received word (which depends on the secret key) and the partial values
// of the evaluations are used as addresses in the tables of hqc_gf256_multiply_not_constant_time.
uint8_t hqc_reed_solomon_syndromes_not_constant_time(uint8_t syndromes[2 * HQC_DELTA], const uint8_t received[HQC_N1]) {
    uint8_t point = 1;

    for (uint16_t i = 0; i < 2 * HQC_DELTA; ++i) {
        point = hqc_gf256_multiply_not_constant_time(point, HQC_GF256_ALPHA);
        syndromes[i] = hqc_gf256_evaluate_not_constant_time(received, HQC_N1, point);
    }
    return SUCCESS;
}

// error locator polynomial sigma, by the algorithm of Berlekamp and Massey.
// The textbook algorithm tests whether the discrepancy is zero, and whether the degree has to grow: both
// depend on the errors, hence on the secret key. Here the number of iterations is fixed (2 * delta),
// every iteration does the same operations, and the conditional updates are selections by a mask.
uint8_t hqc_reed_solomon_error_locator(uint8_t sigma[HQC_DELTA + 1], const uint8_t syndromes[2 * HQC_DELTA]) {
    // copy of sigma before the update of the current iteration
    uint8_t previous_sigma[HQC_DELTA + 1];
    // x^(mu - rho) * sigma^(rho), where rho is the last iteration where the degree grew
    uint8_t x_sigma_rho[HQC_DELTA + 1] = {0, 1};
    uint32_t degree_sigma = 0, degree_previous_sigma, degree_sigma_rho = 0, degree_x_sigma_rho;
    // rho = -1 at the beginning
    uint32_t rho = 0xFFFFFFFFu;
    uint32_t promote, promote_mask;
    // discrepancies
    uint8_t d_rho = 1, d_mu = syndromes[0], quotient;

    sigma[0] = 1;
    for (uint16_t i = 1; i <= HQC_DELTA; ++i)
        sigma[i] = 0;

    for (uint32_t mu = 0; mu < 2 * HQC_DELTA; ++mu) {
        for (uint16_t i = 0; i <= HQC_DELTA; ++i)
            previous_sigma[i] = sigma[i];
        degree_previous_sigma = degree_sigma;

        // sigma = sigma + (d_mu / d_rho) * x^(mu - rho) * sigma^(rho): no effect when d_mu = 0
        quotient = hqc_gf256_multiply(d_mu, hqc_gf256_inverse(d_rho));
        for (uint16_t i = 1; (i <= mu + 1) && (i <= HQC_DELTA); ++i)
            sigma[i] ^= hqc_gf256_multiply(quotient, x_sigma_rho[i]);

        // the degree grows if d_mu != 0 and deg(sigma) < mu - rho + deg(sigma^(rho))
        degree_x_sigma_rho = mu - rho + degree_sigma_rho;
        promote = (uint32_t) (0x1u ^ (uint32_t) utils_is_zero_uint32_t(d_mu))
                  & (uint32_t) utils_is_less_than_uint32_t(degree_previous_sigma, degree_x_sigma_rho);
        promote_mask = utils_mask_uint32_t(promote);

        degree_sigma ^= promote_mask & (degree_x_sigma_rho ^ degree_sigma);
        // in that case (rho, sigma^(rho), d_rho) = (mu, previous sigma, d_mu);
        // in both cases the polynomial is multiplied by x for the next iteration
        for (uint16_t i = HQC_DELTA; i > 0; --i)
            x_sigma_rho[i] = (uint8_t) (x_sigma_rho[i - 1]
                                        ^ (promote_mask & (uint32_t) (previous_sigma[i - 1] ^ x_sigma_rho[i - 1])));
        degree_sigma_rho ^= promote_mask & (degree_previous_sigma ^ degree_sigma_rho);
        rho ^= promote_mask & (mu ^ rho);
        d_rho ^= (uint8_t) (promote_mask & (uint32_t) (d_mu ^ d_rho));

        // next discrepancy: the bounds of the loops only depend on mu
        if (mu + 1 < 2 * HQC_DELTA) {
            d_mu = syndromes[mu + 1];
            for (uint16_t i = 1; (i <= mu + 1) && (i <= HQC_DELTA); ++i)
                d_mu ^= hqc_gf256_multiply(sigma[i], syndromes[mu + 1 - i]);
        }
    }

    utils_secure_zero(previous_sigma, sizeof(previous_sigma));
    utils_secure_zero(x_sigma_rho, sizeof(x_sigma_rho));
    return SUCCESS;
}

// the algorithm of Berlekamp and Massey as it is found in the textbooks (same output):
// "if the discrepancy is not zero, correct sigma; if moreover the degree grows, remember the previous sigma".
// NOT CONSTANT TIME: the two branches depend on the discrepancies, hence on the errors: the number of iterations
// that do the correction (15 multiplications and an inversion more than the others) and the number of those that
// update the saved polynomial reveal the number of errors and how they are spread; with no error at all, no
// iteration does anything. The multiplications use the tables (secret addresses).
uint8_t hqc_reed_solomon_error_locator_not_constant_time(uint8_t sigma[HQC_DELTA + 1], const uint8_t syndromes[2 * HQC_DELTA]) {
    uint8_t previous_sigma[HQC_DELTA + 1];
    // x^(mu - rho) * sigma^(rho), where rho is the last iteration where the degree grew
    uint8_t x_sigma_rho[HQC_DELTA + 1] = {0, 1};
    int16_t degree_sigma = 0, degree_sigma_rho = 0, degree_x_sigma_rho, rho = -1;
    uint8_t d_rho = 1, d_mu, quotient, degree_grows;

    sigma[0] = 1;
    for (uint16_t i = 1; i <= HQC_DELTA; ++i)
        sigma[i] = 0;

    for (int16_t mu = 0; mu < (int16_t) (2 * HQC_DELTA); ++mu) {
        // discrepancy
        d_mu = syndromes[mu];
        for (int16_t i = 1; i <= mu && i <= (int16_t) HQC_DELTA; ++i)
            d_mu ^= hqc_gf256_multiply_not_constant_time(sigma[i], syndromes[mu - i]);

        degree_grows = 0;
        if (d_mu != 0) {
            for (uint16_t i = 0; i <= HQC_DELTA; ++i)
                previous_sigma[i] = sigma[i];
            // sigma = sigma + (d_mu / d_rho) * x^(mu - rho) * sigma^(rho)
            quotient = hqc_gf256_multiply_not_constant_time(d_mu, hqc_gf256_inverse_not_constant_time(d_rho));
            for (int16_t i = 1; i <= mu + 1 && i <= (int16_t) HQC_DELTA; ++i)
                sigma[i] ^= hqc_gf256_multiply_not_constant_time(quotient, x_sigma_rho[i]);

            degree_x_sigma_rho = (int16_t) (mu - rho + degree_sigma_rho);
            if (degree_sigma < degree_x_sigma_rho) {
                degree_grows = 1;
                // (rho, sigma^(rho), d_rho) = (mu, previous sigma, d_mu), multiplied by x for the next iteration
                for (uint16_t i = HQC_DELTA; i > 0; --i)
                    x_sigma_rho[i] = previous_sigma[i - 1];
                degree_sigma_rho = degree_sigma;
                degree_sigma = degree_x_sigma_rho;
                rho = mu;
                d_rho = d_mu;
            }
        }
        if (!degree_grows) {
            // multiplication by x for the next iteration
            for (uint16_t i = HQC_DELTA; i > 0; --i)
                x_sigma_rho[i] = x_sigma_rho[i - 1];
        }
    }
    return SUCCESS;
}

// correct up to delta errors and return the message, which is the last k bytes of the codeword.
// The received word, the number of errors, their positions and their values are secret:
// - the syndromes and the error locator polynomial are always computed, even if there is no error;
// - sigma is evaluated at the point of every position of the message (no search that stops at a root);
// - an error value is computed for every position, and added or not through a mask.
// As in the specification, the redundancy is not corrected since it is not returned.
uint8_t hqc_reed_solomon_decode(uint8_t message[HQC_K], const uint8_t received[HQC_N1]) {
    uint8_t syndromes[2 * HQC_DELTA];
    uint8_t sigma[HQC_DELTA + 1];
    // z(x) = 1 + (sigma_1 + S_1) x + (sigma_2 + sigma_1 S_1 + S_2) x^2 + ...
    uint8_t z[HQC_DELTA + 1];
    // sigma(x) = sigma_even(x^2) + x * sigma_odd(x^2): the two halves are evaluated at x^2, which costs half
    // as many multiplications as two evaluations at x. The second term is x * sigma'(x), in characteristic 2
    uint8_t sigma_even[(HQC_DELTA + 1) / 2], sigma_odd[(HQC_DELTA + 1) / 2];
    uint8_t alpha_inverse = hqc_gf256_inverse(HQC_GF256_ALPHA);
    uint8_t point = 1, square, is_error, numerator, denominator, value;

    hqc_reed_solomon_syndromes(syndromes, received);
    hqc_reed_solomon_error_locator(sigma, syndromes);

    z[0] = 1;
    for (uint16_t i = 0; i < HQC_DELTA; ++i) {
        z[i + 1] = syndromes[i] ^ sigma[i + 1];
        for (uint16_t j = 0; j < i; ++j)
            z[i + 1] ^= hqc_gf256_multiply(sigma[j + 1], syndromes[i - 1 - j]);
    }
    for (uint16_t i = 0; i < (HQC_DELTA + 1) / 2; ++i) {
        sigma_even[i] = sigma[2 * i];
        sigma_odd[i] = sigma[2 * i + 1];
    }

    // the point of the position j of the codeword is alpha^(-j) (public)
    for (uint16_t i = 0; i < HQC_REED_SOLOMON_REDUNDANCY; ++i)
        point = hqc_gf256_multiply(point, alpha_inverse);
    for (uint16_t i = 0; i < HQC_K; ++i) {
        square = hqc_gf256_multiply(point, point);
        // denominator = alpha^(-j) * sigma'(alpha^(-j))
        denominator = hqc_gf256_multiply(point, hqc_gf256_evaluate(sigma_odd, (HQC_DELTA + 1) / 2, square));
        // there is an error at this position if sigma(alpha^(-j)) = 0
        is_error = (uint8_t) utils_is_zero_uint32_t(
                (uint32_t) (hqc_gf256_evaluate(sigma_even, (HQC_DELTA + 1) / 2, square) ^ denominator));
        // its value is z(alpha^(-j)) / (alpha^(-j) * sigma'(alpha^(-j))).
        // if the denominator is zero, its "inverse" is zero and nothing is corrected
        numerator = hqc_gf256_evaluate(z, HQC_DELTA + 1, point);
        value = hqc_gf256_multiply(numerator, hqc_gf256_inverse(denominator));
        message[i] = received[HQC_REED_SOLOMON_REDUNDANCY + i] ^ (uint8_t) (value & utils_mask_uint32_t(is_error));
        point = hqc_gf256_multiply(point, alpha_inverse);
    }

    utils_secure_zero(syndromes, sizeof(syndromes));
    utils_secure_zero(sigma, sizeof(sigma));
    utils_secure_zero(z, sizeof(z));
    utils_secure_zero(sigma_even, sizeof(sigma_even));
    utils_secure_zero(sigma_odd, sizeof(sigma_odd));
    return SUCCESS;
}

// the decoder as it is found in the textbooks (same output, including when there are too many errors):
// stop if the syndromes are zero; otherwise find the roots of sigma by trying the positions one after the other
// (search of Chien), stop when deg(sigma) roots are found, and compute a value only for the errors.
// NOT CONSTANT TIME:
// - the early return tells whether the received word is a codeword (in HQC: whether v - u * y, which depends on
//   the secret key, contains an error after the Reed-Muller decoding);
// - the number of positions tried by the search tells where the last error is, the number of computed
//   values is the number of errors in the message, and the branch tells at which positions they are;
// - all the multiplications and inversions use the tables (secret addresses), and the decoder calls
//   hqc_reed_solomon_error_locator_not_constant_time.
uint8_t hqc_reed_solomon_decode_not_constant_time(uint8_t message[HQC_K], const uint8_t received[HQC_N1]) {
    uint8_t syndromes[2 * HQC_DELTA];
    uint8_t sigma[HQC_DELTA + 1];
    uint8_t z[HQC_DELTA + 1];
    uint8_t sigma_odd[HQC_DELTA + 1] = {0};
    uint8_t alpha_inverse = hqc_gf256_inverse_not_constant_time(HQC_GF256_ALPHA);
    uint8_t point = 1, numerator, denominator, is_codeword = 1;
    uint16_t degree = 0, number_of_roots = 0;

    for (uint16_t i = 0; i < HQC_K; ++i)
        message[i] = received[HQC_REED_SOLOMON_REDUNDANCY + i];

    hqc_reed_solomon_syndromes_not_constant_time(syndromes, received);
    for (uint16_t i = 0; i < 2 * HQC_DELTA; ++i) {
        if (syndromes[i] != 0) {
            is_codeword = 0;
            break;
        }
    }
    if (is_codeword)
        return SUCCESS;

    hqc_reed_solomon_error_locator_not_constant_time(sigma, syndromes);
    for (uint16_t i = 0; i <= HQC_DELTA; ++i) {
        if (sigma[i] != 0)
            degree = i;
    }

    z[0] = 1;
    for (uint16_t i = 0; i < HQC_DELTA; ++i) {
        z[i + 1] = syndromes[i] ^ sigma[i + 1];
        for (uint16_t j = 0; j < i; ++j)
            z[i + 1] ^= hqc_gf256_multiply_not_constant_time(sigma[j + 1], syndromes[i - 1 - j]);
    }
    for (uint16_t i = 1; i <= HQC_DELTA; i += 2)
        sigma_odd[i] = sigma[i];

    // the point of the position j of the codeword is alpha^(-j). A polynomial has at most deg(sigma) roots:
    // once they are found, the other positions cannot be errors
    for (uint16_t position = 0; position < HQC_N1 && number_of_roots < degree; ++position) {
        if (hqc_gf256_evaluate_not_constant_time(sigma, HQC_DELTA + 1, point) == 0) {
            ++number_of_roots;
            // the errors in the redundancy are not corrected, since it is not returned
            if (position >= HQC_REED_SOLOMON_REDUNDANCY) {
                numerator = hqc_gf256_evaluate_not_constant_time(z, HQC_DELTA + 1, point);
                denominator = hqc_gf256_evaluate_not_constant_time(sigma_odd, HQC_DELTA + 1, point);
                if (denominator != 0)
                    message[position - HQC_REED_SOLOMON_REDUNDANCY] ^= hqc_gf256_multiply_not_constant_time(
                            numerator, hqc_gf256_inverse_not_constant_time(denominator));
            }
        }
        point = hqc_gf256_multiply_not_constant_time(point, alpha_inverse);
    }
    return SUCCESS;
}

// Duplicated Reed-Muller code

// each byte of the message is encoded as a word of 128 bits of RM(1,7), stored as four words of 32 bits,
// and this word is repeated HQC_MULTIPLICITY times.
// The rows of the generator matrix are selected by masks made of the bits of the (secret) byte.
uint8_t hqc_reed_muller_encode(hqc_vector_t *codeword, const uint8_t message[HQC_N1]) {
    uint32_t word, bit5, bit6;
    uint64_t low, high;

    for (uint16_t i = 0; i < HQC_N1; ++i) {
        word = utils_mask_uint32_t((uint32_t) (message[i] >> 7u) & 0x1u);
        word ^= utils_mask_uint32_t((uint32_t) (message[i] >> 0u) & 0x1u) & 0x55555555u;
        word ^= utils_mask_uint32_t((uint32_t) (message[i] >> 1u) & 0x1u) & 0x33333333u;
        word ^= utils_mask_uint32_t((uint32_t) (message[i] >> 2u) & 0x1u) & 0x0F0F0F0Fu;
        word ^= utils_mask_uint32_t((uint32_t) (message[i] >> 3u) & 0x1u) & 0xFF00FF00u;
        word ^= utils_mask_uint32_t((uint32_t) (message[i] >> 4u) & 0x1u) & 0xFFFF0000u;
        bit5 = utils_mask_uint32_t((uint32_t) (message[i] >> 5u) & 0x1u);
        bit6 = utils_mask_uint32_t((uint32_t) (message[i] >> 6u) & 0x1u);
        // the four words of 32 bits are word, word ^ bit5, word ^ bit6, word ^ bit5 ^ bit6
        low = (uint64_t) word | ((uint64_t) (word ^ bit5) << 32u);
        high = (uint64_t) (word ^ bit6) | ((uint64_t) (word ^ bit5 ^ bit6) << 32u);
        for (uint16_t copy = 0; copy < HQC_MULTIPLICITY; ++copy) {
            codeword->words[2 * (HQC_MULTIPLICITY * i + copy)] = low;
            codeword->words[2 * (HQC_MULTIPLICITY * i + copy) + 1] = high;
        }
    }
    codeword->words[HQC_CODEWORD_WORD_SIZE] = 0;
    return SUCCESS;
}

// same encoding, written as "for each bit of the byte which is set, add the corresponding row of the matrix".
// NOT CONSTANT TIME: one branch per bit of each byte of the Reed-Solomon codeword, which encodes the secret
// message m: the taken branches (branch predictor) and the number of additions depend on these bits.
uint8_t hqc_reed_muller_encode_not_constant_time(hqc_vector_t *codeword, const uint8_t message[HQC_N1]) {
    // rows of the generator matrix for the bits 0 to 4 of the byte, restricted to the first 32 bits
    static const uint32_t rows[5] = {0x55555555u, 0x33333333u, 0x0F0F0F0Fu, 0xFF00FF00u, 0xFFFF0000u};
    uint32_t words[4];

    for (uint16_t i = 0; i < HQC_N1; ++i) {
        words[0] = 0;
        // the row of the bit 7 is the all-ones word
        if (message[i] & 0x80u)
            words[0] = 0xFFFFFFFFu;
        for (uint8_t bit = 0; bit < 5; ++bit) {
            if ((message[i] >> bit) & 0x1u)
                words[0] ^= rows[bit];
        }
        words[1] = words[2] = words[3] = words[0];
        // the row of the bit 5 is all-ones on the words 1 and 3, the row of the bit 6 on the words 2 and 3
        if (message[i] & 0x20u) {
            words[1] = ~words[1];
            words[3] = ~words[3];
        }
        if (message[i] & 0x40u) {
            words[2] = ~words[2];
            words[3] = ~words[3];
        }
        for (uint16_t copy = 0; copy < HQC_MULTIPLICITY; ++copy) {
            codeword->words[2 * (HQC_MULTIPLICITY * i + copy)] = (uint64_t) words[0] | ((uint64_t) words[1] << 32u);
            codeword->words[2 * (HQC_MULTIPLICITY * i + copy) + 1] = (uint64_t) words[2] | ((uint64_t) words[3] << 32u);
        }
    }
    codeword->words[HQC_CODEWORD_WORD_SIZE] = 0;
    return SUCCESS;
}

// Hadamard transform of the sum of the copies of the block of the given index (see hqc_reed_muller_decode).
// It is shared by the two decoders: a fixed sequence of additions and subtractions, at fixed addresses.
static void hqc_reed_muller_transform(int16_t transform[128], const hqc_vector_t *received, uint16_t block) {
    int16_t sums[128] = {0};
    int16_t *source = sums, *destination = transform, *swap;
    uint32_t word;

    // sum of the copies. The bits of each byte are read from the most significant one (specification)
    for (uint16_t copy = 0; copy < HQC_MULTIPLICITY; ++copy) {
        for (uint16_t part = 0; part < 4; ++part) {
            word = (uint32_t) (received->words[2 * (HQC_MULTIPLICITY * block + copy) + part / 2u] >> (32u * (part % 2u)));
            for (uint16_t bit = 0; bit < 32; ++bit)
                sums[32 * part + bit] = (int16_t) (sums[32 * part + bit] + (int16_t) ((word >> (bit ^ 7u)) & 0x1u));
        }
    }
    // 7 passes of sums and differences; the last one writes in transform
    for (uint8_t pass = 0; pass < 7; ++pass) {
        for (uint16_t j = 0; j < 64; ++j) {
            destination[j] = (int16_t) (source[2 * j] + source[2 * j + 1]);
            destination[j + 64] = (int16_t) (source[2 * j] - source[2 * j + 1]);
        }
        swap = source;
        source = destination;
        destination = swap;
    }
    // the bits were added as 0 and 1 instead of -1 and +1:
    // all the entries are halved, and the first one is too large by 64 * multiplicity
    transform[0] = (int16_t) (transform[0] - 64 * (int16_t) HQC_MULTIPLICITY);
    utils_secure_zero(sums, sizeof(sums));
}

// decoding of the duplicated Reed-Muller code. For each byte:
// - the copies of the received word are added, bit by bit, as integers;
// - the Hadamard transform of these 128 integers is computed: its entry c is the correlation of the
//   received word with the codeword of index c (and the opposite for the complement of this codeword);
// - the decoded byte is given by the position and the sign of the entry of largest absolute value.
// The received word is v - u * y, which depends on the secret key: the transform is a fixed sequence of
// additions and subtractions, and the search of the maximum scans the 128 entries and updates the
// current maximum by selection, without any comparison in a branch.
uint8_t hqc_reed_muller_decode(uint8_t message[HQC_N1], const hqc_vector_t *received) {
    int16_t transform[128];
    uint32_t value, sign_mask, absolute, peak_absolute, peak_value, peak_position, update_mask;

    for (uint16_t i = 0; i < HQC_N1; ++i) {
        hqc_reed_muller_transform(transform, received, i);

        // search of the peak, the first one in case of equality
        peak_absolute = 0;
        peak_value = 0;
        peak_position = 0;
        for (uint32_t j = 0; j < 128; ++j) {
            // value is the entry in two's complement on 32 bits; |entry| <= 64 * multiplicity
            value = (uint32_t) (int32_t) transform[j];
            sign_mask = 0u - (value >> 31u);
            absolute = (value ^ sign_mask) - sign_mask;
            // the three variables of the current maximum are replaced, or not, through the same mask
            update_mask = utils_mask_uint32_t((uint32_t) utils_is_less_than_uint32_t(peak_absolute, absolute));
            peak_value ^= update_mask & (peak_value ^ value);
            peak_position ^= update_mask & (peak_position ^ j);
            peak_absolute ^= update_mask & (peak_absolute ^ absolute);
        }
        // the most significant bit of the byte is set if the peak is positive: -peak is then negative
        message[i] = (uint8_t) (peak_position | (((0u - peak_value) >> 31u) << 7u));
    }

    utils_secure_zero(transform, sizeof(transform));
    return SUCCESS;
}

// same decoding, with the search of the maximum written as everybody writes it.
// NOT CONSTANT TIME: the comparisons "is this entry negative" and "is it larger than the current maximum" are
// branches on the entries of the transform, which are correlations of v - u * y (secret key) with the codewords:
// the pattern of taken branches, and the number of updates of the maximum, depend on the noise of each block.
uint8_t hqc_reed_muller_decode_not_constant_time(uint8_t message[HQC_N1], const hqc_vector_t *received) {
    int16_t transform[128];
    int16_t absolute, peak_absolute, peak_value;
    uint8_t peak_position;

    for (uint16_t i = 0; i < HQC_N1; ++i) {
        hqc_reed_muller_transform(transform, received, i);

        peak_absolute = 0;
        peak_value = 0;
        peak_position = 0;
        for (uint8_t j = 0; j < 128; ++j) {
            absolute = transform[j];
            if (absolute < 0)
                absolute = (int16_t) -absolute;
            if (absolute > peak_absolute) {
                peak_absolute = absolute;
                peak_value = transform[j];
                peak_position = j;
            }
        }
        if (peak_value > 0)
            peak_position |= 0x80u;
        message[i] = peak_position;
    }
    return SUCCESS;
}

// Concatenated code

uint8_t hqc_code_encode(hqc_vector_t *codeword, const uint8_t message[HQC_K]) {
    uint8_t reed_solomon_codeword[HQC_N1];

    hqc_reed_solomon_encode(reed_solomon_codeword, message);
    hqc_reed_muller_encode(codeword, reed_solomon_codeword);

    utils_secure_zero(reed_solomon_codeword, sizeof(reed_solomon_codeword));
    return SUCCESS;
}

uint8_t hqc_code_decode(uint8_t message[HQC_K], const hqc_vector_t *received) {
    uint8_t reed_solomon_received[HQC_N1];

    hqc_reed_muller_decode(reed_solomon_received, received);
    hqc_reed_solomon_decode(message, reed_solomon_received);

    utils_secure_zero(reed_solomon_received, sizeof(reed_solomon_received));
    return SUCCESS;
}

// NOT CONSTANT TIME: same compositions, calling the variable-time encoders and decoders (see their comments).
uint8_t hqc_code_encode_not_constant_time(hqc_vector_t *codeword, const uint8_t message[HQC_K]) {
    uint8_t reed_solomon_codeword[HQC_N1];

    hqc_reed_solomon_encode_not_constant_time(reed_solomon_codeword, message);
    hqc_reed_muller_encode_not_constant_time(codeword, reed_solomon_codeword);
    return SUCCESS;
}

uint8_t hqc_code_decode_not_constant_time(uint8_t message[HQC_K], const hqc_vector_t *received) {
    uint8_t reed_solomon_received[HQC_N1];

    hqc_reed_muller_decode_not_constant_time(reed_solomon_received, received);
    hqc_reed_solomon_decode_not_constant_time(message, reed_solomon_received);
    return SUCCESS;
}

// Hash functions and extendable output function

// domain separation bytes, appended to the input of the hash functions
#define HQC_DOMAIN_G 0u
#define HQC_DOMAIN_H 1u
#define HQC_DOMAIN_I 2u
#define HQC_DOMAIN_J 3u

// the state of a sponge function contains secret data
static void hqc_clear_context(sha3_context_t *context) {
    utils_secure_zero(context, sizeof(sha3_context_t));
}

// start SHAKE256(seed) or, if use_domain != 0, SHAKE256(seed || domain)
static void hqc_xof_init(sha3_context_t *xof, const uint8_t seed[HQC_SEED_BYTE_SIZE], uint8_t use_domain, uint8_t domain) {
    sha3_init(xof, SHA3_SHAKE256_RATE);
    sha3_absorb(xof, seed, HQC_SEED_BYTE_SIZE);
    // use_domain is a constant of the caller, not a secret
    if (use_domain)
        sha3_absorb(xof, &domain, 1);
    sha3_finalize(xof, SHA3_DOMAIN_SHAKE);
}

// (K, theta) = G(H(ek) || m || salt) = SHA3-512(H(ek) || m || salt || 0)
static void hqc_hash_g(uint8_t output[64], const uint8_t public_key_hash[HQC_SEED_BYTE_SIZE],
                       const uint8_t message[HQC_K], const uint8_t salt[HQC_SALT_BYTE_SIZE]) {
    sha3_context_t context;
    const uint8_t domain = HQC_DOMAIN_G;

    sha3_init(&context, SHA3_512_RATE);
    sha3_absorb(&context, public_key_hash, HQC_SEED_BYTE_SIZE);
    sha3_absorb(&context, message, HQC_K);
    sha3_absorb(&context, salt, HQC_SALT_BYTE_SIZE);
    sha3_absorb(&context, &domain, 1);
    sha3_finalize(&context, SHA3_DOMAIN_SHA3);
    sha3_squeeze(&context, output, 64);
    hqc_clear_context(&context);
}

// H(ek) = SHA3-256(ek || 1)
static void hqc_hash_h(uint8_t output[HQC_SEED_BYTE_SIZE], const uint8_t public_key[HQC_PUBLIC_KEY_BYTE_SIZE]) {
    sha3_context_t context;
    const uint8_t domain = HQC_DOMAIN_H;

    sha3_init(&context, SHA3_256_RATE);
    sha3_absorb(&context, public_key, HQC_PUBLIC_KEY_BYTE_SIZE);
    sha3_absorb(&context, &domain, 1);
    sha3_finalize(&context, SHA3_DOMAIN_SHA3);
    sha3_squeeze(&context, output, HQC_SEED_BYTE_SIZE);
    hqc_clear_context(&context);
}

// (seed_dk, seed_ek) = I(seed) = SHA3-512(seed || 2)
static void hqc_hash_i(uint8_t output[64], const uint8_t seed[HQC_SEED_BYTE_SIZE]) {
    sha3_context_t context;
    const uint8_t domain = HQC_DOMAIN_I;

    sha3_init(&context, SHA3_512_RATE);
    sha3_absorb(&context, seed, HQC_SEED_BYTE_SIZE);
    sha3_absorb(&context, &domain, 1);
    sha3_finalize(&context, SHA3_DOMAIN_SHA3);
    sha3_squeeze(&context, output, 64);
    hqc_clear_context(&context);
}

// rejection key: J(H(ek) || sigma || c) = SHA3-256(H(ek) || sigma || c || 3)
static void hqc_hash_j(uint8_t output[HQC_SHARED_SECRET_BYTE_SIZE], const uint8_t public_key_hash[HQC_SEED_BYTE_SIZE],
                       const uint8_t sigma[HQC_K], const uint8_t ciphertext[HQC_CIPHERTEXT_BYTE_SIZE]) {
    sha3_context_t context;
    const uint8_t domain = HQC_DOMAIN_J;

    sha3_init(&context, SHA3_256_RATE);
    sha3_absorb(&context, public_key_hash, HQC_SEED_BYTE_SIZE);
    sha3_absorb(&context, sigma, HQC_K);
    sha3_absorb(&context, ciphertext, HQC_CIPHERTEXT_BYTE_SIZE);
    sha3_absorb(&context, &domain, 1);
    sha3_finalize(&context, SHA3_DOMAIN_SHA3);
    sha3_squeeze(&context, output, HQC_SHARED_SECRET_BYTE_SIZE);
    hqc_clear_context(&context);
}

// Public key encryption
//
// The key generation, the encryption and the decryption exist in two versions, which only differ by the
// functions they call on the secret data. To avoid writing each of them twice, the static functions below take
// a parameter constant_time: it is a choice of the caller, not a secret, and branching on it leaks nothing.

static void hqc_multiply(hqc_vector_t *c, const hqc_vector_t *a, const hqc_vector_t *b, uint8_t constant_time) {
    if (constant_time)
        hqc_vector_multiply(c, a, b);
    else
        hqc_vector_multiply_not_constant_time(c, a, b);
}

static void hqc_sample(hqc_vector_t *a, sha3_context_t *xof, uint16_t weight, uint8_t constant_time) {
    if (constant_time)
        hqc_sample_fixed_weight(a, xof, weight);
    else
        hqc_sample_fixed_weight_not_constant_time(a, xof, weight);
}

static void hqc_sample_with_rejection(hqc_vector_t *a, sha3_context_t *xof, uint16_t weight, uint8_t constant_time) {
    if (constant_time)
        hqc_sample_fixed_weight_with_rejection(a, xof, weight);
    else
        hqc_sample_fixed_weight_with_rejection_not_constant_time(a, xof, weight);
}

// h is a uniform vector of n bits, expanded from the public seed of the encryption key
static void hqc_expand_h(hqc_vector_t *h, const uint8_t seed[HQC_SEED_BYTE_SIZE]) {
    sha3_context_t xof;
    uint8_t bytes[HQC_VECTOR_BYTE_SIZE];

    hqc_xof_init(&xof, seed, 0, 0);
    sha3_squeeze(&xof, bytes, HQC_VECTOR_BYTE_SIZE);
    hqc_vector_from_bytes(h, bytes, HQC_N);
}

// the secret vector y is the first vector sampled from the seed of the decryption key (x is the second one)
static void hqc_expand_secret_key(hqc_vector_t *y, hqc_vector_t *x, const uint8_t seed[HQC_SEED_BYTE_SIZE],
                                  uint8_t constant_time) {
    sha3_context_t xof;

    hqc_xof_init(&xof, seed, 0, 0);
    hqc_sample_with_rejection(y, &xof, HQC_OMEGA, constant_time);
    // x is only needed by the key generation; this choice only depends on the caller
    if (x != 0)
        hqc_sample_with_rejection(x, &xof, HQC_OMEGA, constant_time);
    hqc_clear_context(&xof);
}

// (seed_dk, seed_ek) = I(seed), encryption key = (seed_ek, s = x + h * y), decryption key = seed_dk
static void hqc_pke_keygen_internal(uint8_t encryption_key[HQC_PUBLIC_KEY_BYTE_SIZE],
                                    uint8_t decryption_key[HQC_SEED_BYTE_SIZE],
                                    const uint8_t seed[HQC_SEED_BYTE_SIZE], uint8_t constant_time) {
    uint8_t seeds[2 * HQC_SEED_BYTE_SIZE];
    hqc_vector_t x, y, h, s;

    hqc_hash_i(seeds, seed);
    hqc_expand_secret_key(&y, &x, seeds, constant_time);
    hqc_expand_h(&h, seeds + HQC_SEED_BYTE_SIZE);

    // s = x + h * y: y is secret and sparse
    hqc_multiply(&s, &y, &h, constant_time);
    hqc_vector_add(&s, &s, &x);

    for (uint16_t i = 0; i < HQC_SEED_BYTE_SIZE; ++i) {
        encryption_key[i] = seeds[HQC_SEED_BYTE_SIZE + i];
        decryption_key[i] = seeds[i];
    }
    hqc_vector_to_bytes(encryption_key + HQC_SEED_BYTE_SIZE, &s, HQC_VECTOR_BYTE_SIZE);

    utils_secure_zero(seeds, sizeof(seeds));
    utils_secure_zero(&x, sizeof(x));
    utils_secure_zero(&y, sizeof(y));
}

// u = r1 + h * r2 and v = encode(message) + truncate(s * r2 + e).
// (r2, e, r1) are sampled, in this order, from SHAKE256(theta), by the sampler without rejection.
// v has HQC_N1N2 bits: its last word is zero.
static void hqc_pke_encrypt_internal(hqc_vector_t *u, hqc_vector_t *v,
                                     const uint8_t encryption_key[HQC_PUBLIC_KEY_BYTE_SIZE],
                                     const uint8_t message[HQC_K],
                                     const uint8_t theta[HQC_SEED_BYTE_SIZE], uint8_t constant_time) {
    sha3_context_t xof;
    hqc_vector_t h, s, r1, r2, e, tmp;

    hqc_expand_h(&h, encryption_key);
    // the unused bits of the last byte of s are ignored
    hqc_vector_from_bytes(&s, encryption_key + HQC_SEED_BYTE_SIZE, HQC_N);

    hqc_xof_init(&xof, theta, 0, 0);
    hqc_sample(&r2, &xof, HQC_OMEGA_R, constant_time);
    hqc_sample(&e, &xof, HQC_OMEGA_E, constant_time);
    hqc_sample(&r1, &xof, HQC_OMEGA_R, constant_time);

    // r2 is secret and sparse
    hqc_multiply(u, &r2, &h, constant_time);
    hqc_vector_add(u, u, &r1);

    hqc_multiply(&tmp, &r2, &s, constant_time);
    hqc_vector_add(&tmp, &tmp, &e);
    // truncation to the length of the code
    tmp.words[HQC_CODEWORD_WORD_SIZE] = 0;
    if (constant_time)
        hqc_code_encode(v, message);
    else
        hqc_code_encode_not_constant_time(v, message);
    hqc_vector_add(v, v, &tmp);

    hqc_clear_context(&xof);
    utils_secure_zero(&r1, sizeof(r1));
    utils_secure_zero(&r2, sizeof(r2));
    utils_secure_zero(&e, sizeof(e));
    utils_secure_zero(&tmp, sizeof(tmp));
}

// message = decode(v - truncate(u * y)).
// v - u * y = encode(message) + x * r2 - r1 * y + e: a codeword plus an error of small weight.
// The decoder always returns a message; if there are too many errors it is a wrong one,
// which is detected by the re-encryption in the decapsulation.
static void hqc_pke_decrypt_internal(uint8_t message[HQC_K],
                                     const uint8_t decryption_key[HQC_SEED_BYTE_SIZE],
                                     const hqc_vector_t *u, const hqc_vector_t *v, uint8_t constant_time) {
    hqc_vector_t y, tmp;

    hqc_expand_secret_key(&y, 0, decryption_key, constant_time);
    hqc_multiply(&tmp, &y, u, constant_time);
    tmp.words[HQC_CODEWORD_WORD_SIZE] = 0;
    hqc_vector_add(&tmp, &tmp, v);
    tmp.words[HQC_CODEWORD_WORD_SIZE] = 0;
    if (constant_time)
        hqc_code_decode(message, &tmp);
    else
        hqc_code_decode_not_constant_time(message, &tmp);

    utils_secure_zero(&y, sizeof(y));
    utils_secure_zero(&tmp, sizeof(tmp));
}

// Constant-time versions: the secret vectors are sampled without using their positions as addresses, the
// multiplications treat the sparse secret operand as a dense one, and the code is encoded and decoded with masks.

uint8_t hqc_pke_keygen(uint8_t encryption_key[HQC_PUBLIC_KEY_BYTE_SIZE],
                       uint8_t decryption_key[HQC_SEED_BYTE_SIZE],
                       const uint8_t seed[HQC_SEED_BYTE_SIZE]) {
    hqc_pke_keygen_internal(encryption_key, decryption_key, seed, TRUE);
    return SUCCESS;
}

uint8_t hqc_pke_encrypt(hqc_vector_t *u, hqc_vector_t *v,
                        const uint8_t encryption_key[HQC_PUBLIC_KEY_BYTE_SIZE],
                        const uint8_t message[HQC_K],
                        const uint8_t theta[HQC_SEED_BYTE_SIZE]) {
    hqc_pke_encrypt_internal(u, v, encryption_key, message, theta, TRUE);
    return SUCCESS;
}

uint8_t hqc_pke_decrypt(uint8_t message[HQC_K],
                        const uint8_t decryption_key[HQC_SEED_BYTE_SIZE],
                        const hqc_vector_t *u, const hqc_vector_t *v) {
    hqc_pke_decrypt_internal(message, decryption_key, u, v, TRUE);
    return SUCCESS;
}

// NOT CONSTANT TIME: same key generation, with hqc_sample_fixed_weight_with_rejection_not_constant_time for x
// and y and hqc_vector_multiply_not_constant_time for h * y: the positions of the nonzero coefficients of the
// secret key are used as memory addresses and shift amounts.
uint8_t hqc_pke_keygen_not_constant_time(uint8_t encryption_key[HQC_PUBLIC_KEY_BYTE_SIZE],
                                         uint8_t decryption_key[HQC_SEED_BYTE_SIZE],
                                         const uint8_t seed[HQC_SEED_BYTE_SIZE]) {
    hqc_pke_keygen_internal(encryption_key, decryption_key, seed, FALSE);
    return SUCCESS;
}

// NOT CONSTANT TIME: same encryption, with the variable-time sampler, multiplication and encoder: the positions
// of r1, r2 and e are used as addresses and shift amounts, and the encoder branches on the bits of the
// message and reads tables at addresses that depend on it.
uint8_t hqc_pke_encrypt_not_constant_time(hqc_vector_t *u, hqc_vector_t *v,
                                          const uint8_t encryption_key[HQC_PUBLIC_KEY_BYTE_SIZE],
                                          const uint8_t message[HQC_K],
                                          const uint8_t theta[HQC_SEED_BYTE_SIZE]) {
    hqc_pke_encrypt_internal(u, v, encryption_key, message, theta, FALSE);
    return SUCCESS;
}

// NOT CONSTANT TIME: same decryption, with the variable-time sampler and multiplication (positions of y used
// as addresses and shift amounts) and the variable-time decoders, whose duration depends on the number and on
// the positions of the errors in v - u * y, which is how the first timing attacks on HQC recovered y.
uint8_t hqc_pke_decrypt_not_constant_time(uint8_t message[HQC_K],
                                          const uint8_t decryption_key[HQC_SEED_BYTE_SIZE],
                                          const hqc_vector_t *u, const hqc_vector_t *v) {
    hqc_pke_decrypt_internal(message, decryption_key, u, v, FALSE);
    return SUCCESS;
}

// Key encapsulation mechanism

// seed_pke = first 32 bytes of SHAKE256(seed || k), then key generation of the encryption scheme.
// The secret key is the seed: the decapsulation derives everything again.
static void hqc_kem_keygen_internal(uint8_t public_key[HQC_PUBLIC_KEY_BYTE_SIZE],
                                    uint8_t secret_key[HQC_SECRET_KEY_BYTE_SIZE],
                                    const uint8_t seed[HQC_SEED_BYTE_SIZE], uint8_t constant_time) {
    sha3_context_t xof;
    uint8_t seed_pke[HQC_SEED_BYTE_SIZE];
    uint8_t decryption_key[HQC_SEED_BYTE_SIZE];

    hqc_xof_init(&xof, seed, 1, (uint8_t) HQC_K);
    sha3_squeeze(&xof, seed_pke, HQC_SEED_BYTE_SIZE);
    hqc_pke_keygen_internal(public_key, decryption_key, seed_pke, constant_time);
    for (uint16_t i = 0; i < HQC_SEED_BYTE_SIZE; ++i)
        secret_key[i] = seed[i];

    hqc_clear_context(&xof);
    utils_secure_zero(seed_pke, sizeof(seed_pke));
    utils_secure_zero(decryption_key, sizeof(decryption_key));
}

uint8_t hqc_kem_keygen(uint8_t public_key[HQC_PUBLIC_KEY_BYTE_SIZE],
                       uint8_t secret_key[HQC_SECRET_KEY_BYTE_SIZE],
                       const uint8_t seed[HQC_SEED_BYTE_SIZE]) {
    hqc_kem_keygen_internal(public_key, secret_key, seed, TRUE);
    return SUCCESS;
}

// NOT CONSTANT TIME: same flow, calling hqc_pke_keygen_not_constant_time
// (positions of the secret vectors x and y used as addresses and shift amounts).
uint8_t hqc_kem_keygen_not_constant_time(uint8_t public_key[HQC_PUBLIC_KEY_BYTE_SIZE],
                                         uint8_t secret_key[HQC_SECRET_KEY_BYTE_SIZE],
                                         const uint8_t seed[HQC_SEED_BYTE_SIZE]) {
    hqc_kem_keygen_internal(public_key, secret_key, seed, FALSE);
    return SUCCESS;
}

static void hqc_ciphertext_to_bytes(uint8_t ciphertext[HQC_CIPHERTEXT_BYTE_SIZE], const hqc_vector_t *u,
                                    const hqc_vector_t *v, const uint8_t salt[HQC_SALT_BYTE_SIZE]) {
    hqc_vector_to_bytes(ciphertext, u, HQC_VECTOR_BYTE_SIZE);
    hqc_vector_to_bytes(ciphertext + HQC_VECTOR_BYTE_SIZE, v, HQC_CODEWORD_BYTE_SIZE);
    for (uint16_t i = 0; i < HQC_SALT_BYTE_SIZE; ++i)
        ciphertext[HQC_VECTOR_BYTE_SIZE + HQC_CODEWORD_BYTE_SIZE + i] = salt[i];
}

// (K, theta) = G(H(ek) || m || salt), ciphertext = (encryption of m with the randomness theta, salt)
static void hqc_kem_encapsulate_internal(uint8_t shared_secret[HQC_SHARED_SECRET_BYTE_SIZE],
                                         uint8_t ciphertext[HQC_CIPHERTEXT_BYTE_SIZE],
                                         const uint8_t public_key[HQC_PUBLIC_KEY_BYTE_SIZE],
                                         const uint8_t message[HQC_K],
                                         const uint8_t salt[HQC_SALT_BYTE_SIZE], uint8_t constant_time) {
    uint8_t public_key_hash[HQC_SEED_BYTE_SIZE];
    uint8_t key_and_theta[HQC_SHARED_SECRET_BYTE_SIZE + HQC_SEED_BYTE_SIZE];
    hqc_vector_t u, v;

    hqc_hash_h(public_key_hash, public_key);
    hqc_hash_g(key_and_theta, public_key_hash, message, salt);
    hqc_pke_encrypt_internal(&u, &v, public_key, message, key_and_theta + HQC_SHARED_SECRET_BYTE_SIZE, constant_time);
    hqc_ciphertext_to_bytes(ciphertext, &u, &v, salt);
    for (uint16_t i = 0; i < HQC_SHARED_SECRET_BYTE_SIZE; ++i)
        shared_secret[i] = key_and_theta[i];

    utils_secure_zero(key_and_theta, sizeof(key_and_theta));
}

uint8_t hqc_kem_encapsulate(uint8_t shared_secret[HQC_SHARED_SECRET_BYTE_SIZE],
                            uint8_t ciphertext[HQC_CIPHERTEXT_BYTE_SIZE],
                            const uint8_t public_key[HQC_PUBLIC_KEY_BYTE_SIZE],
                            const uint8_t message[HQC_K],
                            const uint8_t salt[HQC_SALT_BYTE_SIZE]) {
    hqc_kem_encapsulate_internal(shared_secret, ciphertext, public_key, message, salt, TRUE);
    return SUCCESS;
}

// NOT CONSTANT TIME: same flow, calling hqc_pke_encrypt_not_constant_time
// (positions of r1, r2 and e used as addresses and shift amounts, branches and tables on the message).
uint8_t hqc_kem_encapsulate_not_constant_time(uint8_t shared_secret[HQC_SHARED_SECRET_BYTE_SIZE],
                                              uint8_t ciphertext[HQC_CIPHERTEXT_BYTE_SIZE],
                                              const uint8_t public_key[HQC_PUBLIC_KEY_BYTE_SIZE],
                                              const uint8_t message[HQC_K],
                                              const uint8_t salt[HQC_SALT_BYTE_SIZE]) {
    hqc_kem_encapsulate_internal(shared_secret, ciphertext, public_key, message, salt, FALSE);
    return SUCCESS;
}

// First part of the decapsulation, common to the two versions:
// - derive the keys of the encryption scheme and the rejection value sigma from the secret seed;
// - decrypt the ciphertext into m', compute (K', theta') = G(H(ek) || m' || salt),
//   and encrypt m' again with the randomness theta'.
static void hqc_kem_reencrypt(uint8_t key_and_theta[HQC_SHARED_SECRET_BYTE_SIZE + HQC_SEED_BYTE_SIZE],
                              uint8_t reencrypted_ciphertext[HQC_CIPHERTEXT_BYTE_SIZE],
                              uint8_t public_key_hash[HQC_SEED_BYTE_SIZE],
                              uint8_t sigma[HQC_K],
                              const uint8_t secret_key[HQC_SECRET_KEY_BYTE_SIZE],
                              const uint8_t ciphertext[HQC_CIPHERTEXT_BYTE_SIZE], uint8_t constant_time) {
    sha3_context_t xof;
    uint8_t seed_pke[HQC_SEED_BYTE_SIZE];
    uint8_t public_key[HQC_PUBLIC_KEY_BYTE_SIZE];
    uint8_t decryption_key[HQC_SEED_BYTE_SIZE];
    uint8_t message[HQC_K];
    const uint8_t *salt = ciphertext + HQC_VECTOR_BYTE_SIZE + HQC_CODEWORD_BYTE_SIZE;
    hqc_vector_t u, v;

    hqc_xof_init(&xof, secret_key, 1, (uint8_t) HQC_K);
    sha3_squeeze(&xof, seed_pke, HQC_SEED_BYTE_SIZE);
    sha3_squeeze(&xof, sigma, HQC_K);
    hqc_pke_keygen_internal(public_key, decryption_key, seed_pke, constant_time);

    // the unused bits of the last byte of u are ignored here: if they are not zero,
    // the comparison of the ciphertexts fails and the ciphertext is rejected
    hqc_vector_from_bytes(&u, ciphertext, HQC_N);
    hqc_vector_from_bytes(&v, ciphertext + HQC_VECTOR_BYTE_SIZE, HQC_N1N2);
    hqc_pke_decrypt_internal(message, decryption_key, &u, &v, constant_time);

    hqc_hash_h(public_key_hash, public_key);
    hqc_hash_g(key_and_theta, public_key_hash, message, salt);
    hqc_pke_encrypt_internal(&u, &v, public_key, message, key_and_theta + HQC_SHARED_SECRET_BYTE_SIZE, constant_time);
    hqc_ciphertext_to_bytes(reencrypted_ciphertext, &u, &v, salt);

    hqc_clear_context(&xof);
    utils_secure_zero(seed_pke, sizeof(seed_pke));
    utils_secure_zero(decryption_key, sizeof(decryption_key));
    utils_secure_zero(message, sizeof(message));
    utils_secure_zero(&u, sizeof(u));
    utils_secure_zero(&v, sizeof(v));
}

// Decapsulation, with implicit rejection: if the re-encryption of the decrypted message is the received
// ciphertext, the shared secret is K' = G(H(ek) || m' || salt); otherwise it is J(H(ek) || sigma || ciphertext),
// which looks random to whoever does not know sigma.
// Nothing tells the caller, or an observer of the execution time, which of the two cases happened:
// both keys are always computed, the ciphertexts are compared in full, and the selection is done by a mask.
uint8_t hqc_kem_decapsulate(uint8_t shared_secret[HQC_SHARED_SECRET_BYTE_SIZE],
                            const uint8_t secret_key[HQC_SECRET_KEY_BYTE_SIZE],
                            const uint8_t ciphertext[HQC_CIPHERTEXT_BYTE_SIZE]) {
    uint8_t key_and_theta[HQC_SHARED_SECRET_BYTE_SIZE + HQC_SEED_BYTE_SIZE];
    uint8_t reencrypted_ciphertext[HQC_CIPHERTEXT_BYTE_SIZE];
    uint8_t public_key_hash[HQC_SEED_BYTE_SIZE];
    uint8_t sigma[HQC_K];
    uint8_t rejection_key[HQC_SHARED_SECRET_BYTE_SIZE];
    uint8_t are_different;

    hqc_kem_reencrypt(key_and_theta, reencrypted_ciphertext, public_key_hash, sigma, secret_key, ciphertext, TRUE);
    hqc_hash_j(rejection_key, public_key_hash, sigma, ciphertext);

    // constant_time_memcmp returns the OR of the differences of all the bytes
    are_different = (uint8_t) constant_time_memcmp(ciphertext, reencrypted_ciphertext, HQC_CIPHERTEXT_BYTE_SIZE);
    for (uint16_t i = 0; i < HQC_SHARED_SECRET_BYTE_SIZE; ++i)
        shared_secret[i] = key_and_theta[i];
    utils_conditional_copy(shared_secret, rejection_key, HQC_SHARED_SECRET_BYTE_SIZE, are_different);

    utils_secure_zero(sigma, sizeof(sigma));
    utils_secure_zero(key_and_theta, sizeof(key_and_theta));
    utils_secure_zero(rejection_key, sizeof(rejection_key));
    utils_secure_zero(reencrypted_ciphertext, sizeof(reencrypted_ciphertext));
    return SUCCESS;
}

// same decapsulation (same shared secret for every ciphertext, valid or not), written in the natural way:
// "compare the two ciphertexts; if they are equal return K', else compute and return the rejection key".
// NOT CONSTANT TIME:
// - memcmp stops at the first byte that differs: its duration tells how many leading bytes of the re-encrypted
//   ciphertext are equal to the received ones (for a slightly modified ciphertext, where the modification is);
// - the branch, and the hash J which is only computed in one case, tell whether the ciphertext was accepted,
//   which is exactly what the implicit rejection is meant to hide (it gives a decryption failure oracle);
// - the first part calls the variable-time sampler, multiplication and decoders (see their comments).
uint8_t hqc_kem_decapsulate_not_constant_time(uint8_t shared_secret[HQC_SHARED_SECRET_BYTE_SIZE],
                                              const uint8_t secret_key[HQC_SECRET_KEY_BYTE_SIZE],
                                              const uint8_t ciphertext[HQC_CIPHERTEXT_BYTE_SIZE]) {
    uint8_t key_and_theta[HQC_SHARED_SECRET_BYTE_SIZE + HQC_SEED_BYTE_SIZE];
    uint8_t reencrypted_ciphertext[HQC_CIPHERTEXT_BYTE_SIZE];
    uint8_t public_key_hash[HQC_SEED_BYTE_SIZE];
    uint8_t sigma[HQC_K];

    hqc_kem_reencrypt(key_and_theta, reencrypted_ciphertext, public_key_hash, sigma, secret_key, ciphertext, FALSE);

    if (memcmp(ciphertext, reencrypted_ciphertext, HQC_CIPHERTEXT_BYTE_SIZE) == 0)
        memcpy(shared_secret, key_and_theta, HQC_SHARED_SECRET_BYTE_SIZE);
    else
        hqc_hash_j(shared_secret, public_key_hash, sigma, ciphertext);
    return SUCCESS;
}
