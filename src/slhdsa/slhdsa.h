#ifndef CT_ALGO_SLHDSA_H
#define CT_ALGO_SLHDSA_H

#include <stddef.h>
#include <stdint.h>

// SLH-DSA, the stateless hash-based digital signature algorithm of FIPS 205, with SHAKE256.
//
// What is secret, and what is not:
// - SK.seed and SK.prf are secret, and so is every value derived from SK.seed through PRF:
//   the WOTS+ secret values, the intermediate values of the WOTS+ chains and the FORS secret values.
//   These values only ever enter the hash function, as plain input bytes: they are never used
//   as a loop bound, in a condition, as an array index or as an operand of a division.
// - PK.seed, PK.root, the message, the randomizer R and the whole signature are public.
//   The message digest H_msg(R, PK.seed, PK.root, M) is therefore public too, because the verifier
//   recomputes it from the signature and the message. All the data dependent control flow of the
//   signature is driven by this digest (see the comments in slhdsa.c): the FORS indices,
//   the index of the tree and of the leaf in the hypertree, and the lengths of the WOTS+ chains.

// DEFINITIONS

// largest value of the security parameter n, in bytes
#define SLHDSA_MAX_N 32u
// Winternitz parameter: w = 2^lg_w = 16 for all the parameter sets
#define SLHDSA_LG_W 4u
#define SLHDSA_W 16u
// number of base-w digits of the checksum of a WOTS+ message
#define SLHDSA_WOTS_LEN2 3u
// largest number of WOTS+ chains: len = 2n + 3
#define SLHDSA_MAX_WOTS_LEN (2u * SLHDSA_MAX_N + SLHDSA_WOTS_LEN2)
// largest number of FORS trees, largest height of a FORS tree and of an XMSS tree
#define SLHDSA_MAX_K 35u
#define SLHDSA_MAX_A 14u
#define SLHDSA_MAX_H_PRIME 9u
// largest length of the message digest
#define SLHDSA_MAX_M 49u
#define SLHDSA_ADDRESS_BYTE_SIZE 32u
#define SLHDSA_MAX_CONTEXT_BYTE_SIZE 255u

// sizes, in bytes, for a parameter set p (a pointer to a slhdsa_parameters_t)
#define SLHDSA_PUBLIC_KEY_BYTE_SIZE(p) (2u * (p)->n)
#define SLHDSA_SECRET_KEY_BYTE_SIZE(p) (4u * (p)->n)
#define SLHDSA_WOTS_LEN(p) (2u * (p)->n + SLHDSA_WOTS_LEN2)
#define SLHDSA_WOTS_SIGNATURE_BYTE_SIZE(p) (SLHDSA_WOTS_LEN(p) * (p)->n)
#define SLHDSA_XMSS_SIGNATURE_BYTE_SIZE(p) ((SLHDSA_WOTS_LEN(p) + (p)->h_prime) * (p)->n)
#define SLHDSA_HT_SIGNATURE_BYTE_SIZE(p) ((uint32_t) (p)->d * SLHDSA_XMSS_SIGNATURE_BYTE_SIZE(p))
#define SLHDSA_FORS_SIGNATURE_BYTE_SIZE(p) ((uint32_t) (p)->k * ((p)->a + 1u) * (p)->n)
#define SLHDSA_SIGNATURE_BYTE_SIZE(p) ((p)->n + SLHDSA_FORS_SIGNATURE_BYTE_SIZE(p) + SLHDSA_HT_SIGNATURE_BYTE_SIZE(p))

// sizes for the largest parameter sets, to declare buffers
#define SLHDSA_MAX_PUBLIC_KEY_BYTE_SIZE (2u * SLHDSA_MAX_N)
#define SLHDSA_MAX_SECRET_KEY_BYTE_SIZE (4u * SLHDSA_MAX_N)
#define SLHDSA_MAX_SIGNATURE_BYTE_SIZE 49856u

// sizes for SLH-DSA-SHAKE-128f
#define SLHDSA_SHAKE_128F_PUBLIC_KEY_BYTE_SIZE 32u
#define SLHDSA_SHAKE_128F_SECRET_KEY_BYTE_SIZE 64u
#define SLHDSA_SHAKE_128F_SIGNATURE_BYTE_SIZE 17088u

// types of address
#define SLHDSA_ADDRESS_WOTS_HASH 0u
#define SLHDSA_ADDRESS_WOTS_PK 1u
#define SLHDSA_ADDRESS_TREE 2u
#define SLHDSA_ADDRESS_FORS_TREE 3u
#define SLHDSA_ADDRESS_FORS_ROOTS 4u
#define SLHDSA_ADDRESS_WOTS_PRF 5u
#define SLHDSA_ADDRESS_FORS_PRF 6u

// Types

// a parameter set (table 2 of FIPS 205); lg_w = 4 for all of them
typedef struct {
    const char *name;
    // security parameter: length of the hash values, in bytes
    uint8_t n;
    // height of the hypertree, number of layers of XMSS trees and height h / d of each XMSS tree
    uint8_t h;
    uint8_t d;
    uint8_t h_prime;
    // height of the FORS trees, and number of FORS trees
    uint8_t a;
    uint8_t k;
    // length of the message digest, in bytes
    uint8_t m;
} slhdsa_parameters_t;

// an address (ADRS): the public 32-byte tweak which makes each call to the hash function different:
// layer (4 bytes) | tree (12 bytes) | type (4 bytes) | three words of 4 bytes, depending on the type:
// key pair | chain or tree height | hash or tree index. All the integers are big-endian.
typedef struct {
    uint8_t bytes[SLHDSA_ADDRESS_BYTE_SIZE];
} slhdsa_address_t;

// Parameter sets

extern const slhdsa_parameters_t slhdsa_shake_128s;
extern const slhdsa_parameters_t slhdsa_shake_128f;
extern const slhdsa_parameters_t slhdsa_shake_192s;
extern const slhdsa_parameters_t slhdsa_shake_192f;
extern const slhdsa_parameters_t slhdsa_shake_256s;
extern const slhdsa_parameters_t slhdsa_shake_256f;

// Addresses (all the fields are public)

void slhdsa_address_set_layer(slhdsa_address_t *address, uint32_t layer);
void slhdsa_address_set_tree(slhdsa_address_t *address, uint64_t tree);
// set the type and clear the last three words
void slhdsa_address_set_type_and_clear(slhdsa_address_t *address, uint32_t type);
void slhdsa_address_set_key_pair(slhdsa_address_t *address, uint32_t key_pair);
uint32_t slhdsa_address_get_key_pair(const slhdsa_address_t *address);
// the same word holds the chain address (WOTS+) and the tree height (XMSS, FORS)
void slhdsa_address_set_chain(slhdsa_address_t *address, uint32_t chain);
void slhdsa_address_set_tree_height(slhdsa_address_t *address, uint32_t tree_height);
// the same word holds the hash address (WOTS+) and the tree index (XMSS, FORS)
void slhdsa_address_set_hash(slhdsa_address_t *address, uint32_t hash);
void slhdsa_address_set_tree_index(slhdsa_address_t *address, uint32_t tree_index);
uint32_t slhdsa_address_get_tree_index(const slhdsa_address_t *address);

// Hash functions (section 11.1 of FIPS 205: the instantiation with SHAKE256)

// PRF(PK.seed, SK.seed, ADRS) = SHAKE256(PK.seed || ADRS || SK.seed, 8n): output and sk_seed are secret
uint8_t slhdsa_prf(uint8_t *output, const slhdsa_parameters_t *p, const uint8_t *pk_seed, const uint8_t *sk_seed, const slhdsa_address_t *address);
// F(PK.seed, ADRS, M1) = SHAKE256(PK.seed || ADRS || M1, 8n), with M1 of n bytes (possibly secret)
uint8_t slhdsa_f(uint8_t *output, const slhdsa_parameters_t *p, const uint8_t *pk_seed, const slhdsa_address_t *address, const uint8_t *input);
// H(PK.seed, ADRS, left || right) = SHAKE256(PK.seed || ADRS || left || right, 8n)
uint8_t slhdsa_h(uint8_t *output, const slhdsa_parameters_t *p, const uint8_t *pk_seed, const slhdsa_address_t *address, const uint8_t *left, const uint8_t *right);
// T_l(PK.seed, ADRS, M) = SHAKE256(PK.seed || ADRS || M, 8n), with M of count * n bytes
uint8_t slhdsa_t(uint8_t *output, const slhdsa_parameters_t *p, const uint8_t *pk_seed, const slhdsa_address_t *address, const uint8_t *input, uint16_t count);

// Conversion

// split the first ceil(output_len * b / 8) bytes of input into output_len integers of b bits (1 <= b <= 16)
uint8_t slhdsa_base_2b(uint16_t *output, const uint8_t *input, uint8_t b, uint16_t output_len);
// same as slhdsa_base_2b, one bit at a time: only used as a reference in the tests
uint8_t slhdsa_base_2b_reference(uint16_t *output, const uint8_t *input, uint8_t b, uint16_t output_len);
// the len = 2n + 3 base-16 digits of a WOTS+ message of n bytes, followed by its checksum
uint8_t slhdsa_wots_message_to_digits(uint16_t *digits, const slhdsa_parameters_t *p, const uint8_t *message);

// WOTS+ (the message is public: a FORS public key or the root of an XMSS tree)

// apply s times the function F, starting at the position start of the chain; output may be equal to input
uint8_t slhdsa_chain(uint8_t *output, const slhdsa_parameters_t *p, const uint8_t *input, uint32_t start, uint32_t steps, const uint8_t *pk_seed, slhdsa_address_t *address);
uint8_t slhdsa_wots_pk_gen(uint8_t *pk, const slhdsa_parameters_t *p, const uint8_t *sk_seed, const uint8_t *pk_seed, slhdsa_address_t *address);
uint8_t slhdsa_wots_sign(uint8_t *signature, const slhdsa_parameters_t *p, const uint8_t *message, const uint8_t *sk_seed, const uint8_t *pk_seed, slhdsa_address_t *address);
uint8_t slhdsa_wots_pk_from_sig(uint8_t *pk, const slhdsa_parameters_t *p, const uint8_t *signature, const uint8_t *message, const uint8_t *pk_seed, slhdsa_address_t *address);

// XMSS

// node of index i at height z of the XMSS tree designated by the address
uint8_t slhdsa_xmss_node(uint8_t *node, const slhdsa_parameters_t *p, const uint8_t *sk_seed, uint32_t i, uint32_t z, const uint8_t *pk_seed, slhdsa_address_t *address);
uint8_t slhdsa_xmss_sign(uint8_t *signature, const slhdsa_parameters_t *p, const uint8_t *message, const uint8_t *sk_seed, uint32_t index, const uint8_t *pk_seed, slhdsa_address_t *address);
uint8_t slhdsa_xmss_pk_from_sig(uint8_t *root, const slhdsa_parameters_t *p, uint32_t index, const uint8_t *signature, const uint8_t *message, const uint8_t *pk_seed, slhdsa_address_t *address);

// Hypertree

uint8_t slhdsa_ht_sign(uint8_t *signature, const slhdsa_parameters_t *p, const uint8_t *message, const uint8_t *sk_seed, const uint8_t *pk_seed, uint64_t tree_index, uint32_t leaf_index);
// return SUCCESS if the signature is valid, FAILURE otherwise
uint8_t slhdsa_ht_verify(const slhdsa_parameters_t *p, const uint8_t *message, const uint8_t *signature, const uint8_t *pk_seed, uint64_t tree_index, uint32_t leaf_index, const uint8_t *pk_root);

// FORS (the message digest md is public)

uint8_t slhdsa_fors_sk_gen(uint8_t *sk, const slhdsa_parameters_t *p, const uint8_t *sk_seed, const uint8_t *pk_seed, const slhdsa_address_t *address, uint32_t index);
uint8_t slhdsa_fors_node(uint8_t *node, const slhdsa_parameters_t *p, const uint8_t *sk_seed, uint32_t i, uint32_t z, const uint8_t *pk_seed, slhdsa_address_t *address);
uint8_t slhdsa_fors_sign(uint8_t *signature, const slhdsa_parameters_t *p, const uint8_t *md, const uint8_t *sk_seed, const uint8_t *pk_seed, slhdsa_address_t *address);
uint8_t slhdsa_fors_pk_from_sig(uint8_t *pk, const slhdsa_parameters_t *p, const uint8_t *signature, const uint8_t *md, const uint8_t *pk_seed, slhdsa_address_t *address);

// SLH-DSA, internal functions (section 9 of FIPS 205)
// public key = PK.seed || PK.root (2n bytes), secret key = SK.seed || SK.prf || PK.seed || PK.root (4n bytes)

// the three seeds, of n bytes each, must be random: this library has no random generator
uint8_t slhdsa_keygen_internal(uint8_t *pk, uint8_t *sk, const slhdsa_parameters_t *p, const uint8_t *sk_seed, const uint8_t *sk_prf, const uint8_t *pk_seed);
// additional_randomness: n random bytes (hedged variant), or NULL (deterministic variant)
uint8_t slhdsa_sign_internal(uint8_t *signature, const slhdsa_parameters_t *p, const uint8_t *message, size_t message_len, const uint8_t *sk, const uint8_t *additional_randomness);
// return SUCCESS if the signature is valid, FAILURE otherwise
uint8_t slhdsa_verify_internal(const slhdsa_parameters_t *p, const uint8_t *message, size_t message_len, const uint8_t *signature, size_t signature_len, const uint8_t *pk);

// SLH-DSA, external functions for the pure variant (section 10 of FIPS 205):
// the message which is signed is 0x00 || context_len || context || message

// return FAILURE if the context is longer than 255 bytes
uint8_t slhdsa_sign(uint8_t *signature, const slhdsa_parameters_t *p, const uint8_t *message, size_t message_len, const uint8_t *context, size_t context_len, const uint8_t *sk, const uint8_t *additional_randomness);
uint8_t slhdsa_verify(const slhdsa_parameters_t *p, const uint8_t *message, size_t message_len, const uint8_t *context, size_t context_len, const uint8_t *signature, size_t signature_len, const uint8_t *pk);

#endif //CT_ALGO_SLHDSA_H
