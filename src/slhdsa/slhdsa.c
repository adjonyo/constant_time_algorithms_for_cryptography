#include <string.h>
#include <main/constants.h>

#include "slhdsa.h"
#include "../sha3/sha3.h"
#include "../utils/utils.h"

// Constant-time summary (see also slhdsa.h). The loops of this file are driven by:
// - the parameters n, len, h', d, a, k: public constants;
// - the base-16 digits of a WOTS+ message (lengths of the chains in slhdsa_wots_sign and
//   slhdsa_wots_pk_from_sig): the message is a FORS public key or an XMSS root, which the
//   verifier recomputes from the signature, so it is public;
// - the FORS indices (which secret value is revealed, which nodes form the authentication paths):
//   they are the first k * a bits of the message digest, which is public;
// - the tree index and the leaf index (which XMSS trees are used, and which authentication paths):
//   they are the following bits of the message digest, which is public.
// The secret values (SK.seed, SK.prf, the outputs of PRF, the intermediate values of the chains)
// are only copied and hashed. The hash function itself (Keccak) is a fixed sequence of
// XOR, AND, NOT and rotations by constants. Its execution time depends on the length of its
// input, which is here always a public quantity.

// Parameter sets (table 2 of FIPS 205)

//                                                     name                  n   h   d   h'  a   k   m
const slhdsa_parameters_t slhdsa_shake_128s = {"SLH-DSA-SHAKE-128s", 16, 63, 7, 9, 12, 14, 30};
const slhdsa_parameters_t slhdsa_shake_128f = {"SLH-DSA-SHAKE-128f", 16, 66, 22, 3, 6, 33, 34};
const slhdsa_parameters_t slhdsa_shake_192s = {"SLH-DSA-SHAKE-192s", 24, 63, 7, 9, 14, 17, 39};
const slhdsa_parameters_t slhdsa_shake_192f = {"SLH-DSA-SHAKE-192f", 24, 66, 22, 3, 8, 33, 42};
const slhdsa_parameters_t slhdsa_shake_256s = {"SLH-DSA-SHAKE-256s", 32, 64, 8, 8, 14, 22, 47};
const slhdsa_parameters_t slhdsa_shake_256f = {"SLH-DSA-SHAKE-256f", 32, 68, 17, 4, 9, 35, 49};

// Addresses

#define SLHDSA_ADDRESS_OFFSET_LAYER 0u
#define SLHDSA_ADDRESS_OFFSET_TREE 4u
#define SLHDSA_ADDRESS_OFFSET_TYPE 16u
#define SLHDSA_ADDRESS_OFFSET_KEY_PAIR 20u
#define SLHDSA_ADDRESS_OFFSET_CHAIN 24u
#define SLHDSA_ADDRESS_OFFSET_HASH 28u

// toByte(x, 4): big-endian
static void slhdsa_store_uint32_t(uint8_t *output, uint32_t x) {
    output[0] = (uint8_t) (x >> 24u);
    output[1] = (uint8_t) (x >> 16u);
    output[2] = (uint8_t) (x >> 8u);
    output[3] = (uint8_t) x;
}

static uint32_t slhdsa_load_uint32_t(const uint8_t *input) {
    return ((uint32_t) input[0] << 24u) | ((uint32_t) input[1] << 16u) | ((uint32_t) input[2] << 8u) | (uint32_t) input[3];
}

void slhdsa_address_set_layer(slhdsa_address_t *address, uint32_t layer) {
    slhdsa_store_uint32_t(address->bytes + SLHDSA_ADDRESS_OFFSET_LAYER, layer);
}

// the tree address has 12 bytes, but the index of a tree is always smaller than 2^64
void slhdsa_address_set_tree(slhdsa_address_t *address, uint64_t tree) {
    slhdsa_store_uint32_t(address->bytes + SLHDSA_ADDRESS_OFFSET_TREE, 0);
    slhdsa_store_uint32_t(address->bytes + SLHDSA_ADDRESS_OFFSET_TREE + 4, (uint32_t) (tree >> 32u));
    slhdsa_store_uint32_t(address->bytes + SLHDSA_ADDRESS_OFFSET_TREE + 8, (uint32_t) tree);
}

void slhdsa_address_set_type_and_clear(slhdsa_address_t *address, uint32_t type) {
    slhdsa_store_uint32_t(address->bytes + SLHDSA_ADDRESS_OFFSET_TYPE, type);
    memset(address->bytes + SLHDSA_ADDRESS_OFFSET_KEY_PAIR, 0, 12);
}

void slhdsa_address_set_key_pair(slhdsa_address_t *address, uint32_t key_pair) {
    slhdsa_store_uint32_t(address->bytes + SLHDSA_ADDRESS_OFFSET_KEY_PAIR, key_pair);
}

uint32_t slhdsa_address_get_key_pair(const slhdsa_address_t *address) {
    return slhdsa_load_uint32_t(address->bytes + SLHDSA_ADDRESS_OFFSET_KEY_PAIR);
}

void slhdsa_address_set_chain(slhdsa_address_t *address, uint32_t chain) {
    slhdsa_store_uint32_t(address->bytes + SLHDSA_ADDRESS_OFFSET_CHAIN, chain);
}

void slhdsa_address_set_tree_height(slhdsa_address_t *address, uint32_t tree_height) {
    slhdsa_store_uint32_t(address->bytes + SLHDSA_ADDRESS_OFFSET_CHAIN, tree_height);
}

void slhdsa_address_set_hash(slhdsa_address_t *address, uint32_t hash) {
    slhdsa_store_uint32_t(address->bytes + SLHDSA_ADDRESS_OFFSET_HASH, hash);
}

void slhdsa_address_set_tree_index(slhdsa_address_t *address, uint32_t tree_index) {
    slhdsa_store_uint32_t(address->bytes + SLHDSA_ADDRESS_OFFSET_HASH, tree_index);
}

uint32_t slhdsa_address_get_tree_index(const slhdsa_address_t *address) {
    return slhdsa_load_uint32_t(address->bytes + SLHDSA_ADDRESS_OFFSET_HASH);
}

// Hash functions

#define SLHDSA_MAX_HASH_PARTS 5u

// SHAKE256 of the concatenation of several byte strings.
// The secret inputs are only absorbed in the sponge. The context, which contains a state
// from which a secret input could be recomputed, is erased before returning.
static void slhdsa_shake256(uint8_t *output, size_t output_len, const uint8_t *const parts[], const size_t lengths[], uint8_t count) {
    sha3_context_t context;

    sha3_init(&context, SHA3_SHAKE256_RATE);
    for (uint8_t i = 0; i < count; ++i)
        sha3_absorb(&context, parts[i], lengths[i]);
    sha3_finalize(&context, SHA3_DOMAIN_SHAKE);
    sha3_squeeze(&context, output, output_len);
    utils_secure_zero(&context, (uint16_t) sizeof(context));
}

// SHAKE256(PK.seed || ADRS || input_a || input_b, 8n): the tweakable hash functions PRF, F, H and T_l
static void slhdsa_tweakable_hash(uint8_t *output, const slhdsa_parameters_t *p, const uint8_t *pk_seed, const slhdsa_address_t *address,
                                  const uint8_t *input_a, size_t input_a_len, const uint8_t *input_b, size_t input_b_len) {
    const uint8_t *const parts[4] = {pk_seed, address->bytes, input_a, input_b};
    const size_t lengths[4] = {p->n, SLHDSA_ADDRESS_BYTE_SIZE, input_a_len, input_b_len};

    slhdsa_shake256(output, p->n, parts, lengths, 4);
}

uint8_t slhdsa_prf(uint8_t *output, const slhdsa_parameters_t *p, const uint8_t *pk_seed, const uint8_t *sk_seed, const slhdsa_address_t *address) {
    slhdsa_tweakable_hash(output, p, pk_seed, address, sk_seed, p->n, sk_seed, 0);
    return SUCCESS;
}

uint8_t slhdsa_f(uint8_t *output, const slhdsa_parameters_t *p, const uint8_t *pk_seed, const slhdsa_address_t *address, const uint8_t *input) {
    slhdsa_tweakable_hash(output, p, pk_seed, address, input, p->n, input, 0);
    return SUCCESS;
}

uint8_t slhdsa_h(uint8_t *output, const slhdsa_parameters_t *p, const uint8_t *pk_seed, const slhdsa_address_t *address, const uint8_t *left, const uint8_t *right) {
    slhdsa_tweakable_hash(output, p, pk_seed, address, left, p->n, right, p->n);
    return SUCCESS;
}

uint8_t slhdsa_t(uint8_t *output, const slhdsa_parameters_t *p, const uint8_t *pk_seed, const slhdsa_address_t *address, const uint8_t *input, uint16_t count) {
    slhdsa_tweakable_hash(output, p, pk_seed, address, input, (size_t) count * p->n, input, 0);
    return SUCCESS;
}

// PRF_msg(SK.prf, opt_rand, M) = SHAKE256(SK.prf || opt_rand || M, 8n), where M = prefix || message.
// SK.prf is secret and only absorbed; the output is the randomizer R, published in the signature.
static void slhdsa_prf_msg(uint8_t *output, const slhdsa_parameters_t *p, const uint8_t *sk_prf, const uint8_t *opt_rand,
                           const uint8_t *prefix, size_t prefix_len, const uint8_t *message, size_t message_len) {
    const uint8_t *const parts[4] = {sk_prf, opt_rand, prefix, message};
    const size_t lengths[4] = {p->n, p->n, prefix_len, message_len};

    slhdsa_shake256(output, p->n, parts, lengths, 4);
}

// H_msg(R, PK.seed, PK.root, M) = SHAKE256(R || PK.seed || PK.root || M, 8m), where M = prefix || message.
// All the inputs are public: the verifier computes the same digest.
static void slhdsa_h_msg(uint8_t *output, const slhdsa_parameters_t *p, const uint8_t *r, const uint8_t *pk_seed, const uint8_t *pk_root,
                         const uint8_t *prefix, size_t prefix_len, const uint8_t *message, size_t message_len) {
    const uint8_t *const parts[SLHDSA_MAX_HASH_PARTS] = {r, pk_seed, pk_root, prefix, message};
    const size_t lengths[SLHDSA_MAX_HASH_PARTS] = {p->n, p->n, p->n, prefix_len, message_len};

    slhdsa_shake256(output, p->m, parts, lengths, SLHDSA_MAX_HASH_PARTS);
}

// Conversion

// algorithm 4 of FIPS 205: the input is read as a big-endian bit string, cut into blocks of b bits.
// Only shifts and masks: there is no division, and the number of iterations depends on b and output_len only.
uint8_t slhdsa_base_2b(uint16_t *output, const uint8_t *input, uint8_t b, uint16_t output_len) {
    uint32_t total = 0;
    uint8_t bits = 0;
    uint16_t in = 0;

    for (uint16_t out = 0; out < output_len; ++out) {
        while (bits < b) {
            total = (total << 8u) | input[in];
            in++;
            bits = (uint8_t) (bits + 8u);
        }
        bits = (uint8_t) (bits - b);
        output[out] = (uint16_t) ((total >> bits) & ((1u << b) - 1u));
        // forget the bits which have been used, so that total never overflows
        total &= (1u << bits) - 1u;
    }
    return SUCCESS;
}

// reference for the tests: the bit number t of the input is the bit 7 - (t mod 8) of the byte floor(t / 8)
uint8_t slhdsa_base_2b_reference(uint16_t *output, const uint8_t *input, uint8_t b, uint16_t output_len) {
    uint32_t t = 0;

    for (uint16_t out = 0; out < output_len; ++out) {
        output[out] = 0;
        for (uint8_t j = 0; j < b; ++j) {
            output[out] = (uint16_t) ((output[out] << 1u) | ((input[t / 8u] >> (7u - t % 8u)) & 0x1u));
            t++;
        }
    }
    return SUCCESS;
}

// first part of algorithms 7 and 8 of FIPS 205: the 2n digits of the message, then the 3 digits of
// the checksum, which is the sum of (w - 1 - digit) and is at most 2n * 15 = 960 < 2^12
uint8_t slhdsa_wots_message_to_digits(uint16_t *digits, const slhdsa_parameters_t *p, const uint8_t *message) {
    const uint16_t len1 = (uint16_t) (2u * p->n);
    uint32_t checksum = 0;
    uint8_t checksum_bytes[2];

    slhdsa_base_2b(digits, message, SLHDSA_LG_W, len1);
    for (uint16_t i = 0; i < len1; ++i)
        checksum += SLHDSA_W - 1u - digits[i];
    // the checksum has len2 * lg_w = 12 bits: it is shifted by 4 bits to fill two bytes
    checksum <<= 4u;
    checksum_bytes[0] = (uint8_t) (checksum >> 8u);
    checksum_bytes[1] = (uint8_t) checksum;
    slhdsa_base_2b(digits + len1, checksum_bytes, SLHDSA_LG_W, SLHDSA_WOTS_LEN2);
    return SUCCESS;
}

// WOTS+

// algorithm 5 of FIPS 205. The value which is hashed may be secret (signature generation);
// start and steps are public: they are constants, or digits of the public message.
uint8_t slhdsa_chain(uint8_t *output, const slhdsa_parameters_t *p, const uint8_t *input, uint32_t start, uint32_t steps, const uint8_t *pk_seed, slhdsa_address_t *address) {
    memmove(output, input, p->n);
    for (uint32_t j = start; j < start + steps; ++j) {
        slhdsa_address_set_hash(address, j);
        // the input of F is completely absorbed before the output is written: in place is fine
        slhdsa_f(output, p, pk_seed, address, output);
    }
    return SUCCESS;
}

// algorithm 6 of FIPS 205: every chain is computed up to its end, whatever the secret values
uint8_t slhdsa_wots_pk_gen(uint8_t *pk, const slhdsa_parameters_t *p, const uint8_t *sk_seed, const uint8_t *pk_seed, slhdsa_address_t *address) {
    const uint16_t len = (uint16_t) SLHDSA_WOTS_LEN(p);
    uint8_t tmp[SLHDSA_MAX_WOTS_LEN * SLHDSA_MAX_N];
    slhdsa_address_t sk_address = *address, pk_address;

    slhdsa_address_set_type_and_clear(&sk_address, SLHDSA_ADDRESS_WOTS_PRF);
    slhdsa_address_set_key_pair(&sk_address, slhdsa_address_get_key_pair(address));
    for (uint16_t i = 0; i < len; ++i) {
        // secret value of the chain i, replaced in place by the successive values of the chain
        slhdsa_address_set_chain(&sk_address, i);
        slhdsa_prf(tmp + i * p->n, p, pk_seed, sk_seed, &sk_address);
        slhdsa_address_set_chain(address, i);
        slhdsa_chain(tmp + i * p->n, p, tmp + i * p->n, 0, SLHDSA_W - 1u, pk_seed, address);
    }
    pk_address = *address;
    slhdsa_address_set_type_and_clear(&pk_address, SLHDSA_ADDRESS_WOTS_PK);
    slhdsa_address_set_key_pair(&pk_address, slhdsa_address_get_key_pair(address));
    slhdsa_t(pk, p, pk_seed, &pk_address, tmp, len);
    // the ends of the chains are not published as such (only their hash is): erase them
    utils_secure_zero(tmp, (uint16_t) (len * p->n));
    return SUCCESS;
}

// algorithm 7 of FIPS 205. The number of steps of each chain is a digit of the message, which is public.
// The secret value of the chain is only hashed, and the result is a part of the signature.
uint8_t slhdsa_wots_sign(uint8_t *signature, const slhdsa_parameters_t *p, const uint8_t *message, const uint8_t *sk_seed, const uint8_t *pk_seed, slhdsa_address_t *address) {
    const uint16_t len = (uint16_t) SLHDSA_WOTS_LEN(p);
    uint16_t digits[SLHDSA_MAX_WOTS_LEN];
    slhdsa_address_t sk_address = *address;

    slhdsa_wots_message_to_digits(digits, p, message);
    slhdsa_address_set_type_and_clear(&sk_address, SLHDSA_ADDRESS_WOTS_PRF);
    slhdsa_address_set_key_pair(&sk_address, slhdsa_address_get_key_pair(address));
    for (uint16_t i = 0; i < len; ++i) {
        slhdsa_address_set_chain(&sk_address, i);
        slhdsa_prf(signature + i * p->n, p, pk_seed, sk_seed, &sk_address);
        slhdsa_address_set_chain(address, i);
        slhdsa_chain(signature + i * p->n, p, signature + i * p->n, 0, digits[i], pk_seed, address);
    }
    return SUCCESS;
}

// algorithm 8 of FIPS 205: only public values
uint8_t slhdsa_wots_pk_from_sig(uint8_t *pk, const slhdsa_parameters_t *p, const uint8_t *signature, const uint8_t *message, const uint8_t *pk_seed, slhdsa_address_t *address) {
    const uint16_t len = (uint16_t) SLHDSA_WOTS_LEN(p);
    uint16_t digits[SLHDSA_MAX_WOTS_LEN];
    uint8_t tmp[SLHDSA_MAX_WOTS_LEN * SLHDSA_MAX_N];
    slhdsa_address_t pk_address;

    slhdsa_wots_message_to_digits(digits, p, message);
    for (uint16_t i = 0; i < len; ++i) {
        slhdsa_address_set_chain(address, i);
        slhdsa_chain(tmp + i * p->n, p, signature + i * p->n, digits[i], SLHDSA_W - 1u - digits[i], pk_seed, address);
    }
    pk_address = *address;
    slhdsa_address_set_type_and_clear(&pk_address, SLHDSA_ADDRESS_WOTS_PK);
    slhdsa_address_set_key_pair(&pk_address, slhdsa_address_get_key_pair(address));
    slhdsa_t(pk, p, pk_seed, &pk_address, tmp, len);
    return SUCCESS;
}

// XMSS

// algorithm 9 of FIPS 205. i and z are public (loop counters, or bits of the leaf index).
// The recursion has at most h' + 1 <= 10 levels. The nodes of the tree are public values.
uint8_t slhdsa_xmss_node(uint8_t *node, const slhdsa_parameters_t *p, const uint8_t *sk_seed, uint32_t i, uint32_t z, const uint8_t *pk_seed, slhdsa_address_t *address) {
    uint8_t left[SLHDSA_MAX_N], right[SLHDSA_MAX_N];

    if (z == 0) {
        slhdsa_address_set_type_and_clear(address, SLHDSA_ADDRESS_WOTS_HASH);
        slhdsa_address_set_key_pair(address, i);
        slhdsa_wots_pk_gen(node, p, sk_seed, pk_seed, address);
    } else {
        slhdsa_xmss_node(left, p, sk_seed, 2u * i, z - 1u, pk_seed, address);
        slhdsa_xmss_node(right, p, sk_seed, 2u * i + 1u, z - 1u, pk_seed, address);
        slhdsa_address_set_type_and_clear(address, SLHDSA_ADDRESS_TREE);
        slhdsa_address_set_tree_height(address, z);
        slhdsa_address_set_tree_index(address, i);
        slhdsa_h(node, p, pk_seed, address, left, right);
    }
    return SUCCESS;
}

// algorithm 10 of FIPS 205: signature = WOTS+ signature (len * n bytes) || authentication path (h' * n bytes).
// index is public (it comes from the message digest): it selects the WOTS+ key which signs,
// and the siblings of the nodes on the path from this leaf to the root.
uint8_t slhdsa_xmss_sign(uint8_t *signature, const slhdsa_parameters_t *p, const uint8_t *message, const uint8_t *sk_seed, uint32_t index, const uint8_t *pk_seed, slhdsa_address_t *address) {
    uint8_t *authentication_path = signature + SLHDSA_WOTS_SIGNATURE_BYTE_SIZE(p);

    for (uint32_t j = 0; j < p->h_prime; ++j)
        slhdsa_xmss_node(authentication_path + j * p->n, p, sk_seed, (index >> j) ^ 1u, j, pk_seed, address);
    slhdsa_address_set_type_and_clear(address, SLHDSA_ADDRESS_WOTS_HASH);
    slhdsa_address_set_key_pair(address, index);
    slhdsa_wots_sign(signature, p, message, sk_seed, pk_seed, address);
    return SUCCESS;
}

// climb from a node to the root with an authentication path of the given height:
// common part of algorithms 11 and 17 of FIPS 205. The tree index is already set in the address.
// Only public values: the branch below is on a bit of a public index.
static void slhdsa_root_from_authentication_path(uint8_t *root, const slhdsa_parameters_t *p, const uint8_t *node, uint32_t index,
                                                 const uint8_t *authentication_path, uint8_t height, const uint8_t *pk_seed, slhdsa_address_t *address) {
    uint8_t current[SLHDSA_MAX_N];

    memcpy(current, node, p->n);
    for (uint8_t j = 0; j < height; ++j) {
        slhdsa_address_set_tree_height(address, j + 1u);
        slhdsa_address_set_tree_index(address, slhdsa_address_get_tree_index(address) >> 1u);
        if (((index >> j) & 0x1u) == 0)
            slhdsa_h(current, p, pk_seed, address, current, authentication_path + j * p->n);
        else
            slhdsa_h(current, p, pk_seed, address, authentication_path + j * p->n, current);
    }
    memcpy(root, current, p->n);
}

// algorithm 11 of FIPS 205: only public values
uint8_t slhdsa_xmss_pk_from_sig(uint8_t *root, const slhdsa_parameters_t *p, uint32_t index, const uint8_t *signature, const uint8_t *message, const uint8_t *pk_seed, slhdsa_address_t *address) {
    uint8_t node[SLHDSA_MAX_N];

    slhdsa_address_set_type_and_clear(address, SLHDSA_ADDRESS_WOTS_HASH);
    slhdsa_address_set_key_pair(address, index);
    slhdsa_wots_pk_from_sig(node, p, signature, message, pk_seed, address);
    slhdsa_address_set_type_and_clear(address, SLHDSA_ADDRESS_TREE);
    slhdsa_address_set_tree_index(address, index);
    slhdsa_root_from_authentication_path(root, p, node, index, signature + SLHDSA_WOTS_SIGNATURE_BYTE_SIZE(p), p->h_prime, pk_seed, address);
    return SUCCESS;
}

// Hypertree

// algorithm 12 of FIPS 205: one XMSS signature per layer, each one signing the root of the tree below.
// tree_index and leaf_index come from the message digest: they are public.
uint8_t slhdsa_ht_sign(uint8_t *signature, const slhdsa_parameters_t *p, const uint8_t *message, const uint8_t *sk_seed, const uint8_t *pk_seed, uint64_t tree_index, uint32_t leaf_index) {
    const uint32_t xmss_signature_byte_size = SLHDSA_XMSS_SIGNATURE_BYTE_SIZE(p);
    uint8_t root[SLHDSA_MAX_N];
    slhdsa_address_t address;

    memset(&address, 0, sizeof(address));
    memcpy(root, message, p->n);
    for (uint32_t j = 0; j < p->d; ++j) {
        slhdsa_address_set_layer(&address, j);
        slhdsa_address_set_tree(&address, tree_index);
        slhdsa_xmss_sign(signature, p, root, sk_seed, leaf_index, pk_seed, &address);
        // the root of this tree is the message of the next layer (not needed after the last one)
        if (j + 1u < p->d)
            slhdsa_xmss_pk_from_sig(root, p, leaf_index, signature, root, pk_seed, &address);
        signature += xmss_signature_byte_size;
        // the next leaf is given by the h' lowest bits of the tree index
        leaf_index = (uint32_t) (tree_index & ((1u << p->h_prime) - 1u));
        tree_index >>= p->h_prime;
    }
    return SUCCESS;
}

// algorithm 13 of FIPS 205: only public values
uint8_t slhdsa_ht_verify(const slhdsa_parameters_t *p, const uint8_t *message, const uint8_t *signature, const uint8_t *pk_seed, uint64_t tree_index, uint32_t leaf_index, const uint8_t *pk_root) {
    const uint32_t xmss_signature_byte_size = SLHDSA_XMSS_SIGNATURE_BYTE_SIZE(p);
    uint8_t node[SLHDSA_MAX_N];
    slhdsa_address_t address;

    memset(&address, 0, sizeof(address));
    memcpy(node, message, p->n);
    for (uint32_t j = 0; j < p->d; ++j) {
        slhdsa_address_set_layer(&address, j);
        slhdsa_address_set_tree(&address, tree_index);
        slhdsa_xmss_pk_from_sig(node, p, leaf_index, signature, node, pk_seed, &address);
        signature += xmss_signature_byte_size;
        leaf_index = (uint32_t) (tree_index & ((1u << p->h_prime) - 1u));
        tree_index >>= p->h_prime;
    }
    // the comparison does not need to be in constant time (public values), but it costs nothing
    if (constant_time_memcmp(node, pk_root, p->n) != 0)
        return FAILURE;
    return SUCCESS;
}

// FORS

// algorithm 14 of FIPS 205: the secret value number index of the FORS key designated by the address
uint8_t slhdsa_fors_sk_gen(uint8_t *sk, const slhdsa_parameters_t *p, const uint8_t *sk_seed, const uint8_t *pk_seed, const slhdsa_address_t *address, uint32_t index) {
    slhdsa_address_t sk_address = *address;

    slhdsa_address_set_type_and_clear(&sk_address, SLHDSA_ADDRESS_FORS_PRF);
    slhdsa_address_set_key_pair(&sk_address, slhdsa_address_get_key_pair(address));
    slhdsa_address_set_tree_index(&sk_address, index);
    slhdsa_prf(sk, p, pk_seed, sk_seed, &sk_address);
    return SUCCESS;
}

// algorithm 15 of FIPS 205. i and z are public; the recursion has at most a + 1 <= 15 levels.
// A leaf is the hash of a secret value, which is erased as soon as it has been hashed.
uint8_t slhdsa_fors_node(uint8_t *node, const slhdsa_parameters_t *p, const uint8_t *sk_seed, uint32_t i, uint32_t z, const uint8_t *pk_seed, slhdsa_address_t *address) {
    uint8_t left[SLHDSA_MAX_N], right[SLHDSA_MAX_N];

    if (z == 0) {
        slhdsa_fors_sk_gen(left, p, sk_seed, pk_seed, address, i);
        slhdsa_address_set_tree_height(address, 0);
        slhdsa_address_set_tree_index(address, i);
        slhdsa_f(node, p, pk_seed, address, left);
        utils_secure_zero(left, SLHDSA_MAX_N);
    } else {
        slhdsa_fors_node(left, p, sk_seed, 2u * i, z - 1u, pk_seed, address);
        slhdsa_fors_node(right, p, sk_seed, 2u * i + 1u, z - 1u, pk_seed, address);
        slhdsa_address_set_tree_height(address, z);
        slhdsa_address_set_tree_index(address, i);
        slhdsa_h(node, p, pk_seed, address, left, right);
    }
    return SUCCESS;
}

// algorithm 16 of FIPS 205: for each of the k trees, the secret value designated by a bits of md, and its
// authentication path. The indices are public (md is a part of the message digest): they decide which secret
// value is published in the signature. Each tree is computed entirely, except the leaf which is revealed.
uint8_t slhdsa_fors_sign(uint8_t *signature, const slhdsa_parameters_t *p, const uint8_t *md, const uint8_t *sk_seed, const uint8_t *pk_seed, slhdsa_address_t *address) {
    uint16_t indices[SLHDSA_MAX_K];

    slhdsa_base_2b(indices, md, p->a, p->k);
    for (uint32_t i = 0; i < p->k; ++i) {
        slhdsa_fors_sk_gen(signature, p, sk_seed, pk_seed, address, (i << p->a) + indices[i]);
        signature += p->n;
        for (uint32_t j = 0; j < p->a; ++j) {
            // sibling, at height j, of the ancestor of the leaf
            slhdsa_fors_node(signature, p, sk_seed, (i << (p->a - j)) + (((uint32_t) indices[i] >> j) ^ 1u), j, pk_seed, address);
            signature += p->n;
        }
    }
    return SUCCESS;
}

// algorithm 17 of FIPS 205: only public values
uint8_t slhdsa_fors_pk_from_sig(uint8_t *pk, const slhdsa_parameters_t *p, const uint8_t *signature, const uint8_t *md, const uint8_t *pk_seed, slhdsa_address_t *address) {
    uint16_t indices[SLHDSA_MAX_K];
    uint8_t roots[SLHDSA_MAX_K * SLHDSA_MAX_N];
    uint8_t node[SLHDSA_MAX_N];
    slhdsa_address_t pk_address;

    slhdsa_base_2b(indices, md, p->a, p->k);
    for (uint32_t i = 0; i < p->k; ++i) {
        slhdsa_address_set_tree_height(address, 0);
        slhdsa_address_set_tree_index(address, (i << p->a) + indices[i]);
        slhdsa_f(node, p, pk_seed, address, signature);
        signature += p->n;
        slhdsa_root_from_authentication_path(roots + i * p->n, p, node, indices[i], signature, p->a, pk_seed, address);
        signature += (uint32_t) p->a * p->n;
    }
    pk_address = *address;
    slhdsa_address_set_type_and_clear(&pk_address, SLHDSA_ADDRESS_FORS_ROOTS);
    slhdsa_address_set_key_pair(&pk_address, slhdsa_address_get_key_pair(address));
    slhdsa_t(pk, p, pk_seed, &pk_address, roots, p->k);
    return SUCCESS;
}

// SLH-DSA

// algorithm 18 of FIPS 205: PK.root is the root of the XMSS tree of the top layer.
// No data dependent control flow at all: the 2^h' WOTS+ public keys of the tree are computed in order.
uint8_t slhdsa_keygen_internal(uint8_t *pk, uint8_t *sk, const slhdsa_parameters_t *p, const uint8_t *sk_seed, const uint8_t *sk_prf, const uint8_t *pk_seed) {
    uint8_t root[SLHDSA_MAX_N];
    slhdsa_address_t address;

    memset(&address, 0, sizeof(address));
    slhdsa_address_set_layer(&address, p->d - 1u);
    slhdsa_xmss_node(root, p, sk_seed, 0, p->h_prime, pk_seed, &address);

    memcpy(pk, pk_seed, p->n);
    memcpy(pk + p->n, root, p->n);
    memcpy(sk, sk_seed, p->n);
    memcpy(sk + p->n, sk_prf, p->n);
    memcpy(sk + 2u * p->n, pk_seed, p->n);
    memcpy(sk + 3u * p->n, root, p->n);
    return SUCCESS;
}

// split the message digest: md (ceil(k * a / 8) bytes, used as it is by FORS),
// then the index of the tree (h - h' bits) and the index of the leaf (h' bits)
static void slhdsa_digest_to_indices(uint64_t *tree_index, uint32_t *leaf_index, const slhdsa_parameters_t *p, const uint8_t *digest) {
    const uint8_t md_len = (uint8_t) (((uint16_t) p->k * p->a + 7u) / 8u);
    const uint8_t tree_bits = (uint8_t) (p->h - p->h_prime);
    const uint8_t tree_len = (uint8_t) ((tree_bits + 7u) / 8u);
    const uint8_t leaf_len = (uint8_t) ((p->h_prime + 7u) / 8u);
    uint64_t tree = 0;
    uint32_t leaf = 0;

    for (uint8_t i = 0; i < tree_len; ++i)
        tree = (tree << 8u) | digest[md_len + i];
    // reduction modulo 2^(h - h'), where h - h' may be equal to 64
    if (tree_bits < 64u)
        tree &= ((uint64_t) 1 << tree_bits) - 1u;
    for (uint8_t i = 0; i < leaf_len; ++i)
        leaf = (leaf << 8u) | digest[md_len + tree_len + i];
    leaf &= (1u << p->h_prime) - 1u;
    *tree_index = tree;
    *leaf_index = leaf;
}

// algorithm 19 of FIPS 205, for the message prefix || message (the prefix is used by the external interface)
static void slhdsa_sign_message(uint8_t *signature, const slhdsa_parameters_t *p, const uint8_t *prefix, size_t prefix_len,
                                const uint8_t *message, size_t message_len, const uint8_t *sk, const uint8_t *additional_randomness) {
    const uint8_t *sk_seed = sk, *sk_prf = sk + p->n, *pk_seed = sk + 2u * p->n, *pk_root = sk + 3u * p->n;
    // deterministic variant: opt_rand = PK.seed. The test is on a pointer, not on a secret value.
    const uint8_t *opt_rand = (additional_randomness != NULL) ? additional_randomness : pk_seed;
    uint8_t digest[SLHDSA_MAX_M];
    uint8_t pk_fors[SLHDSA_MAX_N];
    uint64_t tree_index;
    uint32_t leaf_index;
    slhdsa_address_t address;

    // the randomizer R is the first part of the signature: it depends on SK.prf, but it is public
    slhdsa_prf_msg(signature, p, sk_prf, opt_rand, prefix, prefix_len, message, message_len);
    // from here, everything which drives the control flow is derived from this public digest
    slhdsa_h_msg(digest, p, signature, pk_seed, pk_root, prefix, prefix_len, message, message_len);
    slhdsa_digest_to_indices(&tree_index, &leaf_index, p, digest);
    signature += p->n;

    memset(&address, 0, sizeof(address));
    slhdsa_address_set_tree(&address, tree_index);
    slhdsa_address_set_type_and_clear(&address, SLHDSA_ADDRESS_FORS_TREE);
    slhdsa_address_set_key_pair(&address, leaf_index);
    slhdsa_fors_sign(signature, p, digest, sk_seed, pk_seed, &address);
    // the FORS public key is recomputed from the signature, as the verifier does
    slhdsa_fors_pk_from_sig(pk_fors, p, signature, digest, pk_seed, &address);
    signature += SLHDSA_FORS_SIGNATURE_BYTE_SIZE(p);

    slhdsa_ht_sign(signature, p, pk_fors, sk_seed, pk_seed, tree_index, leaf_index);
}

// algorithm 20 of FIPS 205: only public values
static uint8_t slhdsa_verify_message(const slhdsa_parameters_t *p, const uint8_t *prefix, size_t prefix_len, const uint8_t *message, size_t message_len,
                                     const uint8_t *signature, size_t signature_len, const uint8_t *pk) {
    const uint8_t *pk_seed = pk, *pk_root = pk + p->n;
    uint8_t digest[SLHDSA_MAX_M];
    uint8_t pk_fors[SLHDSA_MAX_N];
    uint64_t tree_index;
    uint32_t leaf_index;
    slhdsa_address_t address;

    if (signature_len != SLHDSA_SIGNATURE_BYTE_SIZE(p))
        return FAILURE;
    slhdsa_h_msg(digest, p, signature, pk_seed, pk_root, prefix, prefix_len, message, message_len);
    slhdsa_digest_to_indices(&tree_index, &leaf_index, p, digest);
    signature += p->n;

    memset(&address, 0, sizeof(address));
    slhdsa_address_set_tree(&address, tree_index);
    slhdsa_address_set_type_and_clear(&address, SLHDSA_ADDRESS_FORS_TREE);
    slhdsa_address_set_key_pair(&address, leaf_index);
    slhdsa_fors_pk_from_sig(pk_fors, p, signature, digest, pk_seed, &address);
    signature += SLHDSA_FORS_SIGNATURE_BYTE_SIZE(p);

    return slhdsa_ht_verify(p, pk_fors, signature, pk_seed, tree_index, leaf_index, pk_root);
}

uint8_t slhdsa_sign_internal(uint8_t *signature, const slhdsa_parameters_t *p, const uint8_t *message, size_t message_len, const uint8_t *sk, const uint8_t *additional_randomness) {
    slhdsa_sign_message(signature, p, message, 0, message, message_len, sk, additional_randomness);
    return SUCCESS;
}

uint8_t slhdsa_verify_internal(const slhdsa_parameters_t *p, const uint8_t *message, size_t message_len, const uint8_t *signature, size_t signature_len, const uint8_t *pk) {
    return slhdsa_verify_message(p, message, 0, message, message_len, signature, signature_len, pk);
}

// M' = toByte(0, 1) || toByte(|ctx|, 1) || ctx || M: only the first three parts are built here,
// the message is absorbed after them by the hash functions (no copy of the message, no allocation)
static uint16_t slhdsa_pure_prefix(uint8_t prefix[2u + SLHDSA_MAX_CONTEXT_BYTE_SIZE], const uint8_t *context, size_t context_len) {
    prefix[0] = 0;
    prefix[1] = (uint8_t) context_len;
    if (context_len > 0)
        memcpy(prefix + 2, context, context_len);
    return (uint16_t) (2u + context_len);
}

// algorithm 22 of FIPS 205, with the randomness as an explicit argument
uint8_t slhdsa_sign(uint8_t *signature, const slhdsa_parameters_t *p, const uint8_t *message, size_t message_len, const uint8_t *context, size_t context_len, const uint8_t *sk, const uint8_t *additional_randomness) {
    uint8_t prefix[2u + SLHDSA_MAX_CONTEXT_BYTE_SIZE];
    uint16_t prefix_len;

    if (context_len > SLHDSA_MAX_CONTEXT_BYTE_SIZE)
        return FAILURE;
    prefix_len = slhdsa_pure_prefix(prefix, context, context_len);
    slhdsa_sign_message(signature, p, prefix, prefix_len, message, message_len, sk, additional_randomness);
    return SUCCESS;
}

// algorithm 24 of FIPS 205
uint8_t slhdsa_verify(const slhdsa_parameters_t *p, const uint8_t *message, size_t message_len, const uint8_t *context, size_t context_len, const uint8_t *signature, size_t signature_len, const uint8_t *pk) {
    uint8_t prefix[2u + SLHDSA_MAX_CONTEXT_BYTE_SIZE];
    uint16_t prefix_len;

    if (context_len > SLHDSA_MAX_CONTEXT_BYTE_SIZE)
        return FAILURE;
    prefix_len = slhdsa_pure_prefix(prefix, context, context_len);
    return slhdsa_verify_message(p, prefix, prefix_len, message, message_len, signature, signature_len, pk);
}
