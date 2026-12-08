#include <stdio.h>
#include <string.h>
#include "../../main/constants.h"
#include "example_mlkem.h"
#include "../../src/utils/utils.h"

static uint8_t encapsulation_key[MLKEM_MAXIMAL_ENCAPSULATION_KEY_BYTE_SIZE];
static uint8_t decapsulation_key[MLKEM_MAXIMAL_DECAPSULATION_KEY_BYTE_SIZE];
static uint8_t ciphertext[MLKEM_MAXIMAL_CIPHERTEXT_BYTE_SIZE];

static void print_bytes(const char *label, const uint8_t *bytes, uint16_t len) {
    printf("%s", label);
    for (uint16_t i = 0; i < len; ++i)
        printf("%02x", bytes[i]);
    printf("\n");
}

// in a real application d, z and message come from a cryptographically secure random generator
static void fixed_seeds(uint8_t d[32], uint8_t z[32], uint8_t message[32]) {
    for (uint8_t i = 0; i < 32; ++i) {
        d[i] = i;
        z[i] = (uint8_t) (0x80u + i);
        message[i] = (uint8_t) (0xFFu - i);
    }
}

int8_t example_mlkem_768_key_exchange() {
    uint8_t d[32], z[32], message[32];
    uint8_t secret_of_alice[MLKEM_SHARED_SECRET_BYTE_SIZE], secret_of_bob[MLKEM_SHARED_SECRET_BYTE_SIZE];

    fixed_seeds(d, z, message);

    printf("\nML-KEM-768\n");
    // Alice generates a key pair, and sends the encapsulation key to Bob
    mlkem_keygen_internal(encapsulation_key, decapsulation_key, &mlkem_768, d, z);
    printf("encapsulation key: %d bytes\n", mlkem_encapsulation_key_byte_size(&mlkem_768));
    printf("decapsulation key: %d bytes\n", mlkem_decapsulation_key_byte_size(&mlkem_768));
    // Bob encapsulates: he obtains a shared secret, and a ciphertext which he sends to Alice
    mlkem_encaps_internal(ciphertext, secret_of_bob, &mlkem_768, encapsulation_key, message);
    printf("ciphertext:        %d bytes\n", mlkem_ciphertext_byte_size(&mlkem_768));
    // Alice decapsulates
    mlkem_decaps_internal(secret_of_alice, &mlkem_768, decapsulation_key, ciphertext);
    print_bytes("shared secret of Bob   = ", secret_of_bob, MLKEM_SHARED_SECRET_BYTE_SIZE);
    print_bytes("shared secret of Alice = ", secret_of_alice, MLKEM_SHARED_SECRET_BYTE_SIZE);

    if (memcmp(secret_of_alice, secret_of_bob, MLKEM_SHARED_SECRET_BYTE_SIZE) == 0)
        return EXAMPLE_SUCCESS;
    else
        return EXAMPLE_FAILURE;
}

// the decapsulation of a modified ciphertext does not fail: it returns an unrelated key
int8_t example_mlkem_768_implicit_rejection() {
    uint8_t d[32], z[32], message[32];
    uint8_t secret_of_alice[MLKEM_SHARED_SECRET_BYTE_SIZE], secret_of_bob[MLKEM_SHARED_SECRET_BYTE_SIZE];
    uint8_t return_value;

    fixed_seeds(d, z, message);
    mlkem_keygen_internal(encapsulation_key, decapsulation_key, &mlkem_768, d, z);
    mlkem_encaps_internal(ciphertext, secret_of_bob, &mlkem_768, encapsulation_key, message);

    // one bit of the ciphertext is flipped in transit
    ciphertext[10] ^= 0x04u;
    return_value = mlkem_decaps_internal(secret_of_alice, &mlkem_768, decapsulation_key, ciphertext);

    printf("\nreturn value of the decapsulation = %d (SUCCESS)\n", return_value);
    print_bytes("shared secret of Bob   = ", secret_of_bob, MLKEM_SHARED_SECRET_BYTE_SIZE);
    print_bytes("shared secret of Alice = ", secret_of_alice, MLKEM_SHARED_SECRET_BYTE_SIZE);

    if (memcmp(secret_of_alice, secret_of_bob, MLKEM_SHARED_SECRET_BYTE_SIZE) != 0)
        return EXAMPLE_SUCCESS;
    else
        return EXAMPLE_FAILURE;
}

// The two decapsulations return the same key. The variable-time one compares the received ciphertext with the
// re-encrypted one byte by byte, and stops at the first difference: the number of bytes it reads tells the attacker
// whether the ciphertext was valid, and, if not, where the first difference is.
int8_t example_mlkem_768_pairs() {
    uint8_t d[32], z[32], message[32];
    uint8_t secret_1[MLKEM_SHARED_SECRET_BYTE_SIZE], secret_2[MLKEM_SHARED_SECRET_BYTE_SIZE];
    const uint16_t positions[3] = {0, 500, 1087};
    uint8_t same = 1;

    fixed_seeds(d, z, message);
    mlkem_keygen_internal(encapsulation_key, decapsulation_key, &mlkem_768, d, z);
    mlkem_encaps_internal(ciphertext, secret_1, &mlkem_768, encapsulation_key, message);

    printf("\nML-KEM-768 decapsulation: bytes read by the comparison of the ciphertexts (1088 bytes)\n");
    printf("ciphertext                  variable time    constant time    same key\n");
    for (uint8_t t = 0; t < 4; ++t) {
        if (t > 0)
            ciphertext[positions[t - 1]] ^= 0x01u;
        mlkem_decaps_internal(secret_1, &mlkem_768, decapsulation_key, ciphertext);
        mlkem_decaps_internal_not_constant_time(secret_2, &mlkem_768, decapsulation_key, ciphertext);
        same &= (uint8_t) (memcmp(secret_1, secret_2, MLKEM_SHARED_SECRET_BYTE_SIZE) == 0);
        if (t == 0)
            printf("valid                       %4d             1088             %s\n",
                   utils_memcmp_not_constant_time_bytes_read(), same ? "yes" : "NO");
        else
            printf("bit flipped in byte %4d    %4d             1088             %s\n", positions[t - 1],
                   utils_memcmp_not_constant_time_bytes_read(), same ? "yes" : "NO");
        if (t > 0)
            ciphertext[positions[t - 1]] ^= 0x01u;
    }

    return same ? EXAMPLE_SUCCESS : EXAMPLE_FAILURE;
}
