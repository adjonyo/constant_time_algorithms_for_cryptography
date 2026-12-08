#include <stdio.h>
#include <string.h>
#include "../../main/constants.h"
#include "example_slhdsa.h"

static void print_bytes(const char *label, const uint8_t *bytes, size_t len) {
    printf("%s", label);
    for (size_t i = 0; i < len; ++i)
        printf("%02x", bytes[i]);
    printf("\n");
}

// the six parameter sets with SHAKE256, and the sizes which follow from them
int8_t example_slhdsa_parameter_sets() {
    const slhdsa_parameters_t *const parameters[6] = {
            &slhdsa_shake_128s, &slhdsa_shake_128f, &slhdsa_shake_192s, &slhdsa_shake_192f, &slhdsa_shake_256s, &slhdsa_shake_256f
    };

    printf("\n");
    printf("parameter set        n   h   d  h'   a   k   m | public key  secret key  signature (FORS + hypertree)\n");
    for (uint8_t i = 0; i < 6; ++i) {
        const slhdsa_parameters_t *p = parameters[i];
        printf("%s  %2d  %2d  %2d  %2d  %2d  %2d  %2d | %10u  %10u  %9u (%u + %u)\n", p->name, p->n, p->h, p->d, p->h_prime, p->a, p->k, p->m,
               (unsigned) SLHDSA_PUBLIC_KEY_BYTE_SIZE(p), (unsigned) SLHDSA_SECRET_KEY_BYTE_SIZE(p), (unsigned) SLHDSA_SIGNATURE_BYTE_SIZE(p),
               (unsigned) SLHDSA_FORS_SIGNATURE_BYTE_SIZE(p), (unsigned) SLHDSA_HT_SIGNATURE_BYTE_SIZE(p));
    }
    return EXAMPLE_SUCCESS;
}

// a WOTS+ signature: the chain i is advanced by digit[i] steps by the signer, and by the 15 - digit[i]
// remaining steps by the verifier. The digits are public: they are those of the message.
int8_t example_slhdsa_wots_chains() {
    const slhdsa_parameters_t *p = &slhdsa_shake_128f;
    const uint16_t len = (uint16_t) SLHDSA_WOTS_LEN(p);
    uint8_t sk_seed[16], pk_seed[16], message[16];
    uint8_t pk[16], pk_from_sig[16], signature[35 * 16];
    uint16_t digits[35];
    uint32_t steps = 0;
    slhdsa_address_t address;

    // NOT random: a real SK.seed must be random
    for (uint8_t i = 0; i < 16; ++i) {
        sk_seed[i] = (uint8_t) (i + 1u);
        pk_seed[i] = (uint8_t) (0xa0u + i);
        message[i] = (uint8_t) (17u * i + 3u);
    }
    memset(&address, 0, sizeof(address));
    slhdsa_address_set_type_and_clear(&address, SLHDSA_ADDRESS_WOTS_HASH);
    slhdsa_address_set_key_pair(&address, 2);

    slhdsa_wots_message_to_digits(digits, p, message);
    slhdsa_wots_pk_gen(pk, p, sk_seed, pk_seed, &address);
    slhdsa_wots_sign(signature, p, message, sk_seed, pk_seed, &address);
    slhdsa_wots_pk_from_sig(pk_from_sig, p, signature, message, pk_seed, &address);

    printf("\n");
    print_bytes("message                      = ", message, p->n);
    printf("digits (32 + 3 for checksum) = ");
    for (uint16_t i = 0; i < len; ++i) {
        printf("%x%s", digits[i], (i == 2 * p->n - 1) ? " " : "");
        steps += digits[i];
    }
    printf("\nsteps computed by the signer = %u, by the verifier = %u (total %u = 35 chains of 15 steps)\n",
           (unsigned) steps, (unsigned) (len * (SLHDSA_W - 1u) - steps), (unsigned) (len * (SLHDSA_W - 1u)));
    print_bytes("first element of signature   = ", signature, p->n);
    print_bytes("WOTS+ public key             = ", pk, p->n);
    print_bytes("public key from signature    = ", pk_from_sig, p->n);

    if (memcmp(pk, pk_from_sig, p->n) != 0)
        return EXAMPLE_FAILURE;
    return EXAMPLE_SUCCESS;
}

// key generation, signature and verification with SLH-DSA-SHAKE-128f
int8_t example_slhdsa_sign_and_verify() {
    const slhdsa_parameters_t *p = &slhdsa_shake_128f;
    const uint8_t message[] = "constant-time algorithms for cryptography";
    const uint8_t context[] = "example";
    uint8_t sk_seed[16], sk_prf[16], pk_seed[16], randomness[16];
    uint8_t pk[SLHDSA_SHAKE_128F_PUBLIC_KEY_BYTE_SIZE], sk[SLHDSA_SHAKE_128F_SECRET_KEY_BYTE_SIZE];
    // static: 17088 bytes
    static uint8_t signature[SLHDSA_SHAKE_128F_SIGNATURE_BYTE_SIZE];
    uint8_t valid, valid_modified_message, valid_modified_signature;

    // NOT random: the three seeds and the additional randomness must come from a random generator
    for (uint8_t i = 0; i < 16; ++i) {
        sk_seed[i] = (uint8_t) (i + 1u);
        sk_prf[i] = (uint8_t) (0x40u + i);
        pk_seed[i] = (uint8_t) (0xa0u + i);
        randomness[i] = (uint8_t) (0xf0u ^ (7u * i));
    }
    slhdsa_keygen_internal(pk, sk, p, sk_seed, sk_prf, pk_seed);
    slhdsa_sign(signature, p, message, sizeof(message) - 1, context, sizeof(context) - 1, sk, randomness);
    valid = slhdsa_verify(p, message, sizeof(message) - 1, context, sizeof(context) - 1, signature, sizeof(signature), pk);

    printf("\n%s\n", p->name);
    print_bytes("public key (PK.seed || PK.root)   = ", pk, sizeof(pk));
    printf("message                           = \"%s\"\n", (const char *) message);
    printf("signature                         = %u bytes\n", (unsigned) sizeof(signature));
    print_bytes("  randomizer R                    = ", signature, p->n);
    print_bytes("  first FORS secret value         = ", signature + p->n, p->n);
    printf("verification                      = %s\n", valid == SUCCESS ? "valid" : "INVALID");

    valid_modified_message = slhdsa_verify(p, message, sizeof(message) - 2, context, sizeof(context) - 1, signature, sizeof(signature), pk);
    printf("without the last byte of message  = %s\n", valid_modified_message == SUCCESS ? "VALID" : "invalid");
    signature[1000] ^= 0x01u;
    valid_modified_signature = slhdsa_verify(p, message, sizeof(message) - 1, context, sizeof(context) - 1, signature, sizeof(signature), pk);
    printf("with one bit of signature flipped = %s\n", valid_modified_signature == SUCCESS ? "VALID" : "invalid");

    if (valid != SUCCESS || valid_modified_message != FAILURE || valid_modified_signature != FAILURE)
        return EXAMPLE_FAILURE;
    return EXAMPLE_SUCCESS;
}
