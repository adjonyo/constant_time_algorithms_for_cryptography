#include <stdio.h>
#include <string.h>
#include "../../main/constants.h"
#include "../../src/sha3/sha3.h"
#include "example_mldsa.h"

static uint8_t public_key[MLDSA_MAX_PUBLIC_KEY_BYTE_SIZE];
static uint8_t secret_key[MLDSA_MAX_SECRET_KEY_BYTE_SIZE];
static uint8_t signature[MLDSA_MAX_SIGNATURE_BYTE_SIZE];

static void print_bytes(const char *name, const uint8_t *bytes, size_t len, size_t total_len) {
    printf("%s", name);
    for (size_t i = 0; i < len; ++i)
        printf("%02x", bytes[i]);
    printf("%s (%d bytes)\n", (len < total_len) ? "..." : "", (int) total_len);
}

// the high and low bits of a coefficient, computed without division, and the correction by a hint
int8_t example_mldsa_decompose() {
    const int32_t gamma2 = MLDSA_GAMMA2_32;
    const int32_t values[6] = {0, 261888, 261889, 4000000, 8380416 - 261888, 8380416};
    int32_t a0, a1, t0, t1;

    printf("\n");
    printf("q = %d, 2 * gamma2 = %d = (q - 1) / 16\n", MLDSA_MODULUS, 2 * gamma2);
    for (uint8_t i = 0; i < 6; ++i) {
        a1 = mldsa_decompose(&a0, values[i], gamma2);
        t1 = mldsa_power2round(&t0, values[i]);
        printf("a = %7d: Decompose: a1 = %2d, a0 = %7d;  Power2Round: a1 = %4d, a0 = %5d\n",
               values[i], a1, a0, t1, t0);
    }
    // the signer and the verifier compute two values which differ by a small z:
    // one bit of hint lets the verifier recover the high bits computed by the signer
    {
        const int32_t r = 785600, z = 200;
        uint32_t hint = mldsa_make_hint(r + z, r, gamma2);
        printf("r = %d, z = %d: HighBits(r) = %d, HighBits(r + z) = %d, hint = %d, UseHint(hint, r) = %d\n",
               r, z, mldsa_decompose(&a0, r, gamma2), mldsa_decompose(&a0, r + z, gamma2), (int) hint,
               mldsa_use_hint_not_constant_time(hint, r, gamma2));
    }
    return EXAMPLE_SUCCESS;
}

// the challenge polynomial: tau coefficients equal to 1 or -1, among 256
int8_t example_mldsa_sample_in_ball() {
    const mldsa_parameters_t *p = &mldsa_parameters_65;
    uint8_t seed[MLDSA_MAX_CHALLENGE_BYTE_SIZE];
    mldsa_polynomial_t c;
    uint16_t non_zero = 0;

    for (uint8_t i = 0; i < p->challenge_byte_size; ++i)
        seed[i] = i;
    mldsa_sample_in_ball(&c, seed, p->challenge_byte_size, p->tau);
    printf("\nchallenge polynomial of ML-DSA-65 (+ is 1, - is -1, . is 0):\n");
    for (uint16_t i = 0; i < MLDSA_DEGREE; ++i) {
        printf("%c", (c.coefficients[i] == 1) ? '+' : (c.coefficients[i] == -1) ? '-' : '.');
        if (i % 64 == 63)
            printf("\n");
        non_zero = (uint16_t) (non_zero + (c.coefficients[i] != 0));
    }
    printf("%d non-zero coefficients (tau = %d)\n", non_zero, p->tau);
    return (non_zero == p->tau) ? EXAMPLE_SUCCESS : EXAMPLE_FAILURE;
}

// ML-DSA-65: key generation, deterministic and hedged signatures with a context, verification
int8_t example_mldsa_sign_and_verify() {
    const mldsa_parameters_t *p = &mldsa_parameters_65;
    const uint8_t message[] = "Constant-time algorithms for cryptography";
    const uint8_t context[] = "example";
    // NOT SECURE: in a real application the seed and rnd come from a cryptographic random generator
    uint8_t seed[MLDSA_SEED_BYTE_SIZE], random_bytes[MLDSA_RANDOM_BYTE_SIZE] = {0};
    uint8_t valid, valid_hedged, valid_other_message, valid_other_context, valid_modified;

    for (uint8_t i = 0; i < MLDSA_SEED_BYTE_SIZE; ++i)
        seed[i] = (uint8_t) (17u * i + 3u);

    printf("\n");
    mldsa_keygen_internal(public_key, secret_key, seed, p);
    print_bytes("public key: ", public_key, 32, p->public_key_byte_size);
    printf("secret key: %d bytes\n", p->secret_key_byte_size);
    printf("message: \"%s\", context: \"%s\"\n", (const char *) message, (const char *) context);

    // deterministic variant: rnd = 0
    if (mldsa_sign(signature, secret_key, message, sizeof(message) - 1, context, sizeof(context) - 1,
                   random_bytes, p) != SUCCESS)
        return EXAMPLE_FAILURE;
    print_bytes("deterministic signature: ", signature, 32, p->signature_byte_size);
    valid = mldsa_verify(signature, public_key, message, sizeof(message) - 1, context, sizeof(context) - 1, p);
    valid_other_message = mldsa_verify(signature, public_key, message, sizeof(message) - 2, context, sizeof(context) - 1, p);
    valid_other_context = mldsa_verify(signature, public_key, message, sizeof(message) - 1, context, 0, p);
    signature[1000] ^= 0x01u;
    valid_modified = mldsa_verify(signature, public_key, message, sizeof(message) - 1, context, sizeof(context) - 1, p);
    printf("verification: %s\n", valid ? "valid" : "invalid");
    printf("verification with another message: %s\n", valid_other_message ? "valid" : "invalid");
    printf("verification with another context: %s\n", valid_other_context ? "valid" : "invalid");
    printf("verification of a modified signature: %s\n", valid_modified ? "valid" : "invalid");

    // hedged variant: rnd is random
    for (uint8_t i = 0; i < MLDSA_RANDOM_BYTE_SIZE; ++i)
        random_bytes[i] = (uint8_t) (91u * i + 7u);
    if (mldsa_sign(signature, secret_key, message, sizeof(message) - 1, context, sizeof(context) - 1,
                   random_bytes, p) != SUCCESS)
        return EXAMPLE_FAILURE;
    print_bytes("hedged signature:        ", signature, 32, p->signature_byte_size);
    valid_hedged = mldsa_verify(signature, public_key, message, sizeof(message) - 1, context, sizeof(context) - 1, p);
    printf("verification: %s\n", valid_hedged ? "valid" : "invalid");

    if (valid != SUCCESS || valid_hedged != SUCCESS || valid_other_message != FAILURE
        || valid_other_context != FAILURE || valid_modified != FAILURE)
        return EXAMPLE_FAILURE;
    return EXAMPLE_SUCCESS;
}

// the three parameter sets, with the internal interface (the message is signed as it is)
int8_t example_mldsa_parameter_sets() {
    const mldsa_parameters_t *parameters[3] = {&mldsa_parameters_44, &mldsa_parameters_65, &mldsa_parameters_87};
    const char *names[3] = {"ML-DSA-44", "ML-DSA-65", "ML-DSA-87"};
    const uint8_t message[] = "abc";
    const uint8_t seed[MLDSA_SEED_BYTE_SIZE] = {1, 2, 3};
    const uint8_t random_bytes[MLDSA_RANDOM_BYTE_SIZE] = {0};
    uint8_t valid;

    printf("\n");
    printf("           k  l  eta  tau  gamma1  gamma2   public key  secret key  signature  verification\n");
    for (uint8_t i = 0; i < 3; ++i) {
        const mldsa_parameters_t *p = parameters[i];
        mldsa_keygen_internal(public_key, secret_key, seed, p);
        if (mldsa_sign_internal(signature, secret_key, message, 3, random_bytes, p) != SUCCESS)
            return EXAMPLE_FAILURE;
        valid = mldsa_verify_internal(signature, public_key, message, 3, p);
        printf("%s  %d  %d   %d    %d  %6d  %6d    %4d        %4d        %4d     %s\n", names[i], p->k, p->l, p->eta,
               p->tau, p->gamma1, p->gamma2, p->public_key_byte_size, p->secret_key_byte_size,
               p->signature_byte_size, valid ? "valid" : "invalid");
        if (valid != SUCCESS)
            return EXAMPLE_FAILURE;
    }
    return EXAMPLE_SUCCESS;
}

// number of coefficients read by mldsa_check_norm_not_constant_time before it returns (same loop, with a counter)
static uint16_t count_coefficients_read(const mldsa_polynomial_t *a, int32_t bound) {
    for (uint16_t i = 0; i < MLDSA_DEGREE; ++i) {
        if (a->coefficients[i] >= bound || a->coefficients[i] <= -bound)
            return (uint16_t) (i + 1);
    }
    return MLDSA_DEGREE;
}

// number of bytes drawn from SHAKE256 by mldsa_sample_in_ball_not_constant_time, after the 8 bytes of signs
// (same rejection loop, with a counter)
static uint16_t count_bytes_drawn(const uint8_t *seed, uint8_t seed_byte_size, uint8_t tau) {
    sha3_context_t context;
    uint8_t signs[8], j;
    uint16_t count = 0;

    sha3_init(&context, SHA3_SHAKE256_RATE);
    sha3_absorb(&context, seed, seed_byte_size);
    sha3_finalize(&context, SHA3_DOMAIN_SHAKE);
    sha3_squeeze(&context, signs, 8);
    for (uint16_t i = (uint16_t) (MLDSA_DEGREE - tau); i < MLDSA_DEGREE; ++i) {
        do {
            sha3_squeeze(&context, &j, 1);
            count++;
        } while (j > i);
    }
    return count;
}

// constant-time functions and their variable-time siblings: same outputs, but the work done by the
// variable-time versions depends on the secret input
int8_t example_mldsa_pairs() {
    const mldsa_parameters_t *p = &mldsa_parameters_65;
    const int32_t bound = p->gamma1 - p->beta;
    const int32_t values[3] = {261889, 4000000, 8380416};
    const uint8_t message[] = "pairs";
    const uint8_t seed[MLDSA_SEED_BYTE_SIZE] = {4, 5, 6};
    const uint8_t random_bytes[MLDSA_RANDOM_BYTE_SIZE] = {0};
    static uint8_t other_signature[MLDSA_MAX_SIGNATURE_BYTE_SIZE];
    static mldsa_polynomial_t a, c, d;
    uint8_t challenge[MLDSA_MAX_CHALLENGE_BYTE_SIZE];
    int32_t a0, a1, b0, b1;
    uint32_t r, s;
    int8_t result = EXAMPLE_SUCCESS;

    printf("\n");
    printf("Decompose, with a multiplication and shifts, or with / and %% (FIPS 204):\n");
    for (uint8_t i = 0; i < 3; ++i) {
        a1 = mldsa_decompose(&a0, values[i], p->gamma2);
        b1 = mldsa_decompose_not_constant_time(&b0, values[i], p->gamma2);
        printf("  a = %7d: constant time (a1, a0) = (%2d, %7d), variable time (a1, a0) = (%2d, %7d)\n",
               values[i], a1, a0, b1, b0);
        if (a1 != b1 || a0 != b0)
            result = EXAMPLE_FAILURE;
    }

    printf("Norm check (bound = %d): one coefficient is too large, at the position 5 or 250\n", bound);
    for (uint8_t i = 0; i < 2; ++i) {
        const uint16_t position = (i == 0) ? 5 : 250;
        for (uint16_t n = 0; n < MLDSA_DEGREE; ++n)
            a.coefficients[n] = (int32_t) (n * 1000u) - 128000;
        a.coefficients[position] = -bound;
        r = mldsa_check_norm(&a, bound);
        s = mldsa_check_norm_not_constant_time(&a, bound);
        printf("  position %3d: constant time returns %d after reading %d coefficients, "
               "variable time returns %d after reading %d\n",
               position, (int) r, MLDSA_DEGREE, (int) s, count_coefficients_read(&a, bound));
        if (r != 1 || s != 1)
            result = EXAMPLE_FAILURE;
    }

    printf("SampleInBall, for two commitment hashes:\n");
    for (uint8_t i = 0; i < 2; ++i) {
        for (uint8_t n = 0; n < p->challenge_byte_size; ++n)
            challenge[n] = (uint8_t) (n + 100u * i);
        mldsa_sample_in_ball(&c, challenge, p->challenge_byte_size, p->tau);
        mldsa_sample_in_ball_not_constant_time(&d, challenge, p->challenge_byte_size, p->tau);
        printf("  hash %d: %s challenges; bytes of SHAKE256 processed: constant time %d, variable time %d\n", i,
               (memcmp(&c, &d, sizeof(c)) == 0) ? "identical" : "DIFFERENT", MLDSA_SAMPLE_IN_BALL_BYTE_SIZE,
               count_bytes_drawn(challenge, p->challenge_byte_size, p->tau));
        if (memcmp(&c, &d, sizeof(c)) != 0)
            result = EXAMPLE_FAILURE;
    }

    printf("Signature (ML-DSA-65), constant time and variable time (early exit at the first failed condition):\n");
    mldsa_keygen_internal(public_key, secret_key, seed, p);
    if (mldsa_sign_internal(signature, secret_key, message, sizeof(message) - 1, random_bytes, p) != SUCCESS
        || mldsa_sign_internal_not_constant_time(other_signature, secret_key, message, sizeof(message) - 1,
                                                 random_bytes, p) != SUCCESS)
        return EXAMPLE_FAILURE;
    print_bytes("  constant time: ", signature, 24, p->signature_byte_size);
    print_bytes("  variable time: ", other_signature, 24, p->signature_byte_size);
    printf("  the two signatures are %s\n",
           (memcmp(signature, other_signature, p->signature_byte_size) == 0) ? "identical" : "DIFFERENT");
    if (memcmp(signature, other_signature, p->signature_byte_size) != 0)
        result = EXAMPLE_FAILURE;
    return result;
}
