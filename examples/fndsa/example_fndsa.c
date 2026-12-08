#include <stdio.h>
#include <string.h>
#include "../../main/constants.h"
#include "example_fndsa.h"

static double to_double(fndsa_fpr_t x) {
    double d;

    memcpy(&d, &x, sizeof(d));
    return d;
}

static fndsa_fpr_t from_double(double d) {
    fndsa_fpr_t x;

    memcpy(&x, &d, sizeof(x));
    return x;
}

static void print_bytes(const char *name, const uint8_t *bytes, size_t len, size_t total_len) {
    printf("%s (%u bytes): ", name, (unsigned) total_len);
    for (size_t i = 0; i < len; ++i)
        printf("%02x", bytes[i]);
    printf("...\n");
}

// the emulated operations give, bit for bit, the results of the floating-point unit of the processor
int8_t example_fndsa_emulated_floating_point() {
    const fndsa_fpr_t one = FNDSA_FPR_ONE, three = fndsa_fpr_of(3), two = fndsa_fpr_of(2);
    const fndsa_fpr_t third = fndsa_fpr_div(one, three);
    const fndsa_fpr_t root = fndsa_fpr_sqrt(two);
    const fndsa_fpr_t sum = fndsa_fpr_add(from_double(0.1), from_double(0.2));
    const double native_third = 1.0 / 3.0, native_sum = 0.1 + 0.2;

    printf("\n");
    printf("1 / 3     = %.17g, bits %016llx (processor: %016llx)\n", to_double(third),
           (unsigned long long) third, (unsigned long long) from_double(native_third));
    printf("0.1 + 0.2 = %.17g, bits %016llx (processor: %016llx)\n", to_double(sum),
           (unsigned long long) sum, (unsigned long long) from_double(native_sum));
    printf("sqrt(2)   = %.17g, bits %016llx\n", to_double(root), (unsigned long long) root);
    printf("rint(2.5) = %lld, rint(3.5) = %lld, floor(-0.5) = %lld\n", (long long) fndsa_fpr_rint(from_double(2.5)),
           (long long) fndsa_fpr_rint(from_double(3.5)), (long long) fndsa_fpr_floor(from_double(-0.5)));

    if (third != from_double(native_third) || sum != from_double(native_sum))
        return EXAMPLE_FAILURE;
    return EXAMPLE_SUCCESS;
}

// histogram of the Gaussian sampler over the integers, for the center 0.3 and the standard deviation 1.5
int8_t example_fndsa_sampler_z() {
    static const uint8_t seed[7] = {'e', 'x', 'a', 'm', 'p', 'l', 'e'};
    const fndsa_fpr_t mu = from_double(0.3), inverse_sigma = fndsa_fpr_div(FNDSA_FPR_ONE, from_double(1.5));
    uint32_t count[13] = {0};
    fndsa_sampler_t sampler;
    int32_t z;

    fndsa_sampler_init(&sampler, seed, sizeof(seed));
    for (uint32_t i = 0; i < 20000; ++i) {
        z = fndsa_sampler_z(&sampler, mu, inverse_sigma);
        if (z >= -6 && z <= 6)
            count[z + 6]++;
    }
    printf("\n");
    for (int32_t k = -6; k <= 6; ++k) {
        printf("%3d: ", k);
        for (uint32_t i = 0; i < count[k + 6] / 100; ++i)
            printf("*");
        printf("\n");
    }
    return EXAMPLE_SUCCESS;
}

// encoding of the coefficients of a signature: sign, 7 low bits, high bits in unary
int8_t example_fndsa_compress() {
    static const int16_t values[6] = {0, 1, -1, 127, 128, -300};
    int16_t s[FNDSA_DEGREE] = {0}, decoded[FNDSA_DEGREE];
    uint8_t buffer[FNDSA_COMPRESSED_S2_BYTE_SIZE];

    printf("\n");
    for (uint8_t i = 0; i < 6; ++i) {
        s[0] = values[i];
        if (fndsa_compress(buffer, sizeof(buffer), s) != SUCCESS)
            return EXAMPLE_FAILURE;
        // the code of the first coefficient is at the beginning of the buffer; it is followed by the code of 0
        printf("%5d -> ", values[i]);
        for (uint8_t bit = 0; bit < 9u + (uint8_t) ((values[i] < 0 ? -values[i] : values[i]) >> 7); ++bit) {
            printf("%d", (buffer[bit / 8] >> (7 - bit % 8)) & 1);
            if (bit == 0 || bit == 7)
                printf(" ");
        }
        printf("\n");
    }
    if (fndsa_decompress(decoded, buffer, sizeof(buffer)) != SUCCESS || decoded[0] != -300)
        return EXAMPLE_FAILURE;
    return EXAMPLE_SUCCESS;
}

int8_t example_fndsa_keygen_sign_verify() {
    static const uint8_t key_seed[] = "seed of the key generation: must be random and secret";
    static const uint8_t sign_seed[] = "seed of the signature: must be random and secret";
    static const uint8_t message[] = "Falcon: Fast-Fourier lattice-based compact signatures over NTRU";
    uint8_t public_key[FNDSA_PUBLIC_KEY_BYTE_SIZE], secret_key[FNDSA_SECRET_KEY_BYTE_SIZE];
    uint8_t signature[FNDSA_SIGNATURE_BYTE_SIZE];
    // in a real use, 40 random bytes
    uint8_t nonce[FNDSA_NONCE_BYTE_SIZE] = {0x4E, 0x4F, 0x4E, 0x43, 0x45};
    uint8_t status;

    printf("\n");
    if (fndsa_keygen_not_constant_time(public_key, secret_key, key_seed, sizeof(key_seed)) != SUCCESS)
        return EXAMPLE_FAILURE;
    print_bytes("public key", public_key, 24, sizeof(public_key));
    print_bytes("secret key", secret_key, 24, sizeof(secret_key));

    if (fndsa_sign(signature, secret_key, message, sizeof(message), nonce, sign_seed, sizeof(sign_seed)) != SUCCESS)
        return EXAMPLE_FAILURE;
    print_bytes("signature", signature, 24, sizeof(signature));

    status = fndsa_verify(public_key, message, sizeof(message), signature, sizeof(signature));
    printf("verification of the signature: %s\n", status == SUCCESS ? "valid" : "invalid");
    if (status != SUCCESS)
        return EXAMPLE_FAILURE;

    signature[100] ^= 0x01u;
    status = fndsa_verify(public_key, message, sizeof(message), signature, sizeof(signature));
    printf("verification after flipping one bit of the signature: %s\n", status == SUCCESS ? "valid" : "invalid");
    if (status != FAILURE)
        return EXAMPLE_FAILURE;
    signature[100] ^= 0x01u;

    status = fndsa_verify(public_key, message, sizeof(message) - 1, signature, sizeof(signature));
    printf("verification with another message: %s\n", status == SUCCESS ? "valid" : "invalid");
    if (status != FAILURE)
        return EXAMPLE_FAILURE;
    return EXAMPLE_SUCCESS;
}

// what the verification computes: s1 = c - s2 h mod q, and the squared norm of (s1, s2)
int8_t example_fndsa_signature_norm() {
    static const uint8_t key_seed[] = "another seed";
    static const uint8_t message[] = "message";
    uint8_t public_key[FNDSA_PUBLIC_KEY_BYTE_SIZE], secret_key[FNDSA_SECRET_KEY_BYTE_SIZE];
    uint8_t signature[FNDSA_SIGNATURE_BYTE_SIZE], nonce[FNDSA_NONCE_BYTE_SIZE] = {0};
    uint16_t h[FNDSA_DEGREE], c[FNDSA_DEGREE], product[FNDSA_DEGREE];
    int16_t s1[FNDSA_DEGREE], s2[FNDSA_DEGREE];
    uint32_t norm = 0;
    size_t len = sizeof(signature);

    if (fndsa_keygen_not_constant_time(public_key, secret_key, key_seed, sizeof(key_seed)) != SUCCESS
        || fndsa_sign(signature, secret_key, message, sizeof(message), nonce, key_seed, sizeof(key_seed)) != SUCCESS)
        return EXAMPLE_FAILURE;
    if (fndsa_decode_public_key(h, public_key) != SUCCESS
        || fndsa_decompress(s2, signature + 1 + FNDSA_NONCE_BYTE_SIZE, FNDSA_COMPRESSED_S2_BYTE_SIZE) != SUCCESS)
        return EXAMPLE_FAILURE;
    fndsa_hash_to_point(c, nonce, message, sizeof(message));

    for (uint16_t i = 0; i < FNDSA_DEGREE; ++i)
        product[i] = (uint16_t) (s2[i] < 0 ? s2[i] + (int32_t) FNDSA_MODULUS : s2[i]);
    fndsa_ntt(product);
    fndsa_ntt(h);
    for (uint16_t i = 0; i < FNDSA_DEGREE; ++i)
        product[i] = fndsa_mod_q_mul(product[i], h[i]);
    fndsa_inverse_ntt(product);
    for (uint16_t i = 0; i < FNDSA_DEGREE; ++i) {
        s1[i] = fndsa_mod_q_center(fndsa_mod_q_sub(c[i], product[i]));
        norm += (uint32_t) ((int32_t) s1[i] * s1[i] + (int32_t) s2[i] * s2[i]);
    }
    while (len > 0 && signature[len - 1] == 0)
        len--;

    printf("\n");
    printf("c  = ");
    for (uint8_t i = 0; i < 10; ++i)
        printf("%5d ", c[i]);
    printf("...\ns1 = ");
    for (uint8_t i = 0; i < 10; ++i)
        printf("%5d ", s1[i]);
    printf("...\ns2 = ");
    for (uint8_t i = 0; i < 10; ++i)
        printf("%5d ", s2[i]);
    printf("...\n");
    printf("squared norm of (s1, s2) = %u, bound = %u\n", norm, FNDSA_NORM_BOUND);
    printf("signature: %u bytes, the last %u being padding\n", (unsigned) sizeof(signature), (unsigned) (sizeof(signature) - len));
    if (norm > FNDSA_NORM_BOUND)
        return EXAMPLE_FAILURE;
    return EXAMPLE_SUCCESS;
}

// Constant-time functions and their variable-time counterparts, on the same inputs: the results are equal, but the
// amount of work of the variable-time versions depends on the (secret) input. The counts printed here are
// deterministic: number of loop iterations, of table entries read, of random bytes compared.
int8_t example_fndsa_pairs() {
    // 1 - 0.5: one bit cancels; 1 - 0.999999999: thirty bits cancel
    const fndsa_fpr_t one = FNDSA_FPR_ONE;
    const fndsa_fpr_t subtrahends[2] = {from_double(0.5), from_double(0.999999999)};
    // random bytes of the base sampler: a large value u gives z0 = 0, a small one gives a large z0
    static const uint8_t base_bytes[2][9] = {
        {0xF0, 0x12, 0x34, 0x56, 0x78, 0x9A, 0xBC, 0xDE, 0xF0},
        {0x00, 0x00, 0x00, 0x00, 0x00, 0x9A, 0xBC, 0xDE, 0xF0}
    };
    // random bytes of the Bernoulli sampler, compared with the bytes of z = 2^64 ccs exp(-x):
    // for x = 12 the first two bytes of z are 00 00, like the first two random bytes
    static const uint8_t bernoulli_bytes[8] = {0x00, 0x00, 0x91, 0x5C, 0x33, 0x07, 0xE2, 0x48};
    const fndsa_fpr_t x_values[2] = {from_double(0.25), from_double(12.0)};
    const fndsa_fpr_t ccs = from_double(0.75);
    fndsa_sampler_t sampler, sampler_2;
    fndsa_fpr_t difference, difference_2;
    uint64_t mantissa;
    uint32_t shift, shift_2;
    int32_t z0, z0_2;
    uint8_t bit, bit_2;

    printf("\n1. Subtraction of doubles: normalisation of the result (shift to the left until the leading bit is 1)\n");
    for (uint8_t i = 0; i < 2; ++i) {
        difference = fndsa_fpr_sub(one, subtrahends[i]);
        difference_2 = fndsa_fpr_sub_not_constant_time(one, subtrahends[i]);
        // what the subtraction normalises: the difference of the two mantissas (53 bits, with three extra bits),
        // the second one being shifted by one position since its exponent is smaller by one
        mantissa = (1ull << 55u) - (((subtrahends[i] & 0x000FFFFFFFFFFFFFull) | (1ull << 52u)) << 2u);
        fndsa_fpr_normalize(mantissa, &shift);
        fndsa_fpr_normalize_not_constant_time(mantissa, &shift_2);
        printf("   1 - %.9f = %.9g (constant time) = %.9g (variable time)\n", to_double(subtrahends[i]),
               to_double(difference), to_double(difference_2));
        printf("      normalisation: 6 masked shifts (constant time), loop of %u iterations (variable time)\n", shift_2);
        if (difference != difference_2 || shift != shift_2)
            return EXAMPLE_FAILURE;
    }

    printf("2. Base sampler: number of entries of the table larger than a random 72-bit integer\n");
    for (uint8_t i = 0; i < 2; ++i) {
        fndsa_sampler_init_with_random_bytes(&sampler, base_bytes[i], 9);
        fndsa_sampler_init_with_random_bytes(&sampler_2, base_bytes[i], 9);
        z0 = fndsa_sampler_base(&sampler);
        z0_2 = fndsa_sampler_base_not_constant_time(&sampler_2);
        printf("   u = %02x%02x%02x...: z0 = %d (constant time, 18 entries read) = %d (variable time, %d entries read)\n",
               base_bytes[i][0], base_bytes[i][1], base_bytes[i][2], z0, z0_2, z0_2 < 18 ? z0_2 + 1 : 18);
        if (z0 != z0_2)
            return EXAMPLE_FAILURE;
    }

    printf("3. Bernoulli sampler: is a random 64-bit integer smaller than 2^64 ccs exp(-x)?\n");
    for (uint8_t i = 0; i < 2; ++i) {
        fndsa_sampler_init_with_random_bytes(&sampler, bernoulli_bytes, sizeof(bernoulli_bytes));
        fndsa_sampler_init_with_random_bytes(&sampler_2, bernoulli_bytes, sizeof(bernoulli_bytes));
        bit = fndsa_sampler_bernoulli_exp(&sampler, x_values[i], ccs);
        bit_2 = fndsa_sampler_bernoulli_exp_not_constant_time(&sampler_2, x_values[i], ccs);
        printf("   x = %5.2f: %d (constant time, %u random bytes compared) = %d (variable time, %u random bytes compared)\n",
               to_double(x_values[i]), bit, (unsigned) sampler.position, bit_2, (unsigned) sampler_2.position);
        if (bit != bit_2)
            return EXAMPLE_FAILURE;
    }

    printf("4. Reduction modulo q = %u: multiplication and shift, or division\n", FNDSA_MODULUS);
    printf("   123456789 mod q = %u (constant time) = %u (variable time, operator %%)\n",
           fndsa_mod_q_reduce(123456789u), fndsa_mod_q_reduce_not_constant_time(123456789u));
    printf("   1 / 1234 mod q = %u (constant time, 14 squarings and 13 multiplications) = %u (variable time, Euclid)\n",
           fndsa_mod_q_inverse(1234), fndsa_mod_q_inverse_not_constant_time(1234));
    if (fndsa_mod_q_reduce(123456789u) != fndsa_mod_q_reduce_not_constant_time(123456789u)
        || fndsa_mod_q_inverse(1234) != fndsa_mod_q_inverse_not_constant_time(1234))
        return EXAMPLE_FAILURE;
    return EXAMPLE_SUCCESS;
}
