#ifndef CT_ALGO_SYMMETRIC_H
#define CT_ALGO_SYMMETRIC_H

#include <stddef.h>
#include <stdint.h>

// Symmetric primitives which surround the post-quantum algorithms:
// AES (FIPS 197) with the counter mode (SP 800-38A), the random generator CTR_DRBG (SP 800-90A)
// and the authenticated encryption GCM (SP 800-38D); ChaCha20 and Poly1305 (RFC 8439);
// SHA-256, SHA-512 (FIPS 180-4), HMAC (FIPS 198-1) and HKDF (RFC 5869).
// The lengths of the inputs are public; the keys, the plaintexts and the states of the generators are secret.

// DEFINITIONS

#define SYMMETRIC_AES_BLOCK_BYTE_SIZE 16u
// AES-256 has 14 rounds, and one round key more than rounds
#define SYMMETRIC_AES_MAXIMAL_NUMBER_OF_ROUNDS 14u
#define SYMMETRIC_AES_ROUND_KEYS_BYTE_SIZE (SYMMETRIC_AES_BLOCK_BYTE_SIZE * (SYMMETRIC_AES_MAXIMAL_NUMBER_OF_ROUNDS + 1u))

#define SYMMETRIC_CTR_DRBG_KEY_BYTE_SIZE 32u
// the seed of CTR_DRBG with AES-256: the size of the key plus the size of the block
#define SYMMETRIC_CTR_DRBG_SEED_BYTE_SIZE 48u

#define SYMMETRIC_GCM_TAG_BYTE_SIZE 16u
// the size of the initialisation vector for which GCM is the simplest and the most used; the others are accepted
#define SYMMETRIC_GCM_IV_BYTE_SIZE 12u

#define SYMMETRIC_CHACHA20_KEY_BYTE_SIZE 32u
#define SYMMETRIC_CHACHA20_NONCE_BYTE_SIZE 12u
#define SYMMETRIC_CHACHA20_BLOCK_BYTE_SIZE 64u
#define SYMMETRIC_POLY1305_KEY_BYTE_SIZE 32u
#define SYMMETRIC_POLY1305_TAG_BYTE_SIZE 16u

#define SYMMETRIC_SHA256_BYTE_SIZE 32u
#define SYMMETRIC_SHA256_BLOCK_BYTE_SIZE 64u
#define SYMMETRIC_SHA512_BYTE_SIZE 64u
#define SYMMETRIC_SHA512_BLOCK_BYTE_SIZE 128u
// largest output of HKDF with SHA-256: 255 blocks
#define SYMMETRIC_HKDF_SHA256_MAXIMAL_OUTPUT_BYTE_SIZE (255u * SYMMETRIC_SHA256_BYTE_SIZE)

// Types

// an expanded AES key: the round keys are secret, the number of rounds (10, 12 or 14) is public
typedef struct {
    uint8_t round_keys[SYMMETRIC_AES_ROUND_KEYS_BYTE_SIZE];
    uint8_t number_of_rounds;
} symmetric_aes_key_t;

// the working state of CTR_DRBG: key and v are secret
typedef struct {
    uint8_t key[SYMMETRIC_CTR_DRBG_KEY_BYTE_SIZE];
    uint8_t v[SYMMETRIC_AES_BLOCK_BYTE_SIZE];
    uint32_t reseed_counter;
} symmetric_ctr_drbg_t;

typedef struct {
    uint32_t state[8];
    // bytes of the current block which have been received
    uint8_t block[SYMMETRIC_SHA256_BLOCK_BYTE_SIZE];
    // number of bytes received so far
    uint64_t byte_size;
} symmetric_sha256_context_t;

// AES

// product in GF(2^8) = GF(2)[x] / (x^8 + x^4 + x^3 + x + 1), the field of AES
uint8_t symmetric_aes_gf256_multiply(uint8_t a, uint8_t b);
// the S-box: inversion in GF(2^8) followed by an affine map
uint8_t symmetric_aes_sbox(uint8_t x);

// key_bit_size is 128, 192 or 256
uint8_t symmetric_aes_key_expansion(symmetric_aes_key_t *expanded_key, const uint8_t *key, uint16_t key_bit_size);
uint8_t symmetric_aes_encrypt_block(uint8_t ciphertext[SYMMETRIC_AES_BLOCK_BYTE_SIZE],
                                    const uint8_t plaintext[SYMMETRIC_AES_BLOCK_BYTE_SIZE],
                                    const symmetric_aes_key_t *expanded_key);

// Counter mode

// add 1 to the integer stored in len bytes, most significant byte first (modulo 2^(8 len))
uint8_t symmetric_aes_ctr_increment(uint8_t *counter, uint8_t len);
// output = input XOR keystream; the counter block is incremented as an integer of 128 bits.
// Encryption and decryption are the same operation.
uint8_t symmetric_aes_ctr(uint8_t *output, const uint8_t *input, size_t len, const symmetric_aes_key_t *expanded_key,
                          const uint8_t counter_block[SYMMETRIC_AES_BLOCK_BYTE_SIZE]);

// CTR_DRBG with AES-256, without derivation function and without prediction resistance (SP 800-90A).
// This is the generator of the known answer tests of the NIST post-quantum submissions (rng.c):
// symmetric_ctr_drbg_instantiate is randombytes_init, symmetric_ctr_drbg_generate is randombytes.

// personalization is NULL or SYMMETRIC_CTR_DRBG_SEED_BYTE_SIZE bytes
uint8_t symmetric_ctr_drbg_instantiate(symmetric_ctr_drbg_t *drbg, const uint8_t entropy[SYMMETRIC_CTR_DRBG_SEED_BYTE_SIZE],
                                       const uint8_t *personalization);
uint8_t symmetric_ctr_drbg_generate(symmetric_ctr_drbg_t *drbg, uint8_t *output, size_t output_len);

// GCM

// z = x * y in GF(2^128) = GF(2)[x] / (x^128 + x^7 + x^2 + x + 1), with the bit order of GCM
uint8_t symmetric_gf128_multiply(uint8_t z[16], const uint8_t x[16], const uint8_t y[16]);
// absorb data in the state y of GHASH with the key h: for each block, y = (y XOR block) * h.
// The last block is completed with zeros.
uint8_t symmetric_ghash_update(uint8_t y[16], const uint8_t h[16], const uint8_t *data, size_t data_len);

// plaintext and ciphertext have len bytes, and may be the same array; the tag has 16 bytes
uint8_t symmetric_aes_gcm_encrypt(uint8_t *ciphertext, uint8_t tag[SYMMETRIC_GCM_TAG_BYTE_SIZE],
                                  const symmetric_aes_key_t *expanded_key, const uint8_t *iv, size_t iv_len,
                                  const uint8_t *associated_data, size_t associated_data_len,
                                  const uint8_t *plaintext, size_t len);
// return SUCCESS if the tag is valid. Otherwise return FAILURE, and plaintext is filled with zeros:
// no byte of the decryption of a forged ciphertext is released
uint8_t symmetric_aes_gcm_decrypt(uint8_t *plaintext, const symmetric_aes_key_t *expanded_key,
                                  const uint8_t *iv, size_t iv_len,
                                  const uint8_t *associated_data, size_t associated_data_len,
                                  const uint8_t *ciphertext, size_t len, const uint8_t tag[SYMMETRIC_GCM_TAG_BYTE_SIZE]);

// ChaCha20 and Poly1305 (RFC 8439)

uint8_t symmetric_chacha20_block(uint8_t output[SYMMETRIC_CHACHA20_BLOCK_BYTE_SIZE],
                                 const uint8_t key[SYMMETRIC_CHACHA20_KEY_BYTE_SIZE], uint32_t counter,
                                 const uint8_t nonce[SYMMETRIC_CHACHA20_NONCE_BYTE_SIZE]);
// output = input XOR keystream, starting from the block number counter
uint8_t symmetric_chacha20(uint8_t *output, const uint8_t *input, size_t len,
                           const uint8_t key[SYMMETRIC_CHACHA20_KEY_BYTE_SIZE], uint32_t counter,
                           const uint8_t nonce[SYMMETRIC_CHACHA20_NONCE_BYTE_SIZE]);
// one-time authenticator: a key must not be used for two messages
uint8_t symmetric_poly1305(uint8_t tag[SYMMETRIC_POLY1305_TAG_BYTE_SIZE], const uint8_t *message, size_t len,
                           const uint8_t key[SYMMETRIC_POLY1305_KEY_BYTE_SIZE]);

uint8_t symmetric_chacha20_poly1305_encrypt(uint8_t *ciphertext, uint8_t tag[SYMMETRIC_POLY1305_TAG_BYTE_SIZE],
                                            const uint8_t key[SYMMETRIC_CHACHA20_KEY_BYTE_SIZE],
                                            const uint8_t nonce[SYMMETRIC_CHACHA20_NONCE_BYTE_SIZE],
                                            const uint8_t *associated_data, size_t associated_data_len,
                                            const uint8_t *plaintext, size_t len);
// return SUCCESS if the tag is valid. Otherwise return FAILURE, and plaintext is filled with zeros
uint8_t symmetric_chacha20_poly1305_decrypt(uint8_t *plaintext, const uint8_t key[SYMMETRIC_CHACHA20_KEY_BYTE_SIZE],
                                            const uint8_t nonce[SYMMETRIC_CHACHA20_NONCE_BYTE_SIZE],
                                            const uint8_t *associated_data, size_t associated_data_len,
                                            const uint8_t *ciphertext, size_t len,
                                            const uint8_t tag[SYMMETRIC_POLY1305_TAG_BYTE_SIZE]);

// SHA-2, HMAC and HKDF

uint8_t symmetric_sha256_init(symmetric_sha256_context_t *context);
uint8_t symmetric_sha256_update(symmetric_sha256_context_t *context, const uint8_t *input, size_t input_len);
uint8_t symmetric_sha256_final(symmetric_sha256_context_t *context, uint8_t digest[SYMMETRIC_SHA256_BYTE_SIZE]);

uint8_t symmetric_sha256(uint8_t digest[SYMMETRIC_SHA256_BYTE_SIZE], const uint8_t *input, size_t input_len);
uint8_t symmetric_sha512(uint8_t digest[SYMMETRIC_SHA512_BYTE_SIZE], const uint8_t *input, size_t input_len);

uint8_t symmetric_hmac_sha256(uint8_t mac[SYMMETRIC_SHA256_BYTE_SIZE], const uint8_t *key, size_t key_len,
                              const uint8_t *message, size_t message_len);
// derive output_len bytes from a secret which is not necessarily uniform, such as a shared secret;
// salt and info are public, and may be empty. FAILURE if output_len is larger than 255 blocks
uint8_t symmetric_hkdf_sha256(uint8_t *output, size_t output_len, const uint8_t *secret, size_t secret_len,
                              const uint8_t *salt, size_t salt_len, const uint8_t *info, size_t info_len);

// Variable-time counterparts
// Same inputs and outputs as the functions with the same name without the suffix, written in the natural way:
// the S-box of AES is a table read at secret addresses, the multiplications branch on the bits of their operands,
// and the tags are compared with an early exit. They are here to be compared, not to be used.

uint8_t symmetric_aes_gf256_multiply_not_constant_time(uint8_t a, uint8_t b);
uint8_t symmetric_aes_sbox_not_constant_time(uint8_t x);
uint8_t symmetric_aes_key_expansion_not_constant_time(symmetric_aes_key_t *expanded_key, const uint8_t *key, uint16_t key_bit_size);
uint8_t symmetric_aes_encrypt_block_not_constant_time(uint8_t ciphertext[SYMMETRIC_AES_BLOCK_BYTE_SIZE],
                                                      const uint8_t plaintext[SYMMETRIC_AES_BLOCK_BYTE_SIZE],
                                                      const symmetric_aes_key_t *expanded_key);
uint8_t symmetric_aes_ctr_increment_not_constant_time(uint8_t *counter, uint8_t len);
uint8_t symmetric_aes_ctr_not_constant_time(uint8_t *output, const uint8_t *input, size_t len,
                                            const symmetric_aes_key_t *expanded_key,
                                            const uint8_t counter_block[SYMMETRIC_AES_BLOCK_BYTE_SIZE]);
uint8_t symmetric_ctr_drbg_instantiate_not_constant_time(symmetric_ctr_drbg_t *drbg,
                                                         const uint8_t entropy[SYMMETRIC_CTR_DRBG_SEED_BYTE_SIZE],
                                                         const uint8_t *personalization);
uint8_t symmetric_ctr_drbg_generate_not_constant_time(symmetric_ctr_drbg_t *drbg, uint8_t *output, size_t output_len);
uint8_t symmetric_gf128_multiply_not_constant_time(uint8_t z[16], const uint8_t x[16], const uint8_t y[16]);
uint8_t symmetric_ghash_update_not_constant_time(uint8_t y[16], const uint8_t h[16], const uint8_t *data, size_t data_len);
uint8_t symmetric_aes_gcm_encrypt_not_constant_time(uint8_t *ciphertext, uint8_t tag[SYMMETRIC_GCM_TAG_BYTE_SIZE],
                                                    const symmetric_aes_key_t *expanded_key, const uint8_t *iv, size_t iv_len,
                                                    const uint8_t *associated_data, size_t associated_data_len,
                                                    const uint8_t *plaintext, size_t len);
uint8_t symmetric_aes_gcm_decrypt_not_constant_time(uint8_t *plaintext, const symmetric_aes_key_t *expanded_key,
                                                    const uint8_t *iv, size_t iv_len,
                                                    const uint8_t *associated_data, size_t associated_data_len,
                                                    const uint8_t *ciphertext, size_t len,
                                                    const uint8_t tag[SYMMETRIC_GCM_TAG_BYTE_SIZE]);
uint8_t symmetric_chacha20_poly1305_decrypt_not_constant_time(uint8_t *plaintext,
                                                              const uint8_t key[SYMMETRIC_CHACHA20_KEY_BYTE_SIZE],
                                                              const uint8_t nonce[SYMMETRIC_CHACHA20_NONCE_BYTE_SIZE],
                                                              const uint8_t *associated_data, size_t associated_data_len,
                                                              const uint8_t *ciphertext, size_t len,
                                                              const uint8_t tag[SYMMETRIC_POLY1305_TAG_BYTE_SIZE]);

#endif //CT_ALGO_SYMMETRIC_H
