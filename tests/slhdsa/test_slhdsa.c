#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../../main/constants.h"
#include "../../src/sha3/sha3.h"
#include "test_slhdsa.h"

// Official vectors: NIST ACVP, https://github.com/usnistgov/ACVP-Server, directory gen-val/json-files/,
// files SLH-DSA-keyGen-FIPS205/internalProjection.json, SLH-DSA-sigGen-FIPS205/internalProjection.json
// and SLH-DSA-sigVer-FIPS205/internalProjection.json (vsId 53 in the three files).
// Each vector below is designated by its test group (tgId) and its test case (tcId).
// The signatures are too large to be embedded: the SHA3-256 digest of the official signature is given instead.

typedef struct {
    const slhdsa_parameters_t *p;
    int tc_id;
    const uint8_t *sk_seed;
    const uint8_t *sk_prf;
    const uint8_t *pk_seed;
    // the official public key is PK.seed || PK.root, and the official secret key is SK.seed || SK.prf || PK.seed || PK.root
    const uint8_t *pk_root;
} keygen_vector_t;

typedef struct {
    const slhdsa_parameters_t *p;
    int tc_id;
    // 1: external interface (pure, with a context string), 0: internal interface
    int external;
    const uint8_t *sk;
    const uint8_t *message;
    size_t message_len;
    const uint8_t *context;
    size_t context_len;
    // NULL for the deterministic variant
    const uint8_t *randomness;
    const uint8_t *signature_digest;
} siggen_vector_t;

// tgId 4 (SLH-DSA-SHAKE-128f), tcId 31
static const uint8_t keygen_31_sk_seed[16] = {
        0xf9, 0x0d, 0x48, 0x9f, 0x34, 0xb1, 0x26, 0xb4, 0x9f, 0xa1, 0x6c, 0x11, 0x84, 0x64, 0xc3, 0x3a
};
static const uint8_t keygen_31_sk_prf[16] = {
        0x59, 0xbb, 0x92, 0xc3, 0x81, 0x04, 0xa1, 0x7e, 0xc8, 0xa7, 0x79, 0xa2, 0x84, 0xf1, 0xc8, 0x81
};
static const uint8_t keygen_31_pk_seed[16] = {
        0x4d, 0xa1, 0x31, 0x65, 0xd7, 0x5c, 0x1a, 0xb5, 0x4d, 0xe5, 0xef, 0x82, 0x7c, 0xd5, 0x2e, 0x57
};
static const uint8_t keygen_31_pk_root[16] = {
        0xe6, 0x38, 0xb3, 0x04, 0xaf, 0xe1, 0x65, 0x14, 0x0d, 0x9f, 0xd0, 0x93, 0x4b, 0x11, 0x05, 0x63
};
// tgId 4 (SLH-DSA-SHAKE-128f), tcId 32
static const uint8_t keygen_32_sk_seed[16] = {
        0x13, 0xc4, 0x74, 0x1c, 0x8f, 0x85, 0x2e, 0x20, 0x98, 0x28, 0x48, 0x67, 0x72, 0x58, 0xc1, 0x13
};
static const uint8_t keygen_32_sk_prf[16] = {
        0xc9, 0x36, 0xfc, 0xf6, 0x0c, 0xcb, 0x91, 0x71, 0xed, 0x5a, 0xc8, 0xcf, 0xab, 0x0a, 0xf6, 0x32
};
static const uint8_t keygen_32_pk_seed[16] = {
        0xb6, 0x08, 0x36, 0x8f, 0xd0, 0x05, 0x59, 0x01, 0x70, 0x7f, 0xeb, 0xfe, 0x1c, 0xb4, 0x78, 0xb1
};
static const uint8_t keygen_32_pk_root[16] = {
        0x6c, 0x01, 0xd2, 0x21, 0x8e, 0xd0, 0xde, 0x0e, 0x35, 0xe4, 0xa7, 0xd1, 0x28, 0xf4, 0xc5, 0x73
};
// tgId 2 (SLH-DSA-SHAKE-128s), tcId 11
static const uint8_t keygen_11_sk_seed[16] = {
        0xc1, 0x3b, 0x55, 0x5b, 0xad, 0x20, 0xc1, 0x72, 0xb8, 0x70, 0x2e, 0x30, 0x89, 0x58, 0x3b, 0x24
};
static const uint8_t keygen_11_sk_prf[16] = {
        0xbe, 0x31, 0x32, 0xe8, 0x70, 0xdf, 0x14, 0x47, 0x68, 0xc8, 0x6f, 0x9c, 0xf7, 0xc0, 0x30, 0x05
};
static const uint8_t keygen_11_pk_seed[16] = {
        0x54, 0x19, 0x68, 0x74, 0xe0, 0x67, 0xb6, 0x10, 0x54, 0x29, 0x92, 0x03, 0x37, 0x8d, 0xf0, 0x38
};
static const uint8_t keygen_11_pk_root[16] = {
        0xc4, 0x74, 0x5d, 0x9c, 0xa2, 0x7f, 0x6a, 0x09, 0xca, 0x30, 0xb1, 0xe6, 0x6f, 0x77, 0xc4, 0x06
};
// tgId 8 (SLH-DSA-SHAKE-192f), tcId 71
static const uint8_t keygen_71_sk_seed[24] = {
        0x34, 0xce, 0x82, 0x76, 0x3f, 0xac, 0xa5, 0xc5, 0x55, 0x61, 0xf7, 0xc7, 0x57, 0x40, 0x3f, 0x75,
        0x29, 0x65, 0xb3, 0xde, 0x6a, 0x24, 0x42, 0x99
};
static const uint8_t keygen_71_sk_prf[24] = {
        0xd3, 0x76, 0xfc, 0xb8, 0xfa, 0x65, 0xf0, 0xc8, 0x19, 0x1c, 0x7a, 0x9b, 0x0d, 0x16, 0xf4, 0x68,
        0xa0, 0xb8, 0x4f, 0x34, 0x50, 0x3c, 0x9c, 0x74
};
static const uint8_t keygen_71_pk_seed[24] = {
        0x4b, 0xba, 0x54, 0xe1, 0xd3, 0xef, 0x9f, 0x87, 0x25, 0xf5, 0x14, 0x76, 0x41, 0xf6, 0xef, 0x74,
        0x17, 0xb8, 0x96, 0x9c, 0x3a, 0x42, 0xe8, 0x2f
};
static const uint8_t keygen_71_pk_root[24] = {
        0x84, 0x93, 0x84, 0x8f, 0x37, 0x61, 0x7a, 0x2e, 0x4c, 0x95, 0x5b, 0x92, 0x8f, 0x7c, 0x94, 0x75,
        0xa6, 0x9a, 0x4e, 0x42, 0x9c, 0x41, 0x2f, 0x9a
};
// tgId 12 (SLH-DSA-SHAKE-256f), tcId 111
static const uint8_t keygen_111_sk_seed[32] = {
        0x8d, 0x29, 0x61, 0xb7, 0x09, 0xd8, 0xe7, 0x8f, 0xc8, 0x72, 0x92, 0xd6, 0x81, 0x88, 0x9c, 0x88,
        0xb3, 0xa6, 0x41, 0xff, 0x2b, 0x8b, 0x7d, 0x47, 0x8f, 0xd8, 0x0c, 0x09, 0x56, 0x0a, 0x83, 0x8b
};
static const uint8_t keygen_111_sk_prf[32] = {
        0xe6, 0xd7, 0xce, 0x34, 0x22, 0xc7, 0x42, 0x10, 0xf9, 0xaa, 0x6d, 0x69, 0x4b, 0x4e, 0x02, 0x54,
        0x3f, 0x8f, 0xcd, 0x66, 0x40, 0x94, 0xbe, 0xa3, 0x69, 0xe0, 0xfc, 0x8d, 0x7c, 0xfb, 0xc5, 0x38
};
static const uint8_t keygen_111_pk_seed[32] = {
        0xd4, 0x35, 0xbd, 0x34, 0x4b, 0x6c, 0x02, 0x1b, 0xcb, 0x24, 0xde, 0x12, 0xb5, 0xb5, 0x98, 0x57,
        0xc2, 0x61, 0x32, 0xfd, 0x17, 0xdd, 0x1f, 0xbc, 0x8b, 0x25, 0x2a, 0x45, 0x3a, 0xf3, 0xfd, 0x53
};
static const uint8_t keygen_111_pk_root[32] = {
        0xd5, 0x99, 0x6a, 0xcc, 0x6a, 0x94, 0xaa, 0x14, 0xe5, 0x76, 0x38, 0x2e, 0xcd, 0xe5, 0xa5, 0xf7,
        0xd7, 0x12, 0xbf, 0x94, 0x90, 0x0d, 0xb6, 0x08, 0x72, 0x1f, 0xa4, 0x50, 0xd3, 0x03, 0x48, 0xf0
};
static const keygen_vector_t keygen_vectors[] = {
        {&slhdsa_shake_128f, 31, keygen_31_sk_seed, keygen_31_sk_prf, keygen_31_pk_seed, keygen_31_pk_root},
        {&slhdsa_shake_128f, 32, keygen_32_sk_seed, keygen_32_sk_prf, keygen_32_pk_seed, keygen_32_pk_root},
        {&slhdsa_shake_128s, 11, keygen_11_sk_seed, keygen_11_sk_prf, keygen_11_pk_seed, keygen_11_pk_root},
        {&slhdsa_shake_192f, 71, keygen_71_sk_seed, keygen_71_sk_prf, keygen_71_pk_seed, keygen_71_pk_root},
        {&slhdsa_shake_256f, 111, keygen_111_sk_seed, keygen_111_sk_prf, keygen_111_pk_seed, keygen_111_pk_root},
};

// tgId 16 (SLH-DSA-SHAKE-128f, internal interface, none, deterministic), tcId 137
static const uint8_t siggen_137_sk[64] = {
        0x0c, 0x9b, 0x64, 0xf1, 0x0e, 0xff, 0x9a, 0x51, 0xa4, 0x16, 0xdc, 0xb9, 0x55, 0xb2, 0xe4, 0x3e,
        0xce, 0x98, 0xd4, 0x0f, 0x7e, 0x6f, 0x14, 0x90, 0x9b, 0x39, 0x43, 0x45, 0xcb, 0x5b, 0x51, 0x8d,
        0xbf, 0xf5, 0x40, 0x77, 0xed, 0xf1, 0x66, 0xd0, 0xad, 0x0a, 0x40, 0x14, 0x5d, 0x4d, 0x16, 0x67,
        0x3c, 0xde, 0x06, 0x03, 0xf3, 0xac, 0x2f, 0x36, 0xe6, 0xe4, 0x12, 0x18, 0x73, 0xbc, 0x87, 0x53
};
static const uint8_t siggen_137_message[1] = {
        0xba
};
// SHA3-256 of the official signature (17088 bytes)
static const uint8_t siggen_137_signature_digest[32] = {
        0x6d, 0x8b, 0xb2, 0xbe, 0x62, 0x26, 0x13, 0x1a, 0x60, 0x85, 0x5c, 0xc1, 0xa0, 0xf2, 0xc9, 0x32,
        0x5f, 0xad, 0xc2, 0xfc, 0x89, 0x88, 0x07, 0xfe, 0xee, 0xa1, 0xc8, 0x51, 0xa1, 0xb2, 0x84, 0x66
};
// tgId 52 (SLH-DSA-SHAKE-128f, internal interface, none, hedged), tcId 449
static const uint8_t siggen_449_sk[64] = {
        0xf3, 0x5c, 0xc1, 0x1d, 0x9d, 0xcb, 0x4f, 0xbf, 0x1e, 0xc8, 0xff, 0xf7, 0x86, 0x9c, 0x45, 0x10,
        0x09, 0x56, 0xb4, 0x39, 0x76, 0x53, 0x69, 0xfc, 0x83, 0x15, 0x74, 0x85, 0x2d, 0x69, 0x05, 0xe8,
        0xdf, 0x55, 0x8a, 0xda, 0xdd, 0x82, 0x9f, 0x9c, 0x7e, 0x04, 0x3d, 0x73, 0xa3, 0xd7, 0x91, 0xda,
        0x02, 0x5f, 0x93, 0x98, 0x73, 0xc3, 0x9f, 0x17, 0x9e, 0xac, 0x23, 0x63, 0x43, 0xf1, 0x0c, 0x8e
};
static const uint8_t siggen_449_message[1] = {
        0x58
};
static const uint8_t siggen_449_randomness[16] = {
        0xf9, 0x0a, 0xe5, 0x51, 0xac, 0x8e, 0x8a, 0x18, 0x2f, 0x9c, 0x9a, 0xd0, 0xe9, 0xb7, 0x20, 0xfe
};
// SHA3-256 of the official signature (17088 bytes)
static const uint8_t siggen_449_signature_digest[32] = {
        0x4b, 0xa2, 0x31, 0x52, 0xa8, 0xa1, 0xa0, 0xe3, 0xa3, 0x81, 0xdf, 0x3c, 0xa9, 0xdb, 0xf9, 0x81,
        0xb0, 0x4d, 0xda, 0x3f, 0x63, 0xff, 0x83, 0xd1, 0x56, 0x11, 0x00, 0xce, 0x85, 0x0f, 0xa0, 0xae
};
// tgId 7 (SLH-DSA-SHAKE-128f, external interface, pure, deterministic), tcId 62
static const uint8_t siggen_62_sk[64] = {
        0x8d, 0x53, 0x07, 0x2d, 0x85, 0x56, 0x4b, 0x96, 0xe5, 0x0d, 0xda, 0xa5, 0x1b, 0x5c, 0x7c, 0xf0,
        0x41, 0x57, 0xa4, 0x15, 0xf2, 0x03, 0xfd, 0x3e, 0x96, 0xe0, 0x5d, 0x48, 0x8d, 0x1b, 0xb8, 0x7f,
        0x87, 0xe6, 0xf2, 0xad, 0x19, 0x82, 0x7a, 0x9d, 0x36, 0xad, 0xbd, 0x08, 0xfc, 0x69, 0xe0, 0xb2,
        0xe5, 0xeb, 0x4d, 0xd2, 0x1e, 0x4c, 0x15, 0xee, 0xfa, 0x4e, 0xe6, 0xbb, 0xef, 0x1c, 0xf1, 0xd6
};
static const uint8_t siggen_62_message[1] = {
        0x7e
};
static const uint8_t siggen_62_context[228] = {
        0xf0, 0xcc, 0xde, 0x37, 0x1c, 0x63, 0x4c, 0xb5, 0xb7, 0x87, 0x78, 0xb1, 0x7c, 0x44, 0xfc, 0x16,
        0x3c, 0xdb, 0x63, 0xf1, 0x2c, 0x79, 0x77, 0x05, 0x04, 0x1d, 0x31, 0xa5, 0x70, 0x50, 0xf2, 0xcb,
        0xd5, 0x36, 0xee, 0x6f, 0x60, 0x13, 0x4c, 0x32, 0xa5, 0x09, 0x11, 0xf4, 0xd4, 0xe1, 0x33, 0x21,
        0xc4, 0x21, 0x43, 0x5c, 0xfc, 0xfa, 0xa8, 0xdf, 0x3c, 0x3e, 0x4a, 0x69, 0x95, 0xf1, 0xbf, 0xc8,
        0x7b, 0x4c, 0x93, 0xb0, 0x65, 0xc0, 0x38, 0x7f, 0x37, 0x5f, 0xec, 0xd5, 0x58, 0xb3, 0x44, 0x4e,
        0x86, 0xc7, 0x96, 0x30, 0x18, 0x6e, 0x17, 0x69, 0xe6, 0x53, 0x30, 0x99, 0x92, 0x84, 0x92, 0x91,
        0xde, 0x69, 0xa7, 0x18, 0x30, 0xba, 0xe8, 0x5a, 0x51, 0x5b, 0xca, 0x14, 0x63, 0x8e, 0x33, 0x6c,
        0xd8, 0xdd, 0xed, 0x27, 0x82, 0x9e, 0x32, 0x23, 0x65, 0xc3, 0x6a, 0x4d, 0x1b, 0x8a, 0xdb, 0x02,
        0x74, 0x50, 0x63, 0x8b, 0x1f, 0x1c, 0x2b, 0x73, 0xef, 0x19, 0xce, 0x4b, 0x91, 0x7c, 0x2c, 0x50,
        0xa1, 0x4b, 0x23, 0x6e, 0x86, 0x06, 0xe1, 0x42, 0xf5, 0xc6, 0x34, 0x5b, 0x2d, 0xd7, 0x74, 0x20,
        0xa7, 0x5c, 0x91, 0x90, 0xde, 0xd4, 0xb7, 0xfb, 0x4b, 0x73, 0x2e, 0x64, 0xe0, 0x28, 0xe9, 0x9a,
        0x1f, 0x98, 0x25, 0x8f, 0xaa, 0x82, 0x5e, 0x05, 0xe0, 0x41, 0x60, 0xd6, 0x17, 0x76, 0xe7, 0x1d,
        0x7d, 0xaf, 0x73, 0x7b, 0x17, 0x4c, 0xe8, 0xc6, 0xdb, 0xcd, 0xf0, 0xe5, 0x0b, 0xc2, 0x84, 0x56,
        0x9d, 0x4c, 0xd2, 0x15, 0xf4, 0xf2, 0xd0, 0x1a, 0xd7, 0xa8, 0xdc, 0xc6, 0x9b, 0x92, 0xc9, 0x3b,
        0x59, 0x39, 0x26, 0x65
};
// SHA3-256 of the official signature (17088 bytes)
static const uint8_t siggen_62_signature_digest[32] = {
        0x97, 0x38, 0x1d, 0x47, 0x66, 0x5d, 0xd0, 0xa6, 0x50, 0xf4, 0x2f, 0x86, 0xfc, 0x47, 0x17, 0xba,
        0x2a, 0x62, 0xb3, 0x60, 0xa6, 0xc3, 0xb8, 0x00, 0xa8, 0x71, 0x5e, 0x1a, 0x81, 0x80, 0xd6, 0xff
};
// tgId 43 (SLH-DSA-SHAKE-128f, external interface, pure, hedged), tcId 371
static const uint8_t siggen_371_sk[64] = {
        0xd3, 0x21, 0x4a, 0x2d, 0x82, 0x1c, 0x16, 0x1c, 0xa4, 0x31, 0x3f, 0x90, 0x6f, 0xe7, 0xc1, 0xc8,
        0xd7, 0x8a, 0xe4, 0x47, 0x59, 0x6b, 0xb5, 0x2a, 0xbd, 0x3b, 0xab, 0x5b, 0x52, 0x43, 0x36, 0xf8,
        0xe3, 0x04, 0x4f, 0x10, 0xb8, 0xeb, 0x73, 0x4a, 0x94, 0x94, 0x0b, 0x11, 0x05, 0xe5, 0x17, 0xc2,
        0x22, 0x7f, 0x73, 0xdc, 0x25, 0xda, 0x34, 0xcd, 0xd1, 0x5f, 0xdf, 0x99, 0xb1, 0x53, 0x42, 0xd9
};
static const uint8_t siggen_371_message[1] = {
        0x1b
};
static const uint8_t siggen_371_context[28] = {
        0xc0, 0xe8, 0x07, 0xaf, 0xa1, 0xec, 0xc1, 0x1b, 0x64, 0x16, 0xc0, 0x44, 0x8b, 0x38, 0x5c, 0xd8,
        0xd3, 0xda, 0x45, 0x29, 0x86, 0x1c, 0xe7, 0x58, 0x51, 0x9e, 0xf7, 0xa9
};
static const uint8_t siggen_371_randomness[16] = {
        0xc6, 0xe7, 0x7f, 0xc8, 0x2f, 0x69, 0x85, 0xeb, 0xed, 0x9d, 0x3e, 0x88, 0xb1, 0xda, 0xad, 0x82
};
// SHA3-256 of the official signature (17088 bytes)
static const uint8_t siggen_371_signature_digest[32] = {
        0x36, 0xf2, 0x39, 0x15, 0x11, 0xe0, 0x7f, 0x74, 0x5f, 0x2e, 0x7b, 0x46, 0x13, 0x4f, 0xc1, 0x4f,
        0x13, 0x22, 0x65, 0xfc, 0x8c, 0xae, 0x82, 0xc1, 0x07, 0x19, 0x77, 0x91, 0x42, 0xe8, 0x40, 0xaa
};
// tgId 17 (SLH-DSA-SHAKE-192f, internal interface, none, deterministic), tcId 144
static const uint8_t siggen_144_sk[96] = {
        0xe7, 0x0a, 0xd6, 0x4a, 0x0d, 0xfe, 0xab, 0xcd, 0x15, 0xcc, 0x3b, 0x53, 0xb4, 0x7f, 0x25, 0x8f,
        0x3b, 0x7b, 0x5e, 0xbf, 0x5b, 0x61, 0x25, 0xe9, 0x77, 0xac, 0xc5, 0x41, 0xf2, 0x01, 0x84, 0xb5,
        0x1f, 0xe6, 0xb7, 0xd5, 0x6a, 0x4c, 0x85, 0x36, 0xd4, 0xc6, 0x68, 0x92, 0xc9, 0xbe, 0x31, 0xa7,
        0x16, 0x40, 0x62, 0xef, 0xce, 0x7d, 0xaa, 0x5f, 0x27, 0xa8, 0xb1, 0x9f, 0x8e, 0xb4, 0x79, 0x1a,
        0x13, 0x9e, 0x15, 0xf4, 0x04, 0xe1, 0xe7, 0x87, 0x24, 0x2e, 0xba, 0x31, 0xe7, 0xf4, 0x45, 0x6e,
        0x06, 0xa0, 0x24, 0xb4, 0x89, 0xc4, 0x32, 0xe7, 0x13, 0x1c, 0xe7, 0xa1, 0x13, 0x9f, 0xc9, 0x5e
};
static const uint8_t siggen_144_message[1] = {
        0xc4
};
// SHA3-256 of the official signature (35664 bytes)
static const uint8_t siggen_144_signature_digest[32] = {
        0x13, 0xb1, 0x3a, 0xa9, 0x56, 0x64, 0xca, 0x2d, 0xf9, 0x73, 0xc3, 0xc6, 0x9f, 0xb1, 0xc1, 0xd9,
        0x90, 0x3a, 0xd3, 0x08, 0x54, 0xcf, 0x26, 0x56, 0xcd, 0xc2, 0x63, 0xdb, 0x97, 0xaf, 0x15, 0x9d
};
static const siggen_vector_t siggen_vectors[] = {
        {&slhdsa_shake_128f, 137, 0, siggen_137_sk, siggen_137_message, 1, NULL, 0, NULL, siggen_137_signature_digest},
        {&slhdsa_shake_128f, 449, 0, siggen_449_sk, siggen_449_message, 1, NULL, 0, siggen_449_randomness, siggen_449_signature_digest},
        {&slhdsa_shake_128f, 62, 1, siggen_62_sk, siggen_62_message, 1, siggen_62_context, 228, NULL, siggen_62_signature_digest},
        {&slhdsa_shake_128f, 371, 1, siggen_371_sk, siggen_371_message, 1, siggen_371_context, 28, siggen_371_randomness, siggen_371_signature_digest},
        {&slhdsa_shake_192f, 144, 0, siggen_144_sk, siggen_144_message, 1, NULL, 0, NULL, siggen_144_signature_digest},
};

// tgId 7 (SLH-DSA-SHAKE-128f, external interface, pure), tcId 98: testPassed = True, reason = "valid signature and message - signature should verify successfully"
static const uint8_t sigver_98_sk[64] = {
        0x21, 0x0b, 0x39, 0x1f, 0x6f, 0x1c, 0xb3, 0x6c, 0xe0, 0x8e, 0x88, 0x7c, 0x43, 0x3d, 0xef, 0xdf,
        0xfd, 0x6b, 0x82, 0x46, 0xa5, 0xab, 0xf0, 0x89, 0x74, 0x7d, 0xdc, 0x35, 0x04, 0xd1, 0x96, 0x98,
        0xd7, 0x92, 0x02, 0x0b, 0xb8, 0xa3, 0xdd, 0x1b, 0x0d, 0x64, 0x5f, 0xba, 0xd9, 0x55, 0xef, 0xbf,
        0x1f, 0x9e, 0x6e, 0x05, 0x60, 0xaf, 0xd3, 0x5e, 0x6e, 0x3c, 0x88, 0x96, 0x56, 0x0f, 0x7d, 0x64
};
static const uint8_t sigver_98_pk[32] = {
        0xd7, 0x92, 0x02, 0x0b, 0xb8, 0xa3, 0xdd, 0x1b, 0x0d, 0x64, 0x5f, 0xba, 0xd9, 0x55, 0xef, 0xbf,
        0x1f, 0x9e, 0x6e, 0x05, 0x60, 0xaf, 0xd3, 0x5e, 0x6e, 0x3c, 0x88, 0x96, 0x56, 0x0f, 0x7d, 0x64
};
static const uint8_t sigver_98_message[1] = {
        0x01
};
static const uint8_t sigver_98_context[254] = {
        0x94, 0x93, 0xc5, 0xe7, 0x4d, 0x7e, 0x19, 0x74, 0x71, 0x11, 0xb8, 0x0c, 0x03, 0xe1, 0xb3, 0x9d,
        0xd7, 0x32, 0xec, 0x12, 0x07, 0xc6, 0x82, 0xaa, 0x56, 0xd8, 0x0b, 0xf3, 0x9e, 0xa5, 0x81, 0x9d,
        0x53, 0xc9, 0x45, 0x92, 0x93, 0x93, 0x5c, 0x08, 0x1e, 0xfc, 0xdb, 0x58, 0x78, 0xa1, 0x2d, 0xcd,
        0x14, 0xa5, 0x46, 0x25, 0x4a, 0xb4, 0x65, 0xda, 0x26, 0x58, 0x7b, 0xaa, 0x87, 0x38, 0x70, 0x4c,
        0x6a, 0x30, 0xae, 0x31, 0xaf, 0xc7, 0x43, 0x1d, 0x58, 0x36, 0xc6, 0x6d, 0xa0, 0xa8, 0x02, 0xd1,
        0x83, 0x93, 0x2c, 0x0e, 0xf2, 0xeb, 0xce, 0x02, 0xfa, 0xf5, 0x59, 0xd6, 0xb1, 0xb4, 0x3e, 0xe5,
        0x6a, 0x7c, 0x00, 0x7b, 0x73, 0xb0, 0x60, 0x40, 0xb4, 0x38, 0x10, 0x18, 0xb6, 0x60, 0xcf, 0x7f,
        0x2e, 0x2c, 0x5f, 0xc6, 0x1d, 0xda, 0xc9, 0x6a, 0xac, 0x21, 0xe1, 0x0f, 0x07, 0xf7, 0x56, 0x68,
        0x4f, 0x7d, 0xce, 0x70, 0x27, 0x31, 0xfe, 0xe2, 0x59, 0x49, 0xe9, 0xbb, 0x56, 0x7a, 0x23, 0xdc,
        0x05, 0x61, 0xcd, 0x08, 0x1d, 0x8d, 0x62, 0x38, 0xec, 0x28, 0xac, 0x71, 0x93, 0xba, 0x89, 0x9d,
        0xf3, 0x66, 0x93, 0xda, 0x3d, 0xd4, 0xe0, 0xfc, 0x34, 0x7c, 0x54, 0x7f, 0x13, 0xb6, 0x93, 0x58,
        0x93, 0x74, 0xca, 0x91, 0x94, 0x4a, 0xcf, 0xe2, 0x57, 0x0b, 0x45, 0x08, 0x2d, 0x33, 0x5f, 0xad,
        0xc9, 0xfd, 0x71, 0xe9, 0xd3, 0xb7, 0x51, 0xcf, 0xf3, 0x62, 0x52, 0xec, 0x70, 0xb9, 0x43, 0x32,
        0x30, 0xd9, 0xa5, 0xf2, 0x67, 0x52, 0x9a, 0x65, 0x50, 0x66, 0x92, 0x8e, 0xa4, 0xd3, 0x5e, 0x87,
        0x69, 0xc4, 0x39, 0x57, 0xe8, 0xc3, 0x31, 0x38, 0x67, 0x31, 0xe4, 0x2f, 0xaf, 0x1f, 0x48, 0xe9,
        0x99, 0xe9, 0xdc, 0x8b, 0xba, 0xc8, 0x72, 0x02, 0x54, 0x59, 0xad, 0x05, 0xf0, 0xb8
};
static const uint8_t sigver_98_randomness[16] = {
        0x1c, 0x0c, 0xf4, 0x14, 0xd6, 0xce, 0x4a, 0x55, 0xc1, 0x20, 0x07, 0xa0, 0xa3, 0xac, 0x60, 0x9b
};
// first byte of the official signature: 72
// SHA3-256 of the official signature (17088 bytes)
static const uint8_t sigver_98_signature_digest[32] = {
        0x44, 0x01, 0xf4, 0x16, 0x1f, 0x29, 0xdd, 0x2e, 0xb1, 0xb0, 0x5c, 0xc7, 0xba, 0x8f, 0x85, 0x3e,
        0x91, 0x3a, 0xb5, 0x9f, 0xa0, 0x41, 0xa4, 0xdf, 0xd0, 0x05, 0x5d, 0x16, 0x94, 0x58, 0x30, 0x4e
};
// tgId 16 (SLH-DSA-SHAKE-128f, internal interface, none), tcId 222: testPassed = False, reason = "modified signature - R"
static const uint8_t sigver_222_sk[64] = {
        0xee, 0xc3, 0xb8, 0xf1, 0xfa, 0xcd, 0x44, 0x08, 0xbf, 0xf4, 0x57, 0x78, 0xed, 0x2a, 0xd6, 0x43,
        0x70, 0xbd, 0x29, 0x97, 0xec, 0xdf, 0x36, 0xb6, 0x25, 0x9c, 0xa0, 0xff, 0xd5, 0x7b, 0xdb, 0xaa,
        0xd8, 0x55, 0x0a, 0x02, 0x13, 0xdd, 0x4e, 0xef, 0xe7, 0x5d, 0xb3, 0x64, 0x9a, 0x4f, 0x42, 0x0d,
        0xe5, 0x32, 0x3b, 0xd7, 0x4d, 0xd6, 0xf9, 0x67, 0x09, 0xd1, 0xd7, 0x86, 0x16, 0x07, 0xce, 0xd4
};
static const uint8_t sigver_222_pk[32] = {
        0xd8, 0x55, 0x0a, 0x02, 0x13, 0xdd, 0x4e, 0xef, 0xe7, 0x5d, 0xb3, 0x64, 0x9a, 0x4f, 0x42, 0x0d,
        0xe5, 0x32, 0x3b, 0xd7, 0x4d, 0xd6, 0xf9, 0x67, 0x09, 0xd1, 0xd7, 0x86, 0x16, 0x07, 0xce, 0xd4
};
static const uint8_t sigver_222_message[1] = {
        0x5d
};
static const uint8_t sigver_222_randomness[16] = {
        0x86, 0xde, 0x28, 0x07, 0x77, 0x41, 0x36, 0x04, 0x39, 0xa3, 0xf4, 0x5b, 0x2a, 0x48, 0x17, 0xbe
};
// first byte of the official signature: 28
// SHA3-256 of the official signature (17088 bytes)
static const uint8_t sigver_222_signature_digest[32] = {
        0xb7, 0x76, 0x2b, 0x8e, 0x04, 0xdb, 0x68, 0x7d, 0x9b, 0x10, 0x56, 0x5b, 0xdf, 0x4f, 0xad, 0x5f,
        0x6f, 0xd5, 0xa5, 0x4d, 0x2d, 0x59, 0x2c, 0xc0, 0x0f, 0x6b, 0x6a, 0x0a, 0x5b, 0xf5, 0x9a, 0xc0
};


#define NUMBER_OF(table) (sizeof(table) / sizeof((table)[0]))

static const slhdsa_parameters_t *const all_parameters[6] = {
        &slhdsa_shake_128s, &slhdsa_shake_128f, &slhdsa_shake_192s, &slhdsa_shake_192f, &slhdsa_shake_256s, &slhdsa_shake_256f
};

// large buffers are static: they would not be welcome on the stack
static uint8_t signature_buffer[SLHDSA_MAX_SIGNATURE_BYTE_SIZE + 1];

static void random_bytes_not_secure(uint8_t *bytes, size_t len) {
    for (size_t i = 0; i < len; ++i)
        bytes[i] = (uint8_t) rand();
}

// the sizes of table 2 of FIPS 205, and the relations between the parameters
int8_t test_slhdsa_parameters() {
    const uint32_t signature_sizes[6] = {7856, 17088, 16224, 35664, 29792, 49856};

    for (uint8_t i = 0; i < 6; ++i) {
        const slhdsa_parameters_t *p = all_parameters[i];
        uint32_t m = (p->k * p->a + 7u) / 8u + (p->h - p->h_prime + 7u) / 8u + (p->h_prime + 7u) / 8u;

        if (SLHDSA_SIGNATURE_BYTE_SIZE(p) != signature_sizes[i] || p->h != p->d * p->h_prime || p->m != m)
            return TEST_FAILURE;
        if (p->n > SLHDSA_MAX_N || p->k > SLHDSA_MAX_K || p->a > SLHDSA_MAX_A || p->h_prime > SLHDSA_MAX_H_PRIME || p->m > SLHDSA_MAX_M
            || SLHDSA_SIGNATURE_BYTE_SIZE(p) > SLHDSA_MAX_SIGNATURE_BYTE_SIZE)
            return TEST_FAILURE;
    }
    if (SLHDSA_SIGNATURE_BYTE_SIZE(&slhdsa_shake_128f) != SLHDSA_SHAKE_128F_SIGNATURE_BYTE_SIZE
        || SLHDSA_PUBLIC_KEY_BYTE_SIZE(&slhdsa_shake_128f) != SLHDSA_SHAKE_128F_PUBLIC_KEY_BYTE_SIZE
        || SLHDSA_SECRET_KEY_BYTE_SIZE(&slhdsa_shake_128f) != SLHDSA_SHAKE_128F_SECRET_KEY_BYTE_SIZE)
        return TEST_FAILURE;
    return TEST_SUCCESS;
}

// layout of the 32 bytes of an address
int8_t test_slhdsa_address() {
    const uint8_t expected[SLHDSA_ADDRESS_BYTE_SIZE] = {
            0x01, 0x02, 0x03, 0x04,
            0x00, 0x00, 0x00, 0x00, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18,
            0x00, 0x00, 0x00, 0x03,
            0x21, 0x22, 0x23, 0x24, 0x31, 0x32, 0x33, 0x34, 0x41, 0x42, 0x43, 0x44
    };
    slhdsa_address_t address;

    memset(&address, 0xff, sizeof(address));
    slhdsa_address_set_layer(&address, 0x01020304u);
    slhdsa_address_set_tree(&address, 0x1112131415161718ull);
    slhdsa_address_set_type_and_clear(&address, SLHDSA_ADDRESS_FORS_TREE);
    if (slhdsa_address_get_key_pair(&address) != 0 || slhdsa_address_get_tree_index(&address) != 0)
        return TEST_FAILURE;
    slhdsa_address_set_key_pair(&address, 0x21222324u);
    slhdsa_address_set_tree_height(&address, 0x31323334u);
    slhdsa_address_set_tree_index(&address, 0x41424344u);
    if (memcmp(address.bytes, expected, SLHDSA_ADDRESS_BYTE_SIZE) != 0)
        return TEST_FAILURE;
    if (slhdsa_address_get_key_pair(&address) != 0x21222324u || slhdsa_address_get_tree_index(&address) != 0x41424344u)
        return TEST_FAILURE;
    // the chain address and the hash address are the same words as the tree height and the tree index
    slhdsa_address_set_chain(&address, 0x31323334u);
    slhdsa_address_set_hash(&address, 0x41424344u);
    if (memcmp(address.bytes, expected, SLHDSA_ADDRESS_BYTE_SIZE) != 0)
        return TEST_FAILURE;
    return TEST_SUCCESS;
}

// base_2b against the bit by bit reference: all the inputs of two bytes for every b,
// then random inputs with the lengths used by the scheme
int8_t test_slhdsa_base_2b() {
    uint16_t output[2 * SLHDSA_MAX_N], reference[2 * SLHDSA_MAX_N];
    uint8_t input[SLHDSA_MAX_M];

    for (uint8_t b = 1; b <= 16; ++b) {
        uint16_t output_len = (uint16_t) (16u / b);
        for (uint32_t x = 0; x < 65536; ++x) {
            input[0] = (uint8_t) (x >> 8u);
            input[1] = (uint8_t) x;
            slhdsa_base_2b(output, input, b, output_len);
            slhdsa_base_2b_reference(reference, input, b, output_len);
            if (memcmp(output, reference, output_len * sizeof(uint16_t)) != 0) {
                printf("\nx = %u, b = %u\n", (unsigned) x, b);
                return TEST_FAILURE;
            }
        }
    }
    for (uint16_t i = 0; i < 200; ++i) {
        random_bytes_not_secure(input, sizeof(input));
        // FORS indices: k integers of a bits
        for (uint8_t j = 0; j < 6; ++j) {
            const slhdsa_parameters_t *p = all_parameters[j];
            slhdsa_base_2b(output, input, p->a, p->k);
            slhdsa_base_2b_reference(reference, input, p->a, p->k);
            if (memcmp(output, reference, p->k * sizeof(uint16_t)) != 0)
                return TEST_FAILURE;
        }
        // WOTS+ digits: 2n integers of 4 bits
        slhdsa_base_2b(output, input, SLHDSA_LG_W, 2 * SLHDSA_MAX_N);
        slhdsa_base_2b_reference(reference, input, SLHDSA_LG_W, 2 * SLHDSA_MAX_N);
        if (memcmp(output, reference, 2 * SLHDSA_MAX_N * sizeof(uint16_t)) != 0)
            return TEST_FAILURE;
    }
    return TEST_SUCCESS;
}

// the digits of a WOTS+ message and of its checksum, against a computation with divisions
int8_t test_slhdsa_wots_message_to_digits() {
    uint16_t digits[SLHDSA_MAX_WOTS_LEN];
    uint8_t message[SLHDSA_MAX_N];

    for (uint16_t i = 0; i < 300; ++i) {
        const slhdsa_parameters_t *p = all_parameters[i % 6];
        uint32_t checksum = 0;

        random_bytes_not_secure(message, p->n);
        // extreme values of the checksum
        if (i < 6)
            memset(message, 0x00, p->n);
        else if (i < 12)
            memset(message, 0xff, p->n);
        slhdsa_wots_message_to_digits(digits, p, message);
        for (uint16_t j = 0; j < p->n; ++j) {
            if (digits[2 * j] != message[j] / 16 || digits[2 * j + 1] != message[j] % 16)
                return TEST_FAILURE;
            checksum += (uint32_t) (15 - message[j] / 16) + (uint32_t) (15 - message[j] % 16);
        }
        if (digits[2 * p->n] != checksum / 256 || digits[2 * p->n + 1] != (checksum / 16) % 16 || digits[2 * p->n + 2] != checksum % 16)
            return TEST_FAILURE;
    }
    return TEST_SUCCESS;
}

// chain(chain(x, 0, i), i, j) = chain(x, 0, i + j)
int8_t test_slhdsa_chain() {
    uint8_t pk_seed[SLHDSA_MAX_N], x[SLHDSA_MAX_N], y[SLHDSA_MAX_N], z[SLHDSA_MAX_N];
    slhdsa_address_t address;

    for (uint8_t t = 0; t < 6; ++t) {
        const slhdsa_parameters_t *p = all_parameters[t];
        random_bytes_not_secure(pk_seed, p->n);
        random_bytes_not_secure(x, p->n);
        random_bytes_not_secure(address.bytes, SLHDSA_ADDRESS_BYTE_SIZE);
        slhdsa_chain(z, p, x, 0, SLHDSA_W - 1u, pk_seed, &address);
        for (uint32_t i = 0; i < SLHDSA_W; ++i) {
            slhdsa_chain(y, p, x, 0, i, pk_seed, &address);
            // zero step: the value is unchanged
            if (i == 0 && memcmp(x, y, p->n) != 0)
                return TEST_FAILURE;
            // in place
            slhdsa_chain(y, p, y, i, SLHDSA_W - 1u - i, pk_seed, &address);
            if (memcmp(y, z, p->n) != 0)
                return TEST_FAILURE;
        }
    }
    return TEST_SUCCESS;
}

// the public key computed from a WOTS+ signature is the public key, and only for the signed message
int8_t test_slhdsa_wots_round_trip() {
    uint8_t sk_seed[SLHDSA_MAX_N], pk_seed[SLHDSA_MAX_N], message[SLHDSA_MAX_N], pk[SLHDSA_MAX_N], pk_from_sig[SLHDSA_MAX_N];
    uint8_t signature[SLHDSA_MAX_WOTS_LEN * SLHDSA_MAX_N];
    slhdsa_address_t address;

    for (uint8_t t = 0; t < 12; ++t) {
        const slhdsa_parameters_t *p = all_parameters[t % 6];
        random_bytes_not_secure(sk_seed, p->n);
        random_bytes_not_secure(pk_seed, p->n);
        random_bytes_not_secure(message, p->n);
        memset(&address, 0, sizeof(address));
        slhdsa_address_set_layer(&address, t);
        slhdsa_address_set_tree(&address, 0x0123456789abcdefull + t);
        slhdsa_address_set_type_and_clear(&address, SLHDSA_ADDRESS_WOTS_HASH);
        slhdsa_address_set_key_pair(&address, 5u + t);

        slhdsa_wots_pk_gen(pk, p, sk_seed, pk_seed, &address);
        slhdsa_wots_sign(signature, p, message, sk_seed, pk_seed, &address);
        slhdsa_wots_pk_from_sig(pk_from_sig, p, signature, message, pk_seed, &address);
        if (memcmp(pk, pk_from_sig, p->n) != 0)
            return TEST_FAILURE;
        // another message
        message[t % p->n] ^= 0x10u;
        slhdsa_wots_pk_from_sig(pk_from_sig, p, signature, message, pk_seed, &address);
        if (memcmp(pk, pk_from_sig, p->n) == 0)
            return TEST_FAILURE;
        message[t % p->n] ^= 0x10u;
        // a modified signature
        signature[(7u * t) % SLHDSA_WOTS_SIGNATURE_BYTE_SIZE(p)] ^= 0x01u;
        slhdsa_wots_pk_from_sig(pk_from_sig, p, signature, message, pk_seed, &address);
        if (memcmp(pk, pk_from_sig, p->n) == 0)
            return TEST_FAILURE;
    }
    return TEST_SUCCESS;
}

// for every leaf of an XMSS tree, the root computed from the XMSS signature is the root of the tree
int8_t test_slhdsa_xmss_round_trip() {
    const slhdsa_parameters_t *const parameters[2] = {&slhdsa_shake_128f, &slhdsa_shake_256f};
    uint8_t sk_seed[SLHDSA_MAX_N], pk_seed[SLHDSA_MAX_N], message[SLHDSA_MAX_N], root[SLHDSA_MAX_N], root_from_sig[SLHDSA_MAX_N];
    uint8_t signature[(SLHDSA_MAX_WOTS_LEN + SLHDSA_MAX_H_PRIME) * SLHDSA_MAX_N];
    slhdsa_address_t address;

    for (uint8_t t = 0; t < 2; ++t) {
        const slhdsa_parameters_t *p = parameters[t];
        // every leaf for 128f (8 leaves), three leaves for 256f (16 leaves)
        const uint32_t step = (t == 0) ? 1u : 7u;

        random_bytes_not_secure(sk_seed, p->n);
        random_bytes_not_secure(pk_seed, p->n);
        random_bytes_not_secure(message, p->n);
        memset(&address, 0, sizeof(address));
        slhdsa_address_set_layer(&address, 2);
        slhdsa_address_set_tree(&address, 12345);
        slhdsa_xmss_node(root, p, sk_seed, 0, p->h_prime, pk_seed, &address);
        for (uint32_t index = 0; index < (1u << p->h_prime); index += step) {
            slhdsa_xmss_sign(signature, p, message, sk_seed, index, pk_seed, &address);
            slhdsa_xmss_pk_from_sig(root_from_sig, p, index, signature, message, pk_seed, &address);
            if (memcmp(root, root_from_sig, p->n) != 0)
                return TEST_FAILURE;
            // with the index of another leaf, the root is different
            slhdsa_xmss_pk_from_sig(root_from_sig, p, index ^ 1u, signature, message, pk_seed, &address);
            if (memcmp(root, root_from_sig, p->n) == 0)
                return TEST_FAILURE;
        }
    }
    return TEST_SUCCESS;
}

// the FORS public key computed from a signature does not depend on the message digest which is signed
int8_t test_slhdsa_fors_round_trip() {
    uint8_t sk_seed[SLHDSA_MAX_N], pk_seed[SLHDSA_MAX_N], md[SLHDSA_MAX_M], pk[2][SLHDSA_MAX_N], other[SLHDSA_MAX_N], node[SLHDSA_MAX_N];
    uint8_t *signature = signature_buffer;
    slhdsa_address_t address;

    for (uint8_t t = 0; t < 2; ++t) {
        const slhdsa_parameters_t *p = (t == 0) ? &slhdsa_shake_128f : &slhdsa_shake_192f;
        random_bytes_not_secure(sk_seed, p->n);
        random_bytes_not_secure(pk_seed, p->n);
        memset(&address, 0, sizeof(address));
        slhdsa_address_set_tree(&address, 77);
        slhdsa_address_set_type_and_clear(&address, SLHDSA_ADDRESS_FORS_TREE);
        slhdsa_address_set_key_pair(&address, 3);
        for (uint8_t i = 0; i < 2; ++i) {
            random_bytes_not_secure(md, sizeof(md));
            slhdsa_fors_sign(signature, p, md, sk_seed, pk_seed, &address);
            slhdsa_fors_pk_from_sig(pk[i], p, signature, md, pk_seed, &address);
        }
        if (memcmp(pk[0], pk[1], p->n) != 0)
            return TEST_FAILURE;
        // another message digest with the same signature
        md[0] ^= 0x80u;
        slhdsa_fors_pk_from_sig(other, p, signature, md, pk_seed, &address);
        if (memcmp(pk[0], other, p->n) == 0)
            return TEST_FAILURE;
        md[0] ^= 0x80u;
        // a modified signature
        signature[SLHDSA_FORS_SIGNATURE_BYTE_SIZE(p) - 1u] ^= 0x01u;
        slhdsa_fors_pk_from_sig(other, p, signature, md, pk_seed, &address);
        if (memcmp(pk[0], other, p->n) == 0)
            return TEST_FAILURE;
        // the first element of the signature is the secret value designated by the first index
        {
            uint16_t index;
            slhdsa_base_2b(&index, md, p->a, 1);
            slhdsa_fors_sk_gen(node, p, sk_seed, pk_seed, &address, index);
            if (memcmp(node, signature, p->n) != 0)
                return TEST_FAILURE;
        }
    }
    return TEST_SUCCESS;
}

// ACVP key generation (slh_keygen_internal): two vectors for SLH-DSA-SHAKE-128f,
// one for SLH-DSA-SHAKE-128s, SLH-DSA-SHAKE-192f and SLH-DSA-SHAKE-256f
int8_t test_slhdsa_keygen_acvp() {
    uint8_t pk[SLHDSA_MAX_PUBLIC_KEY_BYTE_SIZE], sk[SLHDSA_MAX_SECRET_KEY_BYTE_SIZE];

    for (size_t i = 0; i < NUMBER_OF(keygen_vectors); ++i) {
        const keygen_vector_t *v = &keygen_vectors[i];
        const uint8_t n = v->p->n;

        if (slhdsa_keygen_internal(pk, sk, v->p, v->sk_seed, v->sk_prf, v->pk_seed) != SUCCESS)
            return TEST_FAILURE;
        if (memcmp(pk, v->pk_seed, n) != 0 || memcmp(pk + n, v->pk_root, n) != 0
            || memcmp(sk, v->sk_seed, n) != 0 || memcmp(sk + n, v->sk_prf, n) != 0
            || memcmp(sk + 2 * n, v->pk_seed, n) != 0 || memcmp(sk + 3 * n, v->pk_root, n) != 0) {
            printf("\ntcId = %d\n", v->tc_id);
            return TEST_FAILURE;
        }
    }
    return TEST_SUCCESS;
}

// sign with the interface of the vector, and compare the SHA3-256 digest of the signature
static int8_t check_siggen_vectors(int external) {
    uint8_t digest[32];

    for (size_t i = 0; i < NUMBER_OF(siggen_vectors); ++i) {
        const siggen_vector_t *v = &siggen_vectors[i];
        uint8_t status;

        if (v->external != external)
            continue;
        if (external)
            status = slhdsa_sign(signature_buffer, v->p, v->message, v->message_len, v->context, v->context_len, v->sk, v->randomness);
        else
            status = slhdsa_sign_internal(signature_buffer, v->p, v->message, v->message_len, v->sk, v->randomness);
        sha3_256(digest, signature_buffer, SLHDSA_SIGNATURE_BYTE_SIZE(v->p));
        if (status != SUCCESS || memcmp(digest, v->signature_digest, 32) != 0) {
            printf("\ntcId = %d\n", v->tc_id);
            return TEST_FAILURE;
        }
        // the public key is the second half of the secret key: the signature must be accepted
        if (external)
            status = slhdsa_verify(v->p, v->message, v->message_len, v->context, v->context_len, signature_buffer, SLHDSA_SIGNATURE_BYTE_SIZE(v->p), v->sk + 2 * v->p->n);
        else
            status = slhdsa_verify_internal(v->p, v->message, v->message_len, signature_buffer, SLHDSA_SIGNATURE_BYTE_SIZE(v->p), v->sk + 2 * v->p->n);
        if (status != SUCCESS)
            return TEST_FAILURE;
    }
    return TEST_SUCCESS;
}

// ACVP signature generation, internal interface (slh_sign_internal):
// SLH-DSA-SHAKE-128f deterministic and hedged, SLH-DSA-SHAKE-192f deterministic
int8_t test_slhdsa_sign_internal_acvp() {
    return check_siggen_vectors(0);
}

// ACVP signature generation, external pure interface (slh_sign, with a context string):
// SLH-DSA-SHAKE-128f deterministic and hedged
int8_t test_slhdsa_sign_external_acvp() {
    return check_siggen_vectors(1);
}

// ACVP signature verification for SLH-DSA-SHAKE-128f. The official signatures (17088 bytes) are rebuilt from
// the secret key and the randomness given with the vectors, and their SHA3-256 digest is checked
// before the verification, so that the signature which is verified is the official one, byte for byte.
int8_t test_slhdsa_verify_acvp() {
    const slhdsa_parameters_t *p = &slhdsa_shake_128f;
    const size_t signature_len = SLHDSA_SHAKE_128F_SIGNATURE_BYTE_SIZE;
    uint8_t digest[32];

    // tcId 98, external pure interface: a valid signature
    slhdsa_sign(signature_buffer, p, sigver_98_message, sizeof(sigver_98_message), sigver_98_context, sizeof(sigver_98_context), sigver_98_sk, sigver_98_randomness);
    sha3_256(digest, signature_buffer, signature_len);
    if (memcmp(digest, sigver_98_signature_digest, 32) != 0)
        return TEST_FAILURE;
    if (slhdsa_verify(p, sigver_98_message, sizeof(sigver_98_message), sigver_98_context, sizeof(sigver_98_context), signature_buffer, signature_len, sigver_98_pk) != SUCCESS)
        return TEST_FAILURE;

    // tcId 222, internal interface, "modified signature - R": the official signature is the valid
    // signature, except its first byte (a byte of R), which is 0x28
    slhdsa_sign_internal(signature_buffer, p, sigver_222_message, sizeof(sigver_222_message), sigver_222_sk, sigver_222_randomness);
    if (slhdsa_verify_internal(p, sigver_222_message, sizeof(sigver_222_message), signature_buffer, signature_len, sigver_222_pk) != SUCCESS)
        return TEST_FAILURE;
    signature_buffer[0] = 0x28;
    sha3_256(digest, signature_buffer, signature_len);
    if (memcmp(digest, sigver_222_signature_digest, 32) != 0)
        return TEST_FAILURE;
    if (slhdsa_verify_internal(p, sigver_222_message, sizeof(sigver_222_message), signature_buffer, signature_len, sigver_222_pk) != FAILURE)
        return TEST_FAILURE;
    return TEST_SUCCESS;
}

// key generation, signature and verification with our own keys, then rejection of every kind of modification
int8_t test_slhdsa_round_trip_and_tampering() {
    const slhdsa_parameters_t *p = &slhdsa_shake_128f;
    const size_t signature_len = SLHDSA_SIGNATURE_BYTE_SIZE(p);
    // one position in R, in the FORS signature, in the first and in the last XMSS signature
    const size_t positions[6] = {0, 15, 16, 16 + 3695, 16 + 3696, 17087};
    uint8_t seeds[3][SLHDSA_MAX_N], randomness[SLHDSA_MAX_N];
    uint8_t pk[SLHDSA_MAX_PUBLIC_KEY_BYTE_SIZE], sk[SLHDSA_MAX_SECRET_KEY_BYTE_SIZE];
    uint8_t message[100], context[SLHDSA_MAX_CONTEXT_BYTE_SIZE + 1];
    uint8_t *signature = signature_buffer;

    random_bytes_not_secure((uint8_t *) seeds, sizeof(seeds));
    random_bytes_not_secure(randomness, p->n);
    random_bytes_not_secure(message, sizeof(message));
    random_bytes_not_secure(context, sizeof(context));
    slhdsa_keygen_internal(pk, sk, p, seeds[0], seeds[1], seeds[2]);

    if (slhdsa_sign(signature, p, message, sizeof(message), context, 10, sk, randomness) != SUCCESS)
        return TEST_FAILURE;
    if (slhdsa_verify(p, message, sizeof(message), context, 10, signature, signature_len, pk) != SUCCESS)
        return TEST_FAILURE;

    // modified message, shorter message
    message[50] ^= 0x01u;
    if (slhdsa_verify(p, message, sizeof(message), context, 10, signature, signature_len, pk) != FAILURE)
        return TEST_FAILURE;
    message[50] ^= 0x01u;
    if (slhdsa_verify(p, message, sizeof(message) - 1, context, 10, signature, signature_len, pk) != FAILURE)
        return TEST_FAILURE;
    // modified context, other length of context, signature for the internal interface
    context[0] ^= 0x01u;
    if (slhdsa_verify(p, message, sizeof(message), context, 10, signature, signature_len, pk) != FAILURE)
        return TEST_FAILURE;
    context[0] ^= 0x01u;
    if (slhdsa_verify(p, message, sizeof(message), context, 9, signature, signature_len, pk) != FAILURE)
        return TEST_FAILURE;
    if (slhdsa_verify_internal(p, message, sizeof(message), signature, signature_len, pk) != FAILURE)
        return TEST_FAILURE;
    // modified signature
    for (uint8_t i = 0; i < 6; ++i) {
        signature[positions[i]] ^= 0x04u;
        if (slhdsa_verify(p, message, sizeof(message), context, 10, signature, signature_len, pk) != FAILURE)
            return TEST_FAILURE;
        signature[positions[i]] ^= 0x04u;
    }
    // signature too short or too long, signature of another parameter set
    if (slhdsa_verify(p, message, sizeof(message), context, 10, signature, signature_len - 1, pk) != FAILURE
        || slhdsa_verify(p, message, sizeof(message), context, 10, signature, signature_len + 1, pk) != FAILURE
        || slhdsa_verify(&slhdsa_shake_128s, message, sizeof(message), context, 10, signature, signature_len, pk) != FAILURE)
        return TEST_FAILURE;
    // modified public key: PK.seed, then PK.root
    pk[0] ^= 0x01u;
    if (slhdsa_verify(p, message, sizeof(message), context, 10, signature, signature_len, pk) != FAILURE)
        return TEST_FAILURE;
    pk[0] ^= 0x01u;
    pk[2 * p->n - 1] ^= 0x01u;
    if (slhdsa_verify(p, message, sizeof(message), context, 10, signature, signature_len, pk) != FAILURE)
        return TEST_FAILURE;
    pk[2 * p->n - 1] ^= 0x01u;
    // the context is limited to 255 bytes
    if (slhdsa_sign(signature, p, message, sizeof(message), context, SLHDSA_MAX_CONTEXT_BYTE_SIZE + 1, sk, randomness) != FAILURE
        || slhdsa_verify(p, message, sizeof(message), context, SLHDSA_MAX_CONTEXT_BYTE_SIZE + 1, signature, signature_len, pk) != FAILURE)
        return TEST_FAILURE;
    // after all these modifications and their cancellation, the signature is still valid
    if (slhdsa_verify(p, message, sizeof(message), context, 10, signature, signature_len, pk) != SUCCESS)
        return TEST_FAILURE;
    return TEST_SUCCESS;
}
