#include <stdio.h>
#include <string.h>
#include "../../main/constants.h"
#include "example_symmetric.h"
#include "../../src/mlkem/mlkem.h"
#include "../../src/utils/utils.h"

static uint8_t encapsulation_key[MLKEM_MAXIMAL_ENCAPSULATION_KEY_BYTE_SIZE];
static uint8_t decapsulation_key[MLKEM_MAXIMAL_DECAPSULATION_KEY_BYTE_SIZE];
static uint8_t kem_ciphertext[MLKEM_MAXIMAL_CIPHERTEXT_BYTE_SIZE];

static void print_bytes(const char *label, const uint8_t *bytes, size_t len) {
    printf("%s", label);
    for (size_t i = 0; i < len; ++i)
        printf("%02x", bytes[i]);
    printf("\n");
}

// the S-box of AES as a table, and computed: an inversion in GF(2^8) and an affine map
int8_t example_symmetric_aes_sbox_two_ways() {
    static const uint8_t inputs[4] = {0x00, 0x01, 0x53, 0xFF};
    uint8_t from_table, computed;

    printf("\n   x  table  computed\n");
    for (uint8_t i = 0; i < 4; ++i) {
        from_table = symmetric_aes_sbox_not_constant_time(inputs[i]);
        computed = symmetric_aes_sbox(inputs[i]);
        printf("  %02x     %02x        %02x\n", inputs[i], from_table, computed);
        if (from_table != computed)
            return EXAMPLE_FAILURE;
    }
    return EXAMPLE_SUCCESS;
}

// The library has no source of entropy. The known answer tests of the NIST submissions do not have one either:
// they instantiate CTR_DRBG with the 48 bytes 00 01 ... 2f, and every "random" value of the algorithm under test
// is an output of the generator. Here the generator produces the seeds d and z of an ML-KEM key generation.
// In a real application the 48 bytes come from the operating system or from a hardware source.
static void seeded_generator(symmetric_ctr_drbg_t *drbg) {
    uint8_t entropy[SYMMETRIC_CTR_DRBG_SEED_BYTE_SIZE];

    for (uint8_t i = 0; i < SYMMETRIC_CTR_DRBG_SEED_BYTE_SIZE; ++i)
        entropy[i] = i;
    symmetric_ctr_drbg_instantiate(drbg, entropy, NULL);
}

int8_t example_symmetric_ctr_drbg_seeds_a_key_generation() {
    symmetric_ctr_drbg_t drbg;
    uint8_t d[MLKEM_SEED_BYTE_SIZE], z[MLKEM_SEED_BYTE_SIZE];

    seeded_generator(&drbg);
    symmetric_ctr_drbg_generate(&drbg, d, MLKEM_SEED_BYTE_SIZE);
    symmetric_ctr_drbg_generate(&drbg, z, MLKEM_SEED_BYTE_SIZE);
    print_bytes("\nd = ", d, MLKEM_SEED_BYTE_SIZE);
    print_bytes("z = ", z, MLKEM_SEED_BYTE_SIZE);

    if (mlkem_keygen_internal(encapsulation_key, decapsulation_key, &mlkem_768, d, z) != SUCCESS)
        return EXAMPLE_FAILURE;
    print_bytes("ML-KEM-768 encapsulation key (first 32 bytes) = ", encapsulation_key, 32);
    printf("calls to the generator so far: %u\n", (unsigned) drbg.reseed_counter - 1u);

    // the seeds are secret: they are the whole key
    utils_secure_zero(d, sizeof(d));
    utils_secure_zero(z, sizeof(z));
    utils_secure_zero(&drbg, sizeof(drbg));
    return EXAMPLE_SUCCESS;
}

// A key encapsulation mechanism only produces a shared secret: the data is protected by a symmetric cipher.
// Alice has an ML-KEM key pair. Bob encapsulates, derives the key of an authenticated cipher from the shared
// secret with HKDF, and encrypts his message. Alice decapsulates, derives the same key, and decrypts.
// Every step on the side of Alice processes secrets: the decapsulation, the key derivation, the decryption
// and the verification of the tag.
#define EXAMPLE_MESSAGE "the constant-time decapsulation is only the first half"
#define EXAMPLE_MESSAGE_LEN 54u
#define EXAMPLE_HEADER "example"
#define EXAMPLE_HEADER_LEN 7u

// the key pair of Alice, and the encapsulation of Bob: ciphertext and shared secret
static void key_exchange(uint8_t shared_secret[MLKEM_SHARED_SECRET_BYTE_SIZE]) {
    symmetric_ctr_drbg_t drbg;
    uint8_t d[MLKEM_SEED_BYTE_SIZE], z[MLKEM_SEED_BYTE_SIZE], message[MLKEM_SEED_BYTE_SIZE];

    seeded_generator(&drbg);
    symmetric_ctr_drbg_generate(&drbg, d, MLKEM_SEED_BYTE_SIZE);
    symmetric_ctr_drbg_generate(&drbg, z, MLKEM_SEED_BYTE_SIZE);
    symmetric_ctr_drbg_generate(&drbg, message, MLKEM_SEED_BYTE_SIZE);
    mlkem_keygen_internal(encapsulation_key, decapsulation_key, &mlkem_768, d, z);
    mlkem_encaps_internal(kem_ciphertext, shared_secret, &mlkem_768, encapsulation_key, message);
    utils_secure_zero(d, sizeof(d));
    utils_secure_zero(z, sizeof(z));
    utils_secure_zero(message, sizeof(message));
    utils_secure_zero(&drbg, sizeof(drbg));
}

// the key of the cipher: 32 bytes derived from the shared secret, with a label which names the cipher.
// Two ciphers never receive the same key.
static void derive_key(uint8_t key[32], const uint8_t shared_secret[MLKEM_SHARED_SECRET_BYTE_SIZE], const char *label) {
    symmetric_hkdf_sha256(key, 32, shared_secret, MLKEM_SHARED_SECRET_BYTE_SIZE, NULL, 0,
                          (const uint8_t *) label, strlen(label));
}

int8_t example_symmetric_mlkem_then_aes_gcm() {
    // the key is used for one message: a fixed initialisation vector is not repeated
    static const uint8_t iv[SYMMETRIC_GCM_IV_BYTE_SIZE] = {0};
    symmetric_aes_key_t expanded_key;
    uint8_t secret_of_bob[MLKEM_SHARED_SECRET_BYTE_SIZE], secret_of_alice[MLKEM_SHARED_SECRET_BYTE_SIZE];
    uint8_t key[32], ciphertext[EXAMPLE_MESSAGE_LEN], tag[SYMMETRIC_GCM_TAG_BYTE_SIZE], decrypted[EXAMPLE_MESSAGE_LEN + 1] = {0};
    uint8_t status;

    // Bob
    key_exchange(secret_of_bob);
    derive_key(key, secret_of_bob, "example: aes-256-gcm");
    symmetric_aes_key_expansion(&expanded_key, key, 256);
    symmetric_aes_gcm_encrypt(ciphertext, tag, &expanded_key, iv, SYMMETRIC_GCM_IV_BYTE_SIZE,
                              (const uint8_t *) EXAMPLE_HEADER, EXAMPLE_HEADER_LEN,
                              (const uint8_t *) EXAMPLE_MESSAGE, EXAMPLE_MESSAGE_LEN);
    printf("\nBob sends: the ML-KEM-768 ciphertext (%d bytes), and\n", mlkem_ciphertext_byte_size(&mlkem_768));
    print_bytes("AES-256-GCM ciphertext = ", ciphertext, EXAMPLE_MESSAGE_LEN);
    print_bytes("tag                    = ", tag, SYMMETRIC_GCM_TAG_BYTE_SIZE);

    // Alice
    mlkem_decaps_internal(secret_of_alice, &mlkem_768, decapsulation_key, kem_ciphertext);
    derive_key(key, secret_of_alice, "example: aes-256-gcm");
    symmetric_aes_key_expansion(&expanded_key, key, 256);
    status = symmetric_aes_gcm_decrypt(decrypted, &expanded_key, iv, SYMMETRIC_GCM_IV_BYTE_SIZE,
                                       (const uint8_t *) EXAMPLE_HEADER, EXAMPLE_HEADER_LEN,
                                       ciphertext, EXAMPLE_MESSAGE_LEN, tag);
    printf("Alice decrypts: \"%s\"\n", (const char *) decrypted);
    if (status != SUCCESS || memcmp(decrypted, EXAMPLE_MESSAGE, EXAMPLE_MESSAGE_LEN) != 0)
        return EXAMPLE_FAILURE;

    // A modified ML-KEM ciphertext is not refused by the decapsulation (implicit rejection): Alice obtains
    // another shared secret, hence another key, and it is the authenticated cipher which refuses the message.
    kem_ciphertext[0] ^= 0x01;
    mlkem_decaps_internal(secret_of_alice, &mlkem_768, decapsulation_key, kem_ciphertext);
    derive_key(key, secret_of_alice, "example: aes-256-gcm");
    symmetric_aes_key_expansion(&expanded_key, key, 256);
    status = symmetric_aes_gcm_decrypt(decrypted, &expanded_key, iv, SYMMETRIC_GCM_IV_BYTE_SIZE,
                                       (const uint8_t *) EXAMPLE_HEADER, EXAMPLE_HEADER_LEN,
                                       ciphertext, EXAMPLE_MESSAGE_LEN, tag);
    printf("with a modified ML-KEM ciphertext, the tag is %s and the output is \"%s\"\n",
           status == SUCCESS ? "accepted" : "refused", (const char *) decrypted);

    utils_secure_zero(&expanded_key, sizeof(expanded_key));
    utils_secure_zero(key, sizeof(key));
    utils_secure_zero(secret_of_alice, sizeof(secret_of_alice));
    utils_secure_zero(secret_of_bob, sizeof(secret_of_bob));
    if (status != FAILURE || decrypted[0] != 0)
        return EXAMPLE_FAILURE;
    return EXAMPLE_SUCCESS;
}

int8_t example_symmetric_mlkem_then_chacha20_poly1305() {
    static const uint8_t nonce[SYMMETRIC_CHACHA20_NONCE_BYTE_SIZE] = {0};
    uint8_t secret_of_bob[MLKEM_SHARED_SECRET_BYTE_SIZE], secret_of_alice[MLKEM_SHARED_SECRET_BYTE_SIZE];
    uint8_t key[32], ciphertext[EXAMPLE_MESSAGE_LEN], tag[SYMMETRIC_POLY1305_TAG_BYTE_SIZE], decrypted[EXAMPLE_MESSAGE_LEN + 1] = {0};
    uint8_t status;

    // Bob
    key_exchange(secret_of_bob);
    derive_key(key, secret_of_bob, "example: chacha20-poly1305");
    symmetric_chacha20_poly1305_encrypt(ciphertext, tag, key, nonce, (const uint8_t *) EXAMPLE_HEADER, EXAMPLE_HEADER_LEN,
                                        (const uint8_t *) EXAMPLE_MESSAGE, EXAMPLE_MESSAGE_LEN);
    print_bytes("\nChaCha20-Poly1305 ciphertext = ", ciphertext, EXAMPLE_MESSAGE_LEN);
    print_bytes("tag                          = ", tag, SYMMETRIC_POLY1305_TAG_BYTE_SIZE);

    // Alice
    mlkem_decaps_internal(secret_of_alice, &mlkem_768, decapsulation_key, kem_ciphertext);
    derive_key(key, secret_of_alice, "example: chacha20-poly1305");
    status = symmetric_chacha20_poly1305_decrypt(decrypted, key, nonce, (const uint8_t *) EXAMPLE_HEADER, EXAMPLE_HEADER_LEN,
                                                 ciphertext, EXAMPLE_MESSAGE_LEN, tag);
    printf("Alice decrypts: \"%s\"\n", (const char *) decrypted);

    utils_secure_zero(key, sizeof(key));
    utils_secure_zero(secret_of_alice, sizeof(secret_of_alice));
    utils_secure_zero(secret_of_bob, sizeof(secret_of_bob));
    if (status != SUCCESS || memcmp(decrypted, EXAMPLE_MESSAGE, EXAMPLE_MESSAGE_LEN) != 0)
        return EXAMPLE_FAILURE;
    return EXAMPLE_SUCCESS;
}

// The variable-time verification of the tag reads the two tags until the first difference:
// the number of bytes it reads, hence its duration, tells how many leading bytes of a forged tag are correct.
// The constant-time verification always reads the 16 bytes.
int8_t example_symmetric_tag_comparison_leak() {
    static const uint8_t iv[SYMMETRIC_GCM_IV_BYTE_SIZE] = {0};
    symmetric_aes_key_t expanded_key;
    uint8_t key[32], ciphertext[EXAMPLE_MESSAGE_LEN], tag[SYMMETRIC_GCM_TAG_BYTE_SIZE], forged_tag[SYMMETRIC_GCM_TAG_BYTE_SIZE];
    uint8_t decrypted[EXAMPLE_MESSAGE_LEN];
    uint16_t bytes_read;

    for (uint8_t i = 0; i < 32; ++i)
        key[i] = i;
    symmetric_aes_key_expansion(&expanded_key, key, 256);
    symmetric_aes_gcm_encrypt(ciphertext, tag, &expanded_key, iv, SYMMETRIC_GCM_IV_BYTE_SIZE, NULL, 0,
                              (const uint8_t *) EXAMPLE_MESSAGE, EXAMPLE_MESSAGE_LEN);

    printf("\ncorrect leading bytes of the forged tag -> bytes read by the variable-time comparison\n");
    for (uint8_t correct = 0; correct < SYMMETRIC_GCM_TAG_BYTE_SIZE; correct = (uint8_t) (correct + 3)) {
        for (uint8_t i = 0; i < SYMMETRIC_GCM_TAG_BYTE_SIZE; ++i)
            forged_tag[i] = (uint8_t) (i < correct ? tag[i] : tag[i] ^ 0xFFu);
        if (symmetric_aes_gcm_decrypt_not_constant_time(decrypted, &expanded_key, iv, SYMMETRIC_GCM_IV_BYTE_SIZE, NULL, 0,
                                                        ciphertext, EXAMPLE_MESSAGE_LEN, forged_tag) != FAILURE)
            return EXAMPLE_FAILURE;
        bytes_read = utils_memcmp_not_constant_time_bytes_read();
        printf("  %2d -> %2d\n", correct, bytes_read);
        if (bytes_read != correct + 1)
            return EXAMPLE_FAILURE;
        if (symmetric_aes_gcm_decrypt(decrypted, &expanded_key, iv, SYMMETRIC_GCM_IV_BYTE_SIZE, NULL, 0,
                                      ciphertext, EXAMPLE_MESSAGE_LEN, forged_tag) != FAILURE)
            return EXAMPLE_FAILURE;
    }
    return EXAMPLE_SUCCESS;
}
