#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../../main/constants.h"
#include "test_hqc.h"

// OFFICIAL VECTORS
//
// All of them come from the repository of the HQC team, https://gitlab.com/pqc-hqc/hqc , tag v5.1.0
// (commit 06567ccbad10580d78dd7863b15d23f41076d57f), parameter set HQC-1.
// The large values (vectors of n bits, keys, ciphertexts) are replaced by their SHA3-256 digest.

// 1. https://gitlab.com/pqc-hqc/hqc/-/raw/v5.1.0/kats/ref/hqc-1/intermediates_values
//    one key generation, encapsulation and decapsulation, with all the intermediate values.

// seed_kem, seed_pke, seed_dk, seed_ek
static const uint8_t intermediate_seed_kem[32] = {
    0x06, 0x15, 0x50, 0x23, 0x4D, 0x15, 0x8C, 0x5E, 0xC9, 0x55, 0x95, 0xFE, 0x04, 0xEF, 0x7A, 0x25,
    0x76, 0x7F, 0x2E, 0x24, 0xCC, 0x2B, 0xC4, 0x79, 0xD0, 0x9D, 0x86, 0xDC, 0x9A, 0xBC, 0xFD, 0xE7
};
static const uint8_t intermediate_seed_pke[32] = {
    0xC9, 0xA3, 0xA2, 0x40, 0xD0, 0x20, 0x2B, 0x43, 0x73, 0x72, 0x64, 0xE2, 0x4A, 0xA4, 0x95, 0x7A,
    0x3C, 0x5D, 0x03, 0x50, 0x84, 0x04, 0x71, 0x6D, 0x0F, 0xB0, 0x51, 0x8C, 0x5D, 0x67, 0x4B, 0xB1
};
static const uint8_t intermediate_seed_dk[32] = {
    0xFF, 0x43, 0x98, 0x82, 0xE1, 0xA3, 0x25, 0xDC, 0x5E, 0xAC, 0x48, 0x19, 0xEB, 0x63, 0xD1, 0x83,
    0xF5, 0xE9, 0x39, 0xB0, 0x75, 0xFF, 0x9E, 0x5B, 0x2A, 0x92, 0x0A, 0xB0, 0x63, 0x8A, 0xC9, 0x4D
};
static const uint8_t intermediate_seed_ek[32] = {
    0x4E, 0x81, 0xF5, 0x12, 0xAA, 0x3B, 0x5B, 0x34, 0x88, 0x0B, 0xA1, 0x28, 0x6E, 0x13, 0xCB, 0x69,
    0xDD, 0xEF, 0x07, 0xE2, 0xF1, 0xFD, 0x8D, 0x6C, 0xF8, 0x46, 0xDF, 0x74, 0xB9, 0x6B, 0x04, 0x48
};
// SHA3-256 of the 2209 bytes of y
static const uint8_t intermediate_y_digest[32] = {
    0x50, 0xA7, 0x80, 0x35, 0x72, 0xEE, 0x7B, 0x8B, 0xC2, 0x80, 0x1E, 0x31, 0x5F, 0x41, 0x86, 0x0A,
    0x0E, 0xB6, 0x2F, 0x68, 0x80, 0xBF, 0xF4, 0x8B, 0xB3, 0x71, 0x1F, 0xA9, 0x91, 0x7F, 0x1B, 0xCC
};
// SHA3-256 of the 2209 bytes of x
static const uint8_t intermediate_x_digest[32] = {
    0x42, 0x3B, 0x2E, 0xA7, 0x08, 0xC5, 0x64, 0x88, 0x04, 0x71, 0xB1, 0xD8, 0x98, 0xC1, 0x5D, 0x55,
    0xB1, 0x41, 0xFC, 0x86, 0x8C, 0x2D, 0x1F, 0x6F, 0x45, 0x68, 0x3E, 0xD2, 0x68, 0x8C, 0x3A, 0x2E
};
// SHA3-256 of the 2209 bytes of s
static const uint8_t intermediate_s_digest[32] = {
    0x7F, 0x20, 0xF6, 0xB9, 0x12, 0xE8, 0x64, 0x33, 0xF9, 0xD4, 0x84, 0x60, 0x8F, 0xAC, 0xAB, 0x85,
    0x15, 0x50, 0xDA, 0x34, 0xD6, 0xD3, 0x91, 0xD4, 0x8D, 0xEC, 0xFE, 0x04, 0x67, 0xD9, 0x59, 0x24
};
// SHA3-256 of the 2241 bytes of ek_kem = ek_pke
static const uint8_t intermediate_public_key_digest[32] = {
    0x3F, 0x63, 0xD4, 0xB8, 0x08, 0x74, 0xA5, 0x48, 0x3F, 0x8E, 0x0E, 0xB7, 0x86, 0xA6, 0xDC, 0xAE,
    0x9D, 0xF5, 0x10, 0xC9, 0x5F, 0x56, 0x80, 0x13, 0x16, 0x31, 0x02, 0xF0, 0xC8, 0x38, 0x9B, 0x0D
};
static const uint8_t intermediate_m[16] = {
    0x1A, 0x9F, 0xBC, 0xBC, 0x8D, 0xA3, 0x6D, 0xFF, 0x2A, 0xBE, 0x20, 0x32, 0x96, 0x17, 0x0F, 0xDB
};
static const uint8_t intermediate_salt[16] = {
    0xB7, 0x63, 0x31, 0xBA, 0xAC, 0xC5, 0x0F, 0xA4, 0x9A, 0x1D, 0xF7, 0xB2, 0x92, 0x82, 0xCC, 0x72
};
static const uint8_t intermediate_theta[32] = {
    0x59, 0x58, 0x4B, 0x93, 0xF4, 0x52, 0xD5, 0x94, 0x49, 0x0B, 0x12, 0x4F, 0x81, 0x0A, 0x46, 0x98,
    0xD7, 0x5C, 0x6A, 0x87, 0x42, 0x24, 0xBA, 0xCA, 0x3F, 0x22, 0x29, 0xD3, 0x2A, 0xA8, 0x00, 0xEF
};
static const uint8_t intermediate_reed_solomon_codeword[46] = {
    0xCB, 0x2B, 0xDD, 0x10, 0x83, 0x0A, 0xBF, 0xAC, 0x97, 0x8D, 0x18, 0xD1, 0x08, 0x20, 0xE2, 0x79,
    0x10, 0x18, 0x11, 0xFA, 0x70, 0xE2, 0x02, 0x5A, 0xD9, 0x52, 0xE2, 0xD9, 0x36, 0x1A, 0x1A, 0x9F,
    0xBC, 0xBC, 0x8D, 0xA3, 0x6D, 0xFF, 0x2A, 0xBE, 0x20, 0x32, 0x96, 0x17, 0x0F, 0xDB
};
// SHA3-256 of the 2208 bytes of the concatenated code word
static const uint8_t intermediate_codeword_digest[32] = {
    0x48, 0xAF, 0xC6, 0x69, 0xD4, 0x05, 0x46, 0x46, 0xCD, 0x59, 0x79, 0xF6, 0x2B, 0x76, 0xB8, 0x5B,
    0xD6, 0xE5, 0x1A, 0x30, 0x13, 0xC3, 0xD3, 0xAC, 0x8C, 0x35, 0xE4, 0x00, 0x50, 0x99, 0x58, 0x0F
};
// SHA3-256 of the 2209 bytes of r1
static const uint8_t intermediate_r1_digest[32] = {
    0x20, 0x03, 0x20, 0x3D, 0x20, 0xC4, 0xAE, 0x34, 0x81, 0x47, 0x71, 0x1D, 0x26, 0x37, 0x32, 0xE6,
    0xDB, 0x95, 0xE0, 0x51, 0x85, 0x5B, 0x0E, 0xE4, 0x88, 0xA0, 0x7A, 0x98, 0xAC, 0xBA, 0xDC, 0x24
};
// SHA3-256 of the 2209 bytes of r2
static const uint8_t intermediate_r2_digest[32] = {
    0x44, 0x33, 0xBC, 0x11, 0xE3, 0x0E, 0xB9, 0x85, 0x71, 0x43, 0x2C, 0x81, 0x40, 0xC3, 0xB3, 0xFF,
    0xBD, 0x04, 0xC8, 0x56, 0xEF, 0xBA, 0xC6, 0x47, 0xD0, 0xFA, 0x81, 0xE6, 0xD1, 0x0A, 0xCE, 0x52
};
// SHA3-256 of the 2209 bytes of e
static const uint8_t intermediate_e_digest[32] = {
    0x96, 0xA0, 0x36, 0x11, 0x17, 0xEE, 0x69, 0x21, 0x40, 0x42, 0x84, 0x77, 0x86, 0xD9, 0x81, 0x12,
    0x5F, 0x0B, 0xAD, 0xF0, 0x1F, 0x99, 0xAA, 0xB0, 0xC3, 0xEC, 0xFA, 0x02, 0xAB, 0x5C, 0x14, 0x88
};
// SHA3-256 of the 2209 bytes of u
static const uint8_t intermediate_u_digest[32] = {
    0x22, 0x84, 0x25, 0x6F, 0xC7, 0x11, 0xE8, 0x84, 0xFA, 0x16, 0x29, 0xA7, 0x32, 0xE2, 0xC2, 0x18,
    0xD8, 0x4A, 0x7B, 0xC6, 0x34, 0xAE, 0xC9, 0x01, 0x8E, 0xD6, 0x24, 0x9C, 0xE8, 0x47, 0xCE, 0xE3
};
// SHA3-256 of the 2208 bytes of v
static const uint8_t intermediate_v_digest[32] = {
    0x83, 0x4C, 0x68, 0x66, 0xB2, 0x81, 0x79, 0xC7, 0x13, 0xCB, 0x1B, 0x5C, 0x3F, 0x0C, 0x84, 0x54,
    0x84, 0x7C, 0xB0, 0xF9, 0xB4, 0x34, 0xFD, 0x70, 0xA9, 0x3A, 0x8C, 0x88, 0x27, 0x5B, 0xC9, 0x95
};
// SHA3-256 of the 4433 bytes of c_kem
static const uint8_t intermediate_ciphertext_digest[32] = {
    0xD0, 0x53, 0x51, 0x76, 0xFA, 0x32, 0x3D, 0x43, 0x12, 0x5C, 0xE2, 0xDE, 0x47, 0x4B, 0xDF, 0xBC,
    0xE5, 0x14, 0x2E, 0x26, 0x50, 0xA9, 0x65, 0x81, 0xB1, 0xE2, 0x6A, 0x10, 0x55, 0xD7, 0xCA, 0x99
};
static const uint8_t intermediate_shared_secret[32] = {
    0x81, 0x2D, 0xE7, 0x66, 0xA9, 0xE6, 0x62, 0x26, 0x49, 0x57, 0x41, 0x83, 0x0F, 0x17, 0xD2, 0xB9,
    0xEE, 0x61, 0x7A, 0x42, 0x86, 0xDF, 0x66, 0x4C, 0xBB, 0xB3, 0xEA, 0x0D, 0x46, 0xD7, 0x04, 0x12
};
// 2. https://gitlab.com/pqc-hqc/hqc/-/raw/v5.1.0/kats/ref/hqc-1/PQCkemKAT_32.rsp
//    the first three entries (count = 0, 1, 2) of the known answer tests, which contain (seed, pk, sk, ct, ss).
//    sk is the seed of the key generation. The random values (m, salt) of the encapsulation are produced by a
//    generator that is not reproduced here: the salt is read in ct, and m was recovered by decrypting ct.
//    The test checks that the encapsulation with (m, salt) gives a ciphertext whose digest is the one of ct.

typedef struct {
    uint8_t secret_key[32];
    uint8_t message[16];
    uint8_t salt[16];
    uint8_t public_key_digest[32];
    uint8_t ciphertext_digest[32];
    uint8_t shared_secret[32];
} kat_entry_t;

static const kat_entry_t kat_entries[3] = {
    // count = 0
    {
        // sk
        {0x7C, 0x99, 0x35, 0xA0, 0xB0, 0x76, 0x94, 0xAA, 0x0C, 0x6D, 0x10, 0xE4, 0xDB, 0x6B, 0x1A, 0xDD,
         0x2F, 0xD8, 0x1A, 0x25, 0xCC, 0xB1, 0x48, 0x03, 0x2D, 0xCD, 0x73, 0x99, 0x36, 0x73, 0x7F, 0x2D},
        // m, recovered by decrypting ct (it is not in the file)
        {0x86, 0x26, 0xED, 0x79, 0xD4, 0x51, 0x14, 0x08, 0x00, 0xE0, 0x3B, 0x59, 0xB9, 0x56, 0xF8, 0x21},
        // salt: the last 16 bytes of ct
        {0xEF, 0xB3, 0xB2, 0x4D, 0xA2, 0xBC, 0xF2, 0xC8, 0x43, 0xFF, 0x15, 0x80, 0xEF, 0x5A, 0x1C, 0x1B},
        // SHA3-256(pk)
        {0x44, 0xCF, 0x4D, 0xDF, 0x5A, 0xC2, 0xE5, 0xC3, 0x3A, 0x4B, 0xAC, 0x6A, 0x3E, 0xC2, 0x44, 0x00,
         0x02, 0xC7, 0x5A, 0xB2, 0x29, 0x36, 0x69, 0xCA, 0x97, 0xA0, 0x5B, 0xA9, 0xB8, 0x2F, 0xA8, 0x88},
        // SHA3-256(ct)
        {0xF2, 0x1B, 0x3A, 0xB4, 0x5E, 0x4D, 0x45, 0x99, 0xEE, 0xE6, 0xE5, 0xD0, 0xD7, 0xD4, 0x56, 0x30,
         0xB5, 0x13, 0x87, 0xDF, 0xB4, 0x1B, 0x99, 0xC4, 0x4E, 0x7B, 0x0E, 0x22, 0x17, 0x1A, 0x52, 0x0D},
        // ss
        {0x68, 0xE9, 0x99, 0xC2, 0x93, 0x1D, 0x37, 0x54, 0x0D, 0xBC, 0x4A, 0x29, 0x5C, 0x50, 0x5A, 0xC3,
         0xFC, 0x77, 0x8A, 0x68, 0x91, 0x72, 0x76, 0xCC, 0x66, 0x70, 0x3B, 0x52, 0x17, 0x67, 0x8F, 0x48}
    },
    // count = 1
    {
        // sk
        {0xD6, 0x0B, 0x93, 0x49, 0x2A, 0x1D, 0x8C, 0x1C, 0x7B, 0xA6, 0xFC, 0x0B, 0x73, 0x31, 0x37, 0xF3,
         0x40, 0x6C, 0xEE, 0x81, 0x10, 0xA9, 0x3F, 0x17, 0x0E, 0x7A, 0x78, 0x65, 0x8A, 0xF3, 0x26, 0xD9},
        // m, recovered by decrypting ct (it is not in the file)
        {0x00, 0x32, 0x71, 0x53, 0x1C, 0xF2, 0x72, 0x85, 0xB8, 0x72, 0x1E, 0xD5, 0xCB, 0x46, 0x85, 0x30},
        // salt: the last 16 bytes of ct
        {0x70, 0x52, 0x30, 0x8F, 0x06, 0xB5, 0xC1, 0xA2, 0xBB, 0xBD, 0x41, 0xED, 0xD2, 0x7C, 0x81, 0xCE},
        // SHA3-256(pk)
        {0xAA, 0x36, 0xAA, 0x38, 0x0E, 0x07, 0x63, 0xE9, 0x85, 0xCF, 0xF9, 0x34, 0xC3, 0x67, 0xA1, 0x91,
         0x57, 0x98, 0xBE, 0x3E, 0x76, 0xF8, 0x11, 0xC7, 0x03, 0x94, 0x76, 0x07, 0x1C, 0x43, 0xF4, 0xB2},
        // SHA3-256(ct)
        {0xDD, 0x51, 0x1F, 0x58, 0xA3, 0x7B, 0x32, 0xBE, 0x8F, 0x84, 0xEE, 0x15, 0x58, 0xCF, 0x1D, 0x22,
         0xEA, 0x0F, 0xFB, 0x20, 0xC4, 0x6E, 0x22, 0xB2, 0x11, 0x32, 0x88, 0x05, 0x49, 0x59, 0xEC, 0x9B},
        // ss
        {0x07, 0x8A, 0x1C, 0x6B, 0xF3, 0x0E, 0x11, 0x78, 0xB3, 0x7B, 0x39, 0xED, 0x98, 0x8E, 0x75, 0x5C,
         0x96, 0x18, 0x19, 0xA5, 0x3C, 0xB8, 0xCA, 0x0B, 0x9C, 0x03, 0xDC, 0x75, 0x00, 0x0B, 0x66, 0x83}
    },
    // count = 2
    {
        // sk
        {0x4B, 0x62, 0x2D, 0xE1, 0x35, 0x01, 0x19, 0xC4, 0x5A, 0x9F, 0x2E, 0x2E, 0xF3, 0xDC, 0x5D, 0xF5,
         0x0A, 0x75, 0x9D, 0x13, 0x8C, 0xDF, 0xBD, 0x64, 0xC8, 0x1C, 0xC7, 0xCC, 0x2F, 0x51, 0x33, 0x45},
        // m, recovered by decrypting ct (it is not in the file)
        {0xE8, 0x2F, 0xCC, 0x97, 0xCA, 0x60, 0xCC, 0xB2, 0x7B, 0xF6, 0x93, 0x8C, 0x97, 0x56, 0x58, 0xAE},
        // salt: the last 16 bytes of ct
        {0xD0, 0x4F, 0xDC, 0x2E, 0x8C, 0x3B, 0xAF, 0xE2, 0x72, 0xC4, 0x45, 0x5A, 0x60, 0xBE, 0x97, 0x82},
        // SHA3-256(pk)
        {0xB6, 0xD7, 0xB8, 0x6A, 0x76, 0xBC, 0x7F, 0xA8, 0xAF, 0xFB, 0x2C, 0x21, 0xC1, 0x27, 0x86, 0x46,
         0xF6, 0xFE, 0xFF, 0xE9, 0xAD, 0xE1, 0x05, 0xDD, 0x58, 0xEF, 0x4C, 0x41, 0xEE, 0x15, 0xBB, 0x28},
        // SHA3-256(ct)
        {0xBA, 0x53, 0xF3, 0x94, 0x9F, 0x86, 0xA1, 0x26, 0x06, 0x04, 0xFE, 0xC5, 0xA0, 0x62, 0x2E, 0x7D,
         0x9B, 0x6D, 0x6D, 0x86, 0x41, 0xD8, 0xF0, 0x4B, 0x92, 0x23, 0xA6, 0xBA, 0x17, 0xC6, 0x63, 0x44},
        // ss
        {0x43, 0x40, 0x81, 0xF3, 0x62, 0xA8, 0xEE, 0xC2, 0x7B, 0x0F, 0xE3, 0x2F, 0x94, 0x4C, 0xD8, 0x15,
         0x80, 0x19, 0x34, 0xD8, 0xF2, 0xFC, 0xE4, 0x92, 0x16, 0x9E, 0x5F, 0x92, 0xDB, 0xC7, 0xE2, 0xF7}
    }
};
// 3. https://gitlab.com/pqc-hqc/hqc/-/raw/v5.1.0/kats/rs/hqc-1/rs.tv
//    Reed-Solomon code: first sample of three scenarios (7 errors, 15 errors, and 16 errors,
//    which is more than what the code corrects: the vector gives the output of the decoder in that case).

typedef struct {
    uint8_t message[16];
    uint8_t codeword[46];
    uint8_t corrupted[46];
    uint8_t syndromes[30];
    uint8_t sigma[16];
    uint8_t decoded[16];
} reed_solomon_vector_t;

static const reed_solomon_vector_t reed_solomon_vectors[3] = {
    // scenario message_and_parity_errors_mixed, sample 1/100
    {
        // message
        {0x23, 0x4B, 0x55, 0x54, 0x69, 0x54, 0xB8, 0xF7, 0xCA, 0xA7, 0xE6, 0x42, 0x96, 0x8F, 0xE4, 0xC0},
        // codeword
        {0xD1, 0xF5, 0x16, 0x01, 0x02, 0x22, 0x8D, 0xB2, 0xF1, 0x9F, 0xFF, 0x2C, 0x35, 0x13, 0xE9, 0xBD,
         0xDF, 0x7D, 0x8E, 0x20, 0x36, 0xF7, 0x63, 0x7D, 0x0F, 0x51, 0x0D, 0x85, 0x70, 0x8E, 0x23, 0x4B,
         0x55, 0x54, 0x69, 0x54, 0xB8, 0xF7, 0xCA, 0xA7, 0xE6, 0x42, 0x96, 0x8F, 0xE4, 0xC0},
        // corrupted
        {0x13, 0xF5, 0x16, 0x01, 0x02, 0x22, 0x8D, 0xB2, 0xF1, 0x13, 0xFF, 0x2C, 0x35, 0x13, 0xE9, 0xBD,
         0xDF, 0x7D, 0x8E, 0x20, 0xE0, 0x1B, 0x63, 0x7D, 0x0F, 0x51, 0x0D, 0xF9, 0x4A, 0x8E, 0x23, 0x4B,
         0x55, 0x54, 0x69, 0x54, 0xB8, 0xF7, 0xCA, 0xA7, 0xC8, 0x42, 0x96, 0x8F, 0xE4, 0xC0},
        // syndromes
        {0x0D, 0xBB, 0x9E, 0x4C, 0x38, 0x5C, 0x6B, 0xDF, 0x74, 0x47, 0x49, 0xD2, 0xE1, 0x45, 0xB4, 0x26,
         0xB5, 0x42, 0x88, 0xCA, 0xE4, 0x96, 0xE7, 0x26, 0x1C, 0x01, 0xCD, 0xF0, 0x7C, 0xC2},
        // sigma
        {0x01, 0xFA, 0x66, 0x9C, 0xFF, 0x48, 0xE8, 0x5E, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
        // decoded
        {0x23, 0x4B, 0x55, 0x54, 0x69, 0x54, 0xB8, 0xF7, 0xCA, 0xA7, 0xE6, 0x42, 0x96, 0x8F, 0xE4, 0xC0}
    },
    // scenario exactly_t1_errors_any_position, sample 1/100
    {
        // message
        {0xF6, 0x67, 0x0A, 0x77, 0x1C, 0x1F, 0x8A, 0x04, 0xE6, 0x68, 0x3C, 0x00, 0x8A, 0xA4, 0x6B, 0x32},
        // codeword
        {0x67, 0xF6, 0x9D, 0x4D, 0xC2, 0xF7, 0x99, 0x9E, 0x0A, 0x6C, 0x7E, 0xB9, 0x08, 0xA3, 0xE3, 0xB3,
         0x58, 0x44, 0xB6, 0x3B, 0x63, 0x57, 0x52, 0x49, 0x53, 0x63, 0x30, 0x4E, 0x24, 0xED, 0xF6, 0x67,
         0x0A, 0x77, 0x1C, 0x1F, 0x8A, 0x04, 0xE6, 0x68, 0x3C, 0x00, 0x8A, 0xA4, 0x6B, 0x32},
        // corrupted
        {0x67, 0xF6, 0x9D, 0x4D, 0xA2, 0xF7, 0x99, 0x45, 0x0A, 0x6C, 0x7E, 0xB9, 0x08, 0xA3, 0x37, 0x07,
         0x58, 0x8B, 0xB6, 0x5D, 0x63, 0x57, 0x2C, 0x49, 0x99, 0xCF, 0x30, 0x6C, 0x24, 0xED, 0xE7, 0x67,
         0x0A, 0x77, 0xB8, 0x1F, 0x66, 0x0E, 0xE6, 0x68, 0x3C, 0x00, 0x8A, 0x7D, 0x6B, 0x32},
        // syndromes
        {0x50, 0x0B, 0xDC, 0xD9, 0xD2, 0xDA, 0xE7, 0xEC, 0x47, 0x03, 0xAC, 0xC9, 0xB3, 0x8B, 0x3B, 0x0A,
         0x57, 0x08, 0x8F, 0x0F, 0x1C, 0xBF, 0xA7, 0x49, 0x46, 0x57, 0xE2, 0xBB, 0x78, 0xE2},
        // sigma
        {0x01, 0x2F, 0xF7, 0xDD, 0x5B, 0xEC, 0x0C, 0x7C, 0xE3, 0x00, 0x87, 0x27, 0xC5, 0x00, 0x53, 0xF9},
        // decoded
        {0xF6, 0x67, 0x0A, 0x77, 0x1C, 0x1F, 0x8A, 0x04, 0xE6, 0x68, 0x3C, 0x00, 0x8A, 0xA4, 0x6B, 0x32}
    },
    // scenario exceeds_t1_errors_any_position, sample 1/100
    {
        // message
        {0x39, 0xDE, 0x90, 0xB1, 0x2C, 0x77, 0xDC, 0x24, 0xC3, 0xD6, 0x28, 0x6F, 0x02, 0x87, 0x71, 0x07},
        // codeword
        {0xDB, 0x40, 0xBD, 0x42, 0x62, 0xDC, 0x2E, 0xBF, 0x2F, 0xF2, 0xD4, 0x50, 0x78, 0x1E, 0x9B, 0x41,
         0x79, 0x6D, 0xA0, 0x41, 0xFD, 0x40, 0x4B, 0x41, 0x8A, 0xE3, 0x26, 0x58, 0x2C, 0x9C, 0x39, 0xDE,
         0x90, 0xB1, 0x2C, 0x77, 0xDC, 0x24, 0xC3, 0xD6, 0x28, 0x6F, 0x02, 0x87, 0x71, 0x07},
        // corrupted
        {0xDB, 0x40, 0xBD, 0x05, 0x18, 0xDC, 0x2E, 0xBF, 0x2F, 0xD0, 0xD4, 0x50, 0xDA, 0x55, 0xB9, 0x41,
         0xC1, 0x6D, 0x63, 0x41, 0xFD, 0x40, 0x4B, 0x41, 0x8A, 0x9A, 0x8E, 0x58, 0x2C, 0xA4, 0x02, 0xDE,
         0x30, 0x37, 0x2C, 0x02, 0xDC, 0x24, 0xC3, 0xD6, 0x28, 0x6F, 0x02, 0x85, 0x71, 0x07},
        // syndromes
        {0x4A, 0x11, 0x64, 0xAF, 0xAF, 0x91, 0xFE, 0x98, 0xB7, 0x55, 0x1F, 0xFE, 0xAA, 0x29, 0x5D, 0xF1,
         0x17, 0xE6, 0xE4, 0xB9, 0xDC, 0x36, 0xCA, 0x33, 0xC2, 0x61, 0xE5, 0x7F, 0x99, 0x86},
        // sigma
        {0x01, 0x83, 0xD7, 0x11, 0x80, 0xF0, 0xCF, 0x08, 0x55, 0xBE, 0xA9, 0x2B, 0xD3, 0x68, 0x46, 0xD0},
        // decoded
        {0x02, 0xDE, 0x30, 0x37, 0x2C, 0x02, 0xDC, 0x24, 0xC3, 0xD6, 0x28, 0x6F, 0x02, 0x85, 0x71, 0x07}
    }
};
// HELPERS

static void random_bytes_not_secure(uint8_t *bytes, uint16_t size) {
    for (uint16_t i = 0; i < size; ++i)
        bytes[i] = (uint8_t) rand();
}

static uint8_t get_bit(const hqc_vector_t *a, uint32_t position) {
    return (uint8_t) ((a->words[position / 64] >> (position % 64)) & 1u);
}

static void flip_bit(hqc_vector_t *a, uint32_t position) {
    a->words[position / 64] ^= 1ull << (position % 64);
}

static uint16_t weight(const hqc_vector_t *a) {
    uint16_t result = 0;

    for (uint32_t i = 0; i < 64 * HQC_VECTOR_WORD_SIZE; ++i)
        result = (uint16_t) (result + get_bit(a, i));
    return result;
}

static uint8_t vectors_are_equal(const hqc_vector_t *a, const hqc_vector_t *b) {
    return memcmp(a->words, b->words, sizeof(a->words)) == 0;
}

// compare the SHA3-256 digest of the first byte_size bytes of a vector with an expected value
static uint8_t vector_has_digest(const hqc_vector_t *a, uint16_t byte_size, const uint8_t expected[32]) {
    static uint8_t bytes[HQC_VECTOR_BYTE_SIZE];
    uint8_t digest[32];

    hqc_vector_to_bytes(bytes, a, byte_size);
    sha3_256(digest, bytes, byte_size);
    return memcmp(digest, expected, 32) == 0;
}

static uint8_t bytes_have_digest(const uint8_t *bytes, uint16_t byte_size, const uint8_t expected[32]) {
    uint8_t digest[32];

    sha3_256(digest, bytes, byte_size);
    return memcmp(digest, expected, 32) == 0;
}

static void xof_init(sha3_context_t *xof, const uint8_t seed[HQC_SEED_BYTE_SIZE]) {
    sha3_init(xof, SHA3_SHAKE256_RATE);
    sha3_absorb(xof, seed, HQC_SEED_BYTE_SIZE);
    sha3_finalize(xof, SHA3_DOMAIN_SHAKE);
}

// GF(2^8)

// pair: masks against tables of logarithms, on all the inputs (the two share no code and no table)
int8_t test_hqc_gf256_multiply_all_inputs() {
    for (uint16_t a = 0; a < 256; ++a) {
        for (uint16_t b = 0; b < 256; ++b) {
            if (hqc_gf256_multiply((uint8_t) a, (uint8_t) b) != hqc_gf256_multiply_not_constant_time((uint8_t) a, (uint8_t) b)) {
                printf("\na = %d, b = %d\n", a, b);
                return TEST_FAILURE;
            }
        }
    }
    // the product is the one of GF(2)[x] / (x^8 + x^4 + x^3 + x + 1): x * x^7 = x^4 + x^3 + x + 1
    if (hqc_gf256_multiply(0x02, 0x80) != 0x1B || hqc_gf256_multiply(0x01, 0xC5) != 0xC5)
        return TEST_FAILURE;
    return TEST_SUCCESS;
}

// pair: exponentiation against tables, on all the inputs, including 0
int8_t test_hqc_gf256_inverse_all_inputs() {
    uint8_t power = 1;

    if (hqc_gf256_inverse(0) != 0 || hqc_gf256_inverse_not_constant_time(0) != 0)
        return TEST_FAILURE;
    for (uint16_t a = 1; a < 256; ++a) {
        if (hqc_gf256_inverse((uint8_t) a) != hqc_gf256_inverse_not_constant_time((uint8_t) a)
            || hqc_gf256_multiply((uint8_t) a, hqc_gf256_inverse((uint8_t) a)) != 1) {
            printf("\na = %d\n", a);
            return TEST_FAILURE;
        }
    }
    // alpha is a primitive element: its order is 255
    for (uint16_t i = 1; i <= 255; ++i) {
        power = hqc_gf256_multiply(power, HQC_GF256_ALPHA);
        if ((power == 1) != (i == 255))
            return TEST_FAILURE;
    }
    return TEST_SUCCESS;
}

// GF(2)[x] / (x^n - 1)

// pair: masks against one branch per bit
int8_t test_hqc_carryless_multiply_word() {
    uint64_t a, b, result[2], expected[2];

    for (uint16_t i = 0; i < 2000; ++i) {
        random_bytes_not_secure((uint8_t *) &a, 8);
        random_bytes_not_secure((uint8_t *) &b, 8);
        // some special values
        if (i == 0) a = 0;
        if (i == 1) b = 0;
        if (i == 2) a = b = 0xFFFFFFFFFFFFFFFFull;
        if (i == 3) a = 1ull << 63, b = 1ull << 63;

        if (i == 4) a = 1, b = 0x8000000000000001ull;
        if (i == 5) a = 0x8000000000000001ull, b = 1;

        hqc_carryless_multiply_word_not_constant_time(expected, a, b);
        hqc_carryless_multiply_word(result, a, b);
        if (result[0] != expected[0] || result[1] != expected[1])
            return TEST_FAILURE;
        // (x^63)^2 = x^126
        if (i == 3 && (result[0] != 0 || result[1] != 1ull << 62))
            return TEST_FAILURE;
    }
    return TEST_SUCCESS;
}

static void random_vector_not_secure(hqc_vector_t *a) {
    static uint8_t bytes[HQC_VECTOR_BYTE_SIZE];

    random_bytes_not_secure(bytes, HQC_VECTOR_BYTE_SIZE);
    hqc_vector_from_bytes(a, bytes, HQC_N);
}

static void random_sparse_vector_not_secure(hqc_vector_t *a, uint16_t number_of_bits) {
    memset(a, 0, sizeof(hqc_vector_t));
    for (uint16_t i = 0; i < number_of_bits; ++i)
        flip_bit(a, (uint32_t) rand() % HQC_N);
}

// pair: dense multiplication of Karatsuba against the sparse times dense multiplication
int8_t test_hqc_vector_multiply() {
    static hqc_vector_t a, b, c, expected;

    // sparse times dense, as in the scheme, in both orders
    for (uint16_t i = 0; i < 4; ++i) {
        random_sparse_vector_not_secure(&a, HQC_OMEGA_R);
        random_vector_not_secure(&b);
        hqc_vector_multiply_not_constant_time(&expected, &a, &b);
        hqc_vector_multiply(&c, &a, &b);
        if (!vectors_are_equal(&c, &expected))
            return TEST_FAILURE;
        hqc_vector_multiply(&c, &b, &a);
        if (!vectors_are_equal(&c, &expected))
            return TEST_FAILURE;
    }
    // zero and one
    memset(&a, 0, sizeof(a));
    random_vector_not_secure(&b);
    hqc_vector_multiply(&c, &a, &b);
    hqc_vector_multiply_not_constant_time(&expected, &a, &b);
    if (weight(&c) != 0 || weight(&expected) != 0)
        return TEST_FAILURE;
    flip_bit(&a, 0);
    hqc_vector_multiply(&c, &a, &b);
    hqc_vector_multiply_not_constant_time(&expected, &a, &b);
    if (!vectors_are_equal(&c, &b) || !vectors_are_equal(&expected, &b))
        return TEST_FAILURE;
    // multiplication by x^(n-1), in both versions, is a rotation by one position to the right
    memset(&a, 0, sizeof(a));
    flip_bit(&a, HQC_N - 1);
    hqc_vector_multiply(&c, &a, &b);
    hqc_vector_multiply_not_constant_time(&expected, &a, &b);
    if (!vectors_are_equal(&c, &expected))
        return TEST_FAILURE;
    for (uint32_t i = 0; i < HQC_N; ++i) {
        if (get_bit(&c, i) != get_bit(&b, (i + 1) % HQC_N))
            return TEST_FAILURE;
    }
    // the highest coefficients: x^(n-1) * x^(n-1) = x^(n-2)
    memset(&a, 0, sizeof(a));
    flip_bit(&a, HQC_N - 1);
    memset(&expected, 0, sizeof(expected));
    flip_bit(&expected, HQC_N - 2);
    hqc_vector_multiply(&c, &a, &a);
    if (!vectors_are_equal(&c, &expected))
        return TEST_FAILURE;
    hqc_vector_multiply_not_constant_time(&c, &a, &a);
    if (!vectors_are_equal(&c, &expected))
        return TEST_FAILURE;
    // dense times dense
    random_vector_not_secure(&a);
    random_vector_not_secure(&b);
    hqc_vector_multiply_not_constant_time(&expected, &a, &b);
    hqc_vector_multiply(&c, &a, &b);
    if (!vectors_are_equal(&c, &expected))
        return TEST_FAILURE;
    // the output may be one of the inputs
    hqc_vector_multiply(&a, &a, &b);
    if (!vectors_are_equal(&a, &expected))
        return TEST_FAILURE;
    return TEST_SUCCESS;
}

int8_t test_hqc_vector_bytes_round_trip() {
    static uint8_t bytes[HQC_VECTOR_BYTE_SIZE], output[HQC_VECTOR_BYTE_SIZE];
    static hqc_vector_t a;

    random_bytes_not_secure(bytes, HQC_VECTOR_BYTE_SIZE);
    // n bits: the 3 unused bits of the last byte are dropped
    hqc_vector_from_bytes(&a, bytes, HQC_N);
    hqc_vector_to_bytes(output, &a, HQC_VECTOR_BYTE_SIZE);
    if (memcmp(bytes, output, HQC_VECTOR_BYTE_SIZE - 1) != 0)
        return TEST_FAILURE;
    if (output[HQC_VECTOR_BYTE_SIZE - 1] != (bytes[HQC_VECTOR_BYTE_SIZE - 1] & 0x1F))
        return TEST_FAILURE;
    // n1 * n2 bits: the last word is zero
    hqc_vector_from_bytes(&a, bytes, HQC_N1N2);
    hqc_vector_to_bytes(output, &a, HQC_VECTOR_BYTE_SIZE);
    if (memcmp(bytes, output, HQC_CODEWORD_BYTE_SIZE) != 0 || output[HQC_VECTOR_BYTE_SIZE - 1] != 0)
        return TEST_FAILURE;
    if (hqc_vector_from_bytes(&a, bytes, HQC_N + 1) != FAILURE)
        return TEST_FAILURE;
    return TEST_SUCCESS;
}

// Sampling

// pair: Barrett reduction against %, on all the inputs (the candidates are integers of 24 bits)
int8_t test_hqc_reduce_modulo_n_all_inputs() {
    for (uint32_t x = 0; x < (1u << 24); ++x) {
        if (hqc_reduce_modulo_n(x) != hqc_reduce_modulo_n_not_constant_time(x)) {
            printf("\nx = %u\n", x);
            return TEST_FAILURE;
        }
    }
    if (hqc_reduce_modulo_n(HQC_N - 1) != HQC_N - 1 || hqc_reduce_modulo_n(HQC_N) != 0 || hqc_reduce_modulo_n(2 * HQC_N + 5) != 5)
        return TEST_FAILURE;
    return TEST_SUCCESS;
}

// pair: full scan with masks against direct writes
int8_t test_hqc_vector_from_support() {
    static hqc_vector_t a, expected;
    uint32_t support[HQC_OMEGA_R];

    for (uint16_t i = 0; i < 50; ++i) {
        memset(&expected, 0, sizeof(expected));
        for (uint16_t j = 0; j < HQC_OMEGA_R; ++j) {
            support[j] = (uint32_t) rand() % HQC_N;
            // first, last and repeated positions
            if (i == 0 && j < 3)
                support[j] = j == 0 ? 0 : HQC_N - 1;
            expected.words[support[j] / 64] |= 1ull << (support[j] % 64);
        }
        hqc_vector_from_support(&a, support, HQC_OMEGA_R);
        if (!vectors_are_equal(&a, &expected))
            return TEST_FAILURE;
        hqc_vector_from_support_not_constant_time(&a, support, HQC_OMEGA_R);
        if (!vectors_are_equal(&a, &expected))
            return TEST_FAILURE;
        // a smaller weight, and the empty support
        hqc_vector_from_support(&a, support, (uint16_t) (i % 3));
        hqc_vector_from_support_not_constant_time(&expected, support, (uint16_t) (i % 3));
        if (!vectors_are_equal(&a, &expected))
            return TEST_FAILURE;
    }
    if (hqc_vector_from_support(&a, support, HQC_OMEGA_R + 1) != FAILURE
        || hqc_vector_from_support_not_constant_time(&a, support, HQC_OMEGA_R + 1) != FAILURE)
        return TEST_FAILURE;
    return TEST_SUCCESS;
}

// pairs: the two samplers against their natural versions, on the same streams. Over the 150 seeds, there are
// collisions between positions in both samplers, and candidates above the threshold in the one with rejection
int8_t test_hqc_sample_fixed_weight() {
    static hqc_vector_t a, b;
    sha3_context_t xof, xof_reference;
    uint8_t seed[HQC_SEED_BYTE_SIZE];

    for (uint16_t i = 0; i < 150; ++i) {
        random_bytes_not_secure(seed, HQC_SEED_BYTE_SIZE);
        xof_init(&xof, seed);
        xof_init(&xof_reference, seed);
        // several vectors from the same stream, of different weights
        for (uint16_t w = HQC_OMEGA; w <= HQC_OMEGA_R; w = (uint16_t) (w + 9)) {
            hqc_sample_fixed_weight(&a, &xof, w);
            hqc_sample_fixed_weight_not_constant_time(&b, &xof_reference, w);
            if (weight(&a) != w || a.words[HQC_VECTOR_WORD_SIZE - 1] >> 5 != 0 || !vectors_are_equal(&a, &b))
                return TEST_FAILURE;
        }
        for (uint16_t w = HQC_OMEGA; w <= HQC_OMEGA_R; w = (uint16_t) (w + 9)) {
            hqc_sample_fixed_weight_with_rejection(&a, &xof, w);
            hqc_sample_fixed_weight_with_rejection_not_constant_time(&b, &xof_reference, w);
            if (weight(&a) != w || a.words[HQC_VECTOR_WORD_SIZE - 1] >> 5 != 0 || !vectors_are_equal(&a, &b))
                return TEST_FAILURE;
        }
        // the two versions have read the same number of bytes: the streams are still synchronised
        sha3_squeeze(&xof, seed, 8);
        sha3_squeeze(&xof_reference, seed + 8, 8);
        if (memcmp(seed, seed + 8, 8) != 0)
            return TEST_FAILURE;
    }
    // weight 1, and invalid weights
    hqc_sample_fixed_weight(&a, &xof, 1);
    hqc_sample_fixed_weight_not_constant_time(&b, &xof_reference, 1);
    if (weight(&a) != 1 || !vectors_are_equal(&a, &b))
        return TEST_FAILURE;
    if (hqc_sample_fixed_weight_not_constant_time(&a, &xof, 0) != FAILURE
        || hqc_sample_fixed_weight_with_rejection_not_constant_time(&a, &xof, HQC_OMEGA_R + 1) != FAILURE)
        return TEST_FAILURE;
    if (hqc_sample_fixed_weight(&a, &xof, HQC_OMEGA_R + 1) != FAILURE
        || hqc_sample_fixed_weight_with_rejection(&a, &xof, 0) != FAILURE)
        return TEST_FAILURE;
    return TEST_SUCCESS;
}

// official intermediate values: (y, x) from seed_dk with rejections, (r2, e, r1) from theta without rejection
int8_t test_hqc_sample_official_vectors() {
    static hqc_vector_t a;
    sha3_context_t xof;

    xof_init(&xof, intermediate_seed_dk);
    hqc_sample_fixed_weight_with_rejection(&a, &xof, HQC_OMEGA);
    if (!vector_has_digest(&a, HQC_VECTOR_BYTE_SIZE, intermediate_y_digest))
        return TEST_FAILURE;
    hqc_sample_fixed_weight_with_rejection(&a, &xof, HQC_OMEGA);
    if (!vector_has_digest(&a, HQC_VECTOR_BYTE_SIZE, intermediate_x_digest))
        return TEST_FAILURE;

    xof_init(&xof, intermediate_theta);
    hqc_sample_fixed_weight(&a, &xof, HQC_OMEGA_R);
    if (!vector_has_digest(&a, HQC_VECTOR_BYTE_SIZE, intermediate_r2_digest))
        return TEST_FAILURE;
    hqc_sample_fixed_weight(&a, &xof, HQC_OMEGA_E);
    if (!vector_has_digest(&a, HQC_VECTOR_BYTE_SIZE, intermediate_e_digest))
        return TEST_FAILURE;
    hqc_sample_fixed_weight(&a, &xof, HQC_OMEGA_R);
    if (!vector_has_digest(&a, HQC_VECTOR_BYTE_SIZE, intermediate_r1_digest))
        return TEST_FAILURE;
    return TEST_SUCCESS;
}

// Codes

int8_t test_hqc_reed_solomon_official_vectors() {
    uint8_t codeword[HQC_N1], syndromes[2 * HQC_DELTA], sigma[HQC_DELTA + 1], decoded[HQC_K];

    for (uint8_t i = 0; i < 3; ++i) {
        const reed_solomon_vector_t *vector = &reed_solomon_vectors[i];

        hqc_reed_solomon_encode(codeword, vector->message);
        if (memcmp(codeword, vector->codeword, HQC_N1) != 0)
            return TEST_FAILURE;
        hqc_reed_solomon_syndromes(syndromes, vector->corrupted);
        if (memcmp(syndromes, vector->syndromes, 2 * HQC_DELTA) != 0)
            return TEST_FAILURE;
        hqc_reed_solomon_error_locator(sigma, syndromes);
        if (memcmp(sigma, vector->sigma, HQC_DELTA + 1) != 0)
            return TEST_FAILURE;
        hqc_reed_solomon_decode(decoded, vector->corrupted);
        if (memcmp(decoded, vector->decoded, HQC_K) != 0)
            return TEST_FAILURE;
    }
    return TEST_SUCCESS;
}

// every number of errors from 0 to delta, at random positions
int8_t test_hqc_reed_solomon_corrects_errors() {
    uint8_t message[HQC_K], codeword[HQC_N1], syndromes[2 * HQC_DELTA], decoded[HQC_K];
    uint8_t is_error[HQC_N1];

    for (uint16_t i = 0; i < 20; ++i) {
        for (uint16_t number_of_errors = 0; number_of_errors <= HQC_DELTA; ++number_of_errors) {
            random_bytes_not_secure(message, HQC_K);
            hqc_reed_solomon_encode(codeword, message);
            // a codeword is a multiple of the generator polynomial: its syndromes are zero
            hqc_reed_solomon_syndromes(syndromes, codeword);
            for (uint16_t j = 0; j < 2 * HQC_DELTA; ++j) {
                if (syndromes[j] != 0)
                    return TEST_FAILURE;
            }
            memset(is_error, 0, HQC_N1);
            for (uint16_t j = 0; j < number_of_errors;) {
                uint16_t position = (uint16_t) ((uint32_t) rand() % HQC_N1);
                if (is_error[position])
                    continue;
                is_error[position] = 1;
                codeword[position] ^= (uint8_t) (1 + (uint32_t) rand() % 255);
                ++j;
            }
            hqc_reed_solomon_decode(decoded, codeword);
            if (memcmp(decoded, message, HQC_K) != 0) {
                printf("\n%d errors\n", number_of_errors);
                return TEST_FAILURE;
            }
        }
    }
    return TEST_SUCCESS;
}

// the minimum distance of the duplicated code is 3 * 64 = 192: up to 95 errors per block are corrected
int8_t test_hqc_reed_muller_all_messages_with_noise() {
    static hqc_vector_t codeword;
    uint8_t message[HQC_N1], decoded[HQC_N1];
    uint8_t is_error[HQC_N2];

    for (uint16_t first = 0; first < 256; first = (uint16_t) (first + HQC_N1)) {
        for (uint16_t i = 0; i < HQC_N1; ++i)
            message[i] = (uint8_t) (first + i);
        hqc_reed_muller_encode(&codeword, message);
        for (uint16_t i = 0; i < HQC_N1; ++i) {
            // the block i contains 2 * i errors (0 to 90), and exactly 95 errors for the last block
            uint16_t number_of_errors = (uint16_t) (i == HQC_N1 - 1 ? 95 : 2 * i);
            memset(is_error, 0, HQC_N2);
            for (uint16_t j = 0; j < number_of_errors;) {
                uint16_t position = (uint16_t) ((uint32_t) rand() % HQC_N2);
                if (is_error[position])
                    continue;
                is_error[position] = 1;
                flip_bit(&codeword, (uint32_t) (HQC_N2 * i + position));
                ++j;
            }
        }
        hqc_reed_muller_decode(decoded, &codeword);
        if (memcmp(decoded, message, HQC_N1) != 0)
            return TEST_FAILURE;
    }
    return TEST_SUCCESS;
}

int8_t test_hqc_code_official_vector() {
    static hqc_vector_t codeword;
    uint8_t reed_solomon_codeword[HQC_N1], decoded[HQC_K];

    hqc_reed_solomon_encode(reed_solomon_codeword, intermediate_m);
    if (memcmp(reed_solomon_codeword, intermediate_reed_solomon_codeword, HQC_N1) != 0)
        return TEST_FAILURE;
    hqc_code_encode(&codeword, intermediate_m);
    if (!vector_has_digest(&codeword, HQC_CODEWORD_BYTE_SIZE, intermediate_codeword_digest))
        return TEST_FAILURE;
    if (codeword.words[HQC_CODEWORD_WORD_SIZE] != 0)
        return TEST_FAILURE;
    hqc_code_decode(decoded, &codeword);
    if (memcmp(decoded, intermediate_m, HQC_K) != 0)
        return TEST_FAILURE;
    return TEST_SUCCESS;
}

// 15 blocks are replaced by random bits, and 80 errors are added in each of the other blocks
int8_t test_hqc_code_round_trip_with_noise() {
    static hqc_vector_t codeword;
    uint8_t message[HQC_K], decoded[HQC_K];

    for (uint16_t i = 0; i < 20; ++i) {
        random_bytes_not_secure(message, HQC_K);
        hqc_code_encode(&codeword, message);
        for (uint16_t block = 0; block < HQC_N1; ++block) {
            // the blocks 3 * j + (i mod 3) are destroyed, for j < 15
            uint8_t destroyed = (block % 3 == i % 3) && (block / 3 < HQC_DELTA);
            for (uint16_t j = 0; j < (destroyed ? HQC_N2 : 80); ++j) {
                uint32_t position = HQC_N2 * block + (destroyed ? j : (uint32_t) rand() % HQC_N2);
                if (!destroyed || (rand() & 1))
                    flip_bit(&codeword, position);
            }
        }
        hqc_code_decode(decoded, &codeword);
        if (memcmp(decoded, message, HQC_K) != 0)
            return TEST_FAILURE;
    }
    return TEST_SUCCESS;
}

// Public key encryption

// official intermediate values of the key generation and of the encryption
int8_t test_hqc_pke_official_vector() {
    static uint8_t encryption_key[HQC_PUBLIC_KEY_BYTE_SIZE];
    static hqc_vector_t u, v;
    uint8_t decryption_key[HQC_SEED_BYTE_SIZE], message[HQC_K];

    hqc_pke_keygen(encryption_key, decryption_key, intermediate_seed_pke);
    if (memcmp(decryption_key, intermediate_seed_dk, HQC_SEED_BYTE_SIZE) != 0
        || memcmp(encryption_key, intermediate_seed_ek, HQC_SEED_BYTE_SIZE) != 0)
        return TEST_FAILURE;
    if (!bytes_have_digest(encryption_key + HQC_SEED_BYTE_SIZE, HQC_VECTOR_BYTE_SIZE, intermediate_s_digest))
        return TEST_FAILURE;

    hqc_pke_encrypt(&u, &v, encryption_key, intermediate_m, intermediate_theta);
    if (!vector_has_digest(&u, HQC_VECTOR_BYTE_SIZE, intermediate_u_digest)
        || !vector_has_digest(&v, HQC_CODEWORD_BYTE_SIZE, intermediate_v_digest))
        return TEST_FAILURE;

    hqc_pke_decrypt(message, decryption_key, &u, &v);
    if (memcmp(message, intermediate_m, HQC_K) != 0)
        return TEST_FAILURE;
    return TEST_SUCCESS;
}

int8_t test_hqc_pke_round_trip() {
    static uint8_t encryption_key[HQC_PUBLIC_KEY_BYTE_SIZE];
    static hqc_vector_t u, v;
    uint8_t decryption_key[HQC_SEED_BYTE_SIZE], seed[HQC_SEED_BYTE_SIZE], theta[HQC_SEED_BYTE_SIZE];
    uint8_t message[HQC_K], decrypted[HQC_K];

    for (uint16_t i = 0; i < 5; ++i) {
        random_bytes_not_secure(seed, HQC_SEED_BYTE_SIZE);
        random_bytes_not_secure(theta, HQC_SEED_BYTE_SIZE);
        random_bytes_not_secure(message, HQC_K);
        hqc_pke_keygen(encryption_key, decryption_key, seed);
        hqc_pke_encrypt(&u, &v, encryption_key, message, theta);
        hqc_pke_decrypt(decrypted, decryption_key, &u, &v);
        if (memcmp(message, decrypted, HQC_K) != 0)
            return TEST_FAILURE;
    }
    return TEST_SUCCESS;
}

// Key encapsulation mechanism

static uint8_t public_key[HQC_PUBLIC_KEY_BYTE_SIZE];
static uint8_t ciphertext[HQC_CIPHERTEXT_BYTE_SIZE];

int8_t test_hqc_kem_official_intermediate_values() {
    uint8_t secret_key[HQC_SECRET_KEY_BYTE_SIZE];
    uint8_t shared_secret[HQC_SHARED_SECRET_BYTE_SIZE], decapsulated[HQC_SHARED_SECRET_BYTE_SIZE];

    hqc_kem_keygen(public_key, secret_key, intermediate_seed_kem);
    if (memcmp(secret_key, intermediate_seed_kem, HQC_SECRET_KEY_BYTE_SIZE) != 0)
        return TEST_FAILURE;
    if (!bytes_have_digest(public_key, HQC_PUBLIC_KEY_BYTE_SIZE, intermediate_public_key_digest))
        return TEST_FAILURE;

    hqc_kem_encapsulate(shared_secret, ciphertext, public_key, intermediate_m, intermediate_salt);
    if (!bytes_have_digest(ciphertext, HQC_CIPHERTEXT_BYTE_SIZE, intermediate_ciphertext_digest))
        return TEST_FAILURE;
    if (memcmp(shared_secret, intermediate_shared_secret, HQC_SHARED_SECRET_BYTE_SIZE) != 0)
        return TEST_FAILURE;

    hqc_kem_decapsulate(decapsulated, secret_key, ciphertext);
    if (memcmp(decapsulated, intermediate_shared_secret, HQC_SHARED_SECRET_BYTE_SIZE) != 0)
        return TEST_FAILURE;
    return TEST_SUCCESS;
}

int8_t test_hqc_kem_official_known_answer_tests() {
    uint8_t secret_key[HQC_SECRET_KEY_BYTE_SIZE];
    uint8_t shared_secret[HQC_SHARED_SECRET_BYTE_SIZE];

    for (uint8_t i = 0; i < 3; ++i) {
        const kat_entry_t *entry = &kat_entries[i];

        // key generation: pk from sk, which is the seed
        hqc_kem_keygen(public_key, secret_key, entry->secret_key);
        if (!bytes_have_digest(public_key, HQC_PUBLIC_KEY_BYTE_SIZE, entry->public_key_digest)) {
            printf("\ncount = %d: wrong public key\n", i);
            return TEST_FAILURE;
        }
        // encapsulation: (ct, ss) from (pk, m, salt)
        hqc_kem_encapsulate(shared_secret, ciphertext, public_key, entry->message, entry->salt);
        if (!bytes_have_digest(ciphertext, HQC_CIPHERTEXT_BYTE_SIZE, entry->ciphertext_digest)
            || memcmp(shared_secret, entry->shared_secret, HQC_SHARED_SECRET_BYTE_SIZE) != 0) {
            printf("\ncount = %d: wrong encapsulation\n", i);
            return TEST_FAILURE;
        }
        // decapsulation: ss from (sk, ct). ciphertext is now known to be the official ct
        memset(shared_secret, 0, HQC_SHARED_SECRET_BYTE_SIZE);
        hqc_kem_decapsulate(shared_secret, entry->secret_key, ciphertext);
        if (memcmp(shared_secret, entry->shared_secret, HQC_SHARED_SECRET_BYTE_SIZE) != 0) {
            printf("\ncount = %d: wrong decapsulation\n", i);
            return TEST_FAILURE;
        }
        memset(shared_secret, 0, HQC_SHARED_SECRET_BYTE_SIZE);
        hqc_kem_decapsulate_not_constant_time(shared_secret, entry->secret_key, ciphertext);
        if (memcmp(shared_secret, entry->shared_secret, HQC_SHARED_SECRET_BYTE_SIZE) != 0) {
            printf("\ncount = %d: wrong variable-time decapsulation\n", i);
            return TEST_FAILURE;
        }
    }
    return TEST_SUCCESS;
}

int8_t test_hqc_kem_round_trip() {
    uint8_t seed[HQC_SEED_BYTE_SIZE], secret_key[HQC_SECRET_KEY_BYTE_SIZE];
    uint8_t message[HQC_K], salt[HQC_SALT_BYTE_SIZE];
    uint8_t shared_secret[HQC_SHARED_SECRET_BYTE_SIZE], decapsulated[HQC_SHARED_SECRET_BYTE_SIZE];

    for (uint16_t i = 0; i < 5; ++i) {
        random_bytes_not_secure(seed, HQC_SEED_BYTE_SIZE);
        random_bytes_not_secure(message, HQC_K);
        random_bytes_not_secure(salt, HQC_SALT_BYTE_SIZE);
        hqc_kem_keygen(public_key, secret_key, seed);
        hqc_kem_encapsulate(shared_secret, ciphertext, public_key, message, salt);
        hqc_kem_decapsulate(decapsulated, secret_key, ciphertext);
        if (memcmp(shared_secret, decapsulated, HQC_SHARED_SECRET_BYTE_SIZE) != 0)
            return TEST_FAILURE;
    }
    return TEST_SUCCESS;
}

// a modified ciphertext gives another shared secret, which depends on the ciphertext and on the secret key
int8_t test_hqc_kem_implicit_rejection() {
    // one position in u, the unused bits of the last byte of u, one position in v, one position in the salt
    const uint16_t positions[4] = {100, HQC_VECTOR_BYTE_SIZE - 1, HQC_VECTOR_BYTE_SIZE + 1000, HQC_CIPHERTEXT_BYTE_SIZE - 1};
    const uint8_t masks[4] = {0x01, 0x80, 0x10, 0x04};
    uint8_t seed[HQC_SEED_BYTE_SIZE], secret_key[HQC_SECRET_KEY_BYTE_SIZE], other_secret_key[HQC_SECRET_KEY_BYTE_SIZE];
    uint8_t message[HQC_K], salt[HQC_SALT_BYTE_SIZE];
    uint8_t shared_secret[HQC_SHARED_SECRET_BYTE_SIZE];
    uint8_t rejected[5][HQC_SHARED_SECRET_BYTE_SIZE];

    random_bytes_not_secure(seed, HQC_SEED_BYTE_SIZE);
    random_bytes_not_secure(message, HQC_K);
    random_bytes_not_secure(salt, HQC_SALT_BYTE_SIZE);
    hqc_kem_keygen(public_key, secret_key, seed);
    hqc_kem_encapsulate(shared_secret, ciphertext, public_key, message, salt);

    for (uint8_t i = 0; i < 4; ++i) {
        ciphertext[positions[i]] ^= masks[i];
        if (hqc_kem_decapsulate(rejected[i], secret_key, ciphertext) != SUCCESS)
            return TEST_FAILURE;
        // the same input gives the same output
        hqc_kem_decapsulate(rejected[4], secret_key, ciphertext);
        ciphertext[positions[i]] ^= masks[i];
        if (memcmp(rejected[i], rejected[4], HQC_SHARED_SECRET_BYTE_SIZE) != 0)
            return TEST_FAILURE;
        // not the shared secret, and not the output for another invalid ciphertext
        if (memcmp(rejected[i], shared_secret, HQC_SHARED_SECRET_BYTE_SIZE) == 0)
            return TEST_FAILURE;
        for (uint8_t j = 0; j < i; ++j) {
            if (memcmp(rejected[i], rejected[j], HQC_SHARED_SECRET_BYTE_SIZE) == 0)
                return TEST_FAILURE;
        }
    }
    // a valid ciphertext for another key is rejected as well
    seed[0] ^= 1;
    hqc_kem_keygen(public_key, other_secret_key, seed);
    hqc_kem_decapsulate(rejected[4], other_secret_key, ciphertext);
    if (memcmp(rejected[4], shared_secret, HQC_SHARED_SECRET_BYTE_SIZE) == 0)
        return TEST_FAILURE;
    // the original ciphertext is still accepted
    hqc_kem_decapsulate(rejected[4], secret_key, ciphertext);
    if (memcmp(rejected[4], shared_secret, HQC_SHARED_SECRET_BYTE_SIZE) != 0)
        return TEST_FAILURE;
    return TEST_SUCCESS;
}

// PAIRS: constant-time functions against their natural, variable-time, versions
// (the pairs of the arithmetic and of the samplers are tested above)

// add the given number of errors, at distinct positions between first and last (included)
static void add_symbol_errors(uint8_t word[HQC_N1], uint16_t number_of_errors, uint16_t first, uint16_t last) {
    uint8_t is_error[HQC_N1] = {0};

    for (uint16_t j = 0; j < number_of_errors;) {
        uint16_t position = (uint16_t) (first + (uint32_t) rand() % (uint32_t) (last - first + 1));
        if (is_error[position])
            continue;
        is_error[position] = 1;
        word[position] ^= (uint8_t) (1 + (uint32_t) rand() % 255);
        ++j;
    }
}

static uint8_t reed_solomon_versions_agree(const uint8_t received[HQC_N1]) {
    uint8_t syndromes[2][2 * HQC_DELTA], sigma[2][HQC_DELTA + 1], decoded[2][HQC_K];

    hqc_reed_solomon_syndromes(syndromes[0], received);
    hqc_reed_solomon_syndromes_not_constant_time(syndromes[1], received);
    if (memcmp(syndromes[0], syndromes[1], 2 * HQC_DELTA) != 0)
        return 0;
    hqc_reed_solomon_error_locator(sigma[0], syndromes[0]);
    hqc_reed_solomon_error_locator_not_constant_time(sigma[1], syndromes[0]);
    if (memcmp(sigma[0], sigma[1], HQC_DELTA + 1) != 0)
        return 0;
    hqc_reed_solomon_decode(decoded[0], received);
    hqc_reed_solomon_decode_not_constant_time(decoded[1], received);
    return memcmp(decoded[0], decoded[1], HQC_K) == 0;
}

// encoding, syndromes, error locator and decoding: with no error, with every number of errors up to the
// length of the code (the output when there are more than 15 errors must be the same too), with errors only
// in the redundancy or only in the message, and for arbitrary words
int8_t test_hqc_reed_solomon_pair() {
    uint8_t message[HQC_K], codeword[HQC_N1], other_codeword[HQC_N1], decoded[HQC_K];

    // the official vectors, including the one with 16 errors
    for (uint8_t i = 0; i < 3; ++i) {
        if (!reed_solomon_versions_agree(reed_solomon_vectors[i].corrupted))
            return TEST_FAILURE;
        hqc_reed_solomon_decode_not_constant_time(decoded, reed_solomon_vectors[i].corrupted);
        if (memcmp(decoded, reed_solomon_vectors[i].decoded, HQC_K) != 0)
            return TEST_FAILURE;
    }
    for (uint16_t i = 0; i < 12; ++i) {
        random_bytes_not_secure(message, HQC_K);
        // messages with zeros: the variable-time versions have special cases for them
        if (i == 0)
            memset(message, 0, HQC_K);
        if (i == 1)
            memset(message + 1, 0, HQC_K - 1);
        hqc_reed_solomon_encode(codeword, message);
        hqc_reed_solomon_encode_not_constant_time(other_codeword, message);
        if (memcmp(codeword, other_codeword, HQC_N1) != 0)
            return TEST_FAILURE;

        for (uint16_t number_of_errors = 0; number_of_errors <= HQC_N1; ++number_of_errors) {
            memcpy(other_codeword, codeword, HQC_N1);
            add_symbol_errors(other_codeword, number_of_errors, 0, HQC_N1 - 1);
            if (!reed_solomon_versions_agree(other_codeword)) {
                printf("\n%d errors\n", number_of_errors);
                return TEST_FAILURE;
            }
            if (number_of_errors <= HQC_DELTA) {
                hqc_reed_solomon_decode_not_constant_time(decoded, other_codeword);
                if (memcmp(decoded, message, HQC_K) != 0)
                    return TEST_FAILURE;
            }
        }
        for (uint16_t number_of_errors = 1; number_of_errors <= HQC_K; ++number_of_errors) {
            // only in the redundancy (the search of the roots can stop before the message)
            memcpy(other_codeword, codeword, HQC_N1);
            add_symbol_errors(other_codeword, number_of_errors, 0, HQC_N1 - HQC_K - 1);
            if (!reed_solomon_versions_agree(other_codeword))
                return TEST_FAILURE;
            // only in the message, the last position being always an error
            memcpy(other_codeword, codeword, HQC_N1);
            add_symbol_errors(other_codeword, (uint16_t) (number_of_errors - 1), HQC_N1 - HQC_K, HQC_N1 - 2);
            other_codeword[HQC_N1 - 1] ^= 0x01;
            if (!reed_solomon_versions_agree(other_codeword))
                return TEST_FAILURE;
        }
        // arbitrary words
        for (uint16_t j = 0; j < 30; ++j) {
            random_bytes_not_secure(other_codeword, HQC_N1);
            if (!reed_solomon_versions_agree(other_codeword))
                return TEST_FAILURE;
        }
    }
    return TEST_SUCCESS;
}

// encoding of all the bytes; decoding of words with no noise, with moderate noise, and of arbitrary words,
// for which several entries of the transform have the same absolute value (the first one must be chosen)
int8_t test_hqc_reed_muller_pair() {
    static hqc_vector_t codeword, other_codeword;
    static uint8_t bytes[HQC_VECTOR_BYTE_SIZE];
    uint8_t message[HQC_N1], decoded[HQC_N1], other_decoded[HQC_N1];

    for (uint16_t first = 0; first < 256; first = (uint16_t) (first + HQC_N1)) {
        for (uint16_t i = 0; i < HQC_N1; ++i)
            message[i] = (uint8_t) (first + i);
        hqc_reed_muller_encode(&codeword, message);
        hqc_reed_muller_encode_not_constant_time(&other_codeword, message);
        if (!vectors_are_equal(&codeword, &other_codeword))
            return TEST_FAILURE;
        hqc_reed_muller_decode_not_constant_time(decoded, &codeword);
        if (memcmp(decoded, message, HQC_N1) != 0)
            return TEST_FAILURE;
    }
    for (uint16_t i = 0; i < 40; ++i) {
        // the block j contains about 384 * j / 90 errors: from none to half of the bits
        for (uint32_t position = 0; position < HQC_N1N2; ++position) {
            if ((uint32_t) rand() % 90 < position / HQC_N2)
                flip_bit(&codeword, position);
        }
        hqc_reed_muller_decode(decoded, &codeword);
        hqc_reed_muller_decode_not_constant_time(other_decoded, &codeword);
        if (memcmp(decoded, other_decoded, HQC_N1) != 0)
            return TEST_FAILURE;
        // arbitrary words
        random_bytes_not_secure(bytes, HQC_CODEWORD_BYTE_SIZE);
        hqc_vector_from_bytes(&codeword, bytes, HQC_N1N2);
        hqc_reed_muller_decode(decoded, &codeword);
        hqc_reed_muller_decode_not_constant_time(other_decoded, &codeword);
        if (memcmp(decoded, other_decoded, HQC_N1) != 0)
            return TEST_FAILURE;
    }
    // constant words: all the entries of the transform but the first one are zero. Then words where two
    // of the three copies of each block are complemented, and words with a block half zero and half one
    for (uint8_t i = 0; i < 4; ++i) {
        memset(&codeword, 0, sizeof(codeword));
        for (uint16_t j = 0; j < HQC_CODEWORD_WORD_SIZE; ++j) {
            if (i == 1 || (i == 2 && (j / 2) % 3 != 0) || (i == 3 && j % 2 == 0))
                codeword.words[j] = 0xFFFFFFFFFFFFFFFFull;
        }
        hqc_reed_muller_decode(decoded, &codeword);
        hqc_reed_muller_decode_not_constant_time(other_decoded, &codeword);
        if (memcmp(decoded, other_decoded, HQC_N1) != 0)
            return TEST_FAILURE;
        if ((i == 0 && decoded[0] != 0x00) || (i == 1 && decoded[0] != 0x80))
            return TEST_FAILURE;
    }
    return TEST_SUCCESS;
}

// concatenated code: decodable words, and words with too much noise
int8_t test_hqc_code_pair() {
    static hqc_vector_t codeword, other_codeword;
    uint8_t message[HQC_K], decoded[HQC_K], other_decoded[HQC_K];

    for (uint16_t i = 0; i < 30; ++i) {
        random_bytes_not_secure(message, HQC_K);
        hqc_code_encode(&codeword, message);
        hqc_code_encode_not_constant_time(&other_codeword, message);
        if (!vectors_are_equal(&codeword, &other_codeword))
            return TEST_FAILURE;
        // one bit out of (2 + i / 3) is flipped: the first iterations are far beyond the capacity of the code
        for (uint32_t position = 0; position < HQC_N1N2; ++position) {
            if ((uint32_t) rand() % (2u + i / 3u) == 0)
                flip_bit(&codeword, position);
        }
        hqc_code_decode(decoded, &codeword);
        hqc_code_decode_not_constant_time(other_decoded, &codeword);
        if (memcmp(decoded, other_decoded, HQC_K) != 0)
            return TEST_FAILURE;
        // the last iterations are decodable
        if (i >= 24 && memcmp(decoded, message, HQC_K) != 0)
            return TEST_FAILURE;
    }
    return TEST_SUCCESS;
}

// key generation, encryption and decryption (of valid and of arbitrary ciphertexts)
int8_t test_hqc_pke_pair() {
    static uint8_t encryption_key[HQC_PUBLIC_KEY_BYTE_SIZE], other_encryption_key[HQC_PUBLIC_KEY_BYTE_SIZE];
    static hqc_vector_t u, v, other_u, other_v;
    uint8_t decryption_key[HQC_SEED_BYTE_SIZE], other_decryption_key[HQC_SEED_BYTE_SIZE];
    uint8_t seed[HQC_SEED_BYTE_SIZE], theta[HQC_SEED_BYTE_SIZE];
    uint8_t message[HQC_K], decrypted[HQC_K], other_decrypted[HQC_K];

    // the official intermediate values
    hqc_pke_keygen_not_constant_time(encryption_key, decryption_key, intermediate_seed_pke);
    hqc_pke_encrypt_not_constant_time(&u, &v, encryption_key, intermediate_m, intermediate_theta);
    if (memcmp(decryption_key, intermediate_seed_dk, HQC_SEED_BYTE_SIZE) != 0
        || !bytes_have_digest(encryption_key + HQC_SEED_BYTE_SIZE, HQC_VECTOR_BYTE_SIZE, intermediate_s_digest)
        || !vector_has_digest(&u, HQC_VECTOR_BYTE_SIZE, intermediate_u_digest)
        || !vector_has_digest(&v, HQC_CODEWORD_BYTE_SIZE, intermediate_v_digest))
        return TEST_FAILURE;

    for (uint16_t i = 0; i < 5; ++i) {
        random_bytes_not_secure(seed, HQC_SEED_BYTE_SIZE);
        random_bytes_not_secure(theta, HQC_SEED_BYTE_SIZE);
        random_bytes_not_secure(message, HQC_K);

        hqc_pke_keygen(encryption_key, decryption_key, seed);
        hqc_pke_keygen_not_constant_time(other_encryption_key, other_decryption_key, seed);
        if (memcmp(encryption_key, other_encryption_key, HQC_PUBLIC_KEY_BYTE_SIZE) != 0
            || memcmp(decryption_key, other_decryption_key, HQC_SEED_BYTE_SIZE) != 0)
            return TEST_FAILURE;

        hqc_pke_encrypt(&u, &v, encryption_key, message, theta);
        hqc_pke_encrypt_not_constant_time(&other_u, &other_v, encryption_key, message, theta);
        if (!vectors_are_equal(&u, &other_u) || !vectors_are_equal(&v, &other_v))
            return TEST_FAILURE;

        hqc_pke_decrypt(decrypted, decryption_key, &u, &v);
        hqc_pke_decrypt_not_constant_time(other_decrypted, decryption_key, &u, &v);
        if (memcmp(decrypted, message, HQC_K) != 0 || memcmp(other_decrypted, message, HQC_K) != 0)
            return TEST_FAILURE;

        // an arbitrary ciphertext is decrypted into the same (meaningless) message
        random_vector_not_secure(&u);
        hqc_pke_decrypt(decrypted, decryption_key, &u, &v);
        hqc_pke_decrypt_not_constant_time(other_decrypted, decryption_key, &u, &v);
        if (memcmp(decrypted, other_decrypted, HQC_K) != 0)
            return TEST_FAILURE;
    }
    return TEST_SUCCESS;
}

static uint8_t decapsulations_agree(uint8_t shared_secret[HQC_SHARED_SECRET_BYTE_SIZE],
                                    const uint8_t secret_key[HQC_SECRET_KEY_BYTE_SIZE],
                                    const uint8_t ct[HQC_CIPHERTEXT_BYTE_SIZE]) {
    uint8_t other_shared_secret[HQC_SHARED_SECRET_BYTE_SIZE];

    if (hqc_kem_decapsulate(shared_secret, secret_key, ct) != SUCCESS
        || hqc_kem_decapsulate_not_constant_time(other_shared_secret, secret_key, ct) != SUCCESS)
        return 0;
    return memcmp(shared_secret, other_shared_secret, HQC_SHARED_SECRET_BYTE_SIZE) == 0;
}

// key generation, encapsulation, and decapsulation of valid and of invalid ciphertexts:
// the two decapsulations must return the same shared secret in all the cases
int8_t test_hqc_kem_pair() {
    static uint8_t other_public_key[HQC_PUBLIC_KEY_BYTE_SIZE], other_ciphertext[HQC_CIPHERTEXT_BYTE_SIZE];
    // modified bytes: in u, the unused bits of the last byte of u, in v, in the salt, the first and the last byte
    const uint16_t positions[6] = {100, HQC_VECTOR_BYTE_SIZE - 1, HQC_VECTOR_BYTE_SIZE + 1000,
                                   HQC_CIPHERTEXT_BYTE_SIZE - 5, 0, HQC_CIPHERTEXT_BYTE_SIZE - 1};
    const uint8_t masks[6] = {0x01, 0x80, 0x10, 0x04, 0xFF, 0x80};
    uint8_t seed[HQC_SEED_BYTE_SIZE], secret_key[HQC_SECRET_KEY_BYTE_SIZE], other_secret_key[HQC_SECRET_KEY_BYTE_SIZE];
    uint8_t message[HQC_K], salt[HQC_SALT_BYTE_SIZE];
    uint8_t shared_secret[HQC_SHARED_SECRET_BYTE_SIZE], other_shared_secret[HQC_SHARED_SECRET_BYTE_SIZE];
    uint8_t decapsulated[HQC_SHARED_SECRET_BYTE_SIZE];

    for (uint16_t i = 0; i < 3; ++i) {
        random_bytes_not_secure(seed, HQC_SEED_BYTE_SIZE);
        random_bytes_not_secure(message, HQC_K);
        random_bytes_not_secure(salt, HQC_SALT_BYTE_SIZE);

        hqc_kem_keygen(public_key, secret_key, seed);
        hqc_kem_keygen_not_constant_time(other_public_key, other_secret_key, seed);
        if (memcmp(public_key, other_public_key, HQC_PUBLIC_KEY_BYTE_SIZE) != 0
            || memcmp(secret_key, other_secret_key, HQC_SECRET_KEY_BYTE_SIZE) != 0)
            return TEST_FAILURE;

        hqc_kem_encapsulate(shared_secret, ciphertext, public_key, message, salt);
        hqc_kem_encapsulate_not_constant_time(other_shared_secret, other_ciphertext, public_key, message, salt);
        if (memcmp(ciphertext, other_ciphertext, HQC_CIPHERTEXT_BYTE_SIZE) != 0
            || memcmp(shared_secret, other_shared_secret, HQC_SHARED_SECRET_BYTE_SIZE) != 0)
            return TEST_FAILURE;

        // valid ciphertext
        if (!decapsulations_agree(decapsulated, secret_key, ciphertext)
            || memcmp(decapsulated, shared_secret, HQC_SHARED_SECRET_BYTE_SIZE) != 0)
            return TEST_FAILURE;
        // slightly modified ciphertexts: decrypted into the same message, but rejected
        for (uint8_t j = 0; j < 6; ++j) {
            ciphertext[positions[j]] ^= masks[j];
            if (!decapsulations_agree(decapsulated, secret_key, ciphertext)
                || memcmp(decapsulated, shared_secret, HQC_SHARED_SECRET_BYTE_SIZE) == 0)
                return TEST_FAILURE;
            ciphertext[positions[j]] ^= masks[j];
        }
        // arbitrary ciphertext: decryption failure, the decoders receive a word with too many errors
        random_bytes_not_secure(other_ciphertext, HQC_CIPHERTEXT_BYTE_SIZE);
        if (!decapsulations_agree(decapsulated, secret_key, other_ciphertext))
            return TEST_FAILURE;
        // all-zero ciphertext, and valid ciphertext for another key
        memset(other_ciphertext, 0, HQC_CIPHERTEXT_BYTE_SIZE);
        if (!decapsulations_agree(decapsulated, secret_key, other_ciphertext))
            return TEST_FAILURE;
        seed[5] ^= 0x40;
        hqc_kem_keygen(other_public_key, other_secret_key, seed);
        if (!decapsulations_agree(decapsulated, other_secret_key, ciphertext)
            || memcmp(decapsulated, shared_secret, HQC_SHARED_SECRET_BYTE_SIZE) == 0)
            return TEST_FAILURE;
    }
    return TEST_SUCCESS;
}
