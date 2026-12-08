#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../../main/constants.h"
#include "../../src/sha3/sha3.h"
#include "test_classic_mceliece.h"

#define M CLASSIC_MCELIECE_M
#define Q CLASSIC_MCELIECE_Q
#define N CLASSIC_MCELIECE_N
#define T CLASSIC_MCELIECE_T

// Known-answer tests
//
// Source: KAT files of the round-4 submission of Classic McEliece,
// https://classic.mceliece.org/nist/mceliece-kat-20221023.tar.gz
// (SHA-256 e63963668d05b78c37bf33994579a12e5792ca086d8d7f2a65df1abc3739dbc3),
// files KAT/kem/mceliece348864/kat_kem.rsp (pk, sk, ct, ss) and kat_kem.int (positions of the errors),
// entries "count = 0" and "count = 1".
//
// The KAT generator draws its random bytes from the AES-256 CTR DRBG of NIST, initialised with the value
// "seed" of the entry: 32 bytes for the seed delta of the key generation, then 256 bytes for each attempt
// of FixedWeight. These bytes are not in the KAT files: the arrays "seed" and "random" below were
// recomputed from the value "seed" of the entry with an independent implementation of this DRBG.
// The other values are copied from the files, the keys being replaced by their SHA3-256 digests.
// In both entries the first seed is rejected by the key generation, so that the seed stored
// at the beginning of the official secret key ("final_seed") is not the first one.

// count = 0
static const uint8_t kat0_seed[32] = {
        0x7c, 0x99, 0x35, 0xa0, 0xb0, 0x76, 0x94, 0xaa, 0x0c, 0x6d, 0x10, 0xe4, 0xdb, 0x6b, 0x1a, 0xdd,
        0x2f, 0xd8, 0x1a, 0x25, 0xcc, 0xb1, 0x48, 0x03, 0x2d, 0xcd, 0x73, 0x99, 0x36, 0x73, 0x7f, 0x2d
};
static const uint8_t kat0_final_seed[32] = {
        0x5b, 0x81, 0x5c, 0x89, 0x01, 0x17, 0x89, 0x3d, 0x8b, 0xb8, 0xe8, 0x86, 0xf6, 0x3a, 0x78, 0xce,
        0x2d, 0x5f, 0x58, 0x34, 0x2d, 0x70, 0x33, 0x48, 0xcb, 0x95, 0x53, 0x9e, 0x14, 0xb9, 0xa7, 0x19
};
static const uint8_t kat0_random_1[256] = {
        0x86, 0x26, 0xed, 0x79, 0xd4, 0x51, 0x14, 0x08, 0x00, 0xe0, 0x3b, 0x59, 0xb9, 0x56, 0xf8, 0x21,
        0x0e, 0x55, 0x60, 0x67, 0x40, 0x7d, 0x13, 0xdc, 0x90, 0xfa, 0x9e, 0x8b, 0x87, 0x2b, 0xfb, 0x8f,
        0xab, 0x0a, 0x72, 0x89, 0x85, 0x21, 0x06, 0xe4, 0x05, 0x38, 0xd3, 0x57, 0x5c, 0x50, 0x02, 0x8d,
        0xa0, 0xe3, 0x7a, 0x21, 0x6d, 0xd5, 0x14, 0xed, 0xd8, 0x90, 0x12, 0xcf, 0xcc, 0x19, 0xd2, 0x06,
        0x51, 0xe0, 0x25, 0x34, 0x66, 0xbc, 0x99, 0x24, 0x56, 0x85, 0x02, 0x5b, 0xf9, 0x1e, 0xcb, 0xd7,
        0x2b, 0x3a, 0xb2, 0x77, 0x9f, 0x87, 0xd6, 0x4e, 0x65, 0x57, 0x69, 0x30, 0xe2, 0x22, 0xf9, 0x49,
        0xf7, 0x26, 0x8c, 0x8d, 0x6e, 0xcc, 0x55, 0x2c, 0x8f, 0xec, 0x69, 0xe2, 0x2a, 0x5f, 0xc0, 0xb6,
        0x3c, 0x5c, 0x51, 0xba, 0x9c, 0x0e, 0xd0, 0xbe, 0x2e, 0x84, 0x31, 0x2d, 0x56, 0x8c, 0x36, 0x8d,
        0x9a, 0x18, 0x22, 0x18, 0xde, 0x7d, 0x30, 0x84, 0x24, 0xf5, 0xe6, 0x85, 0x4a, 0x82, 0x41, 0x48,
        0x2b, 0x85, 0xbd, 0x78, 0x7c, 0x98, 0xe1, 0x42, 0xfd, 0x1b, 0x74, 0x8c, 0xdd, 0xa0, 0x17, 0x02,
        0x09, 0x68, 0xdc, 0xa7, 0x1f, 0x9e, 0x43, 0xcb, 0xdb, 0xc7, 0x20, 0x00, 0x1f, 0x51, 0x7b, 0xe6,
        0xc0, 0x3c, 0xeb, 0x49, 0xe9, 0x27, 0xa9, 0xd4, 0xc6, 0x1f, 0x76, 0xc1, 0x11, 0xdd, 0x06, 0xa3,
        0xc0, 0x5f, 0xea, 0xca, 0x22, 0x71, 0x1a, 0x34, 0x91, 0x43, 0xfc, 0xa2, 0x05, 0x9f, 0x07, 0x09,
        0xf0, 0xe1, 0x6c, 0x99, 0xeb, 0xac, 0x97, 0xa0, 0x93, 0xaa, 0x91, 0x04, 0x50, 0x24, 0xe6, 0x42,
        0xe6, 0x96, 0xe7, 0xb5, 0x2d, 0x20, 0xfe, 0x3f, 0x0a, 0x31, 0xce, 0x5b, 0x18, 0xea, 0x6e, 0x04,
        0xa5, 0xd3, 0x0f, 0xd8, 0x02, 0x6b, 0xe7, 0x95, 0x79, 0x6b, 0xd3, 0x36, 0x87, 0x14, 0x44, 0xa3
};
static const uint8_t kat0_ciphertext[96] = {
        0xde, 0xf6, 0x19, 0x08, 0xa7, 0x0a, 0x30, 0x99, 0xe4, 0x5b, 0x4d, 0x5d, 0x91, 0x95, 0x7a, 0xde,
        0x70, 0xf5, 0x71, 0xd2, 0x10, 0xd5, 0x25, 0xd6, 0x55, 0xdb, 0x72, 0x94, 0x51, 0x5f, 0x91, 0xd9,
        0x77, 0x95, 0xf2, 0x35, 0x36, 0x15, 0xbc, 0x7c, 0xdf, 0x13, 0x50, 0x21, 0x81, 0xe5, 0xbc, 0xc8,
        0xc9, 0xab, 0xfe, 0xf3, 0x18, 0x19, 0xd6, 0x6d, 0xd2, 0x76, 0x03, 0x63, 0x69, 0x4f, 0x78, 0x96,
        0x02, 0x26, 0x4a, 0x3e, 0x24, 0x44, 0x56, 0x81, 0xa0, 0x18, 0x3c, 0xe3, 0x43, 0xa2, 0x26, 0x4f,
        0xdf, 0xf9, 0x6c, 0x82, 0xab, 0x31, 0x8a, 0xe8, 0x88, 0xd1, 0x05, 0xd5, 0x2d, 0x59, 0xbc, 0x1b
};
static const uint8_t kat0_shared_secret[32] = {
        0xb4, 0xf9, 0xff, 0x1e, 0x43, 0x90, 0xe3, 0xbe, 0x0b, 0xbc, 0xeb, 0xff, 0x9a, 0x52, 0x5a, 0xe8,
        0x3b, 0x19, 0x12, 0x11, 0x89, 0x6a, 0xa8, 0x78, 0x6c, 0xe8, 0xbc, 0x51, 0x1c, 0x9f, 0x78, 0xc3
};
// SHA3-256 of the public key (261120 bytes) and of the secret key (6492 bytes)
static const uint8_t kat0_public_key_digest[32] = {
        0x24, 0x04, 0xae, 0x3d, 0xca, 0x68, 0x00, 0xfc, 0xdf, 0xf9, 0xb4, 0x6a, 0xe7, 0xcb, 0x3f, 0x7a,
        0x89, 0x91, 0x5b, 0xb8, 0x3c, 0xb8, 0x80, 0x12, 0x9d, 0x57, 0xa5, 0x70, 0xf4, 0xa3, 0xe9, 0xff
};
static const uint8_t kat0_secret_key_digest[32] = {
        0x8d, 0xc0, 0x9d, 0x86, 0xe9, 0x02, 0x02, 0x96, 0xb0, 0x48, 0x57, 0x1d, 0x46, 0x2e, 0x81, 0x77,
        0xd0, 0xa2, 0x78, 0xa7, 0xfd, 0xe3, 0xa8, 0x02, 0x8e, 0x22, 0xda, 0x20, 0x8b, 0xae, 0xd3, 0xd4
};
// count = 1
static const uint8_t kat1_seed[32] = {
        0xd6, 0x0b, 0x93, 0x49, 0x2a, 0x1d, 0x8c, 0x1c, 0x7b, 0xa6, 0xfc, 0x0b, 0x73, 0x31, 0x37, 0xf3,
        0x40, 0x6c, 0xee, 0x81, 0x10, 0xa9, 0x3f, 0x17, 0x0e, 0x7a, 0x78, 0x65, 0x8a, 0xf3, 0x26, 0xd9
};
static const uint8_t kat1_final_seed[32] = {
        0x73, 0x8e, 0x32, 0xad, 0x8a, 0xe9, 0xe5, 0xe0, 0x96, 0x27, 0x3f, 0x28, 0x8b, 0x20, 0x66, 0x71,
        0x8b, 0x22, 0xb3, 0x29, 0xb6, 0x11, 0x9e, 0x5c, 0xd9, 0x16, 0x47, 0x12, 0x3b, 0x50, 0xa6, 0x57
};
static const uint8_t kat1_random_1[256] = {
        0x00, 0x32, 0x71, 0x53, 0x1c, 0xf2, 0x72, 0x85, 0xb8, 0x72, 0x1e, 0xd5, 0xcb, 0x46, 0x85, 0x30,
        0x43, 0xb3, 0x46, 0xa6, 0x6c, 0xba, 0x6c, 0xf7, 0x65, 0xf1, 0xb0, 0xea, 0xa4, 0x0b, 0xf6, 0x72,
        0x3f, 0x32, 0x79, 0x18, 0xff, 0x97, 0x79, 0x0a, 0xf8, 0x7a, 0xd7, 0xc2, 0xf6, 0x03, 0x03, 0xeb,
        0x0a, 0xdd, 0x8d, 0x36, 0x99, 0x91, 0x46, 0x4f, 0x40, 0x83, 0x42, 0xff, 0xd2, 0x75, 0xd8, 0x17,
        0xbc, 0x62, 0xe0, 0x09, 0x92, 0xee, 0xe6, 0x91, 0x45, 0x45, 0x69, 0x44, 0xc3, 0x1b, 0x60, 0xd6,
        0xab, 0xf6, 0x24, 0xfb, 0x8c, 0x0c, 0x9f, 0xd8, 0x0d, 0x5a, 0xc3, 0xf8, 0x06, 0x6b, 0x67, 0xd9,
        0x20, 0x77, 0x4c, 0x72, 0xe7, 0x4d, 0x33, 0x96, 0xb8, 0x43, 0x53, 0xd4, 0x90, 0xa1, 0x2b, 0x2b,
        0x89, 0x83, 0x57, 0x9c, 0x9a, 0xce, 0xf0, 0x4d, 0xae, 0xfb, 0x35, 0x7c, 0x4e, 0xb5, 0x83, 0x91,
        0x79, 0xca, 0xf2, 0x8b, 0x0d, 0x1c, 0x8f, 0x1a, 0xa5, 0xf1, 0xfd, 0x5e, 0xba, 0xca, 0x04, 0x0f,
        0x1b, 0x01, 0x09, 0xe4, 0x42, 0xa5, 0x61, 0x61, 0xc7, 0x23, 0x7f, 0x64, 0xbb, 0x3e, 0xfd, 0x06,
        0xe1, 0x2d, 0x21, 0xac, 0x19, 0x62, 0x07, 0x90, 0x49, 0xaa, 0xe7, 0x35, 0xcd, 0x19, 0xda, 0x8a,
        0x6a, 0xd1, 0x40, 0x55, 0xb1, 0xe6, 0xcd, 0x5f, 0x5d, 0x35, 0x0c, 0x20, 0x47, 0xf4, 0xb2, 0x55,
        0xbf, 0x25, 0x7a, 0x96, 0x15, 0xfe, 0x21, 0x02, 0x37, 0x33, 0x9f, 0xbd, 0x9b, 0x75, 0x69, 0x64,
        0xee, 0x26, 0x7e, 0xf0, 0xe9, 0x31, 0x2e, 0xb6, 0x21, 0xc8, 0xbb, 0xa6, 0xe3, 0x2b, 0x2d, 0xde,
        0xf7, 0xa4, 0xd7, 0x8a, 0x8e, 0xbe, 0xf9, 0x7c, 0x40, 0xd8, 0x3a, 0xf1, 0x77, 0xc0, 0x51, 0x68,
        0x05, 0xfa, 0x10, 0x7f, 0xc5, 0xd1, 0xec, 0x5c, 0x5b, 0x64, 0x4c, 0xa3, 0xc4, 0x89, 0x9b, 0xef
};
static const uint8_t kat1_random_2[256] = {
        0x31, 0x0b, 0xe9, 0x92, 0x29, 0xe1, 0xca, 0x87, 0x4c, 0x67, 0xbd, 0x3e, 0x30, 0x5b, 0xc9, 0x2e,
        0x9b, 0x37, 0xdf, 0x8e, 0xbf, 0x6a, 0xd4, 0xd0, 0xd2, 0xb1, 0x43, 0xef, 0xd1, 0xc3, 0xb2, 0xd3,
        0x47, 0x97, 0xe1, 0x1f, 0xa8, 0x6b, 0x52, 0xb4, 0x6e, 0xd7, 0x60, 0x4f, 0xf4, 0x14, 0xf3, 0xde,
        0x0a, 0x1a, 0xce, 0x5c, 0xcc, 0x98, 0x2c, 0x8b, 0x6e, 0x23, 0x45, 0xfb, 0xfe, 0xb0, 0xaf, 0x66,
        0x75, 0xf0, 0x87, 0x75, 0x0d, 0x58, 0x2b, 0xf4, 0x75, 0x73, 0x0f, 0x8c, 0x4b, 0x40, 0x15, 0xf6,
        0x9b, 0xf2, 0xb5, 0xee, 0xdc, 0xdc, 0xa7, 0x9f, 0xcd, 0x56, 0x58, 0x8d, 0x82, 0x76, 0x05, 0x6a,
        0x69, 0x43, 0x33, 0x61, 0xa8, 0x28, 0x45, 0xdd, 0x3c, 0x46, 0x34, 0xd7, 0xaa, 0x6b, 0x16, 0x13,
        0xe8, 0x77, 0x2f, 0xd5, 0x05, 0xa6, 0x65, 0xd7, 0x69, 0x16, 0xb4, 0xec, 0x15, 0x61, 0x3c, 0x93,
        0xfa, 0x96, 0x4e, 0xd3, 0x67, 0x53, 0x7d, 0x4b, 0xf0, 0xf9, 0xa7, 0x3c, 0xa0, 0x89, 0x1c, 0x2c,
        0x9f, 0x10, 0x0a, 0xf6, 0xd8, 0x57, 0xf1, 0x67, 0x14, 0x6b, 0xda, 0xce, 0x43, 0xd8, 0x49, 0xc8,
        0xa8, 0xad, 0x72, 0x21, 0xcb, 0xfd, 0x2e, 0xbc, 0x0d, 0x0b, 0xe8, 0xb6, 0x83, 0x35, 0x6d, 0x7d,
        0x67, 0x2e, 0x77, 0xca, 0x30, 0xf1, 0xe9, 0x2f, 0x4a, 0x87, 0xfa, 0x17, 0x0f, 0x9b, 0x1e, 0xa6,
        0x87, 0x31, 0x2f, 0x27, 0xca, 0xbd, 0x68, 0x6d, 0x13, 0xfc, 0x8c, 0xa7, 0xd5, 0xdb, 0xc4, 0x9d,
        0x5f, 0x17, 0x32, 0xc3, 0xd8, 0x69, 0xb4, 0x36, 0xb4, 0x8a, 0xec, 0x7e, 0xb0, 0x8d, 0xce, 0xa5,
        0xf5, 0xd3, 0xbb, 0xbc, 0x7e, 0x01, 0x2c, 0x70, 0xee, 0xb5, 0x94, 0x94, 0x84, 0x43, 0x8b, 0xa0,
        0x80, 0x32, 0xc9, 0xff, 0x4a, 0x6b, 0x1d, 0x7d, 0xb9, 0xeb, 0x06, 0xcc, 0x94, 0x43, 0xec, 0x10
};
static const uint8_t kat1_ciphertext[96] = {
        0xa5, 0x13, 0x7a, 0x52, 0xd7, 0x9e, 0x86, 0xcd, 0x99, 0x7f, 0xef, 0x78, 0x04, 0x4b, 0xbe, 0xb2,
        0x1d, 0xa5, 0x7e, 0x32, 0xff, 0xb0, 0x22, 0x03, 0x54, 0x97, 0x57, 0xfd, 0x7d, 0x05, 0x6f, 0xa8,
        0xc6, 0x6c, 0xf8, 0xe7, 0xd3, 0x11, 0xf3, 0x4c, 0x67, 0xaf, 0xde, 0x7d, 0xb9, 0xa4, 0x13, 0x85,
        0xd6, 0xcc, 0xff, 0x73, 0x42, 0xa7, 0x72, 0xbf, 0xcf, 0xa0, 0xf2, 0x92, 0x1e, 0x91, 0x3c, 0x8f,
        0x1a, 0x5a, 0xf5, 0xc1, 0x0e, 0xc3, 0x3a, 0x21, 0x44, 0x93, 0x8b, 0x5e, 0xc9, 0x86, 0x3b, 0x2b,
        0x82, 0x19, 0xd9, 0x87, 0x63, 0xfc, 0x17, 0x78, 0xb7, 0x33, 0xe6, 0xb2, 0xf5, 0x77, 0xac, 0x0e
};
static const uint8_t kat1_shared_secret[32] = {
        0x6a, 0x66, 0x94, 0x84, 0x6b, 0xbe, 0xc8, 0x63, 0x23, 0xd4, 0x9a, 0x3a, 0x44, 0xda, 0xec, 0xf3,
        0x38, 0x89, 0xbc, 0x70, 0x5a, 0x18, 0x90, 0x97, 0x38, 0x31, 0xa1, 0x73, 0x8b, 0xf3, 0xcf, 0xf4
};
// SHA3-256 of the public key (261120 bytes) and of the secret key (6492 bytes)
static const uint8_t kat1_public_key_digest[32] = {
        0xf3, 0x11, 0xef, 0x08, 0xed, 0x5c, 0x9a, 0xdf, 0xd5, 0x61, 0x20, 0xa7, 0xf2, 0x3e, 0x01, 0x2a,
        0x0f, 0xf0, 0xcf, 0x19, 0x7f, 0x60, 0x14, 0x2a, 0xfb, 0x7c, 0xae, 0x13, 0x10, 0x0d, 0x88, 0x1e
};
static const uint8_t kat1_secret_key_digest[32] = {
        0x56, 0xb1, 0x3a, 0x72, 0xfb, 0x43, 0x80, 0xd6, 0xef, 0x19, 0x92, 0x60, 0x8c, 0x02, 0x91, 0x9f,
        0xff, 0x62, 0x44, 0x85, 0x95, 0x8a, 0x9d, 0x6d, 0x62, 0xcc, 0x24, 0xd0, 0x52, 0x3a, 0x50, 0xc0
};
// count = 0, first line of kat_kem.int: "encrypt e: positions ..."
static const uint16_t kat0_error_positions[64] = {
        0, 81, 92, 105, 216, 378, 389, 468, 504, 586, 617, 738, 928, 1030, 1061, 1070,
        1072, 1177, 1294, 1316, 1366, 1389, 1510, 1670, 1721, 1728, 1746, 1783, 1888, 1893, 1951, 1970,
        1995, 2003, 2053, 2068, 2082, 2113, 2202, 2363, 2418, 2508, 2541, 2553, 2603, 2641, 2704, 2731,
        2818, 2951, 2974, 3091, 3132, 3157, 3158, 3174, 3182, 3215, 3330, 3348, 3377, 3382, 3392, 3468
};

typedef struct {
    const uint8_t *seed;
    const uint8_t *final_seed;
    const uint8_t *public_key_digest;
    const uint8_t *secret_key_digest;
    // random bytes of the attempts of FixedWeight: all are rejected, except the last one
    const uint8_t *random[2];
    uint8_t attempts;
    const uint8_t *ciphertext;
    const uint8_t *shared_secret;
} kat_t;

#define KAT_COUNT 2u

static const kat_t kat[KAT_COUNT] = {
        {kat0_seed, kat0_final_seed, kat0_public_key_digest, kat0_secret_key_digest,
                {kat0_random_1, NULL}, 1, kat0_ciphertext, kat0_shared_secret},
        {kat1_seed, kat1_final_seed, kat1_public_key_digest, kat1_secret_key_digest,
                {kat1_random_1, kat1_random_2}, 2, kat1_ciphertext, kat1_shared_secret},
};

// the key pairs of the known-answer tests are generated once, and used by several tests
static uint8_t kat_public_key[KAT_COUNT][CLASSIC_MCELIECE_PUBLIC_KEY_BYTE_SIZE];
static uint8_t kat_secret_key[KAT_COUNT][CLASSIC_MCELIECE_SECRET_KEY_BYTE_SIZE];
static uint8_t kat_key_pair_is_generated[KAT_COUNT] = {0, 0};

static void generate_kat_key_pair(uint8_t index) {
    if (!kat_key_pair_is_generated[index]) {
        classic_mceliece_keygen(kat_public_key[index], kat_secret_key[index], kat[index].seed);
        kat_key_pair_is_generated[index] = 1;
    }
}

static void random_bytes_not_secure(uint8_t *bytes, size_t len) {
    for (size_t i = 0; i < len; ++i)
        bytes[i] = (uint8_t) rand();
}

// encapsulation with rand(): new random bytes until FixedWeight accepts them
static void encapsulate_not_secure(uint8_t *ciphertext, uint8_t *shared_secret, const uint8_t *public_key) {
    uint8_t random_bytes[CLASSIC_MCELIECE_FIXED_WEIGHT_RANDOM_BYTE_SIZE];

    do {
        random_bytes_not_secure(random_bytes, sizeof(random_bytes));
    } while (classic_mceliece_encapsulate(ciphertext, shared_secret, public_key, random_bytes) == FAILURE);
}

static uint16_t vector_weight(const uint8_t *vector, uint16_t byte_size) {
    uint16_t weight = 0;

    for (uint16_t i = 0; i < 8 * byte_size; ++i)
        weight += (vector[i / 8] >> (i % 8)) & 0x1u;
    return weight;
}

// Field arithmetic

// pair: the masked multiplication against the one with branches, on all the 2^24 pairs of field elements
int8_t test_classic_mceliece_gf_multiply() {
    for (uint16_t a = 0; a < Q; ++a) {
        for (uint16_t b = 0; b < Q; ++b) {
            if (classic_mceliece_gf_multiply(a, b) != classic_mceliece_gf_multiply_not_constant_time(a, b)) {
                printf("\na = %d, b = %d\n", a, b);
                return TEST_FAILURE;
            }
        }
    }
    return TEST_SUCCESS;
}

// all the field elements
int8_t test_classic_mceliece_gf_square() {
    for (uint16_t a = 0; a < Q; ++a) {
        if (classic_mceliece_gf_square(a) != classic_mceliece_gf_multiply_not_constant_time(a, a)) {
            printf("\na = %d\n", a);
            return TEST_FAILURE;
        }
    }
    return TEST_SUCCESS;
}

// all the field elements: a * a^(-1) = 1, and the inverse of 0 is 0;
// pair: the fixed chain of squarings and multiplications against the extended Euclidean algorithm
int8_t test_classic_mceliece_gf_inverse() {
    if (classic_mceliece_gf_inverse(0) != 0)
        return TEST_FAILURE;
    for (uint16_t a = 0; a < Q; ++a) {
        if (classic_mceliece_gf_inverse(a) != classic_mceliece_gf_inverse_not_constant_time(a)) {
            printf("\na = %d\n", a);
            return TEST_FAILURE;
        }
    }
    for (uint16_t a = 1; a < Q; ++a) {
        if (classic_mceliece_gf_multiply_not_constant_time(a, classic_mceliece_gf_inverse(a)) != 1) {
            printf("\na = %d\n", a);
            return TEST_FAILURE;
        }
    }
    return TEST_SUCCESS;
}

static void random_extension_element_not_secure(classic_mceliece_gf_t a[T]) {
    for (uint16_t i = 0; i < T; ++i)
        a[i] = (classic_mceliece_gf_t) (rand() & CLASSIC_MCELIECE_FIELD_MASK);
}

// GF(2^12)[y] / (y^64 + y^3 + y + z): multiplication by 1 and by y, commutativity, associativity, distributivity
int8_t test_classic_mceliece_extension_multiply() {
    classic_mceliece_gf_t a[T], b[T], c[T], ab[T], ba[T], x[T], w[T], one[T] = {1}, y[T] = {0, 1};

    for (uint16_t i = 0; i < 20; ++i) {
        random_extension_element_not_secure(a);
        random_extension_element_not_secure(b);
        random_extension_element_not_secure(c);

        classic_mceliece_extension_multiply(x, a, one);
        if (memcmp(x, a, sizeof(x)) != 0)
            return TEST_FAILURE;
        // a * y: the coefficients are shifted, and a[63] y^64 = a[63] (y^3 + y + z)
        classic_mceliece_extension_multiply(x, a, y);
        w[0] = 0;
        for (uint16_t j = 1; j < T; ++j)
            w[j] = a[j - 1];
        w[0] ^= classic_mceliece_gf_multiply_not_constant_time(a[T - 1], 2);
        w[1] ^= a[T - 1];
        w[3] ^= a[T - 1];
        if (memcmp(x, w, sizeof(x)) != 0)
            return TEST_FAILURE;

        classic_mceliece_extension_multiply(ab, a, b);
        classic_mceliece_extension_multiply(ba, b, a);
        if (memcmp(ab, ba, sizeof(ab)) != 0)
            return TEST_FAILURE;
        // (a * b) * c = a * (b * c), computed in place
        classic_mceliece_extension_multiply(x, ab, c);
        classic_mceliece_extension_multiply(w, b, c);
        classic_mceliece_extension_multiply(w, a, w);
        if (memcmp(x, w, sizeof(x)) != 0)
            return TEST_FAILURE;
        // (a + b) * c = a * c + b * c
        for (uint16_t j = 0; j < T; ++j)
            x[j] = a[j] ^ b[j];
        classic_mceliece_extension_multiply(x, x, c);
        classic_mceliece_extension_multiply(w, a, c);
        classic_mceliece_extension_multiply(ba, b, c);
        for (uint16_t j = 0; j < T; ++j)
            if (x[j] != (w[j] ^ ba[j]))
                return TEST_FAILURE;
    }
    return TEST_SUCCESS;
}

// Sorting and permutations

static int compare_uint64_t(const void *a, const void *b) {
    const uint64_t x = *(const uint64_t *) a, y = *(const uint64_t *) b;

    return (x > y) - (x < y);
}

// pair: the sorting network against the insertion sort, and both against qsort, for all the lengths up to 200 and for some larger ones, with repeated values
int8_t test_classic_mceliece_sort() {
    static uint64_t values[Q], expected[Q], insertion[Q];
    const uint16_t large_lengths[5] = {255, 1000, 2048, 3488, 4096};

    for (uint16_t k = 0; k < 205; ++k) {
        const uint16_t len = (uint16_t) (k <= 200 ? k : large_lengths[k - 201]);
        for (uint16_t i = 0; i < len; ++i) {
            values[i] = ((uint64_t) rand() << 40u) ^ ((uint64_t) rand() << 20u) ^ (uint64_t) rand();
            // some small values, to get equal elements, and some large ones, to use the most significant bit
            if (i % 3 == 0)
                values[i] &= 0xFu;
            if (i % 5 == 0)
                values[i] |= 0x8000000000000000ull;
            expected[i] = values[i];
            // some inputs which are already sorted, or sorted in decreasing order
            if (k % 7 == 5)
                expected[i] = values[i] = i;
            if (k % 7 == 6)
                expected[i] = values[i] = (uint64_t) (len - i);
            insertion[i] = values[i];
        }
        classic_mceliece_sort(values, len);
        classic_mceliece_sort_not_constant_time(insertion, len);
        qsort(expected, len, sizeof(uint64_t), compare_uint64_t);
        if (len > 0 && (memcmp(values, expected, len * sizeof(uint64_t)) != 0
                        || memcmp(insertion, expected, len * sizeof(uint64_t)) != 0)) {
            printf("\nlen = %d\n", len);
            return TEST_FAILURE;
        }
    }
    return TEST_SUCCESS;
}

static uint16_t bit_reverse_reference(uint16_t a) {
    uint16_t r = 0;

    for (uint8_t i = 0; i < M; ++i)
        if ((a >> i) & 0x1u)
            r |= (uint16_t) (1u << (M - 1u - i));
    return r;
}

// the Benes network, with the control bits of pi, maps the array (0, 1, ..., 4095) to pi,
// and the array of the bit reversals to the support
static int8_t check_control_bits(const uint16_t pi[Q]) {
    static uint8_t control_bits[CLASSIC_MCELIECE_CONTROL_BITS_BYTE_SIZE];
    uint16_t values[Q];
    classic_mceliece_gf_t alpha[N];

    classic_mceliece_control_bits(control_bits, pi);
    for (uint16_t i = 0; i < Q; ++i)
        values[i] = i;
    classic_mceliece_apply_control_bits(values, control_bits);
    if (memcmp(values, pi, sizeof(values)) != 0)
        return TEST_FAILURE;
    classic_mceliece_support(alpha, control_bits);
    for (uint16_t i = 0; i < N; ++i)
        if (alpha[i] != bit_reverse_reference(pi[i]))
            return TEST_FAILURE;
    return TEST_SUCCESS;
}

int8_t test_classic_mceliece_control_bits() {
    uint16_t pi[Q], j, tmp;

    // identity, reversal, rotation
    for (uint16_t i = 0; i < Q; ++i)
        pi[i] = i;
    if (check_control_bits(pi) != TEST_SUCCESS)
        return TEST_FAILURE;
    for (uint16_t i = 0; i < Q; ++i)
        pi[i] = (uint16_t) (Q - 1 - i);
    if (check_control_bits(pi) != TEST_SUCCESS)
        return TEST_FAILURE;
    for (uint16_t i = 0; i < Q; ++i)
        pi[i] = (uint16_t) ((i + 1) % Q);
    if (check_control_bits(pi) != TEST_SUCCESS)
        return TEST_FAILURE;
    // random permutations (Fisher-Yates shuffle)
    for (uint16_t k = 0; k < 5; ++k) {
        for (uint16_t i = Q - 1; i > 0; --i) {
            j = (uint16_t) (rand() % (i + 1));
            tmp = pi[i];
            pi[i] = pi[j];
            pi[j] = tmp;
        }
        if (check_control_bits(pi) != TEST_SUCCESS)
            return TEST_FAILURE;
    }
    return TEST_SUCCESS;
}

// Parts of the key generation

// pi sorts the random integers, and equal integers are detected
int8_t test_classic_mceliece_field_ordering() {
    static uint8_t random_bytes[CLASSIC_MCELIECE_FIELD_ORDERING_RANDOM_BYTE_SIZE];
    uint16_t pi[Q];
    uint8_t seen[Q];
    uint32_t a, previous = 0;

    random_bytes_not_secure(random_bytes, sizeof(random_bytes));
    // make the integers distinct, whatever rand() gives: 12 of their bits are the bit reversal of their index
    for (uint16_t i = 0; i < Q; ++i) {
        random_bytes[4 * i + 1] = (uint8_t) (bit_reverse_reference(i) & 0xFFu);
        random_bytes[4 * i + 2] = (uint8_t) ((random_bytes[4 * i + 2] & 0xF0u) | (bit_reverse_reference(i) >> 8u));
    }
    if (classic_mceliece_field_ordering(pi, random_bytes) != SUCCESS)
        return TEST_FAILURE;
    memset(seen, 0, sizeof(seen));
    for (uint16_t i = 0; i < Q; ++i) {
        if (pi[i] >= Q || seen[pi[i]])
            return TEST_FAILURE;
        seen[pi[i]] = 1;
        a = (uint32_t) random_bytes[4 * pi[i]] | ((uint32_t) random_bytes[4 * pi[i] + 1] << 8u)
            | ((uint32_t) random_bytes[4 * pi[i] + 2] << 16u) | ((uint32_t) random_bytes[4 * pi[i] + 3] << 24u);
        if (i > 0 && a <= previous)
            return TEST_FAILURE;
        previous = a;
    }
    // two equal integers, far from each other
    memcpy(random_bytes + 4 * 3000, random_bytes + 4 * 17, 4);
    if (classic_mceliece_field_ordering(pi, random_bytes) != FAILURE)
        return TEST_FAILURE;
    return TEST_SUCCESS;
}

// g is monic of degree t and g(beta) = 0 in GF(2^12)[y] / (y^64 + y^3 + y + z);
// FAILURE when beta is in a subfield (its minimal polynomial has a smaller degree)
int8_t test_classic_mceliece_irreducible() {
    uint8_t random_bytes[CLASSIC_MCELIECE_IRREDUCIBLE_RANDOM_BYTE_SIZE];
    classic_mceliece_gf_t g[T], beta[T], value[T];
    uint8_t successes = 0;

    for (uint16_t k = 0; k < 10; ++k) {
        random_bytes_not_secure(random_bytes, sizeof(random_bytes));
        if (classic_mceliece_irreducible(g, random_bytes) != SUCCESS)
            continue;
        successes++;
        for (uint16_t i = 0; i < T; ++i)
            beta[i] = (classic_mceliece_gf_t) ((random_bytes[2 * i] | (random_bytes[2 * i + 1] << 8u)) & CLASSIC_MCELIECE_FIELD_MASK);
        // Horner's rule: value = (...((beta + g[63]) * beta + g[62]) * beta + ...) + g[0]
        memcpy(value, beta, sizeof(value));
        value[0] ^= g[T - 1];
        for (uint16_t i = T - 1; i > 0; --i) {
            classic_mceliece_extension_multiply(value, value, beta);
            value[0] ^= g[i - 1];
        }
        for (uint16_t i = 0; i < T; ++i)
            if (value[i] != 0)
                return TEST_FAILURE;
    }
    // a random beta is in a strict subfield of GF(2^768) with a negligible probability
    if (successes != 10)
        return TEST_FAILURE;

    // beta = 0, and beta = a constant of GF(2^12): minimal polynomial of degree 1
    memset(random_bytes, 0, sizeof(random_bytes));
    if (classic_mceliece_irreducible(g, random_bytes) != FAILURE)
        return TEST_FAILURE;
    random_bytes[0] = 0x37;
    random_bytes[1] = 0x0A;
    if (classic_mceliece_irreducible(g, random_bytes) != FAILURE)
        return TEST_FAILURE;
    return TEST_SUCCESS;
}

// MatGen fails when the first columns of the parity check matrix are not invertible:
// here two elements of the "support" are equal, so that two of these columns are equal
int8_t test_classic_mceliece_matrix_generation_failure() {
    static uint8_t public_key[CLASSIC_MCELIECE_PUBLIC_KEY_BYTE_SIZE];
    uint8_t random_bytes[CLASSIC_MCELIECE_IRREDUCIBLE_RANDOM_BYTE_SIZE];
    classic_mceliece_gf_t g[T];
    uint16_t pi[Q];

    do {
        random_bytes_not_secure(random_bytes, sizeof(random_bytes));
    } while (classic_mceliece_irreducible(g, random_bytes) != SUCCESS);
    for (uint16_t i = 0; i < Q; ++i)
        pi[i] = i;
    pi[5] = pi[700];
    if (classic_mceliece_matrix_generation(public_key, g, pi) != FAILURE)
        return TEST_FAILURE;
    return TEST_SUCCESS;
}

// Parts of the encapsulation and of the decapsulation

// pair: the version with masks against the version of the specification, with branches and secret indices
int8_t test_classic_mceliece_fixed_weight() {
    uint8_t random_bytes[CLASSIC_MCELIECE_FIXED_WEIGHT_RANDOM_BYTE_SIZE];
    uint8_t e[CLASSIC_MCELIECE_ERROR_BYTE_SIZE], expected[CLASSIC_MCELIECE_ERROR_BYTE_SIZE];
    uint16_t accepted = 0, rejected = 0;
    uint8_t status;

    // random bytes: about one attempt out of two is accepted
    for (uint16_t k = 0; k < 300; ++k) {
        random_bytes_not_secure(random_bytes, sizeof(random_bytes));
        status = classic_mceliece_fixed_weight(e, random_bytes);
        if (status != classic_mceliece_fixed_weight_not_constant_time(expected, random_bytes))
            return TEST_FAILURE;
        if (status == SUCCESS) {
            accepted++;
            if (memcmp(e, expected, sizeof(e)) != 0 || vector_weight(e, sizeof(e)) != T)
                return TEST_FAILURE;
        } else {
            rejected++;
            if (vector_weight(e, sizeof(e)) != 0 || vector_weight(expected, sizeof(expected)) != 0)
                return TEST_FAILURE;
        }
    }
    if (accepted == 0 || rejected == 0)
        return TEST_FAILURE;

    // the positions 0, 1, ..., 63, and the four upper bits of each integer are ignored
    for (uint16_t i = 0; i < 2 * T; ++i) {
        random_bytes[2 * i] = (uint8_t) i;
        random_bytes[2 * i + 1] = 0xF0;
    }
    if (classic_mceliece_fixed_weight(e, random_bytes) != SUCCESS
        || classic_mceliece_fixed_weight_not_constant_time(expected, random_bytes) != SUCCESS || memcmp(e, expected, sizeof(e)) != 0
        || vector_weight(e, 8) != T)
        return TEST_FAILURE;
    // the positions 0 and 63 are equal
    random_bytes[2 * 63] = 0;
    if (classic_mceliece_fixed_weight(e, random_bytes) != FAILURE
        || classic_mceliece_fixed_weight_not_constant_time(expected, random_bytes) != FAILURE || memcmp(e, expected, sizeof(e)) != 0
       )
        return TEST_FAILURE;
    // ... but an equality with a position which is not used is not a failure
    random_bytes[2 * 63] = 63;
    random_bytes[2 * 64] = 0;
    if (classic_mceliece_fixed_weight(e, random_bytes) != SUCCESS
        || classic_mceliece_fixed_weight_not_constant_time(expected, random_bytes) != SUCCESS || memcmp(e, expected, sizeof(e)) != 0
       )
        return TEST_FAILURE;
    // only 63 integers are smaller than n = 3488 = 0xDA0, then exactly 64, the last one being n - 1
    for (uint16_t i = 63; i < 2 * T; ++i) {
        random_bytes[2 * i] = 0xA0;
        random_bytes[2 * i + 1] = 0x0D;
    }
    if (classic_mceliece_fixed_weight(e, random_bytes) != FAILURE
        || classic_mceliece_fixed_weight_not_constant_time(expected, random_bytes) != FAILURE || memcmp(e, expected, sizeof(e)) != 0
       )
        return TEST_FAILURE;
    random_bytes[2 * 127] = 0x9F;
    if (classic_mceliece_fixed_weight(e, random_bytes) != SUCCESS
        || classic_mceliece_fixed_weight_not_constant_time(expected, random_bytes) != SUCCESS || memcmp(e, expected, sizeof(e)) != 0
        || (e[N / 8 - 1] >> 7u) != 1)
        return TEST_FAILURE;
    return TEST_SUCCESS;
}

// a sequence defined by a linear recurrence of length L <= t:
// the algorithm finds a connection polynomial of degree at most L which generates the sequence
int8_t test_classic_mceliece_berlekamp_massey() {
    classic_mceliece_gf_t c[T + 1], s[2 * T], locator[T + 1];
    const uint16_t lengths[4] = {1, 7, 40, T};

    for (uint16_t k = 0; k < 4; ++k) {
        const uint16_t L = lengths[k];
        // s[i] = c[1] s[i-1] + ... + c[L] s[i-L], with c[L] != 0 and random initial values
        memset(c, 0, sizeof(c));
        c[0] = 1;
        for (uint16_t i = 1; i <= L; ++i)
            c[i] = (classic_mceliece_gf_t) (rand() & CLASSIC_MCELIECE_FIELD_MASK);
        c[L] |= 1;
        for (uint16_t i = 0; i < L; ++i)
            s[i] = (classic_mceliece_gf_t) (rand() & CLASSIC_MCELIECE_FIELD_MASK);
        // a nonzero value among the first ones: the sequence is not zero
        s[L - 1] |= 1;
        for (uint16_t i = L; i < 2 * T; ++i) {
            s[i] = 0;
            for (uint16_t j = 1; j <= L; ++j)
                s[i] ^= classic_mceliece_gf_multiply_not_constant_time(c[j], s[i - j]);
        }
        classic_mceliece_berlekamp_massey(locator, s);
        // the connection polynomial found by the algorithm generates the whole sequence
        if (locator[T] != 1)
            return TEST_FAILURE;
        for (uint16_t i = T; i < 2 * T; ++i) {
            classic_mceliece_gf_t sum = 0;
            for (uint16_t j = 0; j <= T; ++j)
                sum ^= classic_mceliece_gf_multiply_not_constant_time(locator[T - j], s[i - j]);
            if (sum != 0)
                return TEST_FAILURE;
        }
        // its degree is at most L
        for (uint16_t j = L + 1; j <= T; ++j)
            if (locator[T - j] != 0)
                return TEST_FAILURE;
    }
    return TEST_SUCCESS;
}

// Known-answer tests

// SeededKeyGen: the seed drawn by the KAT generator gives the official public key and secret key
int8_t test_classic_mceliece_kat_keygen() {
    uint8_t digest[32];

    for (uint8_t k = 0; k < KAT_COUNT; ++k) {
        generate_kat_key_pair(k);
        // the first seed was rejected: the secret key starts with the seed of the attempt which succeeded
        if (memcmp(kat_secret_key[k], kat[k].final_seed, CLASSIC_MCELIECE_SEED_BYTE_SIZE) != 0) {
            printf("\nvector %d: wrong seed in the secret key\n", k);
            return TEST_FAILURE;
        }
        sha3_256(digest, kat_public_key[k], CLASSIC_MCELIECE_PUBLIC_KEY_BYTE_SIZE);
        if (memcmp(digest, kat[k].public_key_digest, 32) != 0) {
            printf("\nvector %d: wrong public key\n", k);
            return TEST_FAILURE;
        }
        sha3_256(digest, kat_secret_key[k], CLASSIC_MCELIECE_SECRET_KEY_BYTE_SIZE);
        if (memcmp(digest, kat[k].secret_key_digest, 32) != 0) {
            printf("\nvector %d: wrong secret key\n", k);
            return TEST_FAILURE;
        }
    }
    return TEST_SUCCESS;
}

// the key generation from the seed stored in the official secret key gives the same key pair, at the first attempt
int8_t test_classic_mceliece_kat_keygen_from_final_seed() {
    static uint8_t public_key[CLASSIC_MCELIECE_PUBLIC_KEY_BYTE_SIZE];
    uint8_t secret_key[CLASSIC_MCELIECE_SECRET_KEY_BYTE_SIZE];

    generate_kat_key_pair(0);
    classic_mceliece_keygen(public_key, secret_key, kat[0].final_seed);
    if (memcmp(public_key, kat_public_key[0], sizeof(public_key)) != 0
        || memcmp(secret_key, kat_secret_key[0], sizeof(secret_key)) != 0)
        return TEST_FAILURE;
    return TEST_SUCCESS;
}

// Encap: the random bytes drawn by the KAT generator give the official ciphertext and shared secret.
// In the second vector, the first 256 random bytes are rejected by FixedWeight.
int8_t test_classic_mceliece_kat_encapsulate() {
    uint8_t ciphertext[CLASSIC_MCELIECE_CIPHERTEXT_BYTE_SIZE], shared_secret[CLASSIC_MCELIECE_SHARED_SECRET_BYTE_SIZE];

    for (uint8_t k = 0; k < KAT_COUNT; ++k) {
        generate_kat_key_pair(k);
        for (uint8_t i = 0; i + 1 < kat[k].attempts; ++i) {
            if (classic_mceliece_encapsulate(ciphertext, shared_secret, kat_public_key[k], kat[k].random[i]) != FAILURE) {
                printf("\nvector %d: attempt %d is not rejected\n", k, i);
                return TEST_FAILURE;
            }
        }
        if (classic_mceliece_encapsulate(ciphertext, shared_secret, kat_public_key[k], kat[k].random[kat[k].attempts - 1]) != SUCCESS
            || memcmp(ciphertext, kat[k].ciphertext, sizeof(ciphertext)) != 0
            || memcmp(shared_secret, kat[k].shared_secret, sizeof(shared_secret)) != 0) {
            printf("\nvector %d: wrong ciphertext or shared secret\n", k);
            return TEST_FAILURE;
        }
    }
    return TEST_SUCCESS;
}

// Decap: the official ciphertext gives the official shared secret
int8_t test_classic_mceliece_kat_decapsulate() {
    uint8_t shared_secret[CLASSIC_MCELIECE_SHARED_SECRET_BYTE_SIZE];

    for (uint8_t k = 0; k < KAT_COUNT; ++k) {
        generate_kat_key_pair(k);
        classic_mceliece_decapsulate(shared_secret, kat[k].ciphertext, kat_secret_key[k]);
        if (memcmp(shared_secret, kat[k].shared_secret, sizeof(shared_secret)) != 0) {
            printf("\nvector %d: wrong shared secret\n", k);
            return TEST_FAILURE;
        }
    }
    return TEST_SUCCESS;
}

// FixedWeight, Encode and Decode on the first vector: the error vector is the one printed in kat_kem.int
int8_t test_classic_mceliece_kat_error_vector() {
    uint8_t expected[CLASSIC_MCELIECE_ERROR_BYTE_SIZE] = {0}, e[CLASSIC_MCELIECE_ERROR_BYTE_SIZE];
    uint8_t syndrome[CLASSIC_MCELIECE_CIPHERTEXT_BYTE_SIZE];
    const uint8_t *secret_key = kat_secret_key[0];

    generate_kat_key_pair(0);
    for (uint16_t i = 0; i < T; ++i)
        expected[kat0_error_positions[i] / 8] |= (uint8_t) (1u << (kat0_error_positions[i] % 8));

    if (classic_mceliece_fixed_weight(e, kat0_random_1) != SUCCESS || memcmp(e, expected, sizeof(e)) != 0)
        return TEST_FAILURE;
    classic_mceliece_encode(syndrome, expected, kat_public_key[0]);
    if (memcmp(syndrome, kat0_ciphertext, sizeof(syndrome)) != 0)
        return TEST_FAILURE;
    memset(e, 0, sizeof(e));
    if (classic_mceliece_decode(e, kat0_ciphertext, secret_key + CLASSIC_MCELIECE_SECRET_KEY_GOPPA_OFFSET,
                                secret_key + CLASSIC_MCELIECE_SECRET_KEY_CONTROL_BITS_OFFSET) != 1
        || memcmp(e, expected, sizeof(e)) != 0)
        return TEST_FAILURE;
    return TEST_SUCCESS;
}

// Self-consistency tests

// key generation from a seed given by rand(), then encapsulations and decapsulations
int8_t test_classic_mceliece_round_trip() {
    static uint8_t public_key[CLASSIC_MCELIECE_PUBLIC_KEY_BYTE_SIZE];
    uint8_t secret_key[CLASSIC_MCELIECE_SECRET_KEY_BYTE_SIZE];
    uint8_t seed[CLASSIC_MCELIECE_SEED_BYTE_SIZE];
    uint8_t ciphertext[CLASSIC_MCELIECE_CIPHERTEXT_BYTE_SIZE];
    uint8_t shared_secret[CLASSIC_MCELIECE_SHARED_SECRET_BYTE_SIZE], decapsulated[CLASSIC_MCELIECE_SHARED_SECRET_BYTE_SIZE];

    random_bytes_not_secure(seed, sizeof(seed));
    classic_mceliece_keygen(public_key, secret_key, seed);
    for (uint16_t i = 0; i < 10; ++i) {
        encapsulate_not_secure(ciphertext, shared_secret, public_key);
        classic_mceliece_decapsulate(decapsulated, ciphertext, secret_key);
        if (memcmp(shared_secret, decapsulated, sizeof(shared_secret)) != 0)
            return TEST_FAILURE;
    }
    return TEST_SUCCESS;
}

// Decode finds every error vector of weight t, and rejects the syndromes of vectors of weight t - 1 and t + 1
int8_t test_classic_mceliece_decode() {
    uint8_t random_bytes[CLASSIC_MCELIECE_FIXED_WEIGHT_RANDOM_BYTE_SIZE];
    uint8_t e[CLASSIC_MCELIECE_ERROR_BYTE_SIZE], decoded[CLASSIC_MCELIECE_ERROR_BYTE_SIZE];
    uint8_t syndrome[CLASSIC_MCELIECE_CIPHERTEXT_BYTE_SIZE];
    const uint8_t *g = kat_secret_key[0] + CLASSIC_MCELIECE_SECRET_KEY_GOPPA_OFFSET;
    const uint8_t *control_bits = kat_secret_key[0] + CLASSIC_MCELIECE_SECRET_KEY_CONTROL_BITS_OFFSET;
    uint16_t position;

    generate_kat_key_pair(0);
    for (uint16_t k = 0; k < 5; ++k) {
        do {
            random_bytes_not_secure(random_bytes, sizeof(random_bytes));
        } while (classic_mceliece_fixed_weight(e, random_bytes) == FAILURE);
        classic_mceliece_encode(syndrome, e, kat_public_key[0]);
        if (classic_mceliece_decode(decoded, syndrome, g, control_bits) != 1 || memcmp(decoded, e, sizeof(e)) != 0)
            return TEST_FAILURE;

        // remove one error: weight t - 1
        position = 0;
        while (!((e[position / 8] >> (position % 8)) & 0x1u))
            position++;
        e[position / 8] ^= (uint8_t) (1u << (position % 8));
        classic_mceliece_encode(syndrome, e, kat_public_key[0]);
        if (classic_mceliece_decode(decoded, syndrome, g, control_bits) != 0)
            return TEST_FAILURE;

        // put it back and add another one: weight t + 1
        e[position / 8] ^= (uint8_t) (1u << (position % 8));
        position = 0;
        while ((e[position / 8] >> (position % 8)) & 0x1u)
            position++;
        e[position / 8] ^= (uint8_t) (1u << (position % 8));
        classic_mceliece_encode(syndrome, e, kat_public_key[0]);
        if (classic_mceliece_decode(decoded, syndrome, g, control_bits) != 0)
            return TEST_FAILURE;
    }
    return TEST_SUCCESS;
}

// a modified ciphertext gives the shared secret SHAKE256(0 | s | ciphertext), not the one of the sender
int8_t test_classic_mceliece_implicit_rejection() {
    uint8_t ciphertext[CLASSIC_MCELIECE_CIPHERTEXT_BYTE_SIZE];
    uint8_t shared_secret[CLASSIC_MCELIECE_SHARED_SECRET_BYTE_SIZE], decapsulated[CLASSIC_MCELIECE_SHARED_SECRET_BYTE_SIZE];
    uint8_t expected[CLASSIC_MCELIECE_SHARED_SECRET_BYTE_SIZE];
    uint8_t hash_input[1 + CLASSIC_MCELIECE_ERROR_BYTE_SIZE + CLASSIC_MCELIECE_CIPHERTEXT_BYTE_SIZE];
    const uint16_t modified_bits[4] = {0, 77, 400, 767};

    generate_kat_key_pair(0);
    encapsulate_not_secure(ciphertext, shared_secret, kat_public_key[0]);
    for (uint16_t k = 0; k < 4; ++k) {
        ciphertext[modified_bits[k] / 8] ^= (uint8_t) (1u << (modified_bits[k] % 8));

        classic_mceliece_decapsulate(decapsulated, ciphertext, kat_secret_key[0]);
        if (memcmp(decapsulated, shared_secret, sizeof(shared_secret)) == 0)
            return TEST_FAILURE;
        hash_input[0] = 0;
        memcpy(hash_input + 1, kat_secret_key[0] + CLASSIC_MCELIECE_SECRET_KEY_S_OFFSET, CLASSIC_MCELIECE_ERROR_BYTE_SIZE);
        memcpy(hash_input + 1 + CLASSIC_MCELIECE_ERROR_BYTE_SIZE, ciphertext, sizeof(ciphertext));
        sha3_shake256(expected, sizeof(expected), hash_input, sizeof(hash_input));
        if (memcmp(decapsulated, expected, sizeof(expected)) != 0)
            return TEST_FAILURE;

        // the right ciphertext is accepted again
        ciphertext[modified_bits[k] / 8] ^= (uint8_t) (1u << (modified_bits[k] % 8));
        classic_mceliece_decapsulate(decapsulated, ciphertext, kat_secret_key[0]);
        if (memcmp(decapsulated, shared_secret, sizeof(shared_secret)) != 0)
            return TEST_FAILURE;
    }
    // a secret key which is not the one of the public key: implicit rejection as well
    generate_kat_key_pair(1);
    classic_mceliece_decapsulate(decapsulated, ciphertext, kat_secret_key[1]);
    if (memcmp(decapsulated, shared_secret, sizeof(shared_secret)) == 0)
        return TEST_FAILURE;
    return TEST_SUCCESS;
}

// Pairs: the variable-time version of each function gives the same result as the constant-time one

static uint8_t pair_control_bits[2][CLASSIC_MCELIECE_CONTROL_BITS_BYTE_SIZE];

// control bits, application of the Benes network and support, with and without secret indices and branches
static int8_t check_permutation_pair(const uint16_t pi[Q]) {
    uint16_t values[2][Q];
    classic_mceliece_gf_t alpha[2][N];

    classic_mceliece_control_bits(pair_control_bits[0], pi);
    classic_mceliece_control_bits_not_constant_time(pair_control_bits[1], pi);
    if (memcmp(pair_control_bits[0], pair_control_bits[1], sizeof(pair_control_bits[0])) != 0)
        return TEST_FAILURE;
    for (uint16_t i = 0; i < Q; ++i)
        values[0][i] = values[1][i] = (uint16_t) (7u * i + 1u);
    classic_mceliece_apply_control_bits(values[0], pair_control_bits[0]);
    classic_mceliece_apply_control_bits_not_constant_time(values[1], pair_control_bits[0]);
    if (memcmp(values[0], values[1], sizeof(values[0])) != 0)
        return TEST_FAILURE;
    classic_mceliece_support(alpha[0], pair_control_bits[0]);
    classic_mceliece_support_not_constant_time(alpha[1], pair_control_bits[0]);
    if (memcmp(alpha[0], alpha[1], sizeof(alpha[0])) != 0)
        return TEST_FAILURE;
    return TEST_SUCCESS;
}

int8_t test_classic_mceliece_permutation_pairs() {
    uint16_t pi[Q], j, tmp;
    uint16_t values[2][Q];

    // identity, exchange of the neighbours, reversal
    for (uint16_t i = 0; i < Q; ++i)
        pi[i] = i;
    if (check_permutation_pair(pi) != TEST_SUCCESS)
        return TEST_FAILURE;
    for (uint16_t i = 0; i < Q; ++i)
        pi[i] = i ^ 1u;
    if (check_permutation_pair(pi) != TEST_SUCCESS)
        return TEST_FAILURE;
    for (uint16_t i = 0; i < Q; ++i)
        pi[i] = (uint16_t) (Q - 1 - i);
    if (check_permutation_pair(pi) != TEST_SUCCESS)
        return TEST_FAILURE;
    // random permutations
    for (uint16_t k = 0; k < 4; ++k) {
        for (uint16_t i = Q - 1; i > 0; --i) {
            j = (uint16_t) (rand() % (i + 1));
            tmp = pi[i];
            pi[i] = pi[j];
            pi[j] = tmp;
        }
        if (check_permutation_pair(pi) != TEST_SUCCESS)
            return TEST_FAILURE;
    }
    // random control bits, which are not the output of classic_mceliece_control_bits
    random_bytes_not_secure(pair_control_bits[0], sizeof(pair_control_bits[0]));
    for (uint16_t i = 0; i < Q; ++i)
        values[0][i] = values[1][i] = i;
    classic_mceliece_apply_control_bits(values[0], pair_control_bits[0]);
    classic_mceliece_apply_control_bits_not_constant_time(values[1], pair_control_bits[0]);
    if (memcmp(values[0], values[1], sizeof(values[0])) != 0)
        return TEST_FAILURE;
    return TEST_SUCCESS;
}

int8_t test_classic_mceliece_field_ordering_pair() {
    static uint8_t random_bytes[CLASSIC_MCELIECE_FIELD_ORDERING_RANDOM_BYTE_SIZE];
    uint16_t pi[2][Q];

    for (uint16_t k = 0; k < 3; ++k) {
        random_bytes_not_secure(random_bytes, sizeof(random_bytes));
        // distinct integers, see the test of the field ordering
        for (uint16_t i = 0; i < Q; ++i) {
            random_bytes[4 * i + 1] = (uint8_t) (bit_reverse_reference(i) & 0xFFu);
            random_bytes[4 * i + 2] = (uint8_t) ((random_bytes[4 * i + 2] & 0xF0u) | (bit_reverse_reference(i) >> 8u));
        }
        // extreme values
        memset(random_bytes + 4 * 100, 0x00, 4);
        memset(random_bytes + 4 * 200, 0xFF, 4);
        if (classic_mceliece_field_ordering(pi[0], random_bytes) != SUCCESS
            || classic_mceliece_field_ordering_not_constant_time(pi[1], random_bytes) != SUCCESS
            || memcmp(pi[0], pi[1], sizeof(pi[0])) != 0)
            return TEST_FAILURE;
        // two equal integers: both versions fail (pi is then not specified)
        memcpy(random_bytes + 4 * (1000 + k), random_bytes + 4 * 4095, 4);
        if (classic_mceliece_field_ordering(pi[0], random_bytes) != FAILURE
            || classic_mceliece_field_ordering_not_constant_time(pi[1], random_bytes) != FAILURE)
            return TEST_FAILURE;
    }
    return TEST_SUCCESS;
}

int8_t test_classic_mceliece_irreducible_pair() {
    uint8_t random_bytes[CLASSIC_MCELIECE_IRREDUCIBLE_RANDOM_BYTE_SIZE];
    classic_mceliece_gf_t g[2][T];

    for (uint16_t k = 0; k < 10; ++k) {
        random_bytes_not_secure(random_bytes, sizeof(random_bytes));
        // sparse elements too: zero pivots appear during the elimination
        if (k >= 5)
            for (uint16_t i = 0; i < sizeof(random_bytes); ++i)
                if (i / 2 != 3u * k && i / 2 != 5u * k + 1u)
                    random_bytes[i] = 0;
        if (classic_mceliece_irreducible(g[0], random_bytes) != SUCCESS
            || classic_mceliece_irreducible_not_constant_time(g[1], random_bytes) != SUCCESS
            || memcmp(g[0], g[1], sizeof(g[0])) != 0) {
            printf("\nk = %d\n", k);
            return TEST_FAILURE;
        }
    }
    // failures: beta = 0, and beta in GF(2^12) (g is then not specified)
    memset(random_bytes, 0, sizeof(random_bytes));
    if (classic_mceliece_irreducible(g[0], random_bytes) != FAILURE
        || classic_mceliece_irreducible_not_constant_time(g[1], random_bytes) != FAILURE)
        return TEST_FAILURE;
    random_bytes[0] = 0x37;
    random_bytes[1] = 0x0A;
    if (classic_mceliece_irreducible(g[0], random_bytes) != FAILURE
        || classic_mceliece_irreducible_not_constant_time(g[1], random_bytes) != FAILURE)
        return TEST_FAILURE;
    return TEST_SUCCESS;
}

int8_t test_classic_mceliece_matrix_generation_pair() {
    static uint8_t public_key[2][CLASSIC_MCELIECE_PUBLIC_KEY_BYTE_SIZE];
    static uint8_t random_field_ordering[CLASSIC_MCELIECE_FIELD_ORDERING_RANDOM_BYTE_SIZE];
    uint8_t random_bytes[CLASSIC_MCELIECE_IRREDUCIBLE_RANDOM_BYTE_SIZE];
    classic_mceliece_gf_t g[T];
    uint16_t pi[Q];
    uint8_t status, successes = 0, failures = 0;

    // random Goppa codes: both versions agree on the existence of the systematic form, and on the public key
    for (uint16_t k = 0; k < 40 && (successes == 0 || failures == 0); ++k) {
        random_bytes_not_secure(random_bytes, sizeof(random_bytes));
        random_bytes_not_secure(random_field_ordering, sizeof(random_field_ordering));
        if (classic_mceliece_irreducible(g, random_bytes) != SUCCESS
            || classic_mceliece_field_ordering(pi, random_field_ordering) != SUCCESS)
            continue;
        status = classic_mceliece_matrix_generation(public_key[0], g, pi);
        if (classic_mceliece_matrix_generation_not_constant_time(public_key[1], g, pi) != status)
            return TEST_FAILURE;
        if (status == SUCCESS) {
            successes++;
            if (memcmp(public_key[0], public_key[1], sizeof(public_key[0])) != 0)
                return TEST_FAILURE;
        } else {
            failures++;
        }
    }
    if (successes == 0 || failures == 0)
        return TEST_FAILURE;
    return TEST_SUCCESS;
}

int8_t test_classic_mceliece_encode_pair() {
    uint8_t e[CLASSIC_MCELIECE_ERROR_BYTE_SIZE];
    uint8_t syndrome[2][CLASSIC_MCELIECE_CIPHERTEXT_BYTE_SIZE];

    generate_kat_key_pair(0);
    for (uint16_t k = 0; k < 20; ++k) {
        // any vector: zero, all ones, one bit (first, last, on both sides of the identity), random
        random_bytes_not_secure(e, sizeof(e));
        if (k == 0)
            memset(e, 0x00, sizeof(e));
        if (k == 1)
            memset(e, 0xFF, sizeof(e));
        if (k >= 2 && k < 6) {
            const uint16_t positions[4] = {0, 767, 768, N - 1};
            memset(e, 0, sizeof(e));
            e[positions[k - 2] / 8] = (uint8_t) (1u << (positions[k - 2] % 8));
        }
        classic_mceliece_encode(syndrome[0], e, kat_public_key[0]);
        classic_mceliece_encode_not_constant_time(syndrome[1], e, kat_public_key[0]);
        if (memcmp(syndrome[0], syndrome[1], sizeof(syndrome[0])) != 0) {
            printf("\nk = %d\n", k);
            return TEST_FAILURE;
        }
    }
    return TEST_SUCCESS;
}

int8_t test_classic_mceliece_berlekamp_massey_pair() {
    classic_mceliece_gf_t s[2 * T], locator[2][T + 1];

    for (uint16_t k = 0; k < 40; ++k) {
        // random sequences (maximal length), sequences with many zeros, and the zero sequence
        for (uint16_t i = 0; i < 2 * T; ++i) {
            s[i] = (classic_mceliece_gf_t) (rand() & CLASSIC_MCELIECE_FIELD_MASK);
            if (k >= 20 && (rand() % 4) != 0)
                s[i] = 0;
            if (k == 39 || (k >= 30 && i < k))
                s[i] = 0;
        }
        classic_mceliece_berlekamp_massey(locator[0], s);
        classic_mceliece_berlekamp_massey_not_constant_time(locator[1], s);
        if (memcmp(locator[0], locator[1], sizeof(locator[0])) != 0) {
            printf("\nk = %d\n", k);
            return TEST_FAILURE;
        }
    }
    return TEST_SUCCESS;
}

// same decision and same vector, for syndromes of vectors of weight t, t - 1, t + 1, 0, and random syndromes
int8_t test_classic_mceliece_decode_pair() {
    uint8_t random_bytes[CLASSIC_MCELIECE_FIXED_WEIGHT_RANDOM_BYTE_SIZE];
    uint8_t e[CLASSIC_MCELIECE_ERROR_BYTE_SIZE], decoded[2][CLASSIC_MCELIECE_ERROR_BYTE_SIZE];
    uint8_t syndrome[CLASSIC_MCELIECE_CIPHERTEXT_BYTE_SIZE];
    const uint8_t *g = kat_secret_key[0] + CLASSIC_MCELIECE_SECRET_KEY_GOPPA_OFFSET;
    const uint8_t *control_bits = kat_secret_key[0] + CLASSIC_MCELIECE_SECRET_KEY_CONTROL_BITS_OFFSET;
    uint8_t status, expected;

    generate_kat_key_pair(0);
    for (uint16_t k = 0; k < 12; ++k) {
        do {
            random_bytes_not_secure(random_bytes, sizeof(random_bytes));
        } while (classic_mceliece_fixed_weight(e, random_bytes) == FAILURE);
        expected = 1;
        if (k % 4 == 1) {
            // one more error, at the first free position
            for (uint16_t i = 0; i < N; ++i) {
                if (!((e[i / 8] >> (i % 8)) & 0x1u)) {
                    e[i / 8] |= (uint8_t) (1u << (i % 8));
                    break;
                }
            }
            expected = 0;
        }
        if (k % 4 == 2) {
            // one error less: the last one
            for (uint16_t i = N; i > 0; --i) {
                if ((e[(i - 1) / 8] >> ((i - 1) % 8)) & 0x1u) {
                    e[(i - 1) / 8] ^= (uint8_t) (1u << ((i - 1) % 8));
                    break;
                }
            }
            expected = 0;
        }
        classic_mceliece_encode(syndrome, e, kat_public_key[0]);
        if (k % 4 == 3) {
            random_bytes_not_secure(syndrome, sizeof(syndrome));
            expected = 0;
        }
        if (k == 11)
            memset(syndrome, 0, sizeof(syndrome));
        status = classic_mceliece_decode(decoded[0], syndrome, g, control_bits);
        if (status != expected || classic_mceliece_decode_not_constant_time(decoded[1], syndrome, g, control_bits) != status
            || memcmp(decoded[0], decoded[1], sizeof(decoded[0])) != 0) {
            printf("\nk = %d\n", k);
            return TEST_FAILURE;
        }
    }
    return TEST_SUCCESS;
}

// the variable-time key generation gives the official key pair of the first known-answer test
// (two seeds are rejected before the one which succeeds)
int8_t test_classic_mceliece_keygen_pair() {
    static uint8_t public_key[CLASSIC_MCELIECE_PUBLIC_KEY_BYTE_SIZE];
    uint8_t secret_key[CLASSIC_MCELIECE_SECRET_KEY_BYTE_SIZE];

    generate_kat_key_pair(0);
    classic_mceliece_keygen_not_constant_time(public_key, secret_key, kat[0].seed);
    if (memcmp(public_key, kat_public_key[0], sizeof(public_key)) != 0
        || memcmp(secret_key, kat_secret_key[0], sizeof(secret_key)) != 0)
        return TEST_FAILURE;
    return TEST_SUCCESS;
}

// encapsulation and decapsulation: same ciphertexts and same shared secrets, on valid and invalid inputs
int8_t test_classic_mceliece_kem_pair() {
    uint8_t random_bytes[CLASSIC_MCELIECE_FIXED_WEIGHT_RANDOM_BYTE_SIZE];
    uint8_t ciphertext[2][CLASSIC_MCELIECE_CIPHERTEXT_BYTE_SIZE];
    uint8_t shared_secret[2][CLASSIC_MCELIECE_SHARED_SECRET_BYTE_SIZE], decapsulated[2][CLASSIC_MCELIECE_SHARED_SECRET_BYTE_SIZE];
    uint8_t status, accepted = 0, rejected = 0;

    generate_kat_key_pair(0);
    generate_kat_key_pair(1);
    // the official vectors, with the variable-time versions
    for (uint8_t k = 0; k < KAT_COUNT; ++k) {
        for (uint8_t i = 0; i + 1 < kat[k].attempts; ++i)
            if (classic_mceliece_encapsulate_not_constant_time(ciphertext[1], shared_secret[1], kat_public_key[k], kat[k].random[i]) != FAILURE)
                return TEST_FAILURE;
        if (classic_mceliece_encapsulate_not_constant_time(ciphertext[1], shared_secret[1], kat_public_key[k], kat[k].random[kat[k].attempts - 1]) != SUCCESS
            || memcmp(ciphertext[1], kat[k].ciphertext, sizeof(ciphertext[1])) != 0
            || memcmp(shared_secret[1], kat[k].shared_secret, sizeof(shared_secret[1])) != 0)
            return TEST_FAILURE;
        classic_mceliece_decapsulate_not_constant_time(decapsulated[1], kat[k].ciphertext, kat_secret_key[k]);
        if (memcmp(decapsulated[1], kat[k].shared_secret, sizeof(decapsulated[1])) != 0)
            return TEST_FAILURE;
    }

    while (accepted < 5 || rejected < 2) {
        random_bytes_not_secure(random_bytes, sizeof(random_bytes));
        status = classic_mceliece_encapsulate(ciphertext[0], shared_secret[0], kat_public_key[0], random_bytes);
        if (classic_mceliece_encapsulate_not_constant_time(ciphertext[1], shared_secret[1], kat_public_key[0], random_bytes) != status)
            return TEST_FAILURE;
        if (status == FAILURE) {
            rejected++;
            continue;
        }
        accepted++;
        if (memcmp(ciphertext[0], ciphertext[1], sizeof(ciphertext[0])) != 0
            || memcmp(shared_secret[0], shared_secret[1], sizeof(shared_secret[0])) != 0)
            return TEST_FAILURE;

        // valid ciphertext
        classic_mceliece_decapsulate(decapsulated[0], ciphertext[0], kat_secret_key[0]);
        classic_mceliece_decapsulate_not_constant_time(decapsulated[1], ciphertext[0], kat_secret_key[0]);
        if (memcmp(decapsulated[0], shared_secret[0], sizeof(decapsulated[0])) != 0
            || memcmp(decapsulated[1], shared_secret[0], sizeof(decapsulated[1])) != 0)
            return TEST_FAILURE;
        // one modified bit: both versions give the same shared secret, which is not the one of the sender
        ciphertext[0][(13u * accepted) % CLASSIC_MCELIECE_CIPHERTEXT_BYTE_SIZE] ^= (uint8_t) (1u << (accepted % 8));
        classic_mceliece_decapsulate(decapsulated[0], ciphertext[0], kat_secret_key[0]);
        classic_mceliece_decapsulate_not_constant_time(decapsulated[1], ciphertext[0], kat_secret_key[0]);
        if (memcmp(decapsulated[0], decapsulated[1], sizeof(decapsulated[0])) != 0
            || memcmp(decapsulated[0], shared_secret[0], sizeof(decapsulated[0])) == 0)
            return TEST_FAILURE;
        // wrong secret key, random ciphertext, zero ciphertext
        classic_mceliece_decapsulate(decapsulated[0], ciphertext[1], kat_secret_key[1]);
        classic_mceliece_decapsulate_not_constant_time(decapsulated[1], ciphertext[1], kat_secret_key[1]);
        if (memcmp(decapsulated[0], decapsulated[1], sizeof(decapsulated[0])) != 0)
            return TEST_FAILURE;
        random_bytes_not_secure(ciphertext[0], sizeof(ciphertext[0]));
        if (accepted == 1)
            memset(ciphertext[0], 0, sizeof(ciphertext[0]));
        classic_mceliece_decapsulate(decapsulated[0], ciphertext[0], kat_secret_key[0]);
        classic_mceliece_decapsulate_not_constant_time(decapsulated[1], ciphertext[0], kat_secret_key[0]);
        if (memcmp(decapsulated[0], decapsulated[1], sizeof(decapsulated[0])) != 0)
            return TEST_FAILURE;
    }
    return TEST_SUCCESS;
}
