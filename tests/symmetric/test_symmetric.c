#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../../main/constants.h"
#include "test_symmetric.h"

// Helpers

#define MAXIMAL_LEN 160u

static uint8_t hex_digit(char c) {
    if (c >= '0' && c <= '9')
        return (uint8_t) (c - '0');
    if (c >= 'a' && c <= 'f')
        return (uint8_t) (c - 'a' + 10);
    return (uint8_t) (c - 'A' + 10);
}

// convert a string of hexadecimal digits; return the number of bytes
static size_t from_hex(uint8_t *bytes, const char *hex) {
    size_t len = strlen(hex) / 2;

    for (size_t i = 0; i < len; ++i)
        bytes[i] = (uint8_t) (16 * hex_digit(hex[2 * i]) + hex_digit(hex[2 * i + 1]));
    return len;
}

static uint8_t equals_hex(const uint8_t *bytes, const char *hex) {
    uint8_t expected[2 * MAXIMAL_LEN];
    size_t len = from_hex(expected, hex);

    return memcmp(bytes, expected, len) == 0;
}

static void random_bytes_not_secure(uint8_t *bytes, size_t size) {
    for (size_t i = 0; i < size; ++i)
        bytes[i] = (uint8_t) rand();
}

static uint8_t is_zero(const uint8_t *bytes, size_t size) {
    for (size_t i = 0; i < size; ++i) {
        if (bytes[i] != 0)
            return 0;
    }
    return 1;
}

// the message of length n used in the tests of the hash functions: byte i is 7 * i + 3
static void test_message(uint8_t *message, size_t len) {
    for (size_t i = 0; i < len; ++i)
        message[i] = (uint8_t) (7u * i + 3u);
}

static const uint16_t key_bit_sizes[3] = {128, 192, 256};

// AES

// the two multiplications in GF(2^8) agree on the 65536 pairs of operands;
// the product is commutative, 1 is neutral, and x * x^7 is the modulus without its leading term
int8_t test_symmetric_aes_gf256_multiply_pair() {
    for (uint16_t a = 0; a < 256; ++a) {
        for (uint16_t b = 0; b < 256; ++b) {
            uint8_t product = symmetric_aes_gf256_multiply((uint8_t) a, (uint8_t) b);

            if (product != symmetric_aes_gf256_multiply_not_constant_time((uint8_t) a, (uint8_t) b))
                return TEST_FAILURE;
            if (product != symmetric_aes_gf256_multiply((uint8_t) b, (uint8_t) a))
                return TEST_FAILURE;
        }
        if (symmetric_aes_gf256_multiply((uint8_t) a, 1) != a || symmetric_aes_gf256_multiply((uint8_t) a, 0) != 0)
            return TEST_FAILURE;
    }
    if (symmetric_aes_gf256_multiply(0x02, 0x80) != 0x1B)
        return TEST_FAILURE;
    // the example of FIPS 197, section 4.2: {57} * {83} = {c1}
    if (symmetric_aes_gf256_multiply(0x57, 0x83) != 0xC1)
        return TEST_FAILURE;
    return TEST_SUCCESS;
}

// the computed S-box and the table agree on the 256 inputs, and the S-box is a permutation
int8_t test_symmetric_aes_sbox_pair() {
    uint8_t seen[256] = {0};

    for (uint16_t x = 0; x < 256; ++x) {
        uint8_t y = symmetric_aes_sbox((uint8_t) x);

        if (y != symmetric_aes_sbox_not_constant_time((uint8_t) x))
            return TEST_FAILURE;
        if (seen[y])
            return TEST_FAILURE;
        seen[y] = 1;
    }
    // FIPS 197, section 5.1.1: the image of {53} is {ed}; the image of 0 is the constant of the affine map
    if (symmetric_aes_sbox(0x53) != 0xED || symmetric_aes_sbox(0x00) != 0x63)
        return TEST_FAILURE;
    return TEST_SUCCESS;
}

// FIPS 197: the example vectors of appendix C (the three key sizes), the cipher example of appendix B,
// and the last round keys of the key expansions of appendices A.1 and A.3
int8_t test_symmetric_aes_known_answers() {
    static const char *expected[3] = {
            "69c4e0d86a7b0430d8cdb78070b4c55a", "dda97ca4864cdfe06eaf70a0ec0d7191", "8ea2b7ca516745bfeafc49904b496089"
    };
    symmetric_aes_key_t expanded_key;
    uint8_t key[32], plaintext[16], ciphertext[16];

    from_hex(plaintext, "00112233445566778899aabbccddeeff");
    for (uint8_t i = 0; i < 32; ++i)
        key[i] = i;
    for (uint8_t i = 0; i < 3; ++i) {
        if (symmetric_aes_key_expansion(&expanded_key, key, key_bit_sizes[i]) != SUCCESS)
            return TEST_FAILURE;
        if (expanded_key.number_of_rounds != 10 + 2 * i)
            return TEST_FAILURE;
        symmetric_aes_encrypt_block(ciphertext, plaintext, &expanded_key);
        if (!equals_hex(ciphertext, expected[i]))
            return TEST_FAILURE;
        symmetric_aes_key_expansion_not_constant_time(&expanded_key, key, key_bit_sizes[i]);
        symmetric_aes_encrypt_block_not_constant_time(ciphertext, plaintext, &expanded_key);
        if (!equals_hex(ciphertext, expected[i]))
            return TEST_FAILURE;
    }

    from_hex(key, "2b7e151628aed2a6abf7158809cf4f3c");
    from_hex(plaintext, "3243f6a8885a308d313198a2e0370734");
    symmetric_aes_key_expansion(&expanded_key, key, 128);
    if (!equals_hex(expanded_key.round_keys + 160, "d014f9a8c9ee2589e13f0cc8b6630ca6"))
        return TEST_FAILURE;
    symmetric_aes_encrypt_block(ciphertext, plaintext, &expanded_key);
    if (!equals_hex(ciphertext, "3925841d02dc09fbdc118597196a0b32"))
        return TEST_FAILURE;

    from_hex(key, "603deb1015ca71be2b73aef0857d77811f352c073b6108d72d9810a30914dff4");
    symmetric_aes_key_expansion(&expanded_key, key, 256);
    if (!equals_hex(expanded_key.round_keys + 224, "fe4890d1e6188d0b046df344706c631e"))
        return TEST_FAILURE;

    // the other key sizes are refused
    if (symmetric_aes_key_expansion(&expanded_key, key, 64) != FAILURE
        || symmetric_aes_key_expansion_not_constant_time(&expanded_key, key, 200) != FAILURE)
        return TEST_FAILURE;
    return TEST_SUCCESS;
}

// key expansion and encryption of a block: the two versions agree for the three key sizes,
// on arbitrary inputs and on the all-zero and all-one ones; encryption in place is allowed
int8_t test_symmetric_aes_pair() {
    symmetric_aes_key_t expanded_key, other_expanded_key;
    uint8_t key[32], plaintext[16], ciphertext[16], other_ciphertext[16];

    for (uint16_t i = 0; i < 60; ++i) {
        random_bytes_not_secure(key, 32);
        random_bytes_not_secure(plaintext, 16);
        if (i < 3) {
            memset(key, 0, 32);
            memset(plaintext, 0, 16);
        } else if (i < 6) {
            memset(key, 0xFF, 32);
            memset(plaintext, 0xFF, 16);
        }
        memset(&expanded_key, 0, sizeof(expanded_key));
        memset(&other_expanded_key, 0, sizeof(other_expanded_key));
        symmetric_aes_key_expansion(&expanded_key, key, key_bit_sizes[i % 3]);
        symmetric_aes_key_expansion_not_constant_time(&other_expanded_key, key, key_bit_sizes[i % 3]);
        if (memcmp(expanded_key.round_keys, other_expanded_key.round_keys, SYMMETRIC_AES_ROUND_KEYS_BYTE_SIZE) != 0
            || expanded_key.number_of_rounds != other_expanded_key.number_of_rounds)
            return TEST_FAILURE;
        symmetric_aes_encrypt_block(ciphertext, plaintext, &expanded_key);
        symmetric_aes_encrypt_block_not_constant_time(other_ciphertext, plaintext, &expanded_key);
        if (memcmp(ciphertext, other_ciphertext, 16) != 0)
            return TEST_FAILURE;
        symmetric_aes_encrypt_block(plaintext, plaintext, &expanded_key);
        if (memcmp(ciphertext, plaintext, 16) != 0)
            return TEST_FAILURE;
    }
    return TEST_SUCCESS;
}

// Counter mode

// the two increments agree for all the lengths and all the numbers of trailing bytes equal to 0xFF,
// including the counter which wraps to zero
int8_t test_symmetric_aes_ctr_increment_pair() {
    uint8_t counter[16], other_counter[16];

    for (uint8_t len = 0; len <= 16; ++len) {
        for (uint8_t trailing = 0; trailing <= len; ++trailing) {
            random_bytes_not_secure(counter, 16);
            for (uint8_t i = 0; i < trailing; ++i)
                counter[len - 1 - i] = 0xFF;
            if (trailing < len)
                counter[len - 1 - trailing] &= 0x7F;
            memcpy(other_counter, counter, 16);
            symmetric_aes_ctr_increment(counter, len);
            symmetric_aes_ctr_increment_not_constant_time(other_counter, len);
            if (memcmp(counter, other_counter, 16) != 0)
                return TEST_FAILURE;
            // the trailing bytes are now zero
            if (!is_zero(counter + len - trailing, trailing))
                return TEST_FAILURE;
        }
    }
    from_hex(counter, "00000000000000000000000000ffffff");
    symmetric_aes_ctr_increment(counter, 16);
    if (!equals_hex(counter, "00000000000000000000000001000000"))
        return TEST_FAILURE;
    return TEST_SUCCESS;
}

// SP 800-38A, appendix F.5: CTR-AES128 (F.5.1) and CTR-AES256 (F.5.5); the decryption is the same operation
int8_t test_symmetric_aes_ctr_known_answers() {
    static const char *keys[2] = {
            "2b7e151628aed2a6abf7158809cf4f3c", "603deb1015ca71be2b73aef0857d77811f352c073b6108d72d9810a30914dff4"
    };
    static const char *expected[2] = {
            "874d6191b620e3261bef6864990db6ce9806f66b7970fdff8617187bb9fffdff"
            "5ae4df3edbd5d35e5b4f09020db03eab1e031dda2fbe03d1792170a0f3009cee",
            "601ec313775789a5b7a7f504bbf3d228f443e3ca4d62b59aca84e990cacaf5c5"
            "2b0930daa23de94ce87017ba2d84988ddfc9c58db67aada613c2dd08457941a6"
    };
    symmetric_aes_key_t expanded_key;
    uint8_t key[32], counter[16], plaintext[64], ciphertext[64], decrypted[64];

    from_hex(counter, "f0f1f2f3f4f5f6f7f8f9fafbfcfdfeff");
    from_hex(plaintext, "6bc1bee22e409f96e93d7e117393172aae2d8a571e03ac9c9eb76fac45af8e51"
                        "30c81c46a35ce411e5fbc1191a0a52eff69f2445df4f9b17ad2b417be66c3710");
    for (uint8_t i = 0; i < 2; ++i) {
        symmetric_aes_key_expansion(&expanded_key, key, (uint16_t) (4 * from_hex(key, keys[i]) * 2));
        symmetric_aes_ctr(ciphertext, plaintext, 64, &expanded_key, counter);
        if (!equals_hex(ciphertext, expected[i]))
            return TEST_FAILURE;
        symmetric_aes_ctr(decrypted, ciphertext, 64, &expanded_key, counter);
        if (memcmp(decrypted, plaintext, 64) != 0)
            return TEST_FAILURE;
    }
    return TEST_SUCCESS;
}

// the two versions of the counter mode agree for all the lengths from 0 to 50 bytes,
// with counters which produce carries, and a shorter message is a prefix of a longer one
int8_t test_symmetric_aes_ctr_pair() {
    symmetric_aes_key_t expanded_key;
    uint8_t key[32], counter[16], input[50], output[50], other_output[50], previous_output[50];

    for (uint8_t i = 0; i < 3; ++i) {
        random_bytes_not_secure(key, 32);
        random_bytes_not_secure(counter, 16);
        random_bytes_not_secure(input, 50);
        // the counter wraps around during the encryption
        if (i == 1)
            memset(counter, 0xFF, 16);
        if (i == 2)
            memset(counter + 9, 0xFF, 7);
        symmetric_aes_key_expansion(&expanded_key, key, key_bit_sizes[i]);
        for (size_t len = 0; len <= 50; ++len) {
            memset(output, 0xAA, 50);
            memset(other_output, 0xAA, 50);
            symmetric_aes_ctr(output, input, len, &expanded_key, counter);
            symmetric_aes_ctr_not_constant_time(other_output, input, len, &expanded_key, counter);
            // the bytes after the length are untouched
            if (memcmp(output, other_output, 50) != 0)
                return TEST_FAILURE;
            if (len > 0 && memcmp(output, previous_output, len - 1) != 0)
                return TEST_FAILURE;
            memcpy(previous_output, output, 50);
        }
    }
    return TEST_SUCCESS;
}

// CTR_DRBG

// The generator of the known answer tests of the NIST post-quantum submissions, instantiated as their programs do,
// with the entropy input 00 01 ... 2f and no personalization string.
// Its first 48 bytes of output are the value "seed" of the test number 0 in the response files of all the
// submissions (PQCkemKAT_*.rsp, PQCsignKAT_*.rsp). The following values (second and third call, and a generator
// with a personalization string) were computed with an independent implementation of the generator, written in
// Python on top of the AES of the package "cryptography"; this implementation reproduces the first 48 bytes as well.
int8_t test_symmetric_ctr_drbg_known_answers() {
    symmetric_ctr_drbg_t drbg;
    uint8_t entropy[SYMMETRIC_CTR_DRBG_SEED_BYTE_SIZE], personalization[SYMMETRIC_CTR_DRBG_SEED_BYTE_SIZE];
    uint8_t output[48];

    for (uint8_t i = 0; i < SYMMETRIC_CTR_DRBG_SEED_BYTE_SIZE; ++i) {
        entropy[i] = i;
        personalization[i] = (uint8_t) (SYMMETRIC_CTR_DRBG_SEED_BYTE_SIZE + i);
    }

    symmetric_ctr_drbg_instantiate(&drbg, entropy, NULL);
    if (drbg.reseed_counter != 1)
        return TEST_FAILURE;
    symmetric_ctr_drbg_generate(&drbg, output, 48);
    if (!equals_hex(output, "061550234D158C5EC95595FE04EF7A25767F2E24CC2BC479D09D86DC9ABCFDE7056A8C266F9EF97ED08541DBD2E1FFA1"))
        return TEST_FAILURE;
    symmetric_ctr_drbg_generate(&drbg, output, 48);
    if (!equals_hex(output, "d81c4d8d734fcbfbeade3d3f8a039faa2a2c9957e835ad55b22e75bf57bb556ac81adde6aeeb4a5a875c3bfcadfa958f"))
        return TEST_FAILURE;
    // a number of bytes which is not a multiple of the block size
    symmetric_ctr_drbg_generate(&drbg, output, 7);
    if (!equals_hex(output, "64335bf29e5de6"))
        return TEST_FAILURE;
    if (drbg.reseed_counter != 4)
        return TEST_FAILURE;

    symmetric_ctr_drbg_instantiate(&drbg, entropy, personalization);
    symmetric_ctr_drbg_generate(&drbg, output, 40);
    if (!equals_hex(output, "632716e962c9fe0a9474a3e69507237f265ac66de778c53f776d004234a6b7dd99c96218471ee429"))
        return TEST_FAILURE;
    return TEST_SUCCESS;
}

static uint8_t drbg_states_are_equal(const symmetric_ctr_drbg_t *a, const symmetric_ctr_drbg_t *b) {
    return memcmp(a->key, b->key, SYMMETRIC_CTR_DRBG_KEY_BYTE_SIZE) == 0
           && memcmp(a->v, b->v, SYMMETRIC_AES_BLOCK_BYTE_SIZE) == 0 && a->reseed_counter == b->reseed_counter;
}

// the two versions of the generator produce the same outputs and go through the same states,
// from arbitrary seeds, and from states whose counter v ends with bytes equal to 0xFF
// (the increment of the variable-time version treats them differently)
int8_t test_symmetric_ctr_drbg_pair() {
    symmetric_ctr_drbg_t drbg, other_drbg;
    uint8_t entropy[SYMMETRIC_CTR_DRBG_SEED_BYTE_SIZE], personalization[SYMMETRIC_CTR_DRBG_SEED_BYTE_SIZE];
    uint8_t output[70], other_output[70];
    size_t len;

    for (uint8_t i = 0; i < 12; ++i) {
        random_bytes_not_secure(entropy, SYMMETRIC_CTR_DRBG_SEED_BYTE_SIZE);
        random_bytes_not_secure(personalization, SYMMETRIC_CTR_DRBG_SEED_BYTE_SIZE);
        symmetric_ctr_drbg_instantiate(&drbg, entropy, i % 2 ? personalization : NULL);
        symmetric_ctr_drbg_instantiate_not_constant_time(&other_drbg, entropy, i % 2 ? personalization : NULL);
        if (!drbg_states_are_equal(&drbg, &other_drbg))
            return TEST_FAILURE;
        for (uint8_t j = 0; j < 4; ++j) {
            // counters with 1 to 16 trailing bytes equal to 0xFF
            if (j == 2) {
                memset(drbg.v + 16 - (i + 1), 0xFF, (size_t) i + 1);
                memcpy(other_drbg.v, drbg.v, 16);
            }
            len = (size_t) rand() % 71;
            symmetric_ctr_drbg_generate(&drbg, output, len);
            symmetric_ctr_drbg_generate_not_constant_time(&other_drbg, other_output, len);
            if (memcmp(output, other_output, len) != 0 || !drbg_states_are_equal(&drbg, &other_drbg))
                return TEST_FAILURE;
        }
    }
    return TEST_SUCCESS;
}

// GCM

// the two multiplications in GF(2^128) agree on arbitrary and on special operands (zero, all ones, a single bit);
// the product is commutative, the block 80 00 ... 00 is the neutral element, and the product of the
// indeterminate by its power 127 is the reduction polynomial
int8_t test_symmetric_gf128_multiply_pair() {
    uint8_t x[16], y[16], z[16], other_z[16], one[16] = {0x80};

    for (uint16_t i = 0; i < 300; ++i) {
        random_bytes_not_secure(x, 16);
        random_bytes_not_secure(y, 16);
        if (i == 0) memset(x, 0, 16);
        if (i == 1) memset(y, 0, 16);
        if (i == 2) memset(x, 0xFF, 16);
        if (i == 3) memset(x, 0xFF, 16), memset(y, 0xFF, 16);
        if (i >= 4 && i < 132) {
            memset(x, 0, 16);
            x[(i - 4) / 8] = (uint8_t) (0x80u >> ((i - 4) % 8));
        }
        symmetric_gf128_multiply(z, x, y);
        symmetric_gf128_multiply_not_constant_time(other_z, x, y);
        if (memcmp(z, other_z, 16) != 0)
            return TEST_FAILURE;
        symmetric_gf128_multiply(other_z, y, x);
        if (memcmp(z, other_z, 16) != 0)
            return TEST_FAILURE;
        symmetric_gf128_multiply(z, x, one);
        if (memcmp(z, x, 16) != 0)
            return TEST_FAILURE;
        // the result may be written over an operand
        memcpy(z, x, 16);
        symmetric_gf128_multiply(z, z, y);
        if (memcmp(z, other_z, 16) != 0)
            return TEST_FAILURE;
    }
    memset(x, 0, 16);
    memset(y, 0, 16);
    x[0] = 0x40;
    y[15] = 0x01;
    symmetric_gf128_multiply(z, x, y);
    if (!equals_hex(z, "e1000000000000000000000000000000"))
        return TEST_FAILURE;
    return TEST_SUCCESS;
}

typedef struct {
    const char *key;
    const char *iv;
    const char *associated_data;
    const char *plaintext;
    const char *ciphertext;
    const char *tag;
} gcm_vector_t;

#define GCM_KEY "feffe9928665731c6d6a8f9467308308"
#define GCM_PLAINTEXT_60 "d9313225f88406e5a55909c5aff5269a86a7a9531534f7da2e4c303d8a318a72" \
                         "1c3c0c95956809532fcf0e2449a6b525b16aedf5aa0de657ba637b39"
#define GCM_ASSOCIATED_DATA "feedfacedeadbeeffeedfacedeadbeefabaddad2"
#define GCM_IV_12 "cafebabefacedbaddecaf888"
#define GCM_IV_8 "cafebabefacedbad"
#define GCM_IV_60 "9313225df88406e555909c5aff5269aa6a7a9538534f7da1e4c303d2a318a728" \
                  "c3c0c95156809539fcf0e2429a6b525416aedbf5a0de6a57a637b39b"

// The test cases 1 to 6 (AES-128) and 13 to 18 (AES-256) of the specification of GCM by McGrew and Viega:
// empty plaintext, one block, four blocks, an incomplete last block with associated data,
// and initialisation vectors of 8 and of 60 bytes.
// The 12 cases were also reproduced with the AES-GCM of the Python package "cryptography".
static const gcm_vector_t gcm_vectors[] = {
        {"00000000000000000000000000000000", "000000000000000000000000", "", "", "", "58e2fccefa7e3061367f1d57a4e7455a"},
        {"00000000000000000000000000000000", "000000000000000000000000", "", "00000000000000000000000000000000",
                "0388dace60b6a392f328c2b971b2fe78", "ab6e47d42cec13bdf53a67b21257bddf"},
        {GCM_KEY, GCM_IV_12, "", GCM_PLAINTEXT_60 "1aafd255",
                "42831ec2217774244b7221b784d0d49ce3aa212f2c02a4e035c17e2329aca12e"
                "21d514b25466931c7d8f6a5aac84aa051ba30b396a0aac973d58e091473f5985", "4d5c2af327cd64a62cf35abd2ba6fab4"},
        {GCM_KEY, GCM_IV_12, GCM_ASSOCIATED_DATA, GCM_PLAINTEXT_60,
                "42831ec2217774244b7221b784d0d49ce3aa212f2c02a4e035c17e2329aca12e"
                "21d514b25466931c7d8f6a5aac84aa051ba30b396a0aac973d58e091", "5bc94fbc3221a5db94fae95ae7121a47"},
        {GCM_KEY, GCM_IV_8, GCM_ASSOCIATED_DATA, GCM_PLAINTEXT_60,
                "61353b4c2806934a777ff51fa22a4755699b2a714fcdc6f83766e5f97b6c7423"
                "73806900e49f24b22b097544d4896b424989b5e1ebac0f07c23f4598", "3612d2e79e3b0785561be14aaca2fccb"},
        {GCM_KEY, GCM_IV_60, GCM_ASSOCIATED_DATA, GCM_PLAINTEXT_60,
                "8ce24998625615b603a033aca13fb894be9112a5c3a211a8ba262a3cca7e2ca7"
                "01e4a9a4fba43c90ccdcb281d48c7c6fd62875d2aca417034c34aee5", "619cc5aefffe0bfa462af43c1699d050"},
        {"0000000000000000000000000000000000000000000000000000000000000000", "000000000000000000000000", "", "", "",
                "530f8afbc74536b9a963b4f1c4cb738b"},
        {"0000000000000000000000000000000000000000000000000000000000000000", "000000000000000000000000", "",
                "00000000000000000000000000000000", "cea7403d4d606b6e074ec5d3baf39d18", "d0d1c8a799996bf0265b98b5d48ab919"},
        {GCM_KEY GCM_KEY, GCM_IV_12, "", GCM_PLAINTEXT_60 "1aafd255",
                "522dc1f099567d07f47f37a32a84427d643a8cdcbfe5c0c97598a2bd2555d1aa"
                "8cb08e48590dbb3da7b08b1056828838c5f61e6393ba7a0abcc9f662898015ad", "b094dac5d93471bdec1a502270e3cc6c"},
        {GCM_KEY GCM_KEY, GCM_IV_12, GCM_ASSOCIATED_DATA, GCM_PLAINTEXT_60,
                "522dc1f099567d07f47f37a32a84427d643a8cdcbfe5c0c97598a2bd2555d1aa"
                "8cb08e48590dbb3da7b08b1056828838c5f61e6393ba7a0abcc9f662", "76fc6ece0f4e1768cddf8853bb2d551b"},
        {GCM_KEY GCM_KEY, GCM_IV_8, GCM_ASSOCIATED_DATA, GCM_PLAINTEXT_60,
                "c3762df1ca787d32ae47c13bf19844cbaf1ae14d0b976afac52ff7d79bba9de0"
                "feb582d33934a4f0954cc2363bc73f7862ac430e64abe499f47c9b1f", "3a337dbf46a792c45e454913fe2ea8f2"},
        {GCM_KEY GCM_KEY, GCM_IV_60, GCM_ASSOCIATED_DATA, GCM_PLAINTEXT_60,
                "5a8def2f0c9e53f1f75d7853659e2a20eeb2b22aafde6419a058ab4f6f746bf4"
                "0fc0c3b780f244452da3ebf1c5d82cdea2418997200ef82e44ae7e3f", "a44a8266ee1c8eb0c8b5d4cf5ae9f19a"}
};
#define NUMBER_OF_GCM_VECTORS (sizeof(gcm_vectors) / sizeof(gcm_vectors[0]))

typedef struct {
    symmetric_aes_key_t expanded_key;
    uint8_t iv[MAXIMAL_LEN], associated_data[MAXIMAL_LEN], plaintext[MAXIMAL_LEN], ciphertext[MAXIMAL_LEN];
    uint8_t tag[SYMMETRIC_GCM_TAG_BYTE_SIZE];
    size_t iv_len, associated_data_len, len;
} gcm_case_t;

static void load_gcm_vector(gcm_case_t *c, const gcm_vector_t *vector) {
    uint8_t key[32];

    symmetric_aes_key_expansion(&c->expanded_key, key, (uint16_t) (8 * from_hex(key, vector->key)));
    c->iv_len = from_hex(c->iv, vector->iv);
    c->associated_data_len = from_hex(c->associated_data, vector->associated_data);
    c->len = from_hex(c->plaintext, vector->plaintext);
    from_hex(c->ciphertext, vector->ciphertext);
    from_hex(c->tag, vector->tag);
}

int8_t test_symmetric_aes_gcm_known_answers() {
    gcm_case_t c;
    uint8_t output[MAXIMAL_LEN], tag[SYMMETRIC_GCM_TAG_BYTE_SIZE];

    for (uint8_t i = 0; i < NUMBER_OF_GCM_VECTORS; ++i) {
        load_gcm_vector(&c, &gcm_vectors[i]);
        symmetric_aes_gcm_encrypt(output, tag, &c.expanded_key, c.iv, c.iv_len, c.associated_data, c.associated_data_len,
                                  c.plaintext, c.len);
        if (memcmp(output, c.ciphertext, c.len) != 0 || memcmp(tag, c.tag, SYMMETRIC_GCM_TAG_BYTE_SIZE) != 0) {
            printf("\nvector %d\n", i);
            return TEST_FAILURE;
        }
        symmetric_aes_gcm_encrypt_not_constant_time(output, tag, &c.expanded_key, c.iv, c.iv_len, c.associated_data,
                                                    c.associated_data_len, c.plaintext, c.len);
        if (memcmp(output, c.ciphertext, c.len) != 0 || memcmp(tag, c.tag, SYMMETRIC_GCM_TAG_BYTE_SIZE) != 0)
            return TEST_FAILURE;
        memset(output, 0xAA, MAXIMAL_LEN);
        if (symmetric_aes_gcm_decrypt(output, &c.expanded_key, c.iv, c.iv_len, c.associated_data, c.associated_data_len,
                                      c.ciphertext, c.len, c.tag) != SUCCESS
            || memcmp(output, c.plaintext, c.len) != 0)
            return TEST_FAILURE;
        // encryption and decryption in place
        memcpy(output, c.plaintext, c.len);
        symmetric_aes_gcm_encrypt(output, tag, &c.expanded_key, c.iv, c.iv_len, c.associated_data, c.associated_data_len,
                                  output, c.len);
        if (memcmp(output, c.ciphertext, c.len) != 0)
            return TEST_FAILURE;
        if (symmetric_aes_gcm_decrypt(output, &c.expanded_key, c.iv, c.iv_len, c.associated_data, c.associated_data_len,
                                      output, c.len, tag) != SUCCESS
            || memcmp(output, c.plaintext, c.len) != 0)
            return TEST_FAILURE;
    }
    return TEST_SUCCESS;
}

// return 1 if the two decryptions refuse the input and release no byte of plaintext
static uint8_t gcm_forgery_is_rejected(const gcm_case_t *c) {
    uint8_t output[MAXIMAL_LEN];

    memset(output, 0xAA, MAXIMAL_LEN);
    if (symmetric_aes_gcm_decrypt(output, &c->expanded_key, c->iv, c->iv_len, c->associated_data, c->associated_data_len,
                                  c->ciphertext, c->len, c->tag) != FAILURE || !is_zero(output, c->len))
        return 0;
    memset(output, 0xAA, MAXIMAL_LEN);
    if (symmetric_aes_gcm_decrypt_not_constant_time(output, &c->expanded_key, c->iv, c->iv_len, c->associated_data,
                                                    c->associated_data_len, c->ciphertext, c->len, c->tag) != FAILURE
        || !is_zero(output, c->len))
        return 0;
    return 1;
}

// a change of any single bit of the tag, of the ciphertext, of the associated data or of the initialisation vector
// is detected, as well as a truncation; the output is then all zeros
int8_t test_symmetric_aes_gcm_rejects_forgeries() {
    gcm_case_t c;

    // the cases with associated data: 12 bytes and 60 bytes of initialisation vector, the two key sizes
    for (uint8_t i = 3; i < NUMBER_OF_GCM_VECTORS; i = (uint8_t) (i + (i % 6 == 3 ? 2 : 4))) {
        load_gcm_vector(&c, &gcm_vectors[i]);
        for (uint16_t bit = 0; bit < 8 * SYMMETRIC_GCM_TAG_BYTE_SIZE; ++bit) {
            c.tag[bit / 8] ^= (uint8_t) (1u << (bit % 8));
            if (!gcm_forgery_is_rejected(&c))
                return TEST_FAILURE;
            c.tag[bit / 8] ^= (uint8_t) (1u << (bit % 8));
        }
        for (uint16_t bit = 0; bit < 8 * c.len; bit = (uint16_t) (bit + 7)) {
            c.ciphertext[bit / 8] ^= (uint8_t) (1u << (bit % 8));
            if (!gcm_forgery_is_rejected(&c))
                return TEST_FAILURE;
            c.ciphertext[bit / 8] ^= (uint8_t) (1u << (bit % 8));
        }
        for (uint16_t bit = 0; bit < 8 * c.associated_data_len; bit = (uint16_t) (bit + 5)) {
            c.associated_data[bit / 8] ^= (uint8_t) (1u << (bit % 8));
            if (!gcm_forgery_is_rejected(&c))
                return TEST_FAILURE;
            c.associated_data[bit / 8] ^= (uint8_t) (1u << (bit % 8));
        }
        for (uint16_t bit = 0; bit < 8 * c.iv_len; bit = (uint16_t) (bit + 11)) {
            c.iv[bit / 8] ^= (uint8_t) (1u << (bit % 8));
            if (!gcm_forgery_is_rejected(&c))
                return TEST_FAILURE;
            c.iv[bit / 8] ^= (uint8_t) (1u << (bit % 8));
        }
        c.len--;
        if (!gcm_forgery_is_rejected(&c))
            return TEST_FAILURE;
        c.len++;
        c.associated_data_len--;
        if (!gcm_forgery_is_rejected(&c))
            return TEST_FAILURE;
    }
    return TEST_SUCCESS;
}

// the two versions of GCM agree on arbitrary inputs of all the shapes: encryption, decryption of a valid
// ciphertext, and decryption with a tag which is wrong in one byte, at each of the 16 positions
// (the comparison of the variable-time version stops there)
int8_t test_symmetric_aes_gcm_pair() {
    static gcm_case_t c;
    uint8_t key[32];
    uint8_t ciphertext[MAXIMAL_LEN], decrypted[MAXIMAL_LEN], other_decrypted[MAXIMAL_LEN];
    uint8_t tag[SYMMETRIC_GCM_TAG_BYTE_SIZE];
    uint8_t status, other_status;

    for (uint16_t i = 0; i < 96; ++i) {
        random_bytes_not_secure(key, 32);
        symmetric_aes_key_expansion(&c.expanded_key, key, key_bit_sizes[i % 3]);
        c.iv_len = (i % 4 == 0) ? 1 + (size_t) rand() % 40 : SYMMETRIC_GCM_IV_BYTE_SIZE;
        c.associated_data_len = (i % 5 == 0) ? 0 : (size_t) rand() % 40;
        c.len = (i % 7 == 0) ? 0 : (size_t) rand() % 70;
        random_bytes_not_secure(c.iv, c.iv_len);
        random_bytes_not_secure(c.associated_data, c.associated_data_len);
        random_bytes_not_secure(c.plaintext, c.len);

        symmetric_aes_gcm_encrypt(c.ciphertext, c.tag, &c.expanded_key, c.iv, c.iv_len, c.associated_data,
                                  c.associated_data_len, c.plaintext, c.len);
        symmetric_aes_gcm_encrypt_not_constant_time(ciphertext, tag, &c.expanded_key, c.iv, c.iv_len, c.associated_data,
                                                    c.associated_data_len, c.plaintext, c.len);
        if (memcmp(ciphertext, c.ciphertext, c.len) != 0 || memcmp(tag, c.tag, SYMMETRIC_GCM_TAG_BYTE_SIZE) != 0)
            return TEST_FAILURE;

        // j = 0: the valid tag; j = 1: a tag which is wrong in the byte i mod 16;
        // j = 2: the valid tag, with a modified ciphertext or a modified initialisation vector
        for (uint8_t j = 0; j < 3; ++j) {
            memcpy(c.tag, tag, SYMMETRIC_GCM_TAG_BYTE_SIZE);
            if (j == 1)
                c.tag[i % 16] ^= (uint8_t) (1 + rand() % 255);
            if (j == 2 && c.len > 0)
                c.ciphertext[(size_t) rand() % c.len] ^= 0x10;
            if (j == 2 && c.len == 0)
                c.iv[0] ^= 0x01;
            memset(decrypted, 0xAA, MAXIMAL_LEN);
            memset(other_decrypted, 0xAA, MAXIMAL_LEN);
            status = symmetric_aes_gcm_decrypt(decrypted, &c.expanded_key, c.iv, c.iv_len, c.associated_data,
                                               c.associated_data_len, c.ciphertext, c.len, c.tag);
            other_status = symmetric_aes_gcm_decrypt_not_constant_time(other_decrypted, &c.expanded_key, c.iv, c.iv_len,
                                                                       c.associated_data, c.associated_data_len,
                                                                       c.ciphertext, c.len, c.tag);
            if (status != other_status || memcmp(decrypted, other_decrypted, MAXIMAL_LEN) != 0)
                return TEST_FAILURE;
            if (j == 0 && (status != SUCCESS || memcmp(decrypted, c.plaintext, c.len) != 0))
                return TEST_FAILURE;
            if (j > 0 && (status != FAILURE || !is_zero(decrypted, c.len)))
                return TEST_FAILURE;
        }
    }
    return TEST_SUCCESS;
}

// ChaCha20 and Poly1305

#define SUNSCREEN "Ladies and Gentlemen of the class of '99: If I could offer you only one tip for the future, sunscreen would be it."
#define SUNSCREEN_LEN 114u

// RFC 8439: the block function (section 2.3.2) and the encryption (section 2.4.2)
int8_t test_symmetric_chacha20_known_answers() {
    uint8_t key[32], nonce[12], block[64], output[SUNSCREEN_LEN], decrypted[SUNSCREEN_LEN];

    for (uint8_t i = 0; i < 32; ++i)
        key[i] = i;
    from_hex(nonce, "000000090000004a00000000");
    symmetric_chacha20_block(block, key, 1, nonce);
    if (!equals_hex(block, "10f1e7e4d13b5915500fdd1fa32071c4c7d1f4c733c068030422aa9ac3d46c4e"
                           "d2826446079faa0914c2d705d98b02a2b5129cd1de164eb9cbd083e8a2503c4e"))
        return TEST_FAILURE;

    from_hex(nonce, "000000000000004a00000000");
    symmetric_chacha20(output, (const uint8_t *) SUNSCREEN, SUNSCREEN_LEN, key, 1, nonce);
    if (!equals_hex(output, "6e2e359a2568f98041ba0728dd0d6981e97e7aec1d4360c20a27afccfd9fae0b"
                            "f91b65c5524733ab8f593dabcd62b3571639d624e65152ab8f530c359f0861d8"
                            "07ca0dbf500d6a6156a38e088a22b65e52bc514d16ccf806818ce91ab7793736"
                            "5af90bbf74a35be6b40b8eedf2785e42874d"))
        return TEST_FAILURE;
    symmetric_chacha20(decrypted, output, SUNSCREEN_LEN, key, 1, nonce);
    if (memcmp(decrypted, SUNSCREEN, SUNSCREEN_LEN) != 0)
        return TEST_FAILURE;
    return TEST_SUCCESS;
}

typedef struct {
    const char *key;
    const char *message;
    const char *tag;
} poly1305_vector_t;

#define ZEROS "00000000000000000000000000000000"
#define ONES "ffffffffffffffffffffffffffffffff"

// RFC 8439: the example of section 2.5.2, and the test vectors 5 to 11 of appendix A.3, which are built to
// exercise the reductions: an accumulator equal to p, larger than p, larger than 2^130, a carry which goes
// through all the limbs. They were also reproduced with an exact computation on big integers, and with the
// Poly1305 of the Python package "cryptography".
static const poly1305_vector_t poly1305_vectors[] = {
        // the message is "Cryptographic Forum Research Group"
        {"85d6be7857556d337f4452fe42d506a80103808afb0db2fd4abff6af4149f51b",
                "43727970746f6772617068696320466f72756d2052657365617263682047726f7570", "a8061dc1305136c6c22b8baf0c0127a9"},
        {"02000000000000000000000000000000" ZEROS, ONES, "03000000000000000000000000000000"},
        {"02000000000000000000000000000000" ONES, "02000000000000000000000000000000", "03000000000000000000000000000000"},
        {"01000000000000000000000000000000" ZEROS, ONES "f0ffffffffffffffffffffffffffffff" "11000000000000000000000000000000",
                "05000000000000000000000000000000"},
        {"01000000000000000000000000000000" ZEROS, ONES "fbfefefefefefefefefefefefefefefe" "01010101010101010101010101010101",
                ZEROS},
        {"02000000000000000000000000000000" ZEROS, "fdffffffffffffffffffffffffffffff", "faffffffffffffffffffffffffffffff"},
        {"01000000000000000400000000000000" ZEROS,
                "e33594d7505e43b90000000000000000" "3394d7505e4379cd0100000000000000" ZEROS "01000000000000000000000000000000",
                "14000000000000005500000000000000"},
        {"01000000000000000400000000000000" ZEROS,
                "e33594d7505e43b90000000000000000" "3394d7505e4379cd0100000000000000" ZEROS,
                "13000000000000000000000000000000"}
};
#define NUMBER_OF_POLY1305_VECTORS (sizeof(poly1305_vectors) / sizeof(poly1305_vectors[0]))

int8_t test_symmetric_poly1305_known_answers() {
    uint8_t key[32], message[MAXIMAL_LEN], tag[16];
    size_t len;

    for (uint8_t i = 0; i < NUMBER_OF_POLY1305_VECTORS; ++i) {
        from_hex(key, poly1305_vectors[i].key);
        len = from_hex(message, poly1305_vectors[i].message);
        symmetric_poly1305(tag, message, len, key);
        if (!equals_hex(tag, poly1305_vectors[i].tag)) {
            printf("\nvector %d\n", i);
            return TEST_FAILURE;
        }
    }
    return TEST_SUCCESS;
}

#define AEAD_CIPHERTEXT "d31a8d34648e60db7b86afbc53ef7ec2a4aded51296e08fea9e2b5a736ee62d6" \
                        "3dbea45e8ca9671282fafb69da92728b1a71de0a9e060b2905d6a5b67ecd3b36" \
                        "92ddbd7f2d778b8c9803aee328091b58fab324e4fad675945585808b4831d7bc" \
                        "3ff4def08e4b7a9de576d26586cec64b6116"

// RFC 8439, section 2.8.2
int8_t test_symmetric_chacha20_poly1305_known_answers() {
    uint8_t key[32], nonce[12], associated_data[12], output[SUNSCREEN_LEN], tag[16];

    for (uint8_t i = 0; i < 32; ++i)
        key[i] = (uint8_t) (0x80u + i);
    from_hex(nonce, "070000004041424344454647");
    from_hex(associated_data, "50515253c0c1c2c3c4c5c6c7");
    symmetric_chacha20_poly1305_encrypt(output, tag, key, nonce, associated_data, 12, (const uint8_t *) SUNSCREEN, SUNSCREEN_LEN);
    if (!equals_hex(output, AEAD_CIPHERTEXT) || !equals_hex(tag, "1ae10b594f09e26a7e902ecbd0600691"))
        return TEST_FAILURE;
    // in place
    if (symmetric_chacha20_poly1305_decrypt(output, key, nonce, associated_data, 12, output, SUNSCREEN_LEN, tag) != SUCCESS
        || memcmp(output, SUNSCREEN, SUNSCREEN_LEN) != 0)
        return TEST_FAILURE;
    return TEST_SUCCESS;
}

// the two decryptions agree on arbitrary inputs: a valid ciphertext, a tag which is wrong in one byte
// at each of the 16 positions, a modified ciphertext, modified associated data, another key.
// A refused input leaves an output of zeros.
int8_t test_symmetric_chacha20_poly1305_pair() {
    uint8_t key[32], nonce[12], associated_data[40], plaintext[MAXIMAL_LEN], ciphertext[MAXIMAL_LEN];
    uint8_t decrypted[MAXIMAL_LEN], other_decrypted[MAXIMAL_LEN], tag[16], valid_tag[16];
    size_t associated_data_len, len;
    uint8_t status, other_status;

    for (uint16_t i = 0; i < 200; ++i) {
        random_bytes_not_secure(key, 32);
        random_bytes_not_secure(nonce, 12);
        associated_data_len = (i % 5 == 0) ? 0 : (size_t) rand() % 40;
        len = (i % 7 == 0) ? 0 : (size_t) rand() % MAXIMAL_LEN;
        random_bytes_not_secure(associated_data, associated_data_len);
        random_bytes_not_secure(plaintext, len);
        symmetric_chacha20_poly1305_encrypt(ciphertext, valid_tag, key, nonce, associated_data, associated_data_len, plaintext, len);

        // j = 0: the valid tag; j = 1: a tag which is wrong in the byte i mod 16;
        // j = 2: the valid tag, with a modified ciphertext or modified associated data, or with another key
        for (uint8_t j = 0; j < 3; ++j) {
            memcpy(tag, valid_tag, 16);
            if (j == 1)
                tag[i % 16] ^= (uint8_t) (1 + rand() % 255);
            if (j == 2) {
                if (len > 0 && i % 3 == 0)
                    ciphertext[(size_t) rand() % len] ^= 0x01;
                else if (associated_data_len > 0 && i % 3 == 1)
                    associated_data[(size_t) rand() % associated_data_len] ^= 0x40;
                else
                    key[0] ^= 0x80;
            }
            memset(decrypted, 0xAA, MAXIMAL_LEN);
            memset(other_decrypted, 0xAA, MAXIMAL_LEN);
            status = symmetric_chacha20_poly1305_decrypt(decrypted, key, nonce, associated_data, associated_data_len,
                                                         ciphertext, len, tag);
            other_status = symmetric_chacha20_poly1305_decrypt_not_constant_time(other_decrypted, key, nonce, associated_data,
                                                                                 associated_data_len, ciphertext, len, tag);
            if (status != other_status || memcmp(decrypted, other_decrypted, MAXIMAL_LEN) != 0)
                return TEST_FAILURE;
            if (j == 0 && (status != SUCCESS || memcmp(decrypted, plaintext, len) != 0))
                return TEST_FAILURE;
            if (j > 0 && (status != FAILURE || !is_zero(decrypted, len)))
                return TEST_FAILURE;
        }
    }
    return TEST_SUCCESS;
}

// SHA-2, HMAC, HKDF

// Known answers computed with an independent implementation (the hashlib module of Python):
// the first 8 bytes of SHA-256 and of SHA-512 of the message of the given length.
// The lengths are chosen around the block sizes (64 and 128 bytes) and around the positions
// where the padding needs one more block (55 and 111 bytes).
typedef struct {
    uint16_t len;
    uint8_t sha256[8];
    uint8_t sha512[8];
} test_sha2_known_answer_t;

static const test_sha2_known_answer_t sha2_known_answers[] = {
        {0, {0xe3, 0xb0, 0xc4, 0x42, 0x98, 0xfc, 0x1c, 0x14}, {0xcf, 0x83, 0xe1, 0x35, 0x7e, 0xef, 0xb8, 0xbd}},
        {1, {0x08, 0x4f, 0xed, 0x08, 0xb9, 0x78, 0xaf, 0x4d}, {0xe4, 0x5b, 0xf5, 0x81, 0x7d, 0xdf, 0x94, 0xaa}},
        {3, {0x6a, 0xb0, 0xdb, 0xa1, 0xf4, 0xf1, 0xdf, 0xbb}, {0x88, 0x53, 0x16, 0x7a, 0xb1, 0x4c, 0x04, 0x39}},
        {55, {0xe7, 0x31, 0x3d, 0x33, 0x3c, 0x27, 0x2e, 0x63}, {0x14, 0xfd, 0x42, 0x4b, 0x1f, 0xca, 0xde, 0xe6}},
        {56, {0x43, 0x24, 0xd6, 0x5f, 0x3c, 0x10, 0x35, 0x67}, {0x48, 0x0f, 0xa8, 0x5b, 0xe4, 0x1e, 0xf5, 0x5a}},
        {57, {0x35, 0xdf, 0x60, 0x94, 0x37, 0xdc, 0xfe, 0xa3}, {0x05, 0x82, 0xc8, 0x5f, 0xeb, 0xa6, 0x88, 0x1e}},
        {63, {0x81, 0xc8, 0x02, 0x42, 0x13, 0x2f, 0x23, 0x0c}, {0xec, 0xd4, 0x2a, 0x70, 0x3a, 0x4e, 0x93, 0xe1}},
        {64, {0x39, 0xe3, 0xd7, 0xb6, 0xb5, 0xd0, 0x75, 0xd3}, {0x8f, 0x3c, 0xc3, 0x0b, 0x3f, 0xb5, 0xbf, 0x96}},
        {65, {0xaa, 0xcc, 0xa6, 0xff, 0x74, 0xfd, 0xbb, 0x29}, {0x22, 0x05, 0x0d, 0x1b, 0x2c, 0x5b, 0xd0, 0x16}},
        {111, {0x67, 0xd9, 0x49, 0x2e, 0x62, 0x8f, 0xd3, 0x76}, {0x68, 0xcf, 0xfa, 0x6d, 0x0d, 0x76, 0xf3, 0x09}},
        {112, {0x96, 0xb9, 0x28, 0xcf, 0xf8, 0x52, 0x8d, 0xbb}, {0xd0, 0x86, 0x5c, 0x52, 0x4d, 0x1d, 0xdd, 0xf7}},
        {113, {0xcd, 0xed, 0x73, 0xee, 0xd7, 0xdf, 0x41, 0xee}, {0x60, 0x63, 0x14, 0x35, 0x3b, 0xd4, 0x19, 0xf9}},
        {119, {0x9c, 0xe7, 0x36, 0x8e, 0x4d, 0xaf, 0x32, 0x34}, {0x23, 0x6b, 0xdd, 0x7f, 0x38, 0xa6, 0x11, 0xb5}},
        {120, {0x78, 0x36, 0xb7, 0x87, 0x75, 0x7e, 0x95, 0xe5}, {0x4b, 0xd1, 0x6f, 0xef, 0xaa, 0x35, 0xcc, 0x2d}},
        {127, {0xa8, 0xd2, 0x3e, 0x75, 0xd9, 0x36, 0xf3, 0x03}, {0xe0, 0xb6, 0xa2, 0x0f, 0x1c, 0x0c, 0x88, 0x97}},
        {128, {0xd2, 0x74, 0x2f, 0x1f, 0x4a, 0xc6, 0xbb, 0x7c}, {0x99, 0xb1, 0x6f, 0x17, 0xaa, 0x0b, 0x96, 0x9a}},
        {129, {0x30, 0x7f, 0x8f, 0xc2, 0xc1, 0x62, 0x2b, 0x92}, {0xa1, 0x55, 0x6e, 0x29, 0x18, 0x57, 0x78, 0xaa}},
        {200, {0x2c, 0x7e, 0x18, 0xc9, 0x42, 0xef, 0x06, 0x5b}, {0xcc, 0xa3, 0xc0, 0x27, 0x60, 0x46, 0xef, 0x9f}},
        {500, {0xba, 0x62, 0x63, 0x14, 0xec, 0x76, 0xf1, 0xea}, {0x06, 0x1f, 0x26, 0x45, 0x77, 0x5f, 0x33, 0x68}}
};
#define NUMBER_OF_SHA2_KNOWN_ANSWERS (sizeof(sha2_known_answers) / sizeof(sha2_known_answers[0]))

#define MESSAGE_448_BITS "abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq"
#define MESSAGE_896_BITS "abcdefghbcdefghicdefghijdefghijkefghijklfghijklmghijklmnhijklmnoijklmnopjklmnopqklmnopqrlmnopqrsmnopqrstnopqrstu"

// the examples of FIPS 180-4 ("abc" and the message of 448 bits), and the known answers
int8_t test_symmetric_sha256_known_answers() {
    uint8_t message[500], digest[32];

    symmetric_sha256(digest, (const uint8_t *) "abc", 3);
    if (!equals_hex(digest, "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad"))
        return TEST_FAILURE;
    symmetric_sha256(digest, (const uint8_t *) MESSAGE_448_BITS, 56);
    if (!equals_hex(digest, "248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1"))
        return TEST_FAILURE;
    for (uint8_t i = 0; i < NUMBER_OF_SHA2_KNOWN_ANSWERS; ++i) {
        test_message(message, sha2_known_answers[i].len);
        symmetric_sha256(digest, message, sha2_known_answers[i].len);
        if (memcmp(digest, sha2_known_answers[i].sha256, 8) != 0) {
            printf("\nmessage length %d\n", sha2_known_answers[i].len);
            return TEST_FAILURE;
        }
    }
    return TEST_SUCCESS;
}

// the examples of FIPS 180-4 ("abc" and the message of 896 bits), and the known answers
int8_t test_symmetric_sha512_known_answers() {
    uint8_t message[500], digest[64];

    symmetric_sha512(digest, (const uint8_t *) "abc", 3);
    if (!equals_hex(digest, "ddaf35a193617abacc417349ae20413112e6fa4e89a97ea20a9eeee64b55d39a"
                            "2192992a274fc1a836ba3c23a3feebbd454d4423643ce80e2a9ac94fa54ca49f"))
        return TEST_FAILURE;
    symmetric_sha512(digest, (const uint8_t *) MESSAGE_896_BITS, 112);
    if (!equals_hex(digest, "8e959b75dae313da8cf4f72814fc143f8f7779c6eb9f7fa17299aeadb6889018"
                            "501d289e4900f7e4331b99dec4b5433ac7d329eeb6dd26545e96e55b874be909"))
        return TEST_FAILURE;
    for (uint8_t i = 0; i < NUMBER_OF_SHA2_KNOWN_ANSWERS; ++i) {
        test_message(message, sha2_known_answers[i].len);
        symmetric_sha512(digest, message, sha2_known_answers[i].len);
        if (memcmp(digest, sha2_known_answers[i].sha512, 8) != 0) {
            printf("\nmessage length %d\n", sha2_known_answers[i].len);
            return TEST_FAILURE;
        }
    }
    return TEST_SUCCESS;
}

// the message is given in pieces of all the sizes from 1 to 130 bytes
int8_t test_symmetric_sha256_incremental_equals_one_shot() {
    symmetric_sha256_context_t context;
    uint8_t message[500], digest[32], other_digest[32];

    test_message(message, 500);
    symmetric_sha256(digest, message, 500);
    for (uint16_t piece = 1; piece <= 130; ++piece) {
        symmetric_sha256_init(&context);
        for (uint16_t offset = 0; offset < 500; offset = (uint16_t) (offset + piece))
            symmetric_sha256_update(&context, message + offset, (size_t) (offset + piece <= 500 ? piece : 500 - offset));
        symmetric_sha256_final(&context, other_digest);
        if (memcmp(digest, other_digest, 32) != 0)
            return TEST_FAILURE;
    }
    return TEST_SUCCESS;
}

// RFC 4231: the test cases 1, 2 and 6 (a key shorter than the block, a short key, a key longer than the block)
int8_t test_symmetric_hmac_sha256_known_answers() {
    uint8_t key[131], mac[32];

    memset(key, 0x0B, 20);
    symmetric_hmac_sha256(mac, key, 20, (const uint8_t *) "Hi There", 8);
    if (!equals_hex(mac, "b0344c61d8db38535ca8afceaf0bf12b881dc200c9833da726e9376c2e32cff7"))
        return TEST_FAILURE;
    symmetric_hmac_sha256(mac, (const uint8_t *) "Jefe", 4, (const uint8_t *) "what do ya want for nothing?", 28);
    if (!equals_hex(mac, "5bdcc146bf60754e6a042426089575c75a003f089d2739839dec58b964ec3843"))
        return TEST_FAILURE;
    memset(key, 0xAA, 131);
    symmetric_hmac_sha256(mac, key, 131, (const uint8_t *) "Test Using Larger Than Block-Size Key - Hash Key First", 54);
    if (!equals_hex(mac, "60e431591ee0b67f0d8a26aacbf5b77f8e0bc6213728c5140546040f0ee37f54"))
        return TEST_FAILURE;
    return TEST_SUCCESS;
}

// RFC 5869: the test cases 1 (with salt and info) and 3 (without); a shorter output is a prefix of a longer one
int8_t test_symmetric_hkdf_sha256_known_answers() {
    static uint8_t long_output[SYMMETRIC_HKDF_SHA256_MAXIMAL_OUTPUT_BYTE_SIZE + 1];
    uint8_t secret[22], salt[13], info[10], output[42];

    memset(secret, 0x0B, 22);
    for (uint8_t i = 0; i < 13; ++i)
        salt[i] = i;
    for (uint8_t i = 0; i < 10; ++i)
        info[i] = (uint8_t) (0xF0u + i);
    if (symmetric_hkdf_sha256(output, 42, secret, 22, salt, 13, info, 10) != SUCCESS)
        return TEST_FAILURE;
    if (!equals_hex(output, "3cb25f25faacd57a90434f64d0362f2a2d2d0a90cf1a5a4c5db02d56ecc4c5bf34007208d5b887185865"))
        return TEST_FAILURE;
    if (symmetric_hkdf_sha256(output, 42, secret, 22, NULL, 0, NULL, 0) != SUCCESS)
        return TEST_FAILURE;
    if (!equals_hex(output, "8da4e775a563c18f715f802a063c5a31b8a11f5c5ee1879ec3454e5f3c738d2d9d201395faa4b61a96c8"))
        return TEST_FAILURE;

    if (symmetric_hkdf_sha256(long_output, SYMMETRIC_HKDF_SHA256_MAXIMAL_OUTPUT_BYTE_SIZE, secret, 22, NULL, 0, NULL, 0) != SUCCESS
        || memcmp(long_output, output, 42) != 0)
        return TEST_FAILURE;
    if (symmetric_hkdf_sha256(long_output, SYMMETRIC_HKDF_SHA256_MAXIMAL_OUTPUT_BYTE_SIZE + 1, secret, 22, NULL, 0, NULL, 0) != FAILURE)
        return TEST_FAILURE;
    return TEST_SUCCESS;
}
