#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../../main/constants.h"
#include "../../src/utils/utils.h"
#include "test_bike.h"

#define R BIKE_BLOCK_BIT_SIZE
#define D BIKE_BLOCK_WEIGHT
#define T BIKE_ERROR_WEIGHT

// Known-answer tests.
// Source: file tests/kats/BIKE_L1.kat of https://github.com/awslabs/bike-kem (commit f150a1c, round-4 BIKE,
// specification version 5.1, level 1), entries count = 0 and count = 1,
// https://raw.githubusercontent.com/awslabs/bike-kem/master/tests/kats/BIKE_L1.kat
// The file gives, for each entry, the seed of the NIST AES-256 CTR DRBG and the values pk, sk, ct, ss.
// The key generation draws 64 bytes from the DRBG (seed of (h0, h1), then sigma) and the encapsulation
// draws 64 more (the first 32 are the message m). These bytes are not in the file: they were recomputed
// from the seed of each entry with an independent implementation of the DRBG, and are given below.
// pk (1541 bytes), sk (5223 bytes) and ct (1573 bytes) are replaced by their SHA3-256 digests.

// count = 0, seed = 061550234D158C5EC95595FE04EF7A25767F2E24CC2BC479D09D86DC9ABCFDE7056A8C266F9EF97ED08541DBD2E1FFA1
static const uint8_t kat0_keygen_seed[32] = {
        0x7c, 0x99, 0x35, 0xa0, 0xb0, 0x76, 0x94, 0xaa, 0x0c, 0x6d, 0x10, 0xe4, 0xdb, 0x6b, 0x1a, 0xdd,
        0x2f, 0xd8, 0x1a, 0x25, 0xcc, 0xb1, 0x48, 0x03, 0x2d, 0xcd, 0x73, 0x99, 0x36, 0x73, 0x7f, 0x2d
};
static const uint8_t kat0_sigma[32] = {
        0xb5, 0x05, 0xd7, 0xcf, 0xad, 0x1b, 0x49, 0x74, 0x99, 0x32, 0x3c, 0x86, 0x86, 0x32, 0x5e, 0x47,
        0x92, 0xf2, 0x67, 0xaa, 0xfa, 0x3f, 0x87, 0xca, 0x60, 0xd0, 0x1c, 0xb5, 0x4f, 0x29, 0x20, 0x2a
};
static const uint8_t kat0_message[32] = {
        0xeb, 0x4a, 0x7c, 0x66, 0xef, 0x4e, 0xba, 0x2d, 0xdb, 0x38, 0xc8, 0x8d, 0x8b, 0xc7, 0x06, 0xb1,
        0xd6, 0x39, 0x00, 0x21, 0x98, 0x17, 0x2a, 0x7b, 0x19, 0x42, 0xec, 0xa8, 0xf6, 0xc0, 0x01, 0xba
};
static const uint8_t kat0_pk_digest[32] = {
        0xa5, 0x74, 0x90, 0x38, 0xff, 0x7c, 0x47, 0x37, 0xb8, 0xb0, 0xe1, 0xf7, 0xe5, 0x1b, 0xcb, 0xec,
        0x2c, 0x12, 0xd9, 0x2e, 0x7a, 0x30, 0x1c, 0x88, 0x69, 0x84, 0x4a, 0x09, 0x1d, 0x65, 0x2b, 0x84
};
static const uint8_t kat0_sk_digest[32] = {
        0xb5, 0xf4, 0x58, 0x31, 0x6a, 0xb1, 0x9e, 0x70, 0x58, 0x2e, 0x04, 0x8a, 0x95, 0xde, 0x04, 0x21,
        0x5a, 0xbf, 0x2f, 0xb2, 0x30, 0xcc, 0x46, 0xfe, 0xd7, 0xcd, 0xdd, 0xb4, 0x9f, 0x4a, 0xbb, 0x98
};
static const uint8_t kat0_ct_digest[32] = {
        0xdb, 0x1b, 0x77, 0xe2, 0x9f, 0x5a, 0x5a, 0x9c, 0x9a, 0x94, 0xb3, 0xfa, 0xab, 0x55, 0xcd, 0xc9,
        0x1d, 0xd2, 0x34, 0x2a, 0xde, 0xbb, 0x78, 0x4c, 0xa9, 0x8b, 0x03, 0x54, 0x8f, 0x33, 0x10, 0x0f
};
static const uint8_t kat0_shared_secret[32] = {
        0xc7, 0x48, 0xcc, 0x21, 0x21, 0x53, 0x2e, 0xfe, 0xeb, 0xa4, 0x7f, 0x44, 0x6e, 0x83, 0x93, 0xb7,
        0x20, 0x24, 0x00, 0x46, 0x3b, 0xeb, 0xde, 0x6e, 0x45, 0x88, 0x2a, 0xca, 0xb8, 0xdd, 0xee, 0xc6
};

// count = 1, seed = D81C4D8D734FCBFBEADE3D3F8A039FAA2A2C9957E835AD55B22E75BF57BB556AC81ADDE6AEEB4A5A875C3BFCADFA958F
static const uint8_t kat1_keygen_seed[32] = {
        0xd6, 0x0b, 0x93, 0x49, 0x2a, 0x1d, 0x8c, 0x1c, 0x7b, 0xa6, 0xfc, 0x0b, 0x73, 0x31, 0x37, 0xf3,
        0x40, 0x6c, 0xee, 0x81, 0x10, 0xa9, 0x3f, 0x17, 0x0e, 0x7a, 0x78, 0x65, 0x8a, 0xf3, 0x26, 0xd9
};
static const uint8_t kat1_sigma[32] = {
        0x58, 0x85, 0x22, 0xd3, 0x26, 0xe7, 0xf1, 0x05, 0xf1, 0x1c, 0x4e, 0x8d, 0x97, 0xe1, 0x19, 0xe1,
        0x93, 0xaf, 0x42, 0xdc, 0x28, 0x40, 0x9f, 0x4f, 0x75, 0x72, 0xad, 0xa5, 0x38, 0xb5, 0x2c, 0x1f
};
static const uint8_t kat1_message[32] = {
        0x46, 0x40, 0x10, 0x15, 0x60, 0x3c, 0x5e, 0x21, 0x74, 0xcb, 0x94, 0xac, 0x74, 0x2e, 0x83, 0x6b,
        0x51, 0x6e, 0x2d, 0x57, 0x0f, 0x15, 0xde, 0x0b, 0x9d, 0x02, 0x04, 0xd7, 0x9a, 0xc6, 0x4b, 0xa3
};
static const uint8_t kat1_pk_digest[32] = {
        0xd3, 0x1d, 0x84, 0x07, 0x0e, 0x89, 0x09, 0xbd, 0xb4, 0xa7, 0xda, 0xb3, 0x69, 0x57, 0x12, 0xc8,
        0x0b, 0xb7, 0x97, 0x3d, 0x3c, 0xd1, 0xb4, 0xb3, 0xef, 0x4d, 0xe5, 0xe6, 0xa9, 0xef, 0x82, 0x4a
};
static const uint8_t kat1_sk_digest[32] = {
        0x6e, 0x63, 0x02, 0xf9, 0xb6, 0x98, 0x1d, 0xc3, 0x70, 0xa6, 0x5b, 0x2a, 0xd2, 0x2e, 0xd5, 0xae,
        0x3a, 0x40, 0x28, 0x7b, 0xb7, 0x1b, 0xc9, 0xac, 0x5d, 0x24, 0x91, 0x15, 0x55, 0xd4, 0x45, 0x5a
};
static const uint8_t kat1_ct_digest[32] = {
        0xf9, 0x30, 0x19, 0xd6, 0x9e, 0xb7, 0xb4, 0x08, 0xdd, 0x5e, 0x9f, 0x6f, 0x21, 0x12, 0x66, 0xb1,
        0xc7, 0xc0, 0x6d, 0x72, 0xe9, 0x8e, 0x06, 0xec, 0x74, 0xfe, 0xaa, 0xa9, 0xc7, 0xa3, 0x6a, 0x4c
};
static const uint8_t kat1_shared_secret[32] = {
        0x95, 0x7d, 0x85, 0x99, 0x82, 0x31, 0xd0, 0x54, 0x67, 0x3c, 0x22, 0x23, 0x6e, 0xf8, 0x91, 0xef,
        0x69, 0x23, 0xb1, 0xf2, 0x32, 0x0d, 0xdd, 0x1f, 0xcb, 0xf1, 0xae, 0x15, 0x17, 0x84, 0x59, 0xeb
};


typedef struct {
    const uint8_t *keygen_seed, *sigma, *message, *pk_digest, *sk_digest, *ct_digest, *shared_secret;
} kat_t;

#define KAT_COUNT 2u

static const kat_t kats[KAT_COUNT] = {
        {kat0_keygen_seed, kat0_sigma, kat0_message, kat0_pk_digest, kat0_sk_digest, kat0_ct_digest, kat0_shared_secret},
        {kat1_keygen_seed, kat1_sigma, kat1_message, kat1_pk_digest, kat1_sk_digest, kat1_ct_digest, kat1_shared_secret}
};

static uint8_t public_key[BIKE_PUBLIC_KEY_BYTE_SIZE];
static uint8_t secret_key[BIKE_SECRET_KEY_BYTE_SIZE];
static uint8_t ciphertext[BIKE_CIPHERTEXT_BYTE_SIZE];

// Helpers

static void random_bytes_not_secure(uint8_t *bytes, uint16_t len) {
    for (uint16_t i = 0; i < len; ++i)
        bytes[i] = (uint8_t) rand();
}

static void random_polynomial_not_secure(bike_polynomial_t *a) {
    uint8_t bytes[BIKE_BLOCK_BYTE_SIZE];

    random_bytes_not_secure(bytes, BIKE_BLOCK_BYTE_SIZE);
    bike_polynomial_from_bytes(a, bytes);
}

// distinct indices in [0, length), with rejection
static void random_indices_not_secure(uint32_t *indices, uint16_t weight, uint32_t length) {
    uint16_t count = 0;

    while (count < weight) {
        uint32_t candidate = (((uint32_t) rand() << 15u) ^ (uint32_t) rand()) % length;
        uint8_t is_new = 1;
        for (uint16_t j = 0; j < count; ++j) {
            if (indices[j] == candidate)
                is_new = 0;
        }
        if (is_new)
            indices[count++] = candidate;
    }
}

static uint8_t get_bit(const bike_polynomial_t *a, uint32_t i) {
    return (uint8_t) ((a->words[i / 64u] >> (i % 64u)) & 0x1u);
}

static uint8_t are_equal(const bike_polynomial_t *a, const bike_polynomial_t *b) {
    return memcmp(a->words, b->words, sizeof(a->words)) == 0;
}

static uint8_t is_zero(const bike_polynomial_t *a) {
    for (uint16_t i = 0; i < BIKE_BLOCK_WORD_SIZE; ++i) {
        if (a->words[i] != 0)
            return 0;
    }
    return 1;
}

// c = a * b mod (x^r - 1), one coefficient of a at a time, with branches
static void reference_multiply(bike_polynomial_t *c, const bike_polynomial_t *a, const bike_polynomial_t *b) {
    static uint8_t bits_b[R], bits_c[R];

    memset(bits_c, 0, sizeof(bits_c));
    for (uint32_t j = 0; j < R; ++j)
        bits_b[j] = get_bit(b, j);
    for (uint32_t i = 0; i < R; ++i) {
        if (!get_bit(a, i))
            continue;
        for (uint32_t j = 0; j < R - i; ++j)
            bits_c[i + j] ^= bits_b[j];
        for (uint32_t j = R - i; j < R; ++j)
            bits_c[i + j - R] ^= bits_b[j];
    }
    memset(c, 0, sizeof(*c));
    for (uint32_t j = 0; j < R; ++j)
        c->words[j / 64u] |= (uint64_t) bits_c[j] << (j % 64u);
}

static uint8_t digest_equals(const uint8_t *data, size_t len, const uint8_t expected[32]) {
    uint8_t digest[32];

    sha3_256(digest, data, len);
    return memcmp(digest, expected, 32) == 0;
}

static uint32_t load_index(const uint8_t *bytes) {
    return (uint32_t) bytes[0] | ((uint32_t) bytes[1] << 8u) | ((uint32_t) bytes[2] << 16u) | ((uint32_t) bytes[3] << 24u);
}

// Arithmetic

int8_t test_bike_polynomial_bytes() {
    uint8_t bytes[BIKE_BLOCK_BYTE_SIZE], output[BIKE_BLOCK_BYTE_SIZE];
    bike_polynomial_t a;

    for (uint8_t i = 0; i < 10; ++i) {
        random_bytes_not_secure(bytes, BIKE_BLOCK_BYTE_SIZE);
        bike_polynomial_from_bytes(&a, bytes);
        bike_polynomial_to_bytes(output, &a);
        // the bits of index >= r of the last byte are ignored
        bytes[BIKE_BLOCK_BYTE_SIZE - 1u] &= (uint8_t) ((1u << (R % 8u)) - 1u);
        if (memcmp(bytes, output, BIKE_BLOCK_BYTE_SIZE) != 0)
            return TEST_FAILURE;
        for (uint32_t j = 0; j < R; ++j) {
            if (get_bit(&a, j) != ((bytes[j / 8u] >> (j % 8u)) & 0x1u))
                return TEST_FAILURE;
        }
    }
    return TEST_SUCCESS;
}

// comparison with a multiplication which uses a branch for each bit
int8_t test_bike_word_multiply() {
    uint64_t a, b, product[2], expected[2];

    for (uint32_t n = 0; n < 2000; ++n) {
        a = b = 0;
        for (uint8_t i = 0; i < 8; ++i) {
            a = (a << 8u) | (uint8_t) rand();
            b = (b << 8u) | (uint8_t) rand();
        }
        // extreme values
        if (n == 0)
            a = b = 0xFFFFFFFFFFFFFFFFull;
        if (n == 1)
            a = 0;
        if (n == 2)
            b = 0x8000000000000000ull;
        expected[0] = expected[1] = 0;
        for (uint8_t i = 0; i < 64; ++i) {
            if ((b >> i) & 0x1u) {
                expected[0] ^= a << i;
                if (i > 0)
                    expected[1] ^= a >> (64u - i);
            }
        }
        bike_word_multiply(product, a, b);
        if (product[0] != expected[0] || product[1] != expected[1])
            return TEST_FAILURE;
    }
    return TEST_SUCCESS;
}

int8_t test_bike_polynomial_multiply() {
    bike_polynomial_t a, b, c, expected, one = {{1}};
    uint32_t indices[D];

    // dense * dense
    for (uint8_t n = 0; n < 2; ++n) {
        random_polynomial_not_secure(&a);
        random_polynomial_not_secure(&b);
        bike_polynomial_multiply(&c, &a, &b);
        reference_multiply(&expected, &a, &b);
        if (!are_equal(&c, &expected))
            return TEST_FAILURE;
        // commutativity, and aliasing of the output
        bike_polynomial_multiply(&b, &b, &a);
        if (!are_equal(&b, &expected))
            return TEST_FAILURE;
    }
    // sparse * dense
    for (uint8_t n = 0; n < 10; ++n) {
        random_indices_not_secure(indices, D, R);
        bike_polynomial_set_bits(&a, indices, D, 0);
        random_polynomial_not_secure(&b);
        bike_polynomial_multiply(&c, &a, &b);
        reference_multiply(&expected, &a, &b);
        if (!are_equal(&c, &expected))
            return TEST_FAILURE;
    }
    // x^(r-1) * x = 1, and a * 1 = a
    memset(&a, 0, sizeof(a));
    memset(&b, 0, sizeof(b));
    a.words[(R - 1u) / 64u] = 1ull << ((R - 1u) % 64u);
    b.words[0] = 2;
    bike_polynomial_multiply(&c, &a, &b);
    if (!are_equal(&c, &one))
        return TEST_FAILURE;
    random_polynomial_not_secure(&a);
    bike_polynomial_multiply(&c, &a, &one);
    if (!are_equal(&c, &a))
        return TEST_FAILURE;
    return TEST_SUCCESS;
}

// the permutation of the coefficients gives the same result as k multiplications
int8_t test_bike_polynomial_k_square() {
    bike_polynomial_t a, c, expected;
    const uint16_t k_values[4] = {1, 2, 7, 33};

    random_polynomial_not_secure(&a);
    bike_polynomial_k_square(&c, &a, 0);
    if (!are_equal(&c, &a))
        return TEST_FAILURE;
    for (uint8_t n = 0; n < 4; ++n) {
        expected = a;
        for (uint16_t i = 0; i < k_values[n]; ++i)
            bike_polynomial_multiply(&expected, &expected, &expected);
        bike_polynomial_k_square(&c, &a, k_values[n]);
        if (!are_equal(&c, &expected))
            return TEST_FAILURE;
    }
    // a^(2^(r-1)) = a, since the order of 2 modulo r divides r - 1
    bike_polynomial_k_square(&c, &a, (uint16_t) (R - 1u));
    if (!are_equal(&c, &a))
        return TEST_FAILURE;
    return TEST_SUCCESS;
}

int8_t test_bike_polynomial_invert() {
    bike_polynomial_t a, inverse, c, one = {{1}};
    uint32_t indices[D];

    for (uint8_t n = 0; n < 4; ++n) {
        if (n < 3) {
            // sparse polynomial of odd weight, as h0
            random_indices_not_secure(indices, D, R);
            bike_polynomial_set_bits(&a, indices, D, 0);
        } else {
            // dense polynomial of odd weight
            random_polynomial_not_secure(&a);
            a.words[0] ^= (uint64_t) ((bike_polynomial_weight(&a) + 1u) % 2u);
        }
        bike_polynomial_invert(&inverse, &a);
        bike_polynomial_multiply(&c, &a, &inverse);
        if (!are_equal(&c, &one))
            return TEST_FAILURE;
    }
    // inverse of x is x^(r-1)
    memset(&a, 0, sizeof(a));
    a.words[0] = 2;
    bike_polynomial_invert(&inverse, &a);
    if (bike_polynomial_weight(&inverse) != 1 || !get_bit(&inverse, R - 1u))
        return TEST_FAILURE;
    return TEST_SUCCESS;
}

int8_t test_bike_polynomial_weight() {
    bike_polynomial_t a;
    uint32_t weight;

    for (uint8_t n = 0; n < 20; ++n) {
        random_polynomial_not_secure(&a);
        if (n == 0)
            memset(&a, 0, sizeof(a));
        if (n == 1) {
            memset(&a, 0xFF, sizeof(a));
            a.words[BIKE_BLOCK_WORD_SIZE - 1u] = (1ull << (R % 64u)) - 1u;
        }
        weight = 0;
        for (uint32_t j = 0; j < R; ++j)
            weight += get_bit(&a, j);
        if (bike_polynomial_weight(&a) != weight)
            return TEST_FAILURE;
    }
    return TEST_SUCCESS;
}

// Sampling

// the constant-time sampler and its variable-time sibling, on the same SHAKE256 stream
static uint8_t sample_indices_check(uint16_t weight, uint32_t length, uint8_t *has_seen_duplicate) {
    static uint32_t indices[1000], expected[1000];
    uint8_t seed[BIKE_SEED_BYTE_SIZE], bytes[4];
    sha3_context_t prf, reference_prf;

    random_bytes_not_secure(seed, BIKE_SEED_BYTE_SIZE);
    sha3_init(&prf, SHA3_SHAKE256_RATE);
    sha3_absorb(&prf, seed, BIKE_SEED_BYTE_SIZE);
    sha3_finalize(&prf, SHA3_DOMAIN_SHAKE);
    reference_prf = prf;

    bike_sample_indices(indices, weight, length, &prf);
    bike_sample_indices_not_constant_time(expected, weight, length, &reference_prf);
    if (memcmp(indices, expected, weight * sizeof(uint32_t)) != 0)
        return 0;
    // both versions consumed the same number of bytes
    if (memcmp(&prf, &reference_prf, sizeof(prf)) != 0)
        return 0;
    for (uint16_t i = 0; i < weight; ++i) {
        // in the range, and distinct
        if (indices[i] >= length)
            return 0;
        for (uint16_t j = 0; j < i; ++j) {
            if (indices[i] == indices[j])
                return 0;
        }
        // the duplicate positions are replaced by i
        if (indices[i] == i)
            *has_seen_duplicate = 1;
    }
    // exactly 4 * weight bytes were consumed
    reference_prf = prf;
    sha3_init(&prf, SHA3_SHAKE256_RATE);
    sha3_absorb(&prf, seed, BIKE_SEED_BYTE_SIZE);
    sha3_finalize(&prf, SHA3_DOMAIN_SHAKE);
    for (uint16_t i = 0; i < weight; ++i)
        sha3_squeeze(&prf, bytes, 4);
    return memcmp(&prf, &reference_prf, sizeof(prf)) == 0;
}

int8_t test_bike_sample_indices_pair() {
    uint8_t has_seen_duplicate = 0;

    for (uint8_t n = 0; n < 20; ++n) {
        // the two uses of the sampler in BIKE
        if (!sample_indices_check(D, R, &has_seen_duplicate))
            return TEST_FAILURE;
        if (!sample_indices_check(T, 2u * R, &has_seen_duplicate))
            return TEST_FAILURE;
    }
    // a small range, where many positions are drawn twice
    has_seen_duplicate = 0;
    for (uint8_t n = 0; n < 20; ++n) {
        if (!sample_indices_check(900, 1000, &has_seen_duplicate))
            return TEST_FAILURE;
    }
    if (!has_seen_duplicate)
        return TEST_FAILURE;
    // weight = length: the only possible output is the whole range
    if (!sample_indices_check(1000, 1000, &has_seen_duplicate))
        return TEST_FAILURE;
    return TEST_SUCCESS;
}

int8_t test_bike_polynomial_set_bits() {
    uint32_t indices[T];
    bike_polynomial_t e0, e1;
    static uint8_t expected[2u * R];

    for (uint8_t n = 0; n < 20; ++n) {
        random_indices_not_secure(indices, T, 2u * R);
        // boundaries of the two blocks
        if (n == 0) {
            indices[0] = 0;
            indices[1] = R - 1u;
            indices[2] = R;
            indices[3] = 2u * R - 1u;
            random_indices_not_secure(indices + 4, T - 4u, R - 2u);
            for (uint16_t j = 4; j < T; ++j)
                indices[j] += (j % 2u) ? 1u : R + 1u;
        }
        memset(expected, 0, sizeof(expected));
        for (uint16_t j = 0; j < T; ++j)
            expected[indices[j]] = 1;
        bike_polynomial_set_bits(&e0, indices, T, 0);
        bike_polynomial_set_bits(&e1, indices, T, R);
        for (uint32_t j = 0; j < R; ++j) {
            if (get_bit(&e0, j) != expected[j] || get_bit(&e1, j) != expected[R + j])
                return TEST_FAILURE;
        }
        if (bike_polynomial_weight(&e0) + bike_polynomial_weight(&e1) != T)
            return TEST_FAILURE;
        // no bit of index >= r
        if ((e0.words[BIKE_BLOCK_WORD_SIZE - 1u] | e1.words[BIKE_BLOCK_WORD_SIZE - 1u]) >> (R % 64u))
            return TEST_FAILURE;
    }
    // too many indices
    if (bike_polynomial_set_bits(&e0, indices, T + 1u, 0) != FAILURE)
        return TEST_FAILURE;
    return TEST_SUCCESS;
}

int8_t test_bike_hash_h() {
    uint8_t message[BIKE_MESSAGE_BYTE_SIZE];
    bike_polynomial_t e0, e1, f0, f1;

    for (uint8_t n = 0; n < 10; ++n) {
        random_bytes_not_secure(message, BIKE_MESSAGE_BYTE_SIZE);
        bike_hash_h(&e0, &e1, message);
        if (bike_polynomial_weight(&e0) + bike_polynomial_weight(&e1) != T)
            return TEST_FAILURE;
        // deterministic, and sensitive to each bit of the message
        bike_hash_h(&f0, &f1, message);
        if (!are_equal(&e0, &f0) || !are_equal(&e1, &f1))
            return TEST_FAILURE;
        message[n] ^= 0x01u;
        bike_hash_h(&f0, &f1, message);
        if (are_equal(&e0, &f0) && are_equal(&e1, &f1))
            return TEST_FAILURE;
    }
    return TEST_SUCCESS;
}

// Decoder

// all the possible weights of a syndrome, and all the values on 14 bits
int8_t test_bike_decoder_threshold_equals_division() {
    for (uint32_t weight = 0; weight < (1u << 14u); ++weight) {
        if (bike_decoder_threshold(weight) != bike_decoder_threshold_not_constant_time(weight)) {
            printf("\nweight = %u\n", weight);
            return TEST_FAILURE;
        }
    }
    // values of the specification: 0.0069722 * S + 13.530
    if (bike_decoder_threshold(0) != 36 || bike_decoder_threshold(3223) != 36 || bike_decoder_threshold(3224) != 36
        || bike_decoder_threshold(3366) != 36 || bike_decoder_threshold(3367) != 37
        || bike_decoder_threshold(6000) != 55 || bike_decoder_threshold(R) != 99)
        return TEST_FAILURE;
    return TEST_SUCCESS;
}

// comparison with counters computed one position at a time
int8_t test_bike_decoder_counters_at_least() {
    bike_polynomial_t syndrome, flags;
    uint32_t indices[D];
    static uint8_t counters[R];
    const uint32_t thresholds[6] = {0, 1, 33, 36, 40, 72};

    for (uint8_t n = 0; n < 4; ++n) {
        random_polynomial_not_secure(&syndrome);
        random_indices_not_secure(indices, D, R);
        if (n == 1) {
            // extreme rotations, and a syndrome with all its coefficients equal to 1: all the counters are d
            indices[0] = 0;
            indices[1] = R - 1u;
            indices[2] = 63;
            indices[3] = 64;
            random_indices_not_secure(indices + 4, D - 4u, R - 200u);
            for (uint16_t j = 4; j < D; ++j)
                indices[j] += 100;
            memset(&syndrome, 0xFF, sizeof(syndrome));
            syndrome.words[BIKE_BLOCK_WORD_SIZE - 1u] = (1ull << (R % 64u)) - 1u;
        }
        for (uint32_t j = 0; j < R; ++j) {
            counters[j] = 0;
            for (uint16_t k = 0; k < D; ++k)
                counters[j] = (uint8_t) (counters[j] + get_bit(&syndrome, (j + indices[k]) % R));
        }
        for (uint8_t i = 0; i < 6; ++i) {
            bike_decoder_counters_at_least(&flags, &syndrome, indices, thresholds[i]);
            for (uint32_t j = 0; j < R; ++j) {
                if (get_bit(&flags, j) != (counters[j] >= thresholds[i]))
                    return TEST_FAILURE;
            }
            if (flags.words[BIKE_BLOCK_WORD_SIZE - 1u] >> (R % 64u))
                return TEST_FAILURE;
        }
    }
    return TEST_SUCCESS;
}

// random secret key (h0, h1), given by its indices and in dense form
static void random_sparse_key_not_secure(bike_polynomial_t *h0, bike_polynomial_t *h1,
                                         uint32_t h0_indices[D], uint32_t h1_indices[D]) {
    random_indices_not_secure(h0_indices, D, R);
    random_indices_not_secure(h1_indices, D, R);
    bike_polynomial_set_bits(h0, h0_indices, D, 0);
    bike_polynomial_set_bits(h1, h1_indices, D, 0);
}

// syndrome = e0 * h0 + e1 * h1 for a random error of the given weight
static void random_syndrome_not_secure(bike_polynomial_t *syndrome, bike_polynomial_t *e0, bike_polynomial_t *e1,
                                       const bike_polynomial_t *h0, const bike_polynomial_t *h1, uint16_t weight) {
    static uint32_t error_indices[1000];
    bike_polynomial_t product;

    random_indices_not_secure(error_indices, weight, 2u * R);
    memset(e0, 0, sizeof(*e0));
    memset(e1, 0, sizeof(*e1));
    for (uint16_t j = 0; j < weight; ++j) {
        if (error_indices[j] < R)
            e0->words[error_indices[j] / 64u] |= 1ull << (error_indices[j] % 64u);
        else
            e1->words[(error_indices[j] - R) / 64u] |= 1ull << ((error_indices[j] - R) % 64u);
    }
    bike_polynomial_multiply(syndrome, e0, h0);
    bike_polynomial_multiply(&product, e1, h1);
    bike_polynomial_add(syndrome, syndrome, &product);
}

// an error of weight t is recovered from its syndrome
int8_t test_bike_decode() {
    bike_polynomial_t h0, h1, e0, e1, decoded_e0, decoded_e1, syndrome;
    uint32_t h0_indices[D], h1_indices[D];

    for (uint8_t n = 0; n < 4; ++n) {
        random_sparse_key_not_secure(&h0, &h1, h0_indices, h1_indices);
        random_syndrome_not_secure(&syndrome, &e0, &e1, &h0, &h1, T);
        bike_decode(&decoded_e0, &decoded_e1, &syndrome, &h0, &h1, h0_indices, h1_indices);
        if (!are_equal(&e0, &decoded_e0) || !are_equal(&e1, &decoded_e1))
            return TEST_FAILURE;
    }
    // syndrome 0: error 0
    memset(&syndrome, 0, sizeof(syndrome));
    bike_decode(&decoded_e0, &decoded_e1, &syndrome, &h0, &h1, h0_indices, h1_indices);
    if (!is_zero(&decoded_e0) || !is_zero(&decoded_e1))
        return TEST_FAILURE;
    return TEST_SUCCESS;
}

// Errors of weight larger than t, around the limit of what the decoder corrects, where every detail of the
// algorithm (thresholds, black and gray sets) decides between success and failure:
// the bit-sliced decoder and the variable-time one return the same error, or fail together.
int8_t test_bike_decode_pair() {
    bike_polynomial_t h0, h1, e0, e1, decoded_e0, decoded_e1, expected_e0, expected_e1, syndrome;
    uint32_t h0_indices[D], h1_indices[D];
    const uint16_t weights[10] = {T, 146, 152, 156, 158, 160, 162, 164, 168, 200};
    uint8_t successes = 0;

    for (uint8_t n = 0; n < 10; ++n) {
        random_sparse_key_not_secure(&h0, &h1, h0_indices, h1_indices);
        random_syndrome_not_secure(&syndrome, &e0, &e1, &h0, &h1, weights[n]);
        bike_decode(&decoded_e0, &decoded_e1, &syndrome, &h0, &h1, h0_indices, h1_indices);
        bike_decode_not_constant_time(&expected_e0, &expected_e1, &syndrome, &h0, &h1, h0_indices, h1_indices);
        if (!are_equal(&decoded_e0, &expected_e0) || !are_equal(&decoded_e1, &expected_e1))
            return TEST_FAILURE;
        successes = (uint8_t) (successes + (are_equal(&decoded_e0, &e0) && are_equal(&decoded_e1, &e1)));
    }
    // the first ones are decoded, the last one is not
    if (successes < 2 || successes > 9)
        return TEST_FAILURE;

    // edge cases: zero syndrome (immediate exit of the variable-time decoder), errors of weight 1 and 2,
    // many errors and a random syndrome (failure: both return (0, 0))
    for (uint8_t n = 0; n < 5; ++n) {
        const uint16_t edge_weights[5] = {0, 1, 2, 700, 0};
        random_syndrome_not_secure(&syndrome, &e0, &e1, &h0, &h1, edge_weights[n]);
        if (n == 4)
            random_polynomial_not_secure(&syndrome);
        bike_decode(&decoded_e0, &decoded_e1, &syndrome, &h0, &h1, h0_indices, h1_indices);
        bike_decode_not_constant_time(&expected_e0, &expected_e1, &syndrome, &h0, &h1, h0_indices, h1_indices);
        if (!are_equal(&decoded_e0, &expected_e0) || !are_equal(&decoded_e1, &expected_e1))
            return TEST_FAILURE;
        if (n < 3 && (!are_equal(&decoded_e0, &e0) || !are_equal(&decoded_e1, &e1)))
            return TEST_FAILURE;
        if (n >= 3 && (!is_zero(&decoded_e0) || !is_zero(&decoded_e1)))
            return TEST_FAILURE;
    }
    return TEST_SUCCESS;
}

// with too many errors, the decoder returns (0, 0): its output is never an error with a wrong syndrome
int8_t test_bike_decode_failure() {
    bike_polynomial_t h0, h1, e0, e1, decoded_e0, decoded_e1, syndrome, check, product;
    uint32_t h0_indices[D], h1_indices[D];
    const uint16_t weights[3] = {300, 600, 1000};
    uint8_t failures = 0;

    random_sparse_key_not_secure(&h0, &h1, h0_indices, h1_indices);
    for (uint8_t n = 0; n < 3; ++n) {
        random_syndrome_not_secure(&syndrome, &e0, &e1, &h0, &h1, weights[n]);
        bike_decode(&decoded_e0, &decoded_e1, &syndrome, &h0, &h1, h0_indices, h1_indices);
        if (is_zero(&decoded_e0) && is_zero(&decoded_e1)) {
            failures++;
            continue;
        }
        bike_polynomial_multiply(&check, &decoded_e0, &h0);
        bike_polynomial_multiply(&product, &decoded_e1, &h1);
        bike_polynomial_add(&check, &check, &product);
        if (!are_equal(&check, &syndrome))
            return TEST_FAILURE;
    }
    // random syndrome: there is no error of small weight to find
    random_polynomial_not_secure(&syndrome);
    bike_decode(&decoded_e0, &decoded_e1, &syndrome, &h0, &h1, h0_indices, h1_indices);
    if (!is_zero(&decoded_e0) || !is_zero(&decoded_e1))
        return TEST_FAILURE;
    // the decoder cannot correct 600 or 1000 errors
    if (failures < 2)
        return TEST_FAILURE;
    return TEST_SUCCESS;
}

// Known-answer tests

int8_t test_bike_kat_keygen() {
    for (uint8_t n = 0; n < KAT_COUNT; ++n) {
        bike_keygen(public_key, secret_key, kats[n].keygen_seed, kats[n].sigma);
        if (!digest_equals(public_key, BIKE_PUBLIC_KEY_BYTE_SIZE, kats[n].pk_digest))
            return TEST_FAILURE;
        if (!digest_equals(secret_key, BIKE_SECRET_KEY_BYTE_SIZE, kats[n].sk_digest))
            return TEST_FAILURE;
    }
    return TEST_SUCCESS;
}

int8_t test_bike_kat_encapsulate() {
    uint8_t shared_secret[BIKE_SHARED_SECRET_BYTE_SIZE];

    for (uint8_t n = 0; n < KAT_COUNT; ++n) {
        bike_keygen(public_key, secret_key, kats[n].keygen_seed, kats[n].sigma);
        // the public key is the one of the vector
        if (!digest_equals(public_key, BIKE_PUBLIC_KEY_BYTE_SIZE, kats[n].pk_digest))
            return TEST_FAILURE;
        bike_encapsulate(ciphertext, shared_secret, public_key, kats[n].message);
        if (!digest_equals(ciphertext, BIKE_CIPHERTEXT_BYTE_SIZE, kats[n].ct_digest))
            return TEST_FAILURE;
        if (memcmp(shared_secret, kats[n].shared_secret, BIKE_SHARED_SECRET_BYTE_SIZE) != 0)
            return TEST_FAILURE;
    }
    return TEST_SUCCESS;
}

// decapsulation of the ciphertext of the vector with the secret key of the vector:
// both are recomputed, and checked with their digests before being used
int8_t test_bike_kat_decapsulate() {
    uint8_t shared_secret[BIKE_SHARED_SECRET_BYTE_SIZE];

    for (uint8_t n = 0; n < KAT_COUNT; ++n) {
        bike_keygen(public_key, secret_key, kats[n].keygen_seed, kats[n].sigma);
        bike_encapsulate(ciphertext, shared_secret, public_key, kats[n].message);
        if (!digest_equals(secret_key, BIKE_SECRET_KEY_BYTE_SIZE, kats[n].sk_digest))
            return TEST_FAILURE;
        if (!digest_equals(ciphertext, BIKE_CIPHERTEXT_BYTE_SIZE, kats[n].ct_digest))
            return TEST_FAILURE;
        memset(shared_secret, 0, sizeof(shared_secret));
        bike_decapsulate(shared_secret, ciphertext, secret_key);
        if (memcmp(shared_secret, kats[n].shared_secret, BIKE_SHARED_SECRET_BYTE_SIZE) != 0)
            return TEST_FAILURE;
    }
    return TEST_SUCCESS;
}

// layout of the secret key of the vector (whose digest is checked):
// indices of h0, indices of h1, h0, h1, h, sigma
int8_t test_bike_kat_secret_key_format() {
    const uint8_t *dense, *indices;
    bike_polynomial_t h;
    uint32_t index;

    bike_keygen(public_key, secret_key, kats[0].keygen_seed, kats[0].sigma);
    if (BIKE_SECRET_KEY_BYTE_SIZE != 5223 || BIKE_PUBLIC_KEY_BYTE_SIZE != 1541 || BIKE_CIPHERTEXT_BYTE_SIZE != 1573)
        return TEST_FAILURE;
    if (!digest_equals(secret_key, BIKE_SECRET_KEY_BYTE_SIZE, kats[0].sk_digest))
        return TEST_FAILURE;
    for (uint8_t block = 0; block < 2; ++block) {
        indices = secret_key + 4u * D * block;
        dense = secret_key + 8u * D + BIKE_BLOCK_BYTE_SIZE * block;
        bike_polynomial_from_bytes(&h, dense);
        // the dense form has weight d, and its nonzero coefficients are at the listed positions
        if (bike_polynomial_weight(&h) != D)
            return TEST_FAILURE;
        for (uint16_t j = 0; j < D; ++j) {
            index = load_index(indices + 4u * j);
            if (index >= R || !get_bit(&h, index))
                return TEST_FAILURE;
        }
        if (dense[BIKE_BLOCK_BYTE_SIZE - 1u] >> (R % 8u))
            return TEST_FAILURE;
    }
    // then the public key, then sigma
    if (memcmp(secret_key + 8u * D + 2u * BIKE_BLOCK_BYTE_SIZE, public_key, BIKE_PUBLIC_KEY_BYTE_SIZE) != 0)
        return TEST_FAILURE;
    if (memcmp(secret_key + 8u * D + 3u * BIKE_BLOCK_BYTE_SIZE, kats[0].sigma, BIKE_MESSAGE_BYTE_SIZE) != 0)
        return TEST_FAILURE;
    return TEST_SUCCESS;
}

// Key encapsulation mechanism

int8_t test_bike_round_trip() {
    uint8_t seed[BIKE_SEED_BYTE_SIZE], sigma[BIKE_MESSAGE_BYTE_SIZE], message[BIKE_MESSAGE_BYTE_SIZE];
    uint8_t shared_secret[BIKE_SHARED_SECRET_BYTE_SIZE], decapsulated[BIKE_SHARED_SECRET_BYTE_SIZE];
    bike_polynomial_t h, h0, h1, product;

    for (uint8_t n = 0; n < 3; ++n) {
        random_bytes_not_secure(seed, BIKE_SEED_BYTE_SIZE);
        random_bytes_not_secure(sigma, BIKE_MESSAGE_BYTE_SIZE);
        if (bike_keygen(public_key, secret_key, seed, sigma) != SUCCESS)
            return TEST_FAILURE;
        // h * h0 = h1
        bike_polynomial_from_bytes(&h, public_key);
        bike_polynomial_from_bytes(&h0, secret_key + 8u * D);
        bike_polynomial_from_bytes(&h1, secret_key + 8u * D + BIKE_BLOCK_BYTE_SIZE);
        bike_polynomial_multiply(&product, &h, &h0);
        if (!are_equal(&product, &h1) || bike_polynomial_weight(&h0) != D || bike_polynomial_weight(&h1) != D)
            return TEST_FAILURE;
        for (uint8_t i = 0; i < 2; ++i) {
            random_bytes_not_secure(message, BIKE_MESSAGE_BYTE_SIZE);
            if (bike_encapsulate(ciphertext, shared_secret, public_key, message) != SUCCESS)
                return TEST_FAILURE;
            if (bike_decapsulate(decapsulated, ciphertext, secret_key) != SUCCESS)
                return TEST_FAILURE;
            if (memcmp(shared_secret, decapsulated, BIKE_SHARED_SECRET_BYTE_SIZE) != 0)
                return TEST_FAILURE;
        }
    }
    return TEST_SUCCESS;
}

// a modified ciphertext is decapsulated to K(sigma, ciphertext), which is not the shared secret of the sender
int8_t test_bike_implicit_rejection() {
    uint8_t seed[BIKE_SEED_BYTE_SIZE], sigma[BIKE_MESSAGE_BYTE_SIZE], message[BIKE_MESSAGE_BYTE_SIZE];
    uint8_t shared_secret[BIKE_SHARED_SECRET_BYTE_SIZE], decapsulated[BIKE_SHARED_SECRET_BYTE_SIZE];
    uint8_t expected[BIKE_SHARED_SECRET_BYTE_SIZE];
    static uint8_t modified[BIKE_CIPHERTEXT_BYTE_SIZE];

    random_bytes_not_secure(seed, BIKE_SEED_BYTE_SIZE);
    random_bytes_not_secure(sigma, BIKE_MESSAGE_BYTE_SIZE);
    random_bytes_not_secure(message, BIKE_MESSAGE_BYTE_SIZE);
    bike_keygen(public_key, secret_key, seed, sigma);
    bike_encapsulate(ciphertext, shared_secret, public_key, message);

    for (uint8_t n = 0; n < 5; ++n) {
        memcpy(modified, ciphertext, BIKE_CIPHERTEXT_BYTE_SIZE);
        switch (n) {
            case 0:
                // one more error in c0: the decoder finds an error of weight t + 1 or t - 1, which is not H(m')
                modified[0] ^= 0x01u;
                break;
            case 1:
                modified[BIKE_BLOCK_BYTE_SIZE - 2u] ^= 0x80u;
                break;
            case 2:
                // c1 modified: the error is decoded, but m' is wrong
                modified[BIKE_BLOCK_BYTE_SIZE] ^= 0x01u;
                break;
            case 3:
                modified[BIKE_CIPHERTEXT_BYTE_SIZE - 1u] ^= 0x80u;
                break;
            default:
                // random c0: the decoder fails
                random_bytes_not_secure(modified, BIKE_BLOCK_BYTE_SIZE);
                modified[BIKE_BLOCK_BYTE_SIZE - 1u] &= (uint8_t) ((1u << (R % 8u)) - 1u);
                break;
        }
        bike_decapsulate(decapsulated, modified, secret_key);
        if (memcmp(decapsulated, shared_secret, BIKE_SHARED_SECRET_BYTE_SIZE) == 0)
            return TEST_FAILURE;
        bike_hash_k(expected, sigma, modified);
        if (memcmp(decapsulated, expected, BIKE_SHARED_SECRET_BYTE_SIZE) != 0)
            return TEST_FAILURE;
    }
    // the unmodified ciphertext is still accepted
    bike_decapsulate(decapsulated, ciphertext, secret_key);
    if (memcmp(decapsulated, shared_secret, BIKE_SHARED_SECRET_BYTE_SIZE) != 0)
        return TEST_FAILURE;
    return TEST_SUCCESS;
}

// Pairs: each constant-time function and its variable-time sibling return the same output

int8_t test_bike_word_multiply_pair() {
    const uint64_t edges[6] = {0, 1, 2, 0x8000000000000000ull, 0xFFFFFFFFFFFFFFFFull, 0x5555555555555555ull};
    uint64_t a, b, product[2], expected[2];

    for (uint32_t n = 0; n < 2036; ++n) {
        if (n < 36) {
            // all the pairs of extreme values
            a = edges[n / 6u];
            b = edges[n % 6u];
        } else {
            a = b = 0;
            for (uint8_t i = 0; i < 8; ++i) {
                a = (a << 8u) | (uint8_t) rand();
                b = (b << 8u) | (uint8_t) rand();
            }
        }
        bike_word_multiply(product, a, b);
        bike_word_multiply_not_constant_time(expected, a, b);
        if (product[0] != expected[0] || product[1] != expected[1])
            return TEST_FAILURE;
    }
    // exhaustive on the pairs of 8-bit values, placed at both ends of the words
    for (uint32_t n = 0; n < 65536; ++n) {
        a = (uint64_t) (n & 0xFFu) << 56u;
        b = (uint64_t) (n >> 8u) | ((uint64_t) (n >> 8u) << 56u);
        bike_word_multiply(product, a, b);
        bike_word_multiply_not_constant_time(expected, a, b);
        if (product[0] != expected[0] || product[1] != expected[1])
            return TEST_FAILURE;
    }
    return TEST_SUCCESS;
}

int8_t test_bike_polynomial_multiply_pair() {
    bike_polynomial_t a, b, c, expected;
    uint32_t indices[D];

    for (uint8_t n = 0; n < 12; ++n) {
        random_polynomial_not_secure(&a);
        random_polynomial_not_secure(&b);
        if (n < 6) {
            // sparse first operand, as in the scheme
            random_indices_not_secure(indices, D, R);
            bike_polynomial_set_bits(&a, indices, D, 0);
        }
        // edge cases: zero, one, x^(r-1), all the coefficients equal to 1
        if (n == 6)
            memset(&a, 0, sizeof(a));
        if (n == 7) {
            memset(&a, 0, sizeof(a));
            a.words[0] = 1;
        }
        if (n == 8) {
            memset(&a, 0, sizeof(a));
            a.words[(R - 1u) / 64u] = 1ull << ((R - 1u) % 64u);
        }
        if (n == 9) {
            memset(&a, 0xFF, sizeof(a));
            a.words[BIKE_BLOCK_WORD_SIZE - 1u] = (1ull << (R % 64u)) - 1u;
            b = a;
        }
        bike_polynomial_multiply(&c, &a, &b);
        bike_polynomial_multiply_not_constant_time(&expected, &a, &b);
        if (!are_equal(&c, &expected))
            return TEST_FAILURE;
        // output aliased with an operand
        bike_polynomial_multiply_not_constant_time(&a, &a, &b);
        if (!are_equal(&a, &expected))
            return TEST_FAILURE;
    }
    return TEST_SUCCESS;
}

int8_t test_bike_polynomial_invert_pair() {
    bike_polynomial_t a, inverse, expected;
    uint32_t indices[D];

    for (uint8_t n = 0; n < 8; ++n) {
        if (n < 4) {
            // sparse polynomial of odd weight, as h0
            random_indices_not_secure(indices, D, R);
            bike_polynomial_set_bits(&a, indices, D, 0);
        } else {
            // dense polynomial of odd weight
            random_polynomial_not_secure(&a);
            a.words[0] ^= (uint64_t) ((bike_polynomial_weight(&a) + 1u) % 2u);
        }
        // edge cases: 1, x, x^(r-1)
        if (n >= 5) {
            memset(&a, 0, sizeof(a));
            a.words[0] = 1;
        }
        if (n == 6)
            a.words[0] = 2;
        if (n == 7) {
            a.words[0] = 0;
            a.words[(R - 1u) / 64u] = 1ull << ((R - 1u) % 64u);
        }
        bike_polynomial_invert(&inverse, &a);
        if (bike_polynomial_invert_not_constant_time(&expected, &a) != SUCCESS)
            return TEST_FAILURE;
        if (!are_equal(&inverse, &expected))
            return TEST_FAILURE;
    }
    // not invertible (the constant-time version has no failure path: its output is then meaningless):
    // zero, and a polynomial of even weight
    memset(&a, 0, sizeof(a));
    if (bike_polynomial_invert_not_constant_time(&expected, &a) != FAILURE)
        return TEST_FAILURE;
    a.words[0] = 3;
    if (bike_polynomial_invert_not_constant_time(&expected, &a) != FAILURE)
        return TEST_FAILURE;
    return TEST_SUCCESS;
}

int8_t test_bike_polynomial_weight_pair() {
    bike_polynomial_t a;
    uint32_t indices[D];

    for (uint8_t n = 0; n < 30; ++n) {
        random_polynomial_not_secure(&a);
        if (n == 0)
            memset(&a, 0, sizeof(a));
        if (n == 1) {
            memset(&a, 0xFF, sizeof(a));
            a.words[BIKE_BLOCK_WORD_SIZE - 1u] = (1ull << (R % 64u)) - 1u;
        }
        if (n >= 20) {
            random_indices_not_secure(indices, D, R);
            bike_polynomial_set_bits(&a, indices, D, 0);
        }
        if (bike_polynomial_weight(&a) != bike_polynomial_weight_not_constant_time(&a))
            return TEST_FAILURE;
    }
    return TEST_SUCCESS;
}

int8_t test_bike_polynomial_set_bits_pair() {
    uint32_t indices[T];
    bike_polynomial_t a, expected;
    const uint32_t offsets[3] = {0, R, 100};

    for (uint8_t n = 0; n < 20; ++n) {
        random_indices_not_secure(indices, T, 2u * R);
        if (n == 0) {
            // boundaries of the two blocks
            indices[0] = 0;
            indices[1] = R - 1u;
            indices[2] = R;
            indices[3] = 2u * R - 1u;
            indices[4] = 63;
            indices[5] = 64;
            indices[6] = 99;
            indices[7] = 100;
        }
        for (uint8_t i = 0; i < 3; ++i) {
            bike_polynomial_set_bits(&a, indices, T, offsets[i]);
            bike_polynomial_set_bits_not_constant_time(&expected, indices, T, offsets[i]);
            if (!are_equal(&a, &expected))
                return TEST_FAILURE;
        }
        // shorter lists, and the empty one
        bike_polynomial_set_bits(&a, indices, n, 0);
        bike_polynomial_set_bits_not_constant_time(&expected, indices, n, 0);
        if (!are_equal(&a, &expected) || bike_polynomial_weight(&a) > n)
            return TEST_FAILURE;
    }
    // too many indices: both fail
    if (bike_polynomial_set_bits(&a, indices, T + 1u, 0) != FAILURE
        || bike_polynomial_set_bits_not_constant_time(&a, indices, T + 1u, 0) != FAILURE)
        return TEST_FAILURE;
    return TEST_SUCCESS;
}

int8_t test_bike_hash_h_pair() {
    uint8_t message[BIKE_MESSAGE_BYTE_SIZE];
    bike_polynomial_t e0, e1, f0, f1;

    for (uint8_t n = 0; n < 20; ++n) {
        random_bytes_not_secure(message, BIKE_MESSAGE_BYTE_SIZE);
        if (n == 0)
            memset(message, 0, sizeof(message));
        if (n == 1)
            memset(message, 0xFF, sizeof(message));
        bike_hash_h(&e0, &e1, message);
        bike_hash_h_not_constant_time(&f0, &f1, message);
        if (!are_equal(&e0, &f0) || !are_equal(&e1, &f1))
            return TEST_FAILURE;
    }
    return TEST_SUCCESS;
}

int8_t test_bike_decoder_counters_at_least_pair() {
    bike_polynomial_t syndrome, flags, expected;
    uint32_t indices[D];
    const uint32_t thresholds[8] = {0, 1, 30, 36, 37, 45, 71, 72};

    for (uint8_t n = 0; n < 4; ++n) {
        random_polynomial_not_secure(&syndrome);
        random_indices_not_secure(indices, D, R);
        if (n == 1) {
            // extreme rotations
            indices[0] = 0;
            indices[1] = R - 1u;
        }
        if (n == 2)
            memset(&syndrome, 0, sizeof(syndrome));
        if (n == 3) {
            // all the counters are equal to d
            memset(&syndrome, 0xFF, sizeof(syndrome));
            syndrome.words[BIKE_BLOCK_WORD_SIZE - 1u] = (1ull << (R % 64u)) - 1u;
        }
        for (uint8_t i = 0; i < 8; ++i) {
            bike_decoder_counters_at_least(&flags, &syndrome, indices, thresholds[i]);
            bike_decoder_counters_at_least_not_constant_time(&expected, &syndrome, indices, thresholds[i]);
            if (!are_equal(&flags, &expected))
                return TEST_FAILURE;
        }
    }
    return TEST_SUCCESS;
}

// same keys and ciphertexts, on random inputs and on the first official vector
int8_t test_bike_keygen_encapsulate_pair() {
    static uint8_t other_public_key[BIKE_PUBLIC_KEY_BYTE_SIZE], other_secret_key[BIKE_SECRET_KEY_BYTE_SIZE];
    static uint8_t other_ciphertext[BIKE_CIPHERTEXT_BYTE_SIZE];
    uint8_t seed[BIKE_SEED_BYTE_SIZE], sigma[BIKE_MESSAGE_BYTE_SIZE], message[BIKE_MESSAGE_BYTE_SIZE];
    uint8_t shared_secret[BIKE_SHARED_SECRET_BYTE_SIZE], other_shared_secret[BIKE_SHARED_SECRET_BYTE_SIZE];

    for (uint8_t n = 0; n < 4; ++n) {
        random_bytes_not_secure(seed, BIKE_SEED_BYTE_SIZE);
        random_bytes_not_secure(sigma, BIKE_MESSAGE_BYTE_SIZE);
        random_bytes_not_secure(message, BIKE_MESSAGE_BYTE_SIZE);
        if (n == 0) {
            memcpy(seed, kats[0].keygen_seed, BIKE_SEED_BYTE_SIZE);
            memcpy(sigma, kats[0].sigma, BIKE_MESSAGE_BYTE_SIZE);
            memcpy(message, kats[0].message, BIKE_MESSAGE_BYTE_SIZE);
        }
        bike_keygen(public_key, secret_key, seed, sigma);
        if (bike_keygen_not_constant_time(other_public_key, other_secret_key, seed, sigma) != SUCCESS)
            return TEST_FAILURE;
        if (memcmp(public_key, other_public_key, BIKE_PUBLIC_KEY_BYTE_SIZE) != 0
            || memcmp(secret_key, other_secret_key, BIKE_SECRET_KEY_BYTE_SIZE) != 0)
            return TEST_FAILURE;

        bike_encapsulate(ciphertext, shared_secret, public_key, message);
        bike_encapsulate_not_constant_time(other_ciphertext, other_shared_secret, public_key, message);
        if (memcmp(ciphertext, other_ciphertext, BIKE_CIPHERTEXT_BYTE_SIZE) != 0
            || memcmp(shared_secret, other_shared_secret, BIKE_SHARED_SECRET_BYTE_SIZE) != 0)
            return TEST_FAILURE;
        if (n == 0 && (!digest_equals(other_secret_key, BIKE_SECRET_KEY_BYTE_SIZE, kats[0].sk_digest)
                       || !digest_equals(other_ciphertext, BIKE_CIPHERTEXT_BYTE_SIZE, kats[0].ct_digest)
                       || memcmp(other_shared_secret, kats[0].shared_secret, BIKE_SHARED_SECRET_BYTE_SIZE) != 0))
            return TEST_FAILURE;
    }
    return TEST_SUCCESS;
}

// both decapsulations return the same shared secret, on valid and on modified ciphertexts
int8_t test_bike_decapsulate_pair() {
    static uint8_t modified[BIKE_CIPHERTEXT_BYTE_SIZE];
    uint8_t seed[BIKE_SEED_BYTE_SIZE], sigma[BIKE_MESSAGE_BYTE_SIZE], message[BIKE_MESSAGE_BYTE_SIZE];
    uint8_t shared_secret[BIKE_SHARED_SECRET_BYTE_SIZE], decapsulated[BIKE_SHARED_SECRET_BYTE_SIZE];
    uint8_t other_decapsulated[BIKE_SHARED_SECRET_BYTE_SIZE], rejection_secret[BIKE_SHARED_SECRET_BYTE_SIZE];

    for (uint8_t n = 0; n < 2; ++n) {
        random_bytes_not_secure(seed, BIKE_SEED_BYTE_SIZE);
        random_bytes_not_secure(sigma, BIKE_MESSAGE_BYTE_SIZE);
        random_bytes_not_secure(message, BIKE_MESSAGE_BYTE_SIZE);
        if (n == 0) {
            // first official vector
            memcpy(seed, kats[0].keygen_seed, BIKE_SEED_BYTE_SIZE);
            memcpy(sigma, kats[0].sigma, BIKE_MESSAGE_BYTE_SIZE);
            memcpy(message, kats[0].message, BIKE_MESSAGE_BYTE_SIZE);
        }
        bike_keygen(public_key, secret_key, seed, sigma);
        bike_encapsulate(ciphertext, shared_secret, public_key, message);

        for (uint8_t i = 0; i < 7; ++i) {
            memcpy(modified, ciphertext, BIKE_CIPHERTEXT_BYTE_SIZE);
            switch (i) {
                case 0:
                    // valid ciphertext
                    break;
                case 1:
                    // one more (or one less) error in c0
                    modified[0] ^= 0x01u;
                    break;
                case 2:
                    modified[BIKE_BLOCK_BYTE_SIZE - 2u] ^= 0x80u;
                    break;
                case 3:
                    // c1 modified
                    modified[BIKE_BLOCK_BYTE_SIZE] ^= 0x01u;
                    break;
                case 4:
                    modified[BIKE_CIPHERTEXT_BYTE_SIZE - 1u] ^= 0x80u;
                    break;
                case 5:
                    // random c0: decoding failure
                    random_bytes_not_secure(modified, BIKE_BLOCK_BYTE_SIZE);
                    break;
                default:
                    // c0 = 0: syndrome 0, decoded error 0
                    memset(modified, 0, BIKE_BLOCK_BYTE_SIZE);
                    break;
            }
            bike_decapsulate(decapsulated, modified, secret_key);
            if (bike_decapsulate_not_constant_time(other_decapsulated, modified, secret_key) != SUCCESS)
                return TEST_FAILURE;
            if (memcmp(decapsulated, other_decapsulated, BIKE_SHARED_SECRET_BYTE_SIZE) != 0)
                return TEST_FAILURE;
            // accepted if and only if the ciphertext was not modified
            bike_hash_k(rejection_secret, sigma, modified);
            if (memcmp(other_decapsulated, (i == 0) ? shared_secret : rejection_secret,
                       BIKE_SHARED_SECRET_BYTE_SIZE) != 0)
                return TEST_FAILURE;
        }
        if (n == 0 && memcmp(shared_secret, kats[0].shared_secret, BIKE_SHARED_SECRET_BYTE_SIZE) != 0)
            return TEST_FAILURE;
    }
    return TEST_SUCCESS;
}
