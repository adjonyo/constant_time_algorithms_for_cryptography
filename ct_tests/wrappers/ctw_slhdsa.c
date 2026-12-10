#include <string.h>
#include "ctw_slhdsa.h"

#define P (&slhdsa_shake_128f)

// public constants

static const uint8_t ctw_pk_seed[CTW_SLHDSA_N] = {
        0xa0, 0xa1, 0xa2, 0xa3, 0xa4, 0xa5, 0xa6, 0xa7, 0xa8, 0xa9, 0xaa, 0xab, 0xac, 0xad, 0xae, 0xaf
};
// a WOTS+ message whose 32 digits take all the values from 0 to 15: every chain length is exercised
static const uint8_t ctw_wots_message[CTW_SLHDSA_N] = {
        0x01, 0x23, 0x45, 0x67, 0x89, 0xab, 0xcd, 0xef, 0xf0, 0xe1, 0xd2, 0xc3, 0xb4, 0xa5, 0x96, 0x87
};
// a message digest (m = 34 bytes): 25 bytes for the FORS indices, 8 for the tree index, 1 for the leaf index
static const uint8_t ctw_digest[34] = {
        0x3b, 0x5f, 0x02, 0xc4, 0x91, 0xe7, 0x6a, 0x18, 0xd3, 0x7c, 0x45, 0xb9, 0x0e, 0xf2, 0x86, 0x2d,
        0x54, 0xab, 0x39, 0xc0, 0x77, 0x1e, 0x93, 0x68, 0xfd, 0x12, 0x34, 0x56, 0x78, 0x9a, 0xbc, 0xde,
        0xf0, 0x05
};
static const uint8_t ctw_message[] = "message to be signed";
static const uint8_t ctw_context[] = "context";
static const uint8_t ctw_additional_randomness[CTW_SLHDSA_N] = {
        0x10, 0x32, 0x54, 0x76, 0x98, 0xba, 0xdc, 0xfe, 0x0f, 0x1e, 0x2d, 0x3c, 0x4b, 0x5a, 0x69, 0x78
};
#define CTW_TREE_INDEX 0x123456789abcdefull
#define CTW_LEAF_INDEX 5u

// address of a WOTS+ key (or of the XMSS tree which contains it)
static void ctw_wots_address(slhdsa_address_t *address) {
    memset(address, 0, sizeof(*address));
    slhdsa_address_set_layer(address, 3);
    slhdsa_address_set_tree(address, CTW_TREE_INDEX);
    slhdsa_address_set_type_and_clear(address, SLHDSA_ADDRESS_WOTS_HASH);
    slhdsa_address_set_key_pair(address, CTW_LEAF_INDEX);
    slhdsa_address_set_chain(address, 7);
}

// address of a FORS key
static void ctw_fors_address(slhdsa_address_t *address) {
    memset(address, 0, sizeof(*address));
    slhdsa_address_set_tree(address, CTW_TREE_INDEX);
    slhdsa_address_set_type_and_clear(address, SLHDSA_ADDRESS_FORS_TREE);
    slhdsa_address_set_key_pair(address, CTW_LEAF_INDEX);
}

// hash functions: the secret is the input of the hash function

uint8_t ctw_slhdsa_prf(uint8_t *output, const uint8_t *sk_seed) {
    slhdsa_address_t address;

    ctw_wots_address(&address);
    slhdsa_address_set_type_and_clear(&address, SLHDSA_ADDRESS_WOTS_PRF);
    return slhdsa_prf(output, P, ctw_pk_seed, sk_seed, &address);
}

uint8_t ctw_slhdsa_f(uint8_t *output, const uint8_t *input) {
    slhdsa_address_t address;

    ctw_wots_address(&address);
    return slhdsa_f(output, P, ctw_pk_seed, &address, input);
}

uint8_t ctw_slhdsa_h(uint8_t *output, const uint8_t *left, const uint8_t *right) {
    slhdsa_address_t address;

    ctw_wots_address(&address);
    slhdsa_address_set_type_and_clear(&address, SLHDSA_ADDRESS_TREE);
    return slhdsa_h(output, P, ctw_pk_seed, &address, left, right);
}

// input: 35 * 16 bytes (the ends of the chains of a WOTS+ key)
uint8_t ctw_slhdsa_t(uint8_t *output, const uint8_t *input) {
    slhdsa_address_t address;

    ctw_wots_address(&address);
    slhdsa_address_set_type_and_clear(&address, SLHDSA_ADDRESS_WOTS_PK);
    return slhdsa_t(output, P, ctw_pk_seed, &address, input, CTW_SLHDSA_WOTS_LEN);
}

// in the scheme the message is public; here it is the argument, to check that the conversion itself has no leak
uint8_t ctw_slhdsa_wots_message_to_digits(uint16_t *digits, const uint8_t *message) {
    return slhdsa_wots_message_to_digits(digits, P, message);
}

// WOTS+: the whole chain (15 steps) from a secret value
uint8_t ctw_slhdsa_chain(uint8_t *output, const uint8_t *input) {
    slhdsa_address_t address;

    ctw_wots_address(&address);
    return slhdsa_chain(output, P, input, 0, SLHDSA_W - 1u, ctw_pk_seed, &address);
}

uint8_t ctw_slhdsa_wots_pk_gen(uint8_t *pk, const uint8_t *sk_seed) {
    slhdsa_address_t address;

    ctw_wots_address(&address);
    return slhdsa_wots_pk_gen(pk, P, sk_seed, ctw_pk_seed, &address);
}

uint8_t ctw_slhdsa_wots_sign(uint8_t *signature, const uint8_t *sk_seed) {
    slhdsa_address_t address;

    ctw_wots_address(&address);
    return slhdsa_wots_sign(signature, P, ctw_wots_message, sk_seed, ctw_pk_seed, &address);
}

// XMSS: the node 0 of the given (public) height; height 3 is the root of a tree of SLH-DSA-SHAKE-128f
uint8_t ctw_slhdsa_xmss_node(uint8_t *node, const uint8_t *sk_seed, uint32_t height) {
    slhdsa_address_t address;

    ctw_wots_address(&address);
    return slhdsa_xmss_node(node, P, sk_seed, 0, height, ctw_pk_seed, &address);
}

uint8_t ctw_slhdsa_xmss_sign(uint8_t *signature, const uint8_t *sk_seed) {
    slhdsa_address_t address;

    ctw_wots_address(&address);
    return slhdsa_xmss_sign(signature, P, ctw_wots_message, sk_seed, CTW_LEAF_INDEX, ctw_pk_seed, &address);
}

// hypertree: the message (a FORS public key in the scheme) and the two indices are public
uint8_t ctw_slhdsa_ht_sign(uint8_t *signature, const uint8_t *sk_seed) {
    return slhdsa_ht_sign(signature, P, ctw_wots_message, sk_seed, ctw_pk_seed, CTW_TREE_INDEX, CTW_LEAF_INDEX);
}

// FORS: the message digest is public

uint8_t ctw_slhdsa_fors_sk_gen(uint8_t *sk, const uint8_t *sk_seed) {
    slhdsa_address_t address;

    ctw_fors_address(&address);
    return slhdsa_fors_sk_gen(sk, P, sk_seed, ctw_pk_seed, &address, 77);
}

// the node 1 of the given (public) height; height 6 is the root of the second tree of SLH-DSA-SHAKE-128f
uint8_t ctw_slhdsa_fors_node(uint8_t *node, const uint8_t *sk_seed, uint32_t height) {
    slhdsa_address_t address;

    ctw_fors_address(&address);
    return slhdsa_fors_node(node, P, sk_seed, 1, height, ctw_pk_seed, &address);
}

uint8_t ctw_slhdsa_fors_sign(uint8_t *signature, const uint8_t *sk_seed) {
    slhdsa_address_t address;

    ctw_fors_address(&address);
    return slhdsa_fors_sign(signature, P, ctw_digest, sk_seed, ctw_pk_seed, &address);
}

// SLH-DSA: SK.seed and SK.prf are the secrets; PK.seed is public

uint8_t ctw_slhdsa_keygen_internal(uint8_t *pk, uint8_t *sk, const uint8_t *sk_seed, const uint8_t *sk_prf) {
    return slhdsa_keygen_internal(pk, sk, P, sk_seed, sk_prf, ctw_pk_seed);
}

// the secret key is built by the key generation, so that it is a valid key (PK.root matches SK.seed);
// deterministic variant
uint8_t ctw_slhdsa_sign_internal(uint8_t *signature, const uint8_t *sk_seed, const uint8_t *sk_prf) {
    uint8_t pk[SLHDSA_SHAKE_128F_PUBLIC_KEY_BYTE_SIZE], sk[SLHDSA_SHAKE_128F_SECRET_KEY_BYTE_SIZE];

    slhdsa_keygen_internal(pk, sk, P, sk_seed, sk_prf, ctw_pk_seed);
    return slhdsa_sign_internal(signature, P, ctw_message, sizeof(ctw_message) - 1, sk, NULL);
}

// external interface, hedged variant, with a context
uint8_t ctw_slhdsa_sign(uint8_t *signature, const uint8_t *sk_seed, const uint8_t *sk_prf) {
    uint8_t pk[SLHDSA_SHAKE_128F_PUBLIC_KEY_BYTE_SIZE], sk[SLHDSA_SHAKE_128F_SECRET_KEY_BYTE_SIZE];

    slhdsa_keygen_internal(pk, sk, P, sk_seed, sk_prf, ctw_pk_seed);
    return slhdsa_sign(signature, P, ctw_message, sizeof(ctw_message) - 1, ctw_context, sizeof(ctw_context) - 1, sk, ctw_additional_randomness);
}
