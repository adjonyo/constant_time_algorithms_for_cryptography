#include <main/constants.h>

#include "mlkem.h"
#include "../lattice/lattice.h"
#include "../sha3/sha3.h"
#include "../utils/utils.h"

// Parameter sets

const mlkem_parameters_t mlkem_512 = {2, 3, 2, 10, 4};
const mlkem_parameters_t mlkem_768 = {3, 2, 2, 10, 4};
const mlkem_parameters_t mlkem_1024 = {4, 2, 2, 11, 5};

// Sizes

uint16_t mlkem_encapsulation_key_byte_size(const mlkem_parameters_t *parameters) {
    return (uint16_t) MLKEM_ENCAPSULATION_KEY_BYTE_SIZE(parameters->k);
}

uint16_t mlkem_decapsulation_key_byte_size(const mlkem_parameters_t *parameters) {
    return (uint16_t) MLKEM_DECAPSULATION_KEY_BYTE_SIZE(parameters->k);
}

uint16_t mlkem_ciphertext_byte_size(const mlkem_parameters_t *parameters) {
    return (uint16_t) MLKEM_CIPHERTEXT_BYTE_SIZE(parameters->k, parameters->du, parameters->dv);
}

// The secret-dependent building blocks used by the scheme: the constant-time ones, or their variable-time counterparts.
// Which of the two tables is used is a public choice of the caller.
typedef struct {
    uint8_t (*sample_centered_binomial)(polynomial_ring_element_t *, const uint8_t *);
    uint8_t (*sample_centered_binomial_eta3)(polynomial_ring_element_t *, const uint8_t *);
    uint16_t (*compress)(uint16_t, uint8_t);
    uint8_t (*message_to_polynomial)(polynomial_ring_element_t *, const uint8_t *);
    uint8_t (*polynomial_to_message)(uint8_t *, const polynomial_ring_element_t *);
    int16_t (*to_positive)(int16_t);
    uint8_t (*implicit_rejection)(uint8_t *, const uint8_t *, const uint8_t *, const uint8_t *, uint16_t);
} mlkem_operations_t;

static const mlkem_operations_t mlkem_constant_time_operations = {
        lattice_sample_centered_binomial, lattice_sample_centered_binomial_eta3, lattice_compress,
        lattice_message_to_polynomial, lattice_polynomial_to_message, polynomial_ring_to_positive,
        lattice_implicit_rejection
};

static const mlkem_operations_t mlkem_variable_time_operations = {
        lattice_sample_centered_binomial_not_constant_time, lattice_sample_centered_binomial_eta3_not_constant_time,
        lattice_compress_not_constant_time, lattice_message_to_polynomial_not_constant_time,
        lattice_polynomial_to_message_not_constant_time, polynomial_ring_to_positive_not_constant_time,
        lattice_implicit_rejection_not_constant_time
};

// Encoding

// pack the d least significant bits of each of the 256 coefficients, for 1 <= d <= 12
// The positions of the bits are public: only the values of the coefficients are secret.
uint8_t mlkem_byte_encode(uint8_t *bytes, const polynomial_ring_element_t *a, uint8_t d) {
    uint32_t buffer = 0;
    uint8_t bits_in_buffer = 0;
    uint16_t position = 0;

    for (uint16_t i = 0; i < POLYNOMIAL_RING_DEGREE; ++i) {
        buffer |= ((uint32_t) (uint16_t) a->coefficients[i] & ((1u << d) - 1u)) << bits_in_buffer;
        bits_in_buffer = (uint8_t) (bits_in_buffer + d);
        while (bits_in_buffer >= 8) {
            bytes[position++] = (uint8_t) buffer;
            buffer >>= 8u;
            bits_in_buffer = (uint8_t) (bits_in_buffer - 8);
        }
    }
    return SUCCESS;
}

// inverse of mlkem_byte_encode: the coefficients are in [0, 2^d)
uint8_t mlkem_byte_decode(polynomial_ring_element_t *a, const uint8_t *bytes, uint8_t d) {
    uint32_t buffer = 0;
    uint8_t bits_in_buffer = 0;
    uint16_t position = 0;

    for (uint16_t i = 0; i < POLYNOMIAL_RING_DEGREE; ++i) {
        while (bits_in_buffer < d) {
            buffer |= (uint32_t) bytes[position++] << bits_in_buffer;
            bits_in_buffer = (uint8_t) (bits_in_buffer + 8);
        }
        a->coefficients[i] = (int16_t) (buffer & ((1u << d) - 1u));
        buffer >>= d;
        bits_in_buffer = (uint8_t) (bits_in_buffer - d);
    }
    return SUCCESS;
}

// a = Compress_d(a), coefficient by coefficient; the input coefficients have to be in [0, q)
static void mlkem_compress(polynomial_ring_element_t *a, uint8_t d, const mlkem_operations_t *operations) {
    for (uint16_t i = 0; i < POLYNOMIAL_RING_DEGREE; ++i)
        a->coefficients[i] = (int16_t) operations->compress((uint16_t) a->coefficients[i], d);
}

// reduce all the coefficients of a to the interval [0, q)
static void mlkem_to_canonical(polynomial_ring_element_t *a, const mlkem_operations_t *operations) {
    for (uint16_t i = 0; i < POLYNOMIAL_RING_DEGREE; ++i)
        a->coefficients[i] = operations->to_positive(polynomial_ring_barrett_reduce(a->coefficients[i]));
}

// a = Decompress_d(a), coefficient by coefficient
static void mlkem_decompress(polynomial_ring_element_t *a, uint8_t d) {
    for (uint16_t i = 0; i < POLYNOMIAL_RING_DEGREE; ++i)
        a->coefficients[i] = (int16_t) lattice_decompress((uint16_t) a->coefficients[i], d);
}

// Sampling

// sample a polynomial in the NTT domain with uniform coefficients in [0, q), from the public seed rho
// (the algorithm SampleNTT of FIPS 203).
// This is a rejection sampling, with a variable number of iterations and branches on the sampled values:
// it is allowed because the seed rho is part of the public key, so that all the values handled here are public.
uint8_t mlkem_sample_ntt(polynomial_ring_element_t *a, const uint8_t rho[MLKEM_SEED_BYTE_SIZE], uint8_t j, uint8_t i) {
    sha3_context_t context;
    uint8_t indices[2] = {j, i};
    uint8_t block[3];
    uint16_t d1, d2;
    uint16_t count = 0;

    sha3_init(&context, SHA3_SHAKE128_RATE);
    sha3_absorb(&context, rho, MLKEM_SEED_BYTE_SIZE);
    sha3_absorb(&context, indices, 2);
    sha3_finalize(&context, SHA3_DOMAIN_SHAKE);

    while (count < POLYNOMIAL_RING_DEGREE) {
        sha3_squeeze(&context, block, 3);
        d1 = (uint16_t) (block[0] | ((uint16_t) (block[1] & 0x0Fu) << 8u));
        d2 = (uint16_t) ((block[1] >> 4u) | ((uint16_t) block[2] << 4u));
        if (d1 < POLYNOMIAL_RING_MODULUS)
            a->coefficients[count++] = (int16_t) d1;
        if (d2 < POLYNOMIAL_RING_MODULUS && count < POLYNOMIAL_RING_DEGREE)
            a->coefficients[count++] = (int16_t) d2;
    }
    return SUCCESS;
}

// sample a polynomial with small coefficients from the secret seed sigma and the counter:
// the pseudorandom function is SHAKE256, and its output is given to the centered binomial sampler.
// eta is a public parameter, equal to 2 or 3.
static void mlkem_sample_noise_with(polynomial_ring_element_t *a, const uint8_t sigma[MLKEM_SEED_BYTE_SIZE], uint8_t counter,
                                    uint8_t eta, const mlkem_operations_t *operations) {
    uint8_t input[MLKEM_SEED_BYTE_SIZE + 1];
    uint8_t random_bytes[LATTICE_CENTERED_BINOMIAL_ETA3_RANDOM_BYTE_SIZE];

    for (uint8_t i = 0; i < MLKEM_SEED_BYTE_SIZE; ++i)
        input[i] = sigma[i];
    input[MLKEM_SEED_BYTE_SIZE] = counter;

    sha3_shake256(random_bytes, 64u * eta, input, sizeof(input));
    if (eta == 3)
        operations->sample_centered_binomial_eta3(a, random_bytes);
    else
        operations->sample_centered_binomial(a, random_bytes);

    utils_secure_zero(input, sizeof(input));
    utils_secure_zero(random_bytes, sizeof(random_bytes));
}

uint8_t mlkem_sample_noise(polynomial_ring_element_t *a, const uint8_t sigma[MLKEM_SEED_BYTE_SIZE], uint8_t counter, uint8_t eta) {
    mlkem_sample_noise_with(a, sigma, counter, eta, &mlkem_constant_time_operations);
    return SUCCESS;
}

// Vectors of polynomials

// c = sum of a[i] * b[i], for vectors a and b of k polynomials in the NTT domain.
// The coefficients of a and b have to be bounded by q in absolute value;
// the coefficients of c are multiplied by 2^(-16), and are in [-(q-1)/2, (q-1)/2].
static void mlkem_inner_product(polynomial_ring_element_t *c, const polynomial_ring_element_t *a,
                                const polynomial_ring_element_t *b, uint8_t k) {
    polynomial_ring_element_t product;

    polynomial_ring_mul_ntt_domain(c, &a[0], &b[0]);
    for (uint8_t i = 1; i < k; ++i) {
        polynomial_ring_mul_ntt_domain(&product, &a[i], &b[i]);
        // lazy reduction: each product is bounded by 2q, and at most 4 of them are added
        polynomial_ring_add(c, c, &product);
    }
    polynomial_ring_reduce(c);
    utils_secure_zero(&product, sizeof(product));
}

// a = a * 2^16 mod q: removes the factor 2^(-16) left by mlkem_inner_product
static void mlkem_to_montgomery(polynomial_ring_element_t *a) {
    for (uint16_t i = 0; i < POLYNOMIAL_RING_DEGREE; ++i)
        a->coefficients[i] = polynomial_ring_coefficient_mul(a->coefficients[i], POLYNOMIAL_RING_MONTGOMERY_FACTOR_SQUARED);
}

// Public-key encryption (K-PKE)

// K-PKE.KeyGen: the seed d is secret
static void mlkem_pke_keygen_with(uint8_t *encryption_key, uint8_t *decryption_key, const mlkem_parameters_t *parameters,
                                  const uint8_t d[MLKEM_SEED_BYTE_SIZE], const mlkem_operations_t *operations) {
    const uint8_t k = parameters->k;
    polynomial_ring_element_t s[MLKEM_MAXIMAL_RANK], e, row[MLKEM_MAXIMAL_RANK], t;
    uint8_t input[MLKEM_SEED_BYTE_SIZE + 1];
    uint8_t seeds[2 * MLKEM_SEED_BYTE_SIZE];
    const uint8_t *rho = seeds, *sigma = seeds + MLKEM_SEED_BYTE_SIZE;

    // (rho, sigma) = G(d || k): rho is public, sigma is secret
    for (uint8_t i = 0; i < MLKEM_SEED_BYTE_SIZE; ++i)
        input[i] = d[i];
    input[MLKEM_SEED_BYTE_SIZE] = k;
    sha3_512(seeds, input, sizeof(input));

    // the secret vector s, in the NTT domain
    for (uint8_t i = 0; i < k; ++i) {
        mlkem_sample_noise_with(&s[i], sigma, i, parameters->eta1, operations);
        polynomial_ring_ntt(&s[i]);
        polynomial_ring_reduce(&s[i]);
    }

    // t = A * s + e, one row of the public matrix A at a time
    for (uint8_t i = 0; i < k; ++i) {
        for (uint8_t j = 0; j < k; ++j)
            mlkem_sample_ntt(&row[j], rho, j, i);
        mlkem_inner_product(&t, row, s, k);
        mlkem_to_montgomery(&t);

        mlkem_sample_noise_with(&e, sigma, (uint8_t) (k + i), parameters->eta1, operations);
        polynomial_ring_ntt(&e);
        polynomial_ring_add(&t, &t, &e);
        mlkem_to_canonical(&t, operations);
        mlkem_byte_encode(encryption_key + MLKEM_POLYNOMIAL_BYTE_SIZE * i, &t, 12);
    }
    for (uint8_t i = 0; i < MLKEM_SEED_BYTE_SIZE; ++i)
        encryption_key[MLKEM_POLYNOMIAL_BYTE_SIZE * k + i] = rho[i];

    for (uint8_t i = 0; i < k; ++i) {
        mlkem_to_canonical(&s[i], operations);
        mlkem_byte_encode(decryption_key + MLKEM_POLYNOMIAL_BYTE_SIZE * i, &s[i], 12);
    }

    utils_secure_zero(s, sizeof(s));
    utils_secure_zero(&e, sizeof(e));
    utils_secure_zero(&t, sizeof(t));
    utils_secure_zero(input, sizeof(input));
    utils_secure_zero(seeds, sizeof(seeds));
}

// K-PKE.Encrypt.
// During the decapsulation this function is called on the decrypted message, with the randomness derived from it:
// the message, the randomness and all the intermediate values are secret, including the values which are compressed.
// Only the encryption key, and the matrix A which is expanded from it, are public.
static void mlkem_pke_encrypt_with(uint8_t *ciphertext, const mlkem_parameters_t *parameters, const uint8_t *encryption_key,
                                   const uint8_t message[MLKEM_SEED_BYTE_SIZE], const uint8_t randomness[MLKEM_SEED_BYTE_SIZE],
                                   const mlkem_operations_t *operations) {
    const uint8_t k = parameters->k;
    const uint8_t *rho = encryption_key + MLKEM_POLYNOMIAL_BYTE_SIZE * k;
    polynomial_ring_element_t t[MLKEM_MAXIMAL_RANK], y[MLKEM_MAXIMAL_RANK], column[MLKEM_MAXIMAL_RANK], u, v, noise;
    const uint16_t u_byte_size = (uint16_t) (32u * parameters->du);

    for (uint8_t i = 0; i < k; ++i) {
        mlkem_byte_decode(&t[i], encryption_key + MLKEM_POLYNOMIAL_BYTE_SIZE * i, 12);
        // a 12-bit value can be larger than q
        polynomial_ring_reduce(&t[i]);
    }

    for (uint8_t i = 0; i < k; ++i) {
        mlkem_sample_noise_with(&y[i], randomness, i, parameters->eta1, operations);
        polynomial_ring_ntt(&y[i]);
        polynomial_ring_reduce(&y[i]);
    }

    // u = A^T * y + e1, compressed to du bits
    for (uint8_t i = 0; i < k; ++i) {
        // the i-th column of A is the i-th row of its transpose
        for (uint8_t j = 0; j < k; ++j)
            mlkem_sample_ntt(&column[j], rho, i, j);
        mlkem_inner_product(&u, column, y, k);
        polynomial_ring_inverse_ntt(&u);

        mlkem_sample_noise_with(&noise, randomness, (uint8_t) (k + i), parameters->eta2, operations);
        polynomial_ring_add(&u, &u, &noise);
        // the compression needs the representative in [0, q)
        mlkem_to_canonical(&u, operations);
        mlkem_compress(&u, parameters->du, operations);
        mlkem_byte_encode(ciphertext + u_byte_size * i, &u, parameters->du);
    }

    // v = t^T * y + e2 + Encode(message), compressed to dv bits
    mlkem_inner_product(&v, t, y, k);
    polynomial_ring_inverse_ntt(&v);
    mlkem_sample_noise_with(&noise, randomness, (uint8_t) (2u * k), parameters->eta2, operations);
    polynomial_ring_add(&v, &v, &noise);
    operations->message_to_polynomial(&noise, message);
    polynomial_ring_add(&v, &v, &noise);
    mlkem_to_canonical(&v, operations);
    mlkem_compress(&v, parameters->dv, operations);
    mlkem_byte_encode(ciphertext + u_byte_size * k, &v, parameters->dv);

    utils_secure_zero(y, sizeof(y));
    utils_secure_zero(&u, sizeof(u));
    utils_secure_zero(&v, sizeof(v));
    utils_secure_zero(&noise, sizeof(noise));
}

// K-PKE.Decrypt
static void mlkem_pke_decrypt_with(uint8_t message[MLKEM_SEED_BYTE_SIZE], const mlkem_parameters_t *parameters,
                                   const uint8_t *decryption_key, const uint8_t *ciphertext,
                                   const mlkem_operations_t *operations) {
    const uint8_t k = parameters->k;
    polynomial_ring_element_t s[MLKEM_MAXIMAL_RANK], u[MLKEM_MAXIMAL_RANK], v, w;
    const uint16_t u_byte_size = (uint16_t) (32u * parameters->du);

    for (uint8_t i = 0; i < k; ++i) {
        mlkem_byte_decode(&u[i], ciphertext + u_byte_size * i, parameters->du);
        mlkem_decompress(&u[i], parameters->du);
        polynomial_ring_ntt(&u[i]);
        polynomial_ring_reduce(&u[i]);

        mlkem_byte_decode(&s[i], decryption_key + MLKEM_POLYNOMIAL_BYTE_SIZE * i, 12);
        polynomial_ring_reduce(&s[i]);
    }
    mlkem_byte_decode(&v, ciphertext + u_byte_size * k, parameters->dv);
    mlkem_decompress(&v, parameters->dv);

    // w = v - s^T * u
    mlkem_inner_product(&w, s, u, k);
    polynomial_ring_inverse_ntt(&w);
    polynomial_ring_sub(&w, &v, &w);
    mlkem_to_canonical(&w, operations);

    // each coefficient is decoded to the bit 1 if it is closer to q/2 than to 0, without any division
    operations->polynomial_to_message(message, &w);

    utils_secure_zero(s, sizeof(s));
    utils_secure_zero(&w, sizeof(w));
}

uint8_t mlkem_pke_keygen(uint8_t *encryption_key, uint8_t *decryption_key, const mlkem_parameters_t *parameters,
                         const uint8_t d[MLKEM_SEED_BYTE_SIZE]) {
    mlkem_pke_keygen_with(encryption_key, decryption_key, parameters, d, &mlkem_constant_time_operations);
    return SUCCESS;
}

uint8_t mlkem_pke_encrypt(uint8_t *ciphertext, const mlkem_parameters_t *parameters, const uint8_t *encryption_key,
                          const uint8_t message[MLKEM_SEED_BYTE_SIZE], const uint8_t randomness[MLKEM_SEED_BYTE_SIZE]) {
    mlkem_pke_encrypt_with(ciphertext, parameters, encryption_key, message, randomness, &mlkem_constant_time_operations);
    return SUCCESS;
}

uint8_t mlkem_pke_decrypt(uint8_t message[MLKEM_SEED_BYTE_SIZE], const mlkem_parameters_t *parameters,
                          const uint8_t *decryption_key, const uint8_t *ciphertext) {
    mlkem_pke_decrypt_with(message, parameters, decryption_key, ciphertext, &mlkem_constant_time_operations);
    return SUCCESS;
}

// Key-encapsulation mechanism

// ML-KEM.KeyGen_internal
// decapsulation key = decryption key || encapsulation key || H(encapsulation key) || z
static void mlkem_keygen_with(uint8_t *encapsulation_key, uint8_t *decapsulation_key, const mlkem_parameters_t *parameters,
                              const uint8_t d[MLKEM_SEED_BYTE_SIZE], const uint8_t z[MLKEM_SEED_BYTE_SIZE],
                              const mlkem_operations_t *operations) {
    const uint16_t decryption_key_byte_size = (uint16_t) MLKEM_DECRYPTION_KEY_BYTE_SIZE(parameters->k);
    const uint16_t encapsulation_key_byte_size = mlkem_encapsulation_key_byte_size(parameters);
    uint8_t *position = decapsulation_key + decryption_key_byte_size;

    mlkem_pke_keygen_with(encapsulation_key, decapsulation_key, parameters, d, operations);
    for (uint16_t i = 0; i < encapsulation_key_byte_size; ++i)
        position[i] = encapsulation_key[i];
    position += encapsulation_key_byte_size;
    sha3_256(position, encapsulation_key, encapsulation_key_byte_size);
    position += MLKEM_SEED_BYTE_SIZE;
    for (uint8_t i = 0; i < MLKEM_SEED_BYTE_SIZE; ++i)
        position[i] = z[i];
}

uint8_t mlkem_keygen_internal(uint8_t *encapsulation_key, uint8_t *decapsulation_key, const mlkem_parameters_t *parameters,
                              const uint8_t d[MLKEM_SEED_BYTE_SIZE], const uint8_t z[MLKEM_SEED_BYTE_SIZE]) {
    mlkem_keygen_with(encapsulation_key, decapsulation_key, parameters, d, z, &mlkem_constant_time_operations);
    return SUCCESS;
}

// ML-KEM.Encaps_internal
static void mlkem_encaps_with(uint8_t *ciphertext, uint8_t shared_secret[MLKEM_SHARED_SECRET_BYTE_SIZE],
                              const mlkem_parameters_t *parameters, const uint8_t *encapsulation_key,
                              const uint8_t message[MLKEM_SEED_BYTE_SIZE], const mlkem_operations_t *operations) {
    uint8_t input[2 * MLKEM_SEED_BYTE_SIZE];
    uint8_t key_and_randomness[2 * MLKEM_SEED_BYTE_SIZE];

    // (K, r) = G(m || H(ek))
    for (uint8_t i = 0; i < MLKEM_SEED_BYTE_SIZE; ++i)
        input[i] = message[i];
    sha3_256(input + MLKEM_SEED_BYTE_SIZE, encapsulation_key, mlkem_encapsulation_key_byte_size(parameters));
    sha3_512(key_and_randomness, input, sizeof(input));

    mlkem_pke_encrypt_with(ciphertext, parameters, encapsulation_key, message, key_and_randomness + MLKEM_SEED_BYTE_SIZE, operations);
    for (uint8_t i = 0; i < MLKEM_SHARED_SECRET_BYTE_SIZE; ++i)
        shared_secret[i] = key_and_randomness[i];

    utils_secure_zero(input, sizeof(input));
    utils_secure_zero(key_and_randomness, sizeof(key_and_randomness));
}

uint8_t mlkem_encaps_internal(uint8_t *ciphertext, uint8_t shared_secret[MLKEM_SHARED_SECRET_BYTE_SIZE],
                              const mlkem_parameters_t *parameters, const uint8_t *encapsulation_key,
                              const uint8_t message[MLKEM_SEED_BYTE_SIZE]) {
    mlkem_encaps_with(ciphertext, shared_secret, parameters, encapsulation_key, message, &mlkem_constant_time_operations);
    return SUCCESS;
}

// ML-KEM.Decaps_internal
// Everything computed from the decrypted message is secret, until the final selection:
// the function executes the same operations for a valid and for an invalid ciphertext.
uint8_t mlkem_decaps_internal(uint8_t shared_secret[MLKEM_SHARED_SECRET_BYTE_SIZE], const mlkem_parameters_t *parameters,
                              const uint8_t *decapsulation_key, const uint8_t *ciphertext) {
    const uint16_t decryption_key_byte_size = (uint16_t) MLKEM_DECRYPTION_KEY_BYTE_SIZE(parameters->k);
    const uint16_t encapsulation_key_byte_size = mlkem_encapsulation_key_byte_size(parameters);
    const uint16_t ciphertext_byte_size = mlkem_ciphertext_byte_size(parameters);
    const uint8_t *encapsulation_key = decapsulation_key + decryption_key_byte_size;
    const uint8_t *h = encapsulation_key + encapsulation_key_byte_size;
    const uint8_t *z = h + MLKEM_SEED_BYTE_SIZE;
    uint8_t input[2 * MLKEM_SEED_BYTE_SIZE];
    uint8_t key_and_randomness[2 * MLKEM_SEED_BYTE_SIZE];
    uint8_t rejection_secret[MLKEM_SHARED_SECRET_BYTE_SIZE];
    uint8_t reencrypted_ciphertext[MLKEM_MAXIMAL_CIPHERTEXT_BYTE_SIZE];
    sha3_context_t context;

    // m' = Decrypt(dk, c)
    mlkem_pke_decrypt_with(input, parameters, decapsulation_key, ciphertext, &mlkem_constant_time_operations);

    // (K', r') = G(m' || h)
    for (uint8_t i = 0; i < MLKEM_SEED_BYTE_SIZE; ++i)
        input[MLKEM_SEED_BYTE_SIZE + i] = h[i];
    sha3_512(key_and_randomness, input, sizeof(input));

    // rejection key = J(z || c): it is computed for all the ciphertexts, also for the valid ones
    sha3_init(&context, SHA3_SHAKE256_RATE);
    sha3_absorb(&context, z, MLKEM_SEED_BYTE_SIZE);
    sha3_absorb(&context, ciphertext, ciphertext_byte_size);
    sha3_finalize(&context, SHA3_DOMAIN_SHAKE);
    sha3_squeeze(&context, rejection_secret, MLKEM_SHARED_SECRET_BYTE_SIZE);

    // c' = Encrypt(ek, m', r')
    mlkem_pke_encrypt_with(reencrypted_ciphertext, parameters, encapsulation_key, input, key_and_randomness + MLKEM_SEED_BYTE_SIZE,
                           &mlkem_constant_time_operations);

    // if c != c' then K' = rejection key, without revealing the result of the comparison
    for (uint8_t i = 0; i < MLKEM_SHARED_SECRET_BYTE_SIZE; ++i)
        shared_secret[i] = key_and_randomness[i];
    lattice_implicit_rejection(shared_secret, rejection_secret, ciphertext, reencrypted_ciphertext, ciphertext_byte_size);

    utils_secure_zero(input, sizeof(input));
    utils_secure_zero(key_and_randomness, sizeof(key_and_randomness));
    utils_secure_zero(rejection_secret, sizeof(rejection_secret));
    utils_secure_zero(reencrypted_ciphertext, sizeof(reencrypted_ciphertext));
    utils_secure_zero(&context, sizeof(context));
    return SUCCESS;
}

// Input checks

// return SUCCESS if all the coefficients of the encapsulation key are smaller than q
// (the "modulus check" of FIPS 203). The encapsulation key is public: the branches are allowed.
uint8_t mlkem_check_encapsulation_key(const mlkem_parameters_t *parameters, const uint8_t *encapsulation_key) {
    polynomial_ring_element_t t;

    for (uint8_t i = 0; i < parameters->k; ++i) {
        mlkem_byte_decode(&t, encapsulation_key + MLKEM_POLYNOMIAL_BYTE_SIZE * i, 12);
        for (uint16_t j = 0; j < POLYNOMIAL_RING_DEGREE; ++j) {
            if (t.coefficients[j] >= POLYNOMIAL_RING_MODULUS)
                return FAILURE;
        }
    }
    return SUCCESS;
}

// return SUCCESS if the hash stored in the decapsulation key is the hash of the encapsulation key it contains
// (the "hash check" of FIPS 203). Both values are hashes of the public key.
uint8_t mlkem_check_decapsulation_key(const mlkem_parameters_t *parameters, const uint8_t *decapsulation_key) {
    const uint16_t encapsulation_key_byte_size = mlkem_encapsulation_key_byte_size(parameters);
    const uint8_t *encapsulation_key = decapsulation_key + MLKEM_DECRYPTION_KEY_BYTE_SIZE(parameters->k);
    uint8_t h[MLKEM_SEED_BYTE_SIZE];

    sha3_256(h, encapsulation_key, encapsulation_key_byte_size);
    if (constant_time_memcmp(h, encapsulation_key + encapsulation_key_byte_size, MLKEM_SEED_BYTE_SIZE) != 0)
        return FAILURE;
    return SUCCESS;
}

// Variable-time counterparts

// NOT CONSTANT TIME: the noise is sampled with a table indexed by the secret random bits,
// and the coefficients are brought to [0, q) with a branch on their sign.
uint8_t mlkem_keygen_internal_not_constant_time(uint8_t *encapsulation_key, uint8_t *decapsulation_key,
                                                const mlkem_parameters_t *parameters,
                                                const uint8_t d[MLKEM_SEED_BYTE_SIZE], const uint8_t z[MLKEM_SEED_BYTE_SIZE]) {
    mlkem_keygen_with(encapsulation_key, decapsulation_key, parameters, d, z, &mlkem_variable_time_operations);
    return SUCCESS;
}

// NOT CONSTANT TIME: the message is encoded with a branch on each of its bits, the noise is sampled with a table,
// and the ciphertext is compressed with a division by q.
uint8_t mlkem_encaps_internal_not_constant_time(uint8_t *ciphertext, uint8_t shared_secret[MLKEM_SHARED_SECRET_BYTE_SIZE],
                                                const mlkem_parameters_t *parameters, const uint8_t *encapsulation_key,
                                                const uint8_t message[MLKEM_SEED_BYTE_SIZE]) {
    mlkem_encaps_with(ciphertext, shared_secret, parameters, encapsulation_key, message, &mlkem_variable_time_operations);
    return SUCCESS;
}

// ML-KEM.Decaps_internal, written in the natural way.
// NOT CONSTANT TIME, in each of its steps:
// - the message is decoded with a division by q (KyberSlash1);
// - the re-encryption encodes the message with a branch on its bits (the code that Clang turned into a branch
//   in the Clangover attack), samples the noise with a table, and compresses with a division by q (KyberSlash2);
// - the two ciphertexts are compared with an early exit, and the rejection key is computed only when they differ:
//   the execution time tells whether the ciphertext is valid.
// Each of these leaks gives an attacker who submits chosen ciphertexts information on the decrypted message,
// from which the secret key can be recovered.
uint8_t mlkem_decaps_internal_not_constant_time(uint8_t shared_secret[MLKEM_SHARED_SECRET_BYTE_SIZE],
                                                const mlkem_parameters_t *parameters,
                                                const uint8_t *decapsulation_key, const uint8_t *ciphertext) {
    const uint16_t decryption_key_byte_size = (uint16_t) MLKEM_DECRYPTION_KEY_BYTE_SIZE(parameters->k);
    const uint16_t encapsulation_key_byte_size = mlkem_encapsulation_key_byte_size(parameters);
    const uint16_t ciphertext_byte_size = mlkem_ciphertext_byte_size(parameters);
    const uint8_t *encapsulation_key = decapsulation_key + decryption_key_byte_size;
    const uint8_t *h = encapsulation_key + encapsulation_key_byte_size;
    const uint8_t *z = h + MLKEM_SEED_BYTE_SIZE;
    uint8_t input[2 * MLKEM_SEED_BYTE_SIZE];
    uint8_t key_and_randomness[2 * MLKEM_SEED_BYTE_SIZE];
    uint8_t reencrypted_ciphertext[MLKEM_MAXIMAL_CIPHERTEXT_BYTE_SIZE];
    sha3_context_t context;

    mlkem_pke_decrypt_with(input, parameters, decapsulation_key, ciphertext, &mlkem_variable_time_operations);
    for (uint8_t i = 0; i < MLKEM_SEED_BYTE_SIZE; ++i)
        input[MLKEM_SEED_BYTE_SIZE + i] = h[i];
    sha3_512(key_and_randomness, input, sizeof(input));
    mlkem_pke_encrypt_with(reencrypted_ciphertext, parameters, encapsulation_key, input,
                           key_and_randomness + MLKEM_SEED_BYTE_SIZE, &mlkem_variable_time_operations);

    if (utils_memcmp_not_constant_time(ciphertext, reencrypted_ciphertext, ciphertext_byte_size) != 0) {
        // invalid ciphertext: return the rejection key J(z || c)
        sha3_init(&context, SHA3_SHAKE256_RATE);
        sha3_absorb(&context, z, MLKEM_SEED_BYTE_SIZE);
        sha3_absorb(&context, ciphertext, ciphertext_byte_size);
        sha3_finalize(&context, SHA3_DOMAIN_SHAKE);
        sha3_squeeze(&context, shared_secret, MLKEM_SHARED_SECRET_BYTE_SIZE);
        return SUCCESS;
    }
    for (uint8_t i = 0; i < MLKEM_SHARED_SECRET_BYTE_SIZE; ++i)
        shared_secret[i] = key_and_randomness[i];
    return SUCCESS;
}
