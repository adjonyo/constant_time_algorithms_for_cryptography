#include <string.h>
#include "ctw_mlkem.h"
#include "src/mlkem/mlkem.h"
#include "src/sha3/sha3.h"

#define P(x) ((polynomial_ring_element_t *) (x))

static const uint8_t public_encapsulation_key[1184] = CTW_MLKEM_768_ENCAPSULATION_KEY;
static const uint8_t public_ciphertext[1088] = CTW_MLKEM_768_CIPHERTEXT;
static const uint8_t valid_decryption_key[1152] = CTW_MLKEM_768_DECRYPTION_KEY;

// decryption key = valid key XOR secret mask (see ctw_mlkem.h)
static void masked_decryption_key(uint8_t decryption_key[1152], const uint8_t key_mask[1152]) {
    for (uint16_t i = 0; i < 1152; ++i)
        decryption_key[i] = (uint8_t) (valid_decryption_key[i] ^ key_mask[i]);
}

static uint8_t encapsulation_key[1184];
static uint8_t decapsulation_key[2400];
static uint8_t ciphertext[1088];

uint8_t ctw_mlkem_byte_encode(uint8_t bytes[384], int16_t a[256]) { return mlkem_byte_encode(bytes, P(a), 12); }
uint8_t ctw_mlkem_byte_decode(int16_t a[256], uint8_t bytes[384]) { return mlkem_byte_decode(P(a), bytes, 12); }
uint8_t ctw_mlkem_sample_noise(int16_t a[256], uint8_t sigma[32]) { return mlkem_sample_noise(P(a), sigma, 0, 2); }

uint8_t ctw_mlkem_pke_keygen(uint8_t d[32]) { return mlkem_pke_keygen(encapsulation_key, decapsulation_key, &mlkem_768, d); }

uint8_t ctw_mlkem_pke_encrypt(uint8_t message[32], uint8_t randomness[32]) {
    return mlkem_pke_encrypt(ciphertext, &mlkem_768, public_encapsulation_key, message, randomness);
}

uint8_t ctw_mlkem_pke_decrypt(uint8_t message[32], uint8_t key_mask[1152]) {
    uint8_t decryption_key[1152];

    masked_decryption_key(decryption_key, key_mask);
    return mlkem_pke_decrypt(message, &mlkem_768, decryption_key, public_ciphertext);
}

uint8_t ctw_mlkem_keygen_internal(uint8_t d[32], uint8_t z[32]) {
    return mlkem_keygen_internal(encapsulation_key, decapsulation_key, &mlkem_768, d, z);
}

uint8_t ctw_mlkem_keygen_internal_not_constant_time(uint8_t d[32], uint8_t z[32]) {
    return mlkem_keygen_internal_not_constant_time(encapsulation_key, decapsulation_key, &mlkem_768, d, z);
}

uint8_t ctw_mlkem_encaps_internal(uint8_t shared_secret[32], uint8_t message[32]) {
    return mlkem_encaps_internal(ciphertext, shared_secret, &mlkem_768, public_encapsulation_key, message);
}

uint8_t ctw_mlkem_encaps_internal_not_constant_time(uint8_t shared_secret[32], uint8_t message[32]) {
    return mlkem_encaps_internal_not_constant_time(ciphertext, shared_secret, &mlkem_768, public_encapsulation_key, message);
}

// decapsulation key = secret decryption key || public encapsulation key || its hash || secret z
static void build_decapsulation_key(const uint8_t key_mask[1152], const uint8_t z[32]) {
    masked_decryption_key(decapsulation_key, key_mask);
    memcpy(decapsulation_key + 1152, public_encapsulation_key, 1184);
    sha3_256(decapsulation_key + 1152 + 1184, public_encapsulation_key, 1184);
    memcpy(decapsulation_key + 1152 + 1184 + 32, z, 32);
}

// the ciphertext received from the network is public: a valid one, or the same with one bit flipped
static void set_ciphertext(uint8_t invalid) {
    memcpy(ciphertext, public_ciphertext, 1088);
    if (invalid)
        ciphertext[600] ^= 0x04u;
}

uint8_t ctw_mlkem_decaps_internal(uint8_t shared_secret[32], uint8_t key_mask[1152], uint8_t z[32]) {
    build_decapsulation_key(key_mask, z);
    set_ciphertext(0);
    return mlkem_decaps_internal(shared_secret, &mlkem_768, decapsulation_key, ciphertext);
}

uint8_t ctw_mlkem_decaps_internal_not_constant_time(uint8_t shared_secret[32], uint8_t key_mask[1152], uint8_t z[32]) {
    build_decapsulation_key(key_mask, z);
    set_ciphertext(0);
    return mlkem_decaps_internal_not_constant_time(shared_secret, &mlkem_768, decapsulation_key, ciphertext);
}

uint8_t ctw_mlkem_decaps_internal_invalid_ciphertext(uint8_t shared_secret[32], uint8_t key_mask[1152], uint8_t z[32]) {
    build_decapsulation_key(key_mask, z);
    set_ciphertext(1);
    return mlkem_decaps_internal(shared_secret, &mlkem_768, decapsulation_key, ciphertext);
}

uint8_t ctw_mlkem_decaps_internal_not_constant_time_invalid_ciphertext(uint8_t shared_secret[32], uint8_t key_mask[1152], uint8_t z[32]) {
    build_decapsulation_key(key_mask, z);
    set_ciphertext(1);
    return mlkem_decaps_internal_not_constant_time(shared_secret, &mlkem_768, decapsulation_key, ciphertext);
}
