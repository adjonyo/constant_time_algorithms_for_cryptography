#ifndef CT_ALGO_MLKEM_H
#define CT_ALGO_MLKEM_H

#include <stdint.h>
#include "../polynomial_ring/polynomial_ring.h"

// ML-KEM, the module-lattice-based key-encapsulation mechanism of FIPS 203.
// The functions of this module are the "internal" functions of the standard:
// all the randomness is received as an argument.

// DEFINITIONS

#define MLKEM_SEED_BYTE_SIZE 32u
#define MLKEM_SHARED_SECRET_BYTE_SIZE 32u
// largest dimension of the vectors of polynomials (ML-KEM-1024)
#define MLKEM_MAXIMAL_RANK 4u
// a polynomial with 12-bit coefficients
#define MLKEM_POLYNOMIAL_BYTE_SIZE 384u

#define MLKEM_ENCAPSULATION_KEY_BYTE_SIZE(k) (MLKEM_POLYNOMIAL_BYTE_SIZE * (k) + MLKEM_SEED_BYTE_SIZE)
#define MLKEM_DECRYPTION_KEY_BYTE_SIZE(k) (MLKEM_POLYNOMIAL_BYTE_SIZE * (k))
#define MLKEM_DECAPSULATION_KEY_BYTE_SIZE(k) (2u * MLKEM_POLYNOMIAL_BYTE_SIZE * (k) + 3u * MLKEM_SEED_BYTE_SIZE)
#define MLKEM_CIPHERTEXT_BYTE_SIZE(k, du, dv) (32u * ((du) * (k) + (dv)))

#define MLKEM_MAXIMAL_ENCAPSULATION_KEY_BYTE_SIZE MLKEM_ENCAPSULATION_KEY_BYTE_SIZE(MLKEM_MAXIMAL_RANK)
#define MLKEM_MAXIMAL_DECAPSULATION_KEY_BYTE_SIZE MLKEM_DECAPSULATION_KEY_BYTE_SIZE(MLKEM_MAXIMAL_RANK)
#define MLKEM_MAXIMAL_CIPHERTEXT_BYTE_SIZE MLKEM_CIPHERTEXT_BYTE_SIZE(MLKEM_MAXIMAL_RANK, 11u, 5u)

// Types

// a parameter set: all its fields are public
typedef struct {
    // dimension of the vectors of polynomials
    uint8_t k;
    // width of the noise of the secret key and of the first vector of the encryption
    uint8_t eta1;
    // width of the other noise terms of the encryption
    uint8_t eta2;
    // number of bits kept by the compression of the two parts of the ciphertext
    uint8_t du;
    uint8_t dv;
} mlkem_parameters_t;

extern const mlkem_parameters_t mlkem_512;
extern const mlkem_parameters_t mlkem_768;
extern const mlkem_parameters_t mlkem_1024;

// Sizes

uint16_t mlkem_encapsulation_key_byte_size(const mlkem_parameters_t *parameters);
uint16_t mlkem_decapsulation_key_byte_size(const mlkem_parameters_t *parameters);
uint16_t mlkem_ciphertext_byte_size(const mlkem_parameters_t *parameters);

// Encoding

// pack the d least significant bits of each of the 256 coefficients, for 1 <= d <= 12
uint8_t mlkem_byte_encode(uint8_t *bytes, const polynomial_ring_element_t *a, uint8_t d);
uint8_t mlkem_byte_decode(polynomial_ring_element_t *a, const uint8_t *bytes, uint8_t d);

// Sampling

// sample a polynomial in the NTT domain with uniform coefficients in [0, q), from the public seed rho
uint8_t mlkem_sample_ntt(polynomial_ring_element_t *a, const uint8_t rho[MLKEM_SEED_BYTE_SIZE], uint8_t j, uint8_t i);

// sample a polynomial with small coefficients from the secret seed sigma and the counter
uint8_t mlkem_sample_noise(polynomial_ring_element_t *a, const uint8_t sigma[MLKEM_SEED_BYTE_SIZE], uint8_t counter, uint8_t eta);

// Public-key encryption (K-PKE)

uint8_t mlkem_pke_keygen(uint8_t *encryption_key, uint8_t *decryption_key, const mlkem_parameters_t *parameters,
                         const uint8_t d[MLKEM_SEED_BYTE_SIZE]);
uint8_t mlkem_pke_encrypt(uint8_t *ciphertext, const mlkem_parameters_t *parameters, const uint8_t *encryption_key,
                          const uint8_t message[MLKEM_SEED_BYTE_SIZE], const uint8_t randomness[MLKEM_SEED_BYTE_SIZE]);
uint8_t mlkem_pke_decrypt(uint8_t message[MLKEM_SEED_BYTE_SIZE], const mlkem_parameters_t *parameters,
                          const uint8_t *decryption_key, const uint8_t *ciphertext);

// Key-encapsulation mechanism

// ML-KEM.KeyGen_internal: d and z are 32 random bytes each
uint8_t mlkem_keygen_internal(uint8_t *encapsulation_key, uint8_t *decapsulation_key, const mlkem_parameters_t *parameters,
                              const uint8_t d[MLKEM_SEED_BYTE_SIZE], const uint8_t z[MLKEM_SEED_BYTE_SIZE]);

// ML-KEM.Encaps_internal: message is 32 random bytes
uint8_t mlkem_encaps_internal(uint8_t *ciphertext, uint8_t shared_secret[MLKEM_SHARED_SECRET_BYTE_SIZE],
                              const mlkem_parameters_t *parameters, const uint8_t *encapsulation_key,
                              const uint8_t message[MLKEM_SEED_BYTE_SIZE]);

// ML-KEM.Decaps_internal
uint8_t mlkem_decaps_internal(uint8_t shared_secret[MLKEM_SHARED_SECRET_BYTE_SIZE], const mlkem_parameters_t *parameters,
                              const uint8_t *decapsulation_key, const uint8_t *ciphertext);

// Input checks (they involve public values only)

// return SUCCESS if all the coefficients of the encapsulation key are smaller than q
uint8_t mlkem_check_encapsulation_key(const mlkem_parameters_t *parameters, const uint8_t *encapsulation_key);

// return SUCCESS if the hash stored in the decapsulation key is the hash of the encapsulation key it contains
uint8_t mlkem_check_decapsulation_key(const mlkem_parameters_t *parameters, const uint8_t *decapsulation_key);

// Variable-time counterparts
// Same inputs and outputs as the functions with the same name without the suffix, written in the natural way:
// they call the variable-time counterparts of the building blocks, and the decapsulation ends with an early-exit
// comparison and a branch. They are here to be compared, not to be used.

uint8_t mlkem_keygen_internal_not_constant_time(uint8_t *encapsulation_key, uint8_t *decapsulation_key,
                                                const mlkem_parameters_t *parameters,
                                                const uint8_t d[MLKEM_SEED_BYTE_SIZE], const uint8_t z[MLKEM_SEED_BYTE_SIZE]);
uint8_t mlkem_encaps_internal_not_constant_time(uint8_t *ciphertext, uint8_t shared_secret[MLKEM_SHARED_SECRET_BYTE_SIZE],
                                                const mlkem_parameters_t *parameters, const uint8_t *encapsulation_key,
                                                const uint8_t message[MLKEM_SEED_BYTE_SIZE]);
uint8_t mlkem_decaps_internal_not_constant_time(uint8_t shared_secret[MLKEM_SHARED_SECRET_BYTE_SIZE],
                                                const mlkem_parameters_t *parameters,
                                                const uint8_t *decapsulation_key, const uint8_t *ciphertext);

#endif //CT_ALGO_MLKEM_H
