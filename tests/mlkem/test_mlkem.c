#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../../main/constants.h"
#include "../../src/sha3/sha3.h"
#include "test_mlkem.h"
#include "mlkem_vectors.inc"

static const mlkem_parameters_t *const parameter_sets[3] = {&mlkem_512, &mlkem_768, &mlkem_1024};

static uint8_t encapsulation_key[MLKEM_MAXIMAL_ENCAPSULATION_KEY_BYTE_SIZE];
static uint8_t decapsulation_key[MLKEM_MAXIMAL_DECAPSULATION_KEY_BYTE_SIZE];
static uint8_t ciphertext[MLKEM_MAXIMAL_CIPHERTEXT_BYTE_SIZE];

static void random_bytes_not_secure(uint8_t *bytes, uint16_t len) {
    for (uint16_t i = 0; i < len; ++i)
        bytes[i] = (uint8_t) (rand() >> 7);
}

// return 1 if the SHA3-256 digest of the data is the expected one
static uint8_t has_digest(const uint8_t *data, uint16_t len, const uint8_t expected[32]) {
    uint8_t digest[32];

    sha3_256(digest, data, len);
    return memcmp(digest, expected, 32) == 0;
}

// the sizes of FIPS 203, Table 3
int8_t test_mlkem_sizes() {
    const uint16_t expected[3][3] = {{800, 1632, 768}, {1184, 2400, 1088}, {1568, 3168, 1568}};

    for (uint8_t i = 0; i < 3; ++i) {
        if (mlkem_encapsulation_key_byte_size(parameter_sets[i]) != expected[i][0]
            || mlkem_decapsulation_key_byte_size(parameter_sets[i]) != expected[i][1]
            || mlkem_ciphertext_byte_size(parameter_sets[i]) != expected[i][2])
            return TEST_FAILURE;
    }
    return TEST_SUCCESS;
}

int8_t test_mlkem_byte_encode_then_decode() {
    polynomial_ring_element_t a, b;
    uint8_t bytes[MLKEM_POLYNOMIAL_BYTE_SIZE];

    for (uint8_t d = 1; d <= 12; ++d) {
        for (uint16_t i = 0; i < POLYNOMIAL_RING_DEGREE; ++i)
            a.coefficients[i] = (int16_t) (rand() & ((1 << d) - 1));
        // the extreme values
        a.coefficients[0] = 0;
        a.coefficients[POLYNOMIAL_RING_DEGREE - 1] = (int16_t) ((1 << d) - 1);
        mlkem_byte_encode(bytes, &a, d);
        mlkem_byte_decode(&b, bytes, d);
        if (!polynomial_ring_are_equal(&a, &b)) {
            printf("\nd = %d\n", d);
            return TEST_FAILURE;
        }
    }
    // the first coefficient is in the least significant bits of the first byte
    memset(&a, 0, sizeof(a));
    a.coefficients[0] = 0x123;
    a.coefficients[1] = 0xABC;
    mlkem_byte_encode(bytes, &a, 12);
    if (bytes[0] != 0x23 || bytes[1] != 0xC1 || bytes[2] != 0xAB)
        return TEST_FAILURE;
    return TEST_SUCCESS;
}

int8_t test_mlkem_sample_ntt_is_in_range() {
    polynomial_ring_element_t a, b;
    uint8_t rho[MLKEM_SEED_BYTE_SIZE];

    random_bytes_not_secure(rho, MLKEM_SEED_BYTE_SIZE);
    mlkem_sample_ntt(&a, rho, 0, 1);
    mlkem_sample_ntt(&b, rho, 1, 0);
    for (uint16_t i = 0; i < POLYNOMIAL_RING_DEGREE; ++i) {
        if (a.coefficients[i] < 0 || a.coefficients[i] >= POLYNOMIAL_RING_MODULUS)
            return TEST_FAILURE;
    }
    // different indices give different polynomials
    if (polynomial_ring_are_equal(&a, &b))
        return TEST_FAILURE;
    return TEST_SUCCESS;
}

// Decrypt(Encrypt(m)) = m
int8_t test_mlkem_pke_round_trip() {
    uint8_t d[MLKEM_SEED_BYTE_SIZE], message[MLKEM_SEED_BYTE_SIZE], randomness[MLKEM_SEED_BYTE_SIZE];
    uint8_t decrypted[MLKEM_SEED_BYTE_SIZE];

    for (uint8_t i = 0; i < 3; ++i) {
        for (uint8_t j = 0; j < 5; ++j) {
            random_bytes_not_secure(d, MLKEM_SEED_BYTE_SIZE);
            random_bytes_not_secure(message, MLKEM_SEED_BYTE_SIZE);
            random_bytes_not_secure(randomness, MLKEM_SEED_BYTE_SIZE);
            mlkem_pke_keygen(encapsulation_key, decapsulation_key, parameter_sets[i], d);
            mlkem_pke_encrypt(ciphertext, parameter_sets[i], encapsulation_key, message, randomness);
            mlkem_pke_decrypt(decrypted, parameter_sets[i], decapsulation_key, ciphertext);
            if (memcmp(message, decrypted, MLKEM_SEED_BYTE_SIZE) != 0)
                return TEST_FAILURE;
        }
    }
    return TEST_SUCCESS;
}

// official vectors: key generation from the seeds d and z, for the three parameter sets
int8_t test_mlkem_keygen_known_answers() {
    const uint8_t *const d[3] = {keygen_512_d, keygen_768_d, keygen_1024_d};
    const uint8_t *const z[3] = {keygen_512_z, keygen_768_z, keygen_1024_z};
    const uint8_t *const ek_digest[3] = {keygen_512_ek_digest, keygen_768_ek_digest, keygen_1024_ek_digest};
    const uint8_t *const dk_digest[3] = {keygen_512_dk_digest, keygen_768_dk_digest, keygen_1024_dk_digest};

    for (uint8_t i = 0; i < 3; ++i) {
        mlkem_keygen_internal(encapsulation_key, decapsulation_key, parameter_sets[i], d[i], z[i]);
        if (!has_digest(encapsulation_key, mlkem_encapsulation_key_byte_size(parameter_sets[i]), ek_digest[i])
            || !has_digest(decapsulation_key, mlkem_decapsulation_key_byte_size(parameter_sets[i]), dk_digest[i])) {
            printf("\nparameter set %d\n", i);
            return TEST_FAILURE;
        }
    }
    return TEST_SUCCESS;
}

// official vector: encapsulation with a given message
int8_t test_mlkem_768_encaps_known_answer() {
    uint8_t shared_secret[MLKEM_SHARED_SECRET_BYTE_SIZE];

    mlkem_encaps_internal(ciphertext, shared_secret, &mlkem_768, encaps_768_ek, encaps_768_m);
    if (!has_digest(ciphertext, mlkem_ciphertext_byte_size(&mlkem_768), encaps_768_c_digest)
        || memcmp(shared_secret, encaps_768_k, MLKEM_SHARED_SECRET_BYTE_SIZE) != 0)
        return TEST_FAILURE;
    return TEST_SUCCESS;
}

// official vectors: decapsulation of a valid ciphertext, and of a modified one (implicit rejection)
int8_t test_mlkem_768_decaps_known_answers() {
    uint8_t shared_secret[MLKEM_SHARED_SECRET_BYTE_SIZE];

    mlkem_decaps_internal(shared_secret, &mlkem_768, decaps_768_valid_dk, decaps_768_valid_c);
    if (memcmp(shared_secret, decaps_768_valid_k, MLKEM_SHARED_SECRET_BYTE_SIZE) != 0)
        return TEST_FAILURE;
    mlkem_decaps_internal(shared_secret, &mlkem_768, decaps_768_modified_dk, decaps_768_modified_c);
    if (memcmp(shared_secret, decaps_768_modified_k, MLKEM_SHARED_SECRET_BYTE_SIZE) != 0)
        return TEST_FAILURE;
    return TEST_SUCCESS;
}

// official vector: an encapsulation key with a coefficient which is not smaller than q
int8_t test_mlkem_768_check_encapsulation_key() {
    if (mlkem_check_encapsulation_key(&mlkem_768, invalid_768_ek) != FAILURE)
        return TEST_FAILURE;
    if (mlkem_check_encapsulation_key(&mlkem_768, encaps_768_ek) != SUCCESS)
        return TEST_FAILURE;
    return TEST_SUCCESS;
}

int8_t test_mlkem_check_decapsulation_key() {
    if (mlkem_check_decapsulation_key(&mlkem_768, decaps_768_valid_dk) != SUCCESS)
        return TEST_FAILURE;
    // modify one bit of the stored hash
    memcpy(decapsulation_key, decaps_768_valid_dk, 2400);
    decapsulation_key[2400 - 64] ^= 0x01u;
    if (mlkem_check_decapsulation_key(&mlkem_768, decapsulation_key) != FAILURE)
        return TEST_FAILURE;
    return TEST_SUCCESS;
}

// the two parties obtain the same shared secret
int8_t test_mlkem_round_trip() {
    uint8_t d[MLKEM_SEED_BYTE_SIZE], z[MLKEM_SEED_BYTE_SIZE], message[MLKEM_SEED_BYTE_SIZE];
    uint8_t secret_of_sender[MLKEM_SHARED_SECRET_BYTE_SIZE], secret_of_receiver[MLKEM_SHARED_SECRET_BYTE_SIZE];

    for (uint8_t i = 0; i < 3; ++i) {
        for (uint8_t j = 0; j < 10; ++j) {
            random_bytes_not_secure(d, MLKEM_SEED_BYTE_SIZE);
            random_bytes_not_secure(z, MLKEM_SEED_BYTE_SIZE);
            random_bytes_not_secure(message, MLKEM_SEED_BYTE_SIZE);
            mlkem_keygen_internal(encapsulation_key, decapsulation_key, parameter_sets[i], d, z);
            if (mlkem_check_encapsulation_key(parameter_sets[i], encapsulation_key) != SUCCESS
                || mlkem_check_decapsulation_key(parameter_sets[i], decapsulation_key) != SUCCESS)
                return TEST_FAILURE;
            mlkem_encaps_internal(ciphertext, secret_of_sender, parameter_sets[i], encapsulation_key, message);
            mlkem_decaps_internal(secret_of_receiver, parameter_sets[i], decapsulation_key, ciphertext);
            if (memcmp(secret_of_sender, secret_of_receiver, MLKEM_SHARED_SECRET_BYTE_SIZE) != 0) {
                printf("\nparameter set %d\n", i);
                return TEST_FAILURE;
            }
        }
    }
    return TEST_SUCCESS;
}

// a modified ciphertext is decapsulated to the rejection key J(z || c), and not to the shared secret
int8_t test_mlkem_implicit_rejection() {
    uint8_t d[MLKEM_SEED_BYTE_SIZE], z[MLKEM_SEED_BYTE_SIZE], message[MLKEM_SEED_BYTE_SIZE];
    uint8_t secret_of_sender[MLKEM_SHARED_SECRET_BYTE_SIZE], secret_of_receiver[MLKEM_SHARED_SECRET_BYTE_SIZE];
    uint8_t expected[MLKEM_SHARED_SECRET_BYTE_SIZE];
    static uint8_t hash_input[MLKEM_SEED_BYTE_SIZE + MLKEM_MAXIMAL_CIPHERTEXT_BYTE_SIZE];

    for (uint8_t i = 0; i < 3; ++i) {
        const uint16_t ciphertext_byte_size = mlkem_ciphertext_byte_size(parameter_sets[i]);
        // a bit in the first part of the ciphertext, one in the second part, and the last one
        const uint16_t positions[3] = {0, (uint16_t) (ciphertext_byte_size - 100), (uint16_t) (ciphertext_byte_size - 1)};

        random_bytes_not_secure(d, MLKEM_SEED_BYTE_SIZE);
        random_bytes_not_secure(z, MLKEM_SEED_BYTE_SIZE);
        random_bytes_not_secure(message, MLKEM_SEED_BYTE_SIZE);
        mlkem_keygen_internal(encapsulation_key, decapsulation_key, parameter_sets[i], d, z);
        mlkem_encaps_internal(ciphertext, secret_of_sender, parameter_sets[i], encapsulation_key, message);

        for (uint8_t j = 0; j < 3; ++j) {
            ciphertext[positions[j]] ^= (uint8_t) (0x80u >> j);
            mlkem_decaps_internal(secret_of_receiver, parameter_sets[i], decapsulation_key, ciphertext);

            memcpy(hash_input, z, MLKEM_SEED_BYTE_SIZE);
            memcpy(hash_input + MLKEM_SEED_BYTE_SIZE, ciphertext, ciphertext_byte_size);
            sha3_shake256(expected, MLKEM_SHARED_SECRET_BYTE_SIZE, hash_input, MLKEM_SEED_BYTE_SIZE + ciphertext_byte_size);
            if (memcmp(secret_of_receiver, expected, MLKEM_SHARED_SECRET_BYTE_SIZE) != 0
                || memcmp(secret_of_receiver, secret_of_sender, MLKEM_SHARED_SECRET_BYTE_SIZE) == 0)
                return TEST_FAILURE;
            ciphertext[positions[j]] ^= (uint8_t) (0x80u >> j);
        }
        // the restored ciphertext is valid again
        mlkem_decaps_internal(secret_of_receiver, parameter_sets[i], decapsulation_key, ciphertext);
        if (memcmp(secret_of_receiver, secret_of_sender, MLKEM_SHARED_SECRET_BYTE_SIZE) != 0)
            return TEST_FAILURE;
    }
    return TEST_SUCCESS;
}

// constant-time functions and their variable-time counterparts

static uint8_t encapsulation_key_2[MLKEM_MAXIMAL_ENCAPSULATION_KEY_BYTE_SIZE];
static uint8_t decapsulation_key_2[MLKEM_MAXIMAL_DECAPSULATION_KEY_BYTE_SIZE];
static uint8_t ciphertext_2[MLKEM_MAXIMAL_CIPHERTEXT_BYTE_SIZE];

// the two versions generate the same keys and the same ciphertexts, including on the official vectors
int8_t test_mlkem_keygen_and_encaps_pair() {
    uint8_t d[MLKEM_SEED_BYTE_SIZE], z[MLKEM_SEED_BYTE_SIZE], message[MLKEM_SEED_BYTE_SIZE];
    uint8_t secret_1[MLKEM_SHARED_SECRET_BYTE_SIZE], secret_2[MLKEM_SHARED_SECRET_BYTE_SIZE];

    for (uint8_t i = 0; i < 3; ++i) {
        const uint16_t ek_size = mlkem_encapsulation_key_byte_size(parameter_sets[i]);
        const uint16_t dk_size = mlkem_decapsulation_key_byte_size(parameter_sets[i]);
        const uint16_t c_size = mlkem_ciphertext_byte_size(parameter_sets[i]);

        for (uint8_t j = 0; j < 8; ++j) {
            random_bytes_not_secure(d, MLKEM_SEED_BYTE_SIZE);
            random_bytes_not_secure(z, MLKEM_SEED_BYTE_SIZE);
            random_bytes_not_secure(message, MLKEM_SEED_BYTE_SIZE);
            // the all zeros and the all ones message
            if (j < 2)
                memset(message, j ? 0xFF : 0x00, MLKEM_SEED_BYTE_SIZE);
            mlkem_keygen_internal(encapsulation_key, decapsulation_key, parameter_sets[i], d, z);
            mlkem_keygen_internal_not_constant_time(encapsulation_key_2, decapsulation_key_2, parameter_sets[i], d, z);
            if (memcmp(encapsulation_key, encapsulation_key_2, ek_size) != 0
                || memcmp(decapsulation_key, decapsulation_key_2, dk_size) != 0)
                return TEST_FAILURE;
            mlkem_encaps_internal(ciphertext, secret_1, parameter_sets[i], encapsulation_key, message);
            mlkem_encaps_internal_not_constant_time(ciphertext_2, secret_2, parameter_sets[i], encapsulation_key, message);
            if (memcmp(ciphertext, ciphertext_2, c_size) != 0
                || memcmp(secret_1, secret_2, MLKEM_SHARED_SECRET_BYTE_SIZE) != 0)
                return TEST_FAILURE;
        }
    }
    // official vectors, with the variable-time version
    mlkem_keygen_internal_not_constant_time(encapsulation_key, decapsulation_key, &mlkem_768, keygen_768_d, keygen_768_z);
    if (!has_digest(encapsulation_key, 1184, keygen_768_ek_digest) || !has_digest(decapsulation_key, 2400, keygen_768_dk_digest))
        return TEST_FAILURE;
    mlkem_encaps_internal_not_constant_time(ciphertext, secret_1, &mlkem_768, encaps_768_ek, encaps_768_m);
    if (!has_digest(ciphertext, 1088, encaps_768_c_digest) || memcmp(secret_1, encaps_768_k, 32) != 0)
        return TEST_FAILURE;
    return TEST_SUCCESS;
}

// the two decapsulations return the same shared secret, on valid and on invalid ciphertexts
int8_t test_mlkem_decaps_pair() {
    uint8_t d[MLKEM_SEED_BYTE_SIZE], z[MLKEM_SEED_BYTE_SIZE], message[MLKEM_SEED_BYTE_SIZE];
    uint8_t secret_1[MLKEM_SHARED_SECRET_BYTE_SIZE], secret_2[MLKEM_SHARED_SECRET_BYTE_SIZE];
    uint8_t secret_of_sender[MLKEM_SHARED_SECRET_BYTE_SIZE];

    for (uint8_t i = 0; i < 3; ++i) {
        const uint16_t c_size = mlkem_ciphertext_byte_size(parameter_sets[i]);

        random_bytes_not_secure(d, MLKEM_SEED_BYTE_SIZE);
        random_bytes_not_secure(z, MLKEM_SEED_BYTE_SIZE);
        random_bytes_not_secure(message, MLKEM_SEED_BYTE_SIZE);
        mlkem_keygen_internal(encapsulation_key, decapsulation_key, parameter_sets[i], d, z);
        mlkem_encaps_internal(ciphertext, secret_of_sender, parameter_sets[i], encapsulation_key, message);

        // 0: valid; 1..3: one bit modified in the first byte, in the middle, in the last byte;
        // 4: random ciphertext; 5: all zeros; 6: all ones
        for (uint8_t t = 0; t < 7; ++t) {
            memcpy(ciphertext_2, ciphertext, c_size);
            if (t == 1) ciphertext_2[0] ^= 0x01u;
            if (t == 2) ciphertext_2[c_size / 2] ^= 0x10u;
            if (t == 3) ciphertext_2[c_size - 1] ^= 0x80u;
            if (t == 4) random_bytes_not_secure(ciphertext_2, c_size);
            if (t == 5) memset(ciphertext_2, 0x00, c_size);
            if (t == 6) memset(ciphertext_2, 0xFF, c_size);
            mlkem_decaps_internal(secret_1, parameter_sets[i], decapsulation_key, ciphertext_2);
            mlkem_decaps_internal_not_constant_time(secret_2, parameter_sets[i], decapsulation_key, ciphertext_2);
            if (memcmp(secret_1, secret_2, MLKEM_SHARED_SECRET_BYTE_SIZE) != 0) {
                printf("\nparameter set %d, case %d\n", i, t);
                return TEST_FAILURE;
            }
            if ((t == 0) != (memcmp(secret_1, secret_of_sender, MLKEM_SHARED_SECRET_BYTE_SIZE) == 0))
                return TEST_FAILURE;
        }
    }
    // official vectors, with the variable-time version: a valid and a modified ciphertext
    mlkem_decaps_internal_not_constant_time(secret_1, &mlkem_768, decaps_768_valid_dk, decaps_768_valid_c);
    if (memcmp(secret_1, decaps_768_valid_k, MLKEM_SHARED_SECRET_BYTE_SIZE) != 0)
        return TEST_FAILURE;
    mlkem_decaps_internal_not_constant_time(secret_1, &mlkem_768, decaps_768_modified_dk, decaps_768_modified_c);
    if (memcmp(secret_1, decaps_768_modified_k, MLKEM_SHARED_SECRET_BYTE_SIZE) != 0)
        return TEST_FAILURE;
    return TEST_SUCCESS;
}
