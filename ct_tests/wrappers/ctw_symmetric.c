#include "ctw_symmetric.h"

#define CTW_SYMMETRIC_DEFINE(S) \
    /* key expansion of AES-256: the 15 round keys are the output */ \
    uint8_t ctw_symmetric_aes_key_expansion##S(uint8_t *round_keys, const uint8_t *key) { \
        symmetric_aes_key_t expanded_key; \
        uint8_t status = symmetric_aes_key_expansion##S(&expanded_key, key, 256); \
        for (uint16_t i = 0; i < SYMMETRIC_AES_ROUND_KEYS_BYTE_SIZE; ++i) \
            round_keys[i] = expanded_key.round_keys[i]; \
        return status; \
    } \
    /* key expansion and encryption of a block: the key and the plaintext are secret */ \
    uint8_t ctw_symmetric_aes_encrypt_block##S(uint8_t *ciphertext, const uint8_t *plaintext, const uint8_t *key) { \
        symmetric_aes_key_t expanded_key; \
        symmetric_aes_key_expansion##S(&expanded_key, key, 256); \
        return symmetric_aes_encrypt_block##S(ciphertext, plaintext, &expanded_key); \
    } \
    /* counter mode on CTW_SYMMETRIC_LEN bytes: the key and the input are secret, the counter block is public */ \
    uint8_t ctw_symmetric_aes_ctr##S(uint8_t *output, const uint8_t *input, const uint8_t *key, const uint8_t *counter_block) { \
        symmetric_aes_key_t expanded_key; \
        symmetric_aes_key_expansion##S(&expanded_key, key, 256); \
        return symmetric_aes_ctr##S(output, input, CTW_SYMMETRIC_LEN, &expanded_key, counter_block); \
    } \
    /* the generator as the known answer tests use it: instantiation from 48 secret bytes, and one request */ \
    uint8_t ctw_symmetric_ctr_drbg##S(uint8_t *output, const uint8_t *entropy) { \
        symmetric_ctr_drbg_t drbg; \
        symmetric_ctr_drbg_instantiate##S(&drbg, entropy, NULL); \
        return symmetric_ctr_drbg_generate##S(&drbg, output, CTW_SYMMETRIC_DRBG_OUTPUT_LEN); \
    } \
    /* the key and the plaintext are secret; the initialisation vector (12 bytes) and the associated data are public */ \
    uint8_t ctw_symmetric_aes_gcm_encrypt##S(uint8_t *ciphertext, uint8_t *tag, const uint8_t *key, const uint8_t *iv, \
                                            const uint8_t *associated_data, const uint8_t *plaintext) { \
        symmetric_aes_key_t expanded_key; \
        symmetric_aes_key_expansion##S(&expanded_key, key, 256); \
        return symmetric_aes_gcm_encrypt##S(ciphertext, tag, &expanded_key, iv, SYMMETRIC_GCM_IV_BYTE_SIZE, \
                                            associated_data, CTW_SYMMETRIC_ASSOCIATED_DATA_LEN, plaintext, CTW_SYMMETRIC_LEN); \
    } \
    /* decryption of a forgery: the key is secret, the ciphertext and the tag are arbitrary public values, */ \
    /* so that the tag is wrong and the comparison meets a difference */ \
    uint8_t ctw_symmetric_aes_gcm_decrypt##S(uint8_t *plaintext, const uint8_t *key, const uint8_t *iv, \
                                            const uint8_t *associated_data, const uint8_t *ciphertext, const uint8_t *tag) { \
        symmetric_aes_key_t expanded_key; \
        symmetric_aes_key_expansion##S(&expanded_key, key, 256); \
        return symmetric_aes_gcm_decrypt##S(plaintext, &expanded_key, iv, SYMMETRIC_GCM_IV_BYTE_SIZE, \
                                            associated_data, CTW_SYMMETRIC_ASSOCIATED_DATA_LEN, ciphertext, CTW_SYMMETRIC_LEN, tag); \
    } \
    /* decryption of a valid ciphertext: it is produced here with the same key; the key and the plaintext are secret */ \
    uint8_t ctw_symmetric_aes_gcm_round_trip##S(uint8_t *decrypted, const uint8_t *key, const uint8_t *iv, \
                                               const uint8_t *associated_data, const uint8_t *plaintext) { \
        symmetric_aes_key_t expanded_key; \
        uint8_t ciphertext[CTW_SYMMETRIC_LEN], tag[SYMMETRIC_GCM_TAG_BYTE_SIZE]; \
        symmetric_aes_key_expansion##S(&expanded_key, key, 256); \
        symmetric_aes_gcm_encrypt##S(ciphertext, tag, &expanded_key, iv, SYMMETRIC_GCM_IV_BYTE_SIZE, \
                                     associated_data, CTW_SYMMETRIC_ASSOCIATED_DATA_LEN, plaintext, CTW_SYMMETRIC_LEN); \
        return symmetric_aes_gcm_decrypt##S(decrypted, &expanded_key, iv, SYMMETRIC_GCM_IV_BYTE_SIZE, \
                                            associated_data, CTW_SYMMETRIC_ASSOCIATED_DATA_LEN, ciphertext, CTW_SYMMETRIC_LEN, tag); \
    } \
    /* decryption of a valid ciphertext, produced here; the encryption has a single version */ \
    uint8_t ctw_symmetric_chacha20_poly1305_round_trip##S(uint8_t *decrypted, const uint8_t *key, const uint8_t *nonce, \
                                                         const uint8_t *associated_data, const uint8_t *plaintext) { \
        uint8_t ciphertext[CTW_SYMMETRIC_LEN], tag[SYMMETRIC_POLY1305_TAG_BYTE_SIZE]; \
        symmetric_chacha20_poly1305_encrypt(ciphertext, tag, key, nonce, associated_data, CTW_SYMMETRIC_ASSOCIATED_DATA_LEN, \
                                            plaintext, CTW_SYMMETRIC_LEN); \
        return symmetric_chacha20_poly1305_decrypt##S(decrypted, key, nonce, associated_data, CTW_SYMMETRIC_ASSOCIATED_DATA_LEN, \
                                                      ciphertext, CTW_SYMMETRIC_LEN, tag); \
    }

CTW_SYMMETRIC_DEFINE()
CTW_SYMMETRIC_DEFINE(_not_constant_time)
