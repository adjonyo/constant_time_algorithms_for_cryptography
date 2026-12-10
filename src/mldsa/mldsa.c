#include <main/constants.h>

#include "mldsa.h"
#include "../sha3/sha3.h"
#include "../utils/utils.h"

// ML-DSA (FIPS 204). The names in the comments (ExpandA, SampleInBall, w1Encode, ...) are the ones of the standard.
//
// What is secret: the seed xi of the key generation, the secret key (K, s1, s2, t0), the per-signature
// randomness rnd, and every intermediate value of the signature (rho'', the mask y, w, w1, the challenge
// of a rejected attempt, c * s1, c * s2, ...). What is public: the public key (rho, t1), tr, the matrix A,
// the message representative mu, and the signature which is finally output (c~, z, h).

#define Q MLDSA_MODULUS
#define N MLDSA_DEGREE
#define D MLDSA_DROPPED_BITS

// -q^-1 would also work: this is q^-1 mod 2^32
#define MLDSA_Q_INVERSE 58728449u
// 2^64 / 256 mod q: the inverse transform multiplies by 2^32 / 256
#define MLDSA_INVERSE_NTT_FACTOR 41978

// size of the seeds rho and K, and of rho' and rho''
#define MLDSA_RHO_BYTE_SIZE 32u
#define MLDSA_KEY_BYTE_SIZE 32u
#define MLDSA_T1_BITS 10u
#define MLDSA_T1_PACKED_BYTE_SIZE 320u
#define MLDSA_T0_PACKED_BYTE_SIZE 416u
// largest size of w1Encode(w1): 8 polynomials of 4 bits per coefficient (ML-DSA-87)
#define MLDSA_MAX_W1_PACKED_BYTE_SIZE 1024u

// Parameter sets (FIPS 204, table 1)

const mldsa_parameters_t mldsa_parameters_44 = {
        .k = 4, .l = 4, .eta = 2, .eta_bits = 3, .tau = 39, .beta = 78,
        .gamma1 = 1 << 17, .gamma1_bits = 18, .gamma2 = MLDSA_GAMMA2_88, .w1_bits = 6, .omega = 80,
        .challenge_byte_size = 32,
        .public_key_byte_size = MLDSA_44_PUBLIC_KEY_BYTE_SIZE,
        .secret_key_byte_size = MLDSA_44_SECRET_KEY_BYTE_SIZE,
        .signature_byte_size = MLDSA_44_SIGNATURE_BYTE_SIZE
};

const mldsa_parameters_t mldsa_parameters_65 = {
        .k = 6, .l = 5, .eta = 4, .eta_bits = 4, .tau = 49, .beta = 196,
        .gamma1 = 1 << 19, .gamma1_bits = 20, .gamma2 = MLDSA_GAMMA2_32, .w1_bits = 4, .omega = 55,
        .challenge_byte_size = 48,
        .public_key_byte_size = MLDSA_65_PUBLIC_KEY_BYTE_SIZE,
        .secret_key_byte_size = MLDSA_65_SECRET_KEY_BYTE_SIZE,
        .signature_byte_size = MLDSA_65_SIGNATURE_BYTE_SIZE
};

const mldsa_parameters_t mldsa_parameters_87 = {
        .k = 8, .l = 7, .eta = 2, .eta_bits = 3, .tau = 60, .beta = 120,
        .gamma1 = 1 << 19, .gamma1_bits = 20, .gamma2 = MLDSA_GAMMA2_32, .w1_bits = 4, .omega = 75,
        .challenge_byte_size = 64,
        .public_key_byte_size = MLDSA_87_PUBLIC_KEY_BYTE_SIZE,
        .secret_key_byte_size = MLDSA_87_SECRET_KEY_BYTE_SIZE,
        .signature_byte_size = MLDSA_87_SIGNATURE_BYTE_SIZE
};

// Memory cleaning

// utils_secure_zero takes a 16-bit length: larger buffers are erased in chunks
static void mldsa_secure_zero(void *buffer, size_t len) {
    uint8_t *p = buffer;

    while (len > 0x8000u) {
        utils_secure_zero(p, 0x8000u);
        p += 0x8000u;
        len -= 0x8000u;
    }
    utils_secure_zero(p, (uint16_t) len);
}

// Arithmetic modulo q
//
// A coefficient is a signed 32-bit representative, not always in [0, q): each function states the range
// it expects and returns. The operators / and % are never applied to a coefficient. The right shift of a
// negative integer is assumed to be an arithmetic shift (it is with every usual compiler).

// return a * 2^-32 mod q, in (-q, q), for |a| < 2^31 * q
int32_t mldsa_montgomery_reduce(int64_t a) {
    // t = a * q^-1 mod 2^32, as a signed integer: a - t * q is a multiple of 2^32
    int32_t t = (int32_t) ((uint32_t) (uint64_t) a * MLDSA_Q_INVERSE);

    return (int32_t) ((a - (int64_t) t * Q) >> 32u);
}

// return a representative of a mod q in [-6283008, 6283008], for a <= 2^31 - 2^22 - 1.
// As q = 2^23 - 2^13 + 1, the quotient of a by q is approximated by t = round(a / 2^23):
// a - t * q = (a - t * 2^23) + t * (2^13 - 1), where the first term is in [-2^22, 2^22) and |t| <= 2^8
int32_t mldsa_reduce(int32_t a) {
    int32_t t = (a + (1 << 22u)) >> 23u;

    return a - t * Q;
}

// return a mod q in [0, q), for a <= 2^31 - 2^22 - 1
int32_t mldsa_freeze(int32_t a) {
    a = mldsa_reduce(a);
    // a >> 31 is all ones if a is negative, zero otherwise: q is added without any branch on the sign
    a += (a >> 31u) & Q;
    return a;
}

// NOT CONSTANT TIME: the operator % is usually compiled as a division instruction, whose execution time
// depends on the value of its operands, and the sign of the (secret) remainder is tested by a branch.
// Same output as mldsa_freeze, which uses a shift, a multiplication and a mask instead
int32_t mldsa_freeze_not_constant_time(int32_t a) {
    int32_t r = a % Q;

    if (r < 0)
        r += Q;
    return r;
}

// return a mod q in [-(q-1)/2, (q-1)/2], for a <= 2^31 - 2^22 - 1
int32_t mldsa_center(int32_t a) {
    a = mldsa_freeze(a);
    // the subtraction is negative, and the mask all ones, exactly when a > (q-1)/2
    a -= (((Q - 1) / 2 - a) >> 31u) & Q;
    return a;
}

// NOT CONSTANT TIME: a division instruction (%) on the secret a, and a branch on the comparison of the
// secret residue with (q-1)/2. Same output as mldsa_center, which subtracts q through a mask
int32_t mldsa_center_not_constant_time(int32_t a) {
    int32_t r = mldsa_freeze_not_constant_time(a);

    if (r > (Q - 1) / 2)
        r -= Q;
    return r;
}

// Number theoretic transform

// zetas[i] = 2^32 * 1753^(brv(i)) mod q, in [-(q-1)/2, (q-1)/2], where 1753 is a primitive 512-th root
// of unity modulo q and brv reverses the 8 bits of i (FIPS 204, appendix B, in the Montgomery domain)
static const int32_t mldsa_zetas[N] = {
        -4186625,    25847, -2608894,  -518909,   237124,  -777960,  -876248,   466468,
         1826347,  2353451,  -359251, -2091905,  3119733, -2884855,  3111497,  2680103,
         2725464,  1024112, -1079900,  3585928,  -549488, -1119584,  2619752, -2108549,
        -2118186, -3859737, -1399561, -3277672,  1757237,   -19422,  4010497,   280005,
         2706023,    95776,  3077325,  3530437, -1661693, -3592148, -2537516,  3915439,
        -3861115, -3043716,  3574422, -2867647,  3539968,  -300467,  2348700,  -539299,
        -1699267, -1643818,  3505694, -3821735,  3507263, -2140649, -1600420,  3699596,
          811944,   531354,   954230,  3881043,  3900724, -2556880,  2071892, -2797779,
        -3930395, -1528703, -3677745, -3041255, -1452451,  3475950,  2176455, -1585221,
        -1257611,  1939314, -4083598, -1000202, -3190144, -3157330, -3632928,   126922,
         3412210,  -983419,  2147896,  2715295, -2967645, -3693493,  -411027, -2477047,
         -671102, -1228525,   -22981, -1308169,  -381987,  1349076,  1852771, -1430430,
        -3343383,   264944,   508951,  3097992,    44288, -1100098,   904516,  3958618,
        -3724342,    -8578,  1653064, -3249728,  2389356,  -210977,   759969, -1316856,
          189548, -3553272,  3159746, -1851402, -2409325,  -177440,  1315589,  1341330,
         1285669, -1584928,  -812732, -1439742, -3019102, -3881060, -3628969,  3839961,
         2091667,  3407706,  2316500,  3817976, -3342478,  2244091, -2446433, -3562462,
          266997,  2434439, -1235728,  3513181, -3520352, -3759364, -1197226, -3193378,
          900702,  1859098,   909542,   819034,   495491, -1613174,   -43260,  -522500,
         -655327, -3122442,  2031748,  3207046, -3556995,  -525098,  -768622, -3595838,
          342297,   286988, -2437823,  4108315,  3437287, -3342277,  1735879,   203044,
         2842341,  2691481, -2590150,  1265009,  4055324,  1247620,  2486353,  1595974,
        -3767016,  1250494,  2635921, -3548272, -2994039,  1869119,  1903435, -1050970,
        -1333058,  1237275, -3318210, -1430225,  -451100,  1312455,  3306115, -1962642,
        -1279661,  1917081, -2546312, -1374803,  1500165,   777191,  2235880,  3406031,
         -542412, -2831860, -1671176, -1846953, -2584293, -3724270,   594136, -3776993,
        -2013608,  2432395,  2454455,  -164721,  1957272,  3369112,   185531, -1207385,
        -3183426,   162844,  1616392,  3014001,   810149,  1652634, -3694233, -1799107,
        -3038916,  3523897,  3866901,   269760,  2213111,  -975884,  1717735,   472078,
         -426683,  1723600, -1803090,  1910376, -1667432, -1104333,  -260646, -3833893,
        -2939036, -2235985,  -420899, -2286327,   183443,  -976891,  1612842, -3545687,
         -554416,  3919660,   -48306, -1362209,  3937738,  1400424,  -846154,  1976782
};

// in place forward transform: input coefficients in (-q, q), output coefficients in (-9q, 9q).
// Eight layers of Cooley-Tukey butterflies: each layer adds at most q to the absolute value of a coefficient
uint8_t mldsa_ntt(mldsa_polynomial_t *a) {
    uint16_t k = 0;
    int32_t zeta, t;

    for (uint16_t len = N / 2; len > 0; len >>= 1u) {
        for (uint16_t start = 0; start < N; start = (uint16_t) (start + 2 * len)) {
            zeta = mldsa_zetas[++k];
            for (uint16_t j = start; j < start + len; ++j) {
                t = mldsa_montgomery_reduce((int64_t) zeta * a->coefficients[j + len]);
                a->coefficients[j + len] = a->coefficients[j] - t;
                a->coefficients[j] = a->coefficients[j] + t;
            }
        }
    }
    return SUCCESS;
}

// in place inverse transform, including a multiplication by 2^32:
// input coefficients in (-q, q), output coefficients in (-q, q).
// Eight layers of Gentleman-Sande butterflies: the sums are not reduced, they stay below 256 * q < 2^31
uint8_t mldsa_inverse_ntt(mldsa_polynomial_t *a) {
    uint16_t k = N;
    int32_t zeta, t;

    for (uint16_t len = 1; len < N; len <<= 1u) {
        for (uint16_t start = 0; start < N; start = (uint16_t) (start + 2 * len)) {
            zeta = -mldsa_zetas[--k];
            for (uint16_t j = start; j < start + len; ++j) {
                t = a->coefficients[j];
                a->coefficients[j] = t + a->coefficients[j + len];
                a->coefficients[j + len] = t - a->coefficients[j + len];
                a->coefficients[j + len] = mldsa_montgomery_reduce((int64_t) zeta * a->coefficients[j + len]);
            }
        }
    }
    for (uint16_t j = 0; j < N; ++j)
        a->coefficients[j] = mldsa_montgomery_reduce((int64_t) MLDSA_INVERSE_NTT_FACTOR * a->coefficients[j]);
    return SUCCESS;
}

// c = a * b * 2^-32, coefficient by coefficient (product of two polynomials in the NTT domain).
// The factor 2^-32 is cancelled by the factor 2^32 of mldsa_inverse_ntt
uint8_t mldsa_pointwise_multiply(mldsa_polynomial_t *c, const mldsa_polynomial_t *a, const mldsa_polynomial_t *b) {
    for (uint16_t i = 0; i < N; ++i)
        c->coefficients[i] = mldsa_montgomery_reduce((int64_t) a->coefficients[i] * b->coefficients[i]);
    return SUCCESS;
}

// Rounding

// Power2Round: write a = a1 * 2^13 + a0, with a0 in (-2^12, 2^12], for a in [0, q): return a1 and set *a0.
// The division by a power of two is a shift
int32_t mldsa_power2round(int32_t *a0, int32_t a) {
    int32_t a1 = (a + (1 << (D - 1u)) - 1) >> D;

    *a0 = a - a1 * (1 << D);
    return a1;
}

// NOT CONSTANT TIME: Power2Round as it is written in FIPS 204 (algorithm 35), with % and / and a branch
// on the secret remainder (a is a coefficient of t, whose low part t0 is secret). A compiler usually turns a
// division by a power of two into shifts, but nothing guarantees it, and the branch remains
int32_t mldsa_power2round_not_constant_time(int32_t *a0, int32_t a) {
    // a0 = a mod+- 2^d
    *a0 = a % (1 << D);
    if (*a0 > (1 << (D - 1u)))
        *a0 -= 1 << D;
    return (a - *a0) / (1 << D);
}

// Decompose: write a = a1 * 2 * gamma2 + a0, with a0 in (-gamma2, gamma2], for a in [0, q), except that
// a1 = (q - 1) / (2 * gamma2) is replaced by a1 = 0, a0 = a0 - 1: return a1 (HighBits) and set *a0 (LowBits).
// a is secret during the signature (it is a coefficient of w or of w - c * s2), and the standard defines
// a0 and a1 with a Euclidean division by 2 * gamma2. A division instruction is not constant time, and a
// compiler may emit one even for a constant divisor: the quotient is computed by a multiplication and shifts.
// As 2 * gamma2 = 2^7 * m, with m = 1488 or 4092, a1 = round(ceil(a / 2^7) / m), and the rounded division by m
// is a multiplication by 11275 ~ 2^24 / 1488 or by 1025 ~ 2^22 / 4092. The result is exact for every a in [0, q):
// this is checked exhaustively in the tests. gamma2 is a public parameter: branching on it leaks nothing.
int32_t mldsa_decompose(int32_t *a0, int32_t a, int32_t gamma2) {
    int32_t a1 = (a + 127) >> 7u;

    if (gamma2 == MLDSA_GAMMA2_32) {
        a1 = (a1 * 1025 + (1 << 21u)) >> 22u;
        // a1 is in [0, 16], and 16 wraps to 0
        a1 &= 15;
    } else {
        a1 = (a1 * 11275 + (1 << 23u)) >> 24u;
        // a1 is in [0, 44], and 44 wraps to 0: the mask is all ones exactly when a1 > 43
        a1 ^= ((43 - a1) >> 31u) & a1;
    }
    *a0 = a - a1 * 2 * gamma2;
    // if a0 > (q-1)/2 (which only happens when a1 has wrapped to 0) then a0 = a0 - q
    *a0 -= (((Q - 1) / 2 - *a0) >> 31u) & Q;
    return a1;
}

// NOT CONSTANT TIME: Decompose as it is written in FIPS 204 (algorithm 36). The secret a is the operand
// of % and /, which may be compiled as division instructions with an operand-dependent execution time, and
// two branches depend on it (the centering of the remainder, and the special case a - a0 = q - 1)
int32_t mldsa_decompose_not_constant_time(int32_t *a0, int32_t a, int32_t gamma2) {
    // a0 = a mod+- 2 * gamma2
    *a0 = a % (2 * gamma2);
    if (*a0 > gamma2)
        *a0 -= 2 * gamma2;
    if (a - *a0 == Q - 1) {
        *a0 -= 1;
        return 0;
    }
    return (a - *a0) / (2 * gamma2);
}

// MakeHint: return 1 if the high bits of a and b differ, 0 otherwise (a and b in [0, q)).
// In the signature, a = w - c * s2 and b = w - c * s2 + c * t0: this is MakeHint(-c * t0, b) of FIPS 204.
// a and b are secret as long as the signing attempt is not accepted: the comparison has no branch
uint32_t mldsa_make_hint(int32_t a, int32_t b, int32_t gamma2) {
    int32_t a0, b0;
    int32_t a1 = mldsa_decompose(&a0, a, gamma2);
    int32_t b1 = mldsa_decompose(&b0, b, gamma2);

    return 1u ^ (uint32_t) utils_are_equal_uint32_t((uint32_t) a1, (uint32_t) b1);
}

// NOT CONSTANT TIME: the high bits are computed with / and % (mldsa_decompose_not_constant_time), and the
// comparison of the two secret values may be compiled as a branch
uint32_t mldsa_make_hint_not_constant_time(int32_t a, int32_t b, int32_t gamma2) {
    int32_t a0, b0;

    if (mldsa_decompose_not_constant_time(&a0, a, gamma2) != mldsa_decompose_not_constant_time(&b0, b, gamma2))
        return 1;
    return 0;
}

// UseHint: return the high bits of r, corrected by the hint (r in [0, q)).
// NOT CONSTANT TIME: it branches on the hint and on the sign of the low bits. It is only used by the
// verification, where r is computed from the public key and from the signature.
int32_t mldsa_use_hint_not_constant_time(uint32_t hint, int32_t r, int32_t gamma2) {
    int32_t r0;
    int32_t r1 = mldsa_decompose(&r0, r, gamma2);
    // number of possible values of the high bits
    int32_t m = (Q - 1) / (2 * gamma2);

    if (hint == 0)
        return r1;
    if (r0 > 0)
        return (r1 == m - 1) ? 0 : r1 + 1;
    return (r1 == 0) ? m - 1 : r1 - 1;
}

// return 1 if the absolute value of a coefficient of a is greater than or equal to bound, 0 otherwise.
// The coefficients must be in [-(q-1)/2, (q-1)/2].
// The coefficients are secret when the signing attempt is rejected: all of them are scanned and the
// results are accumulated, so that neither the position nor the number of the large coefficients leaks.
// The absolute value is computed with a mask, without any branch on the sign
uint32_t mldsa_check_norm(const mldsa_polynomial_t *a, int32_t bound) {
    uint32_t exceeds = 0;
    int32_t sign, absolute_value;

    for (uint16_t i = 0; i < N; ++i) {
        // sign is all ones if the coefficient is negative, zero otherwise
        sign = a->coefficients[i] >> 31u;
        absolute_value = (a->coefficients[i] ^ sign) - sign;
        // the subtraction is negative exactly when absolute_value >= bound
        exceeds |= (uint32_t) (bound - 1 - absolute_value) >> 31u;
    }
    return exceeds;
}

// NOT CONSTANT TIME: as in the reference implementations, the scan stops at the first coefficient which is
// too large, and the absolute value is computed with a branch on the sign. The number of iterations reveals
// the position of the first large coefficient of a polynomial (z, r0 or c * t0 of a rejected signing attempt),
// and the branch reveals the sign of each coefficient which is read
uint32_t mldsa_check_norm_not_constant_time(const mldsa_polynomial_t *a, int32_t bound) {
    int32_t absolute_value;

    for (uint16_t i = 0; i < N; ++i) {
        absolute_value = a->coefficients[i];
        if (absolute_value < 0)
            absolute_value = -absolute_value;
        if (absolute_value >= bound)
            return 1;
    }
    return 0;
}

// Bit packing
//
// The positions and the lengths only depend on the parameter set: only the values are secret.

// SimpleBitPack: pack the coefficients of a, which are in [0, 2^bits), with 'bits' bits per coefficient
static void mldsa_simple_bit_pack(uint8_t *output, const mldsa_polynomial_t *a, uint8_t bits) {
    uint64_t accumulator = 0;
    uint8_t accumulated_bits = 0;

    for (uint16_t i = 0; i < N; ++i) {
        accumulator |= (uint64_t) (uint32_t) a->coefficients[i] << accumulated_bits;
        accumulated_bits = (uint8_t) (accumulated_bits + bits);
        while (accumulated_bits >= 8) {
            *output++ = (uint8_t) accumulator;
            accumulator >>= 8u;
            accumulated_bits = (uint8_t) (accumulated_bits - 8);
        }
    }
}

// SimpleBitUnpack: the coefficients of a are in [0, 2^bits)
static void mldsa_simple_bit_unpack(mldsa_polynomial_t *a, const uint8_t *input, uint8_t bits) {
    uint64_t accumulator = 0;
    uint8_t accumulated_bits = 0;

    for (uint16_t i = 0; i < N; ++i) {
        while (accumulated_bits < bits) {
            accumulator |= (uint64_t) *input++ << accumulated_bits;
            accumulated_bits = (uint8_t) (accumulated_bits + 8);
        }
        a->coefficients[i] = (int32_t) (accumulator & ((1u << bits) - 1u));
        accumulator >>= bits;
        accumulated_bits = (uint8_t) (accumulated_bits - bits);
    }
}

// BitPack: pack the coefficients of a, which are in (upper - 2^bits, upper]: the value upper - a is stored
static void mldsa_bit_pack(uint8_t *output, const mldsa_polynomial_t *a, uint8_t bits, int32_t upper) {
    mldsa_polynomial_t t;

    for (uint16_t i = 0; i < N; ++i)
        t.coefficients[i] = upper - a->coefficients[i];
    mldsa_simple_bit_pack(output, &t, bits);
    mldsa_secure_zero(&t, sizeof(t));
}

// BitUnpack: the coefficients of a are in (upper - 2^bits, upper]
static void mldsa_bit_unpack(mldsa_polynomial_t *a, const uint8_t *input, uint8_t bits, int32_t upper) {
    mldsa_simple_bit_unpack(a, input, bits);
    for (uint16_t i = 0; i < N; ++i)
        a->coefficients[i] = upper - a->coefficients[i];
}

// HintBitPack: the positions of the ones of each polynomial, then the cumulated number of ones after each
// polynomial. NOT CONSTANT TIME, and it does not need to be: the hint is part of the signature. It is
// only called once the signing attempt is accepted. There are at most omega ones
static void mldsa_hint_pack_not_constant_time(uint8_t *output, const uint8_t hint[MLDSA_MAX_K][N],
                                              const mldsa_parameters_t *parameters) {
    uint16_t index = 0;

    for (uint16_t i = 0; i < (uint16_t) (parameters->omega + parameters->k); ++i)
        output[i] = 0;
    for (uint8_t i = 0; i < parameters->k; ++i) {
        for (uint16_t j = 0; j < N; ++j) {
            if (hint[i][j] != 0)
                output[index++] = (uint8_t) j;
        }
        output[parameters->omega + i] = (uint8_t) index;
    }
}

// HintBitUnpack: return FAILURE if the encoding is not the canonical one (positions not in increasing order,
// too many ones, non-zero padding): this is needed for the strong unforgeability of the scheme.
// NOT CONSTANT TIME: the signature is public
static uint8_t mldsa_hint_unpack_not_constant_time(uint8_t hint[MLDSA_MAX_K][N], const uint8_t *input,
                                                   const mldsa_parameters_t *parameters) {
    uint16_t index = 0, first, last;

    for (uint8_t i = 0; i < parameters->k; ++i) {
        for (uint16_t j = 0; j < N; ++j)
            hint[i][j] = 0;
    }
    for (uint8_t i = 0; i < parameters->k; ++i) {
        last = input[parameters->omega + i];
        if (last < index || last > parameters->omega)
            return FAILURE;
        first = index;
        while (index < last) {
            if (index > first && input[index - 1] >= input[index])
                return FAILURE;
            hint[i][input[index]] = 1;
            index++;
        }
    }
    for (uint16_t i = index; i < parameters->omega; ++i) {
        if (input[i] != 0)
            return FAILURE;
    }
    return SUCCESS;
}

// Sampling

// RejNTTPoly: sample a polynomial with uniform coefficients in [0, q) from SHAKE128(rho || column || row).
// NOT CONSTANT TIME, and it does not need to be: the matrix A is public (rho is part of the public key)
static void mldsa_sample_uniform_not_constant_time(mldsa_polynomial_t *a, const uint8_t rho[MLDSA_RHO_BYTE_SIZE],
                                                   uint8_t column, uint8_t row) {
    sha3_context_t context;
    uint8_t block[SHA3_SHAKE128_RATE];
    const uint8_t indices[2] = {column, row};
    uint16_t count = 0;
    int32_t t;

    sha3_init(&context, SHA3_SHAKE128_RATE);
    sha3_absorb(&context, rho, MLDSA_RHO_BYTE_SIZE);
    sha3_absorb(&context, indices, 2);
    sha3_finalize(&context, SHA3_DOMAIN_SHAKE);
    while (count < N) {
        // the rate, 168, is a multiple of 3
        sha3_squeeze(&context, block, SHA3_SHAKE128_RATE);
        for (uint16_t i = 0; i < SHA3_SHAKE128_RATE && count < N; i = (uint16_t) (i + 3)) {
            // CoeffFromThreeBytes: an integer of 23 bits, rejected if it is not smaller than q
            t = (int32_t) block[i] | ((int32_t) block[i + 1] << 8u) | ((int32_t) (block[i + 2] & 0x7Fu) << 16u);
            if (t < Q)
                a->coefficients[count++] = t;
        }
    }
}

// ExpandA: the k x l matrix A, directly in the NTT domain
static void mldsa_expand_a(mldsa_polynomial_t a[MLDSA_MAX_K][MLDSA_MAX_L], const uint8_t rho[MLDSA_RHO_BYTE_SIZE],
                           const mldsa_parameters_t *parameters) {
    for (uint8_t i = 0; i < parameters->k; ++i) {
        for (uint8_t j = 0; j < parameters->l; ++j)
            mldsa_sample_uniform_not_constant_time(&a[i][j], rho, j, i);
    }
}

// return b mod 5, for b in [0, 256), without any division:
// floor(b / 5) = floor(b * 205 / 2^10), as 205 / 2^10 is slightly larger than 1 / 5 (checked exhaustively in the tests)
uint32_t mldsa_mod_5(uint32_t b) {
    return b - 5u * ((b * 205u) >> 10u);
}

// NOT CONSTANT TIME: the operator % on the secret half byte b may be compiled as a division instruction.
// (Compilers usually replace a division by the constant 5 by a multiplication, but this depends on the
// compiler, on its options and on the target: mldsa_mod_5 does it explicitly.)
uint32_t mldsa_mod_5_not_constant_time(uint32_t b) {
    return b % 5u;
}

// CoeffFromHalfByte, without the rejection: return the coefficient of [-eta, eta] encoded by the half byte b,
// i.e. 2 - (b mod 5) if eta = 2 (b < 15) and 4 - b if eta = 4 (b < 9).
// b is secret; eta is a public parameter
int32_t mldsa_coefficient_from_half_byte(uint32_t b, uint8_t eta) {
    if (eta == 2)
        return 2 - (int32_t) mldsa_mod_5(b);
    return 4 - (int32_t) b;
}

// NOT CONSTANT TIME: CoeffFromHalfByte as it is written in FIPS 204 (algorithm 15), with b mod 5 computed
// by the operator % on the secret half byte
int32_t mldsa_coefficient_from_half_byte_not_constant_time(uint32_t b, uint8_t eta) {
    if (eta == 2)
        return 2 - (int32_t) (b % 5u);
    return 4 - (int32_t) b;
}

// RejBoundedPoly: sample a polynomial with coefficients in [-eta, eta] from SHAKE256(seed || nonce).
// The coefficients are secret (they are the coefficients of s1 and s2). The half bytes which are too large
// are rejected with a branch: this reveals, through the execution time, which half bytes of the output
// of SHAKE256 were rejected, and nothing else. A rejected half byte is discarded, and the accepted ones
// are independent of it (they are other bits of the output of the hash function), so that the
// accept/reject pattern is independent of the coefficients which are kept. The mapping from an accepted
// half byte to a coefficient has no branch, no table and no division.
// variable_time is a public flag: it selects the mapping used by mldsa_keygen_internal_not_constant_time.
static void mldsa_sample_bounded(mldsa_polynomial_t *a, const uint8_t seed[MLDSA_HASH_BYTE_SIZE], uint16_t nonce,
                                 uint8_t eta, uint8_t variable_time) {
    int32_t (*const coefficient_from_half_byte)(uint32_t, uint8_t) =
            variable_time ? mldsa_coefficient_from_half_byte_not_constant_time : mldsa_coefficient_from_half_byte;
    sha3_context_t context;
    uint8_t block[SHA3_SHAKE256_RATE];
    const uint8_t nonce_bytes[2] = {(uint8_t) nonce, (uint8_t) (nonce >> 8u)};
    // a half byte is accepted if it is smaller than this bound
    const uint32_t bound = (eta == 2) ? 15u : 9u;
    uint16_t count = 0;
    uint32_t half_byte;

    sha3_init(&context, SHA3_SHAKE256_RATE);
    sha3_absorb(&context, seed, MLDSA_HASH_BYTE_SIZE);
    sha3_absorb(&context, nonce_bytes, 2);
    sha3_finalize(&context, SHA3_DOMAIN_SHAKE);
    while (count < N) {
        sha3_squeeze(&context, block, SHA3_SHAKE256_RATE);
        for (uint16_t i = 0; i < SHA3_SHAKE256_RATE && count < N; ++i) {
            half_byte = block[i] & 0x0Fu;
            if (half_byte < bound)
                a->coefficients[count++] = coefficient_from_half_byte(half_byte, eta);
            half_byte = block[i] >> 4u;
            if (half_byte < bound && count < N)
                a->coefficients[count++] = coefficient_from_half_byte(half_byte, eta);
        }
    }
    mldsa_secure_zero(&context, sizeof(context));
    mldsa_secure_zero(block, sizeof(block));
}

// one polynomial of ExpandMask: the coefficients, in (-gamma1, gamma1], are unpacked from a fixed number
// of bytes of SHAKE256(seed || nonce). There is no rejection: the function is constant time
static void mldsa_sample_mask(mldsa_polynomial_t *a, const uint8_t seed[MLDSA_HASH_BYTE_SIZE], uint16_t nonce,
                              const mldsa_parameters_t *parameters) {
    sha3_context_t context;
    // 20 bits per coefficient at most
    uint8_t buffer[N / 8u * 20u];
    const uint8_t nonce_bytes[2] = {(uint8_t) nonce, (uint8_t) (nonce >> 8u)};

    sha3_init(&context, SHA3_SHAKE256_RATE);
    sha3_absorb(&context, seed, MLDSA_HASH_BYTE_SIZE);
    sha3_absorb(&context, nonce_bytes, 2);
    sha3_finalize(&context, SHA3_DOMAIN_SHAKE);
    sha3_squeeze(&context, buffer, N / 8u * parameters->gamma1_bits);
    mldsa_bit_unpack(a, buffer, parameters->gamma1_bits, parameters->gamma1);
    mldsa_secure_zero(&context, sizeof(context));
    mldsa_secure_zero(buffer, sizeof(buffer));
}

// 0xFFFFFFFFFFFFFFFF if bit != 0, 0 otherwise
static uint64_t mldsa_mask_uint64_t(uint32_t bit) {
    uint64_t mask = utils_mask_uint32_t(bit);

    return (mask << 32u) | mask;
}

// the 256-bit word, in four 64-bit limbs, whose only non-zero bit is the bit 'position' (zero if
// position >= 256). The position is secret: 1 << position would be a shift by a secret amount, and
// one_hot[position / 64] a secret index. The bit is moved by six conditional shifts by public amounts
// (1, 2, 4, 8, 16, 32), selected by the bits of the position, and the limb is selected by masks
static void mldsa_one_hot(uint64_t one_hot[4], uint32_t position) {
    uint64_t bit = 1;

    for (uint8_t b = 0; b < 6; ++b)
        bit ^= mldsa_mask_uint64_t((position >> b) & 1u) & (bit ^ (bit << (1u << b)));
    for (uint32_t w = 0; w < 4; ++w)
        one_hot[w] = bit & mldsa_mask_uint64_t((uint32_t) utils_are_equal_uint32_t(w, position >> 6u));
}

// one step of SampleInBall: if j <= i < 256 then c[i] = c[j], c[j] = 1 or -1 according to the next sign bit,
// and the sign bit is consumed. Return 1 if j was accepted, 0 otherwise.
// The polynomial c, whose coefficients are in {-1, 0, 1}, is stored as two words of 256 bits:
// the non-zero coefficients, and the negative ones. i and j are secret: the bits i and j are read and
// written through one-hot masks applied to the whole words, never through an index
static uint32_t mldsa_sample_in_ball_step(uint64_t non_zero[4], uint64_t negative[4], uint32_t i, uint32_t j,
                                          uint64_t *signs) {
    uint32_t accept = (1u ^ (uint32_t) utils_is_less_than_uint32_t(i, j)) & (uint32_t) utils_is_less_than_uint32_t(i, N);
    uint64_t accept_mask = mldsa_mask_uint64_t(accept);
    uint64_t sign_mask = mldsa_mask_uint64_t((uint32_t) (*signs & 1u));
    uint64_t hot_i[4], hot_j[4];
    uint64_t non_zero_j = 0, negative_j = 0;

    mldsa_one_hot(hot_i, i);
    mldsa_one_hot(hot_j, j);
    // c_j = c[j], as two masks
    for (uint8_t w = 0; w < 4; ++w) {
        non_zero_j |= non_zero[w] & hot_j[w];
        negative_j |= negative[w] & hot_j[w];
    }
    non_zero_j = 0u - ((non_zero_j | (0u - non_zero_j)) >> 63u);
    negative_j = 0u - ((negative_j | (0u - negative_j)) >> 63u);

    for (uint8_t w = 0; w < 4; ++w) {
        // nothing is modified if j is rejected
        hot_i[w] &= accept_mask;
        hot_j[w] &= accept_mask;
        // c[i] = c[j]
        non_zero[w] = (non_zero[w] & ~hot_i[w]) | (hot_i[w] & non_zero_j);
        negative[w] = (negative[w] & ~hot_i[w]) | (hot_i[w] & negative_j);
        // c[j] = 1 or -1 (done after the previous assignment, as in the standard, in case i = j)
        non_zero[w] |= hot_j[w];
        negative[w] = (negative[w] & ~hot_j[w]) | (hot_j[w] & sign_mask);
    }
    // if accepted, move to the next sign bit: no shift by a secret amount
    *signs ^= accept_mask & (*signs ^ (*signs >> 1u));
    return accept;
}

// SampleInBall: sample the challenge polynomial c, with tau coefficients in {-1, 1} and the others equal
// to 0, from the commitment hash c~ (the seed).
//
// The challenge of an accepted signature is public, but the one of a rejected signing attempt is not:
// together with z = y + c * s1, which fails the norm check, it would give information on s1 (the security
// proofs only simulate the accepted attempts). The algorithm of the standard is a Fisher-Yates shuffle:
// for i = 256 - tau, ..., 255, draw a byte j until j <= i, then c[i] = c[j] and c[j] = +-1. It has
// two secret-dependent features: the memory accesses at the indices j, and the number of bytes drawn.
// Here:
// - c[i] and c[j] are accessed through masks covering the whole polynomial (mldsa_sample_in_ball_step);
// - a fixed number of bytes (two blocks of SHAKE256) is always processed. Each byte is used by the current
//   index i if it is accepted, and i advances by a masked increment; once i has reached 256 the remaining
//   bytes have no effect.
// A byte is accepted with a probability of at least 197/256: the probability that 264 bytes do not provide
// the tau <= 60 accepted bytes is smaller than 2^-250. In that case the function returns FAILURE, and
// SUCCESS otherwise: this status is computed without branch, and the caller decides what to do with it
// (the signature treats it as a rejected attempt, the verification refuses the signature). There is
// no secret-dependent branch at all in the function. When it returns SUCCESS, the output is exactly the
// one of the standard.
uint8_t mldsa_sample_in_ball(mldsa_polynomial_t *c, const uint8_t *seed, uint8_t seed_byte_size, uint8_t tau) {
    sha3_context_t context;
    uint8_t buffer[MLDSA_SAMPLE_IN_BALL_BYTE_SIZE];
    uint64_t non_zero[4] = {0}, negative[4] = {0};
    uint64_t signs = 0;
    uint32_t i = N - tau;
    int32_t is_non_zero, is_negative;

    sha3_init(&context, SHA3_SHAKE256_RATE);
    sha3_absorb(&context, seed, seed_byte_size);
    sha3_finalize(&context, SHA3_DOMAIN_SHAKE);
    // the first 8 bytes are the 64 sign bits (only the first tau are used)
    sha3_squeeze(&context, buffer, 8);
    for (uint8_t n = 0; n < 8; ++n)
        signs |= (uint64_t) buffer[n] << (8u * n);

    sha3_squeeze(&context, buffer, MLDSA_SAMPLE_IN_BALL_BYTE_SIZE);
    for (uint16_t n = 0; n < MLDSA_SAMPLE_IN_BALL_BYTE_SIZE; ++n)
        i += mldsa_sample_in_ball_step(non_zero, negative, i, buffer[n], &signs);

    // from the two words of 256 bits to the coefficients: the positions are public here
    for (uint16_t n = 0; n < N; ++n) {
        is_non_zero = (int32_t) ((non_zero[n / 64u] >> (n % 64u)) & 1u);
        is_negative = (int32_t) ((negative[n / 64u] >> (n % 64u)) & 1u);
        c->coefficients[n] = is_non_zero - 2 * is_negative;
    }

    mldsa_secure_zero(&context, sizeof(context));
    mldsa_secure_zero(buffer, sizeof(buffer));
    mldsa_secure_zero(non_zero, sizeof(non_zero));
    mldsa_secure_zero(negative, sizeof(negative));
    mldsa_secure_zero(&signs, sizeof(signs));
    // SUCCESS if the tau positions have been drawn
    return (uint8_t) utils_are_equal_uint32_t(i, N);
}

// NOT CONSTANT TIME: SampleInBall as it is written in FIPS 204 (algorithm 29) and in the reference
// implementations. The index j, derived from the commitment hash, is used as a memory address (c[j] is read
// and written): the cache reveals the positions of the non-zero coefficients of c. And the number of bytes
// drawn from SHAKE256 (the loop "until j <= i") varies with the seed. Both leak information on the challenge
// of a rejected signing attempt. Same output as mldsa_sample_in_ball (whenever the latter returns SUCCESS)
uint8_t mldsa_sample_in_ball_not_constant_time(mldsa_polynomial_t *c, const uint8_t *seed, uint8_t seed_byte_size,
                                               uint8_t tau) {
    sha3_context_t context;
    uint8_t signs[8], j;
    uint16_t sign_index;

    sha3_init(&context, SHA3_SHAKE256_RATE);
    sha3_absorb(&context, seed, seed_byte_size);
    sha3_finalize(&context, SHA3_DOMAIN_SHAKE);
    sha3_squeeze(&context, signs, 8);
    for (uint16_t n = 0; n < N; ++n)
        c->coefficients[n] = 0;
    for (uint16_t i = (uint16_t) (N - tau); i < N; ++i) {
        // rejection sampling of j in [0, i]
        do {
            sha3_squeeze(&context, &j, 1);
        } while (j > i);
        sign_index = (uint16_t) (i + tau - N);
        c->coefficients[i] = c->coefficients[j];
        c->coefficients[j] = ((signs[sign_index / 8u] >> (sign_index % 8u)) & 1u) ? -1 : 1;
    }
    return SUCCESS;
}

// Vectors and matrices

// w = NTT^-1(A * NTT(v)): the product of the matrix A, which is in the NTT domain, by the vector v.
// The coefficients of v must be in (-q, q), the ones of w are in (-q, q). v is secret (s1 or the mask y)
static void mldsa_matrix_multiply(mldsa_polynomial_t w[MLDSA_MAX_K], const mldsa_polynomial_t a[MLDSA_MAX_K][MLDSA_MAX_L],
                                  const mldsa_polynomial_t v[MLDSA_MAX_L], const mldsa_parameters_t *parameters) {
    mldsa_polynomial_t v_hat, product;

    for (uint8_t i = 0; i < parameters->k; ++i) {
        for (uint16_t n = 0; n < N; ++n)
            w[i].coefficients[n] = 0;
    }
    for (uint8_t j = 0; j < parameters->l; ++j) {
        v_hat = v[j];
        mldsa_ntt(&v_hat);
        for (uint8_t i = 0; i < parameters->k; ++i) {
            mldsa_pointwise_multiply(&product, &a[i][j], &v_hat);
            // each product is in (-q, q): the sum of l <= 7 products does not overflow
            for (uint16_t n = 0; n < N; ++n)
                w[i].coefficients[n] += product.coefficients[n];
        }
    }
    for (uint8_t i = 0; i < parameters->k; ++i) {
        for (uint16_t n = 0; n < N; ++n)
            w[i].coefficients[n] = mldsa_reduce(w[i].coefficients[n]);
        mldsa_inverse_ntt(&w[i]);
    }
    mldsa_secure_zero(&v_hat, sizeof(v_hat));
    mldsa_secure_zero(&product, sizeof(product));
}

// c = NTT^-1(a * b), for a and b in the NTT domain: coefficients in (-q, q)
static void mldsa_multiply(mldsa_polynomial_t *c, const mldsa_polynomial_t *a, const mldsa_polynomial_t *b) {
    mldsa_pointwise_multiply(c, a, b);
    mldsa_inverse_ntt(c);
}

// Key generation

// the key generation. variable_time is a public flag: if it is set, the three secret-dependent steps whose
// natural form is not constant time (the mapping of the half bytes to the coefficients of s1 and s2, the
// reduction of t modulo q and Power2Round) call their variable-time siblings. Everything else (hashing,
// ExpandA, the product A * s1 with the NTT, bit packing) is a fixed sequence of operations and is shared.
// public key: rho || t1.  secret key: rho || K || tr || s1 || s2 || t0
static uint8_t mldsa_keygen(uint8_t *public_key, uint8_t *secret_key, const uint8_t seed[MLDSA_SEED_BYTE_SIZE],
                            const mldsa_parameters_t *parameters, uint8_t variable_time) {
    static const uint16_t expanded_seed_byte_size = MLDSA_RHO_BYTE_SIZE + MLDSA_HASH_BYTE_SIZE + MLDSA_KEY_BYTE_SIZE;
    const uint8_t k = parameters->k, l = parameters->l;
    const uint8_t dimensions[2] = {k, l};
    const uint16_t eta_packed_byte_size = (uint16_t) (N / 8u * parameters->eta_bits);
    sha3_context_t context;
    uint8_t expanded_seed[MLDSA_RHO_BYTE_SIZE + MLDSA_HASH_BYTE_SIZE + MLDSA_KEY_BYTE_SIZE];
    const uint8_t *rho = expanded_seed;
    const uint8_t *rho_prime = expanded_seed + MLDSA_RHO_BYTE_SIZE;
    const uint8_t *key = expanded_seed + MLDSA_RHO_BYTE_SIZE + MLDSA_HASH_BYTE_SIZE;
    mldsa_polynomial_t a[MLDSA_MAX_K][MLDSA_MAX_L];
    mldsa_polynomial_t s1[MLDSA_MAX_L], s2[MLDSA_MAX_K], t[MLDSA_MAX_K];
    mldsa_polynomial_t t0, t1;
    uint8_t *secret_key_position;

    // (rho, rho', K) = H(xi || k || l)
    sha3_init(&context, SHA3_SHAKE256_RATE);
    sha3_absorb(&context, seed, MLDSA_SEED_BYTE_SIZE);
    sha3_absorb(&context, dimensions, 2);
    sha3_finalize(&context, SHA3_DOMAIN_SHAKE);
    sha3_squeeze(&context, expanded_seed, expanded_seed_byte_size);

    mldsa_expand_a(a, rho, parameters);
    // ExpandS
    for (uint8_t j = 0; j < l; ++j)
        mldsa_sample_bounded(&s1[j], rho_prime, j, parameters->eta, variable_time);
    for (uint8_t i = 0; i < k; ++i)
        mldsa_sample_bounded(&s2[i], rho_prime, (uint16_t) (l + i), parameters->eta, variable_time);

    // t = A * s1 + s2
    mldsa_matrix_multiply(t, (const mldsa_polynomial_t (*)[MLDSA_MAX_L]) a, s1, parameters);

    // secret key: rho || K || tr || s1 || s2 || t0 (tr is written once the public key is known)
    for (uint16_t n = 0; n < MLDSA_RHO_BYTE_SIZE; ++n) {
        public_key[n] = rho[n];
        secret_key[n] = rho[n];
    }
    for (uint16_t n = 0; n < MLDSA_KEY_BYTE_SIZE; ++n)
        secret_key[MLDSA_RHO_BYTE_SIZE + n] = key[n];
    secret_key_position = secret_key + MLDSA_RHO_BYTE_SIZE + MLDSA_KEY_BYTE_SIZE + MLDSA_HASH_BYTE_SIZE;
    for (uint8_t j = 0; j < l; ++j) {
        mldsa_bit_pack(secret_key_position, &s1[j], parameters->eta_bits, parameters->eta);
        secret_key_position += eta_packed_byte_size;
    }
    for (uint8_t i = 0; i < k; ++i) {
        mldsa_bit_pack(secret_key_position, &s2[i], parameters->eta_bits, parameters->eta);
        secret_key_position += eta_packed_byte_size;
    }
    for (uint8_t i = 0; i < k; ++i) {
        // (t1, t0) = Power2Round(t): t1 is public, t0 is kept in the secret key
        if (variable_time) {
            for (uint16_t n = 0; n < N; ++n) {
                t1.coefficients[n] = mldsa_power2round_not_constant_time(
                        &t0.coefficients[n],
                        mldsa_freeze_not_constant_time(t[i].coefficients[n] + s2[i].coefficients[n]));
            }
        } else {
            for (uint16_t n = 0; n < N; ++n) {
                t1.coefficients[n] = mldsa_power2round(&t0.coefficients[n],
                                                       mldsa_freeze(t[i].coefficients[n] + s2[i].coefficients[n]));
            }
        }
        mldsa_simple_bit_pack(public_key + MLDSA_RHO_BYTE_SIZE + i * MLDSA_T1_PACKED_BYTE_SIZE, &t1, MLDSA_T1_BITS);
        mldsa_bit_pack(secret_key_position, &t0, D, 1 << (D - 1u));
        secret_key_position += MLDSA_T0_PACKED_BYTE_SIZE;
    }
    // tr = H(pk)
    sha3_shake256(secret_key + MLDSA_RHO_BYTE_SIZE + MLDSA_KEY_BYTE_SIZE, MLDSA_HASH_BYTE_SIZE,
                  public_key, parameters->public_key_byte_size);

    mldsa_secure_zero(&context, sizeof(context));
    mldsa_secure_zero(expanded_seed, sizeof(expanded_seed));
    mldsa_secure_zero(s1, sizeof(s1));
    mldsa_secure_zero(s2, sizeof(s2));
    mldsa_secure_zero(t, sizeof(t));
    mldsa_secure_zero(&t0, sizeof(t0));
    mldsa_secure_zero(&t1, sizeof(t1));
    return SUCCESS;
}

// ML-DSA.KeyGen_internal: derive a key pair from a 32-byte seed (which must be uniformly random and kept secret)
uint8_t mldsa_keygen_internal(uint8_t *public_key, uint8_t *secret_key, const uint8_t seed[MLDSA_SEED_BYTE_SIZE],
                              const mldsa_parameters_t *parameters) {
    return mldsa_keygen(public_key, secret_key, seed, parameters, FALSE);
}

// NOT CONSTANT TIME: same key pair as mldsa_keygen_internal, but the coefficients of s1 and s2 are mapped
// with %, and t is reduced and rounded with % and / and branches on its (secret) coefficients
uint8_t mldsa_keygen_internal_not_constant_time(uint8_t *public_key, uint8_t *secret_key,
                                                const uint8_t seed[MLDSA_SEED_BYTE_SIZE],
                                                const mldsa_parameters_t *parameters) {
    return mldsa_keygen(public_key, secret_key, seed, parameters, TRUE);
}

// Message representative

// mu = H(tr || prefix || message), where tr is the hash of the public key.
// With an empty prefix, the message is the formatted message M' of the internal functions
static void mldsa_hash_message(uint8_t mu[MLDSA_HASH_BYTE_SIZE], const uint8_t tr[MLDSA_HASH_BYTE_SIZE],
                               const uint8_t *prefix, size_t prefix_byte_size,
                               const uint8_t *message, size_t message_byte_size) {
    sha3_context_t context;

    sha3_init(&context, SHA3_SHAKE256_RATE);
    sha3_absorb(&context, tr, MLDSA_HASH_BYTE_SIZE);
    sha3_absorb(&context, prefix, prefix_byte_size);
    sha3_absorb(&context, message, message_byte_size);
    sha3_finalize(&context, SHA3_DOMAIN_SHAKE);
    sha3_squeeze(&context, mu, MLDSA_HASH_BYTE_SIZE);
    mldsa_secure_zero(&context, sizeof(context));
}

// write the prefix 0 || context_byte_size || context of the "pure" version, and return its size.
// The context has at most 255 bytes
static size_t mldsa_format_prefix(uint8_t prefix[2 + MLDSA_MAX_CONTEXT_BYTE_SIZE],
                                  const uint8_t *context, size_t context_byte_size) {
    prefix[0] = 0;
    prefix[1] = (uint8_t) context_byte_size;
    for (size_t i = 0; i < context_byte_size; ++i)
        prefix[2 + i] = context[i];
    return 2 + context_byte_size;
}

// Signature

// the working memory of a signature: everything here is secret, except A
typedef struct {
    mldsa_polynomial_t a[MLDSA_MAX_K][MLDSA_MAX_L];
    // s1, s2 and t0, in the NTT domain
    mldsa_polynomial_t s1[MLDSA_MAX_L], s2[MLDSA_MAX_K], t0[MLDSA_MAX_K];
    mldsa_polynomial_t y[MLDSA_MAX_L], z[MLDSA_MAX_L], w[MLDSA_MAX_K];
    mldsa_polynomial_t c, r, t;
    uint8_t hint[MLDSA_MAX_K][N];
    uint8_t rho_second[MLDSA_HASH_BYTE_SIZE];
    uint8_t w1_packed[MLDSA_MAX_W1_PACKED_BYTE_SIZE];
    uint8_t challenge[MLDSA_MAX_CHALLENGE_BYTE_SIZE];
} mldsa_signing_state_t;

// skDecode, ExpandA and rho'' = H(K || rnd || mu). These steps are shared by the two versions of the
// signature: they are fixed sequences of operations (unpacking, NTT, hashing)
static void mldsa_sign_setup(mldsa_signing_state_t *state, const uint8_t *secret_key,
                             const uint8_t mu[MLDSA_HASH_BYTE_SIZE],
                             const uint8_t random_bytes[MLDSA_RANDOM_BYTE_SIZE],
                             const mldsa_parameters_t *parameters) {
    const uint8_t k = parameters->k, l = parameters->l;
    const uint16_t eta_packed_byte_size = (uint16_t) (N / 8u * parameters->eta_bits);
    const uint8_t *rho = secret_key;
    const uint8_t *key = secret_key + MLDSA_RHO_BYTE_SIZE;
    const uint8_t *secret_key_position = secret_key + MLDSA_RHO_BYTE_SIZE + MLDSA_KEY_BYTE_SIZE + MLDSA_HASH_BYTE_SIZE;
    sha3_context_t context;

    // s1, s2 and t0 are moved to the NTT domain, once for all the attempts
    for (uint8_t j = 0; j < l; ++j) {
        mldsa_bit_unpack(&state->s1[j], secret_key_position, parameters->eta_bits, parameters->eta);
        mldsa_ntt(&state->s1[j]);
        secret_key_position += eta_packed_byte_size;
    }
    for (uint8_t i = 0; i < k; ++i) {
        mldsa_bit_unpack(&state->s2[i], secret_key_position, parameters->eta_bits, parameters->eta);
        mldsa_ntt(&state->s2[i]);
        secret_key_position += eta_packed_byte_size;
    }
    for (uint8_t i = 0; i < k; ++i) {
        mldsa_bit_unpack(&state->t0[i], secret_key_position, D, 1 << (D - 1u));
        mldsa_ntt(&state->t0[i]);
        secret_key_position += MLDSA_T0_PACKED_BYTE_SIZE;
    }
    mldsa_expand_a(state->a, rho, parameters);

    // rho'' = H(K || rnd || mu): the seed of the masks, secret
    sha3_init(&context, SHA3_SHAKE256_RATE);
    sha3_absorb(&context, key, MLDSA_KEY_BYTE_SIZE);
    sha3_absorb(&context, random_bytes, MLDSA_RANDOM_BYTE_SIZE);
    sha3_absorb(&context, mu, MLDSA_HASH_BYTE_SIZE);
    sha3_finalize(&context, SHA3_DOMAIN_SHAKE);
    sha3_squeeze(&context, state->rho_second, MLDSA_HASH_BYTE_SIZE);
    mldsa_secure_zero(&context, sizeof(context));
}

// y = ExpandMask(rho'', kappa), with kappa = l * attempt, and w = A * y, with coefficients in (-q, q)
static void mldsa_sign_mask(mldsa_signing_state_t *state, uint16_t attempt, const mldsa_parameters_t *parameters) {
    for (uint8_t j = 0; j < parameters->l; ++j)
        mldsa_sample_mask(&state->y[j], state->rho_second, (uint16_t) (attempt * parameters->l + j), parameters);
    mldsa_matrix_multiply(state->w, (const mldsa_polynomial_t (*)[MLDSA_MAX_L]) state->a, state->y, parameters);
}

// c~ = H(mu || w1Encode(w1))
static void mldsa_sign_hash_commitment(mldsa_signing_state_t *state, const uint8_t mu[MLDSA_HASH_BYTE_SIZE],
                                       const mldsa_parameters_t *parameters) {
    sha3_context_t context;

    sha3_init(&context, SHA3_SHAKE256_RATE);
    sha3_absorb(&context, mu, MLDSA_HASH_BYTE_SIZE);
    sha3_absorb(&context, state->w1_packed, (size_t) parameters->k * (N / 8u * parameters->w1_bits));
    sha3_finalize(&context, SHA3_DOMAIN_SHAKE);
    sha3_squeeze(&context, state->challenge, parameters->challenge_byte_size);
    mldsa_secure_zero(&context, sizeof(context));
}

// sigEncode: c~ || z || h. It is called once the attempt is accepted: c~, z and h are then public
static void mldsa_sign_encode(uint8_t *signature, const mldsa_signing_state_t *state,
                              const mldsa_parameters_t *parameters) {
    const uint16_t z_packed_byte_size = (uint16_t) (N / 8u * parameters->gamma1_bits);

    for (uint8_t n = 0; n < parameters->challenge_byte_size; ++n)
        signature[n] = state->challenge[n];
    for (uint8_t j = 0; j < parameters->l; ++j) {
        mldsa_bit_pack(signature + parameters->challenge_byte_size + j * z_packed_byte_size, &state->z[j],
                       parameters->gamma1_bits, parameters->gamma1);
    }
    mldsa_hint_pack_not_constant_time(
            signature + parameters->challenge_byte_size + parameters->l * z_packed_byte_size,
            (const uint8_t (*)[N]) state->hint, parameters);
}

// the signature of the message representative mu (steps 6 to 33 of ML-DSA.Sign_internal)
static uint8_t mldsa_sign_mu(uint8_t *signature, const uint8_t *secret_key, const uint8_t mu[MLDSA_HASH_BYTE_SIZE],
                             const uint8_t random_bytes[MLDSA_RANDOM_BYTE_SIZE],
                             const mldsa_parameters_t *parameters) {
    const uint8_t k = parameters->k, l = parameters->l;
    const uint16_t w1_packed_byte_size = (uint16_t) (N / 8u * parameters->w1_bits);
    const int32_t gamma2 = parameters->gamma2;
    mldsa_signing_state_t state;
    uint32_t rejected, hint_count, hint_bit;
    int32_t low_bits;
    uint8_t status = FAILURE;

    mldsa_sign_setup(&state, secret_key, mu, random_bytes, parameters);

    // Rejection sampling loop (Fiat-Shamir with aborts).
    // The number of iterations is NOT constant, and it is allowed to leak. Each attempt uses a fresh mask y,
    // and the rejection conditions are designed so that z = y + c * s1 and the other values of an accepted
    // attempt are distributed independently of the secret key: for instance, when |z| < gamma1 - beta,
    // every value of z has the same number of preimages y = z - c * s1 in the range of the mask, whatever
    // c * s1 is (its coefficients are at most beta = tau * eta in absolute value). An attempt is thus rejected
    // with a probability which does not depend on the key, and the number of attempts, which is all an
    // attacker measures, is independent of the signature which is finally output.
    // What must NOT leak is everything else about a rejected attempt: its mask, its challenge, the value
    // of z or of the low bits, and which of the four conditions failed. Every attempt therefore executes
    // exactly the same operations: the four conditions are always evaluated, by constant-time scans, and
    // they are combined into the single bit 'rejected', the only secret-dependent value which is branched on.
    for (uint16_t attempt = 0; attempt < MLDSA_MAX_SIGNING_ITERATIONS; ++attempt) {
        mldsa_sign_mask(&state, attempt, parameters);

        // w1 = HighBits(w), packed directly (w1Encode)
        for (uint8_t i = 0; i < k; ++i) {
            for (uint16_t n = 0; n < N; ++n) {
                state.w[i].coefficients[n] = mldsa_freeze(state.w[i].coefficients[n]);
                state.t.coefficients[n] = mldsa_decompose(&low_bits, state.w[i].coefficients[n], gamma2);
            }
            mldsa_simple_bit_pack(state.w1_packed + i * w1_packed_byte_size, &state.t, parameters->w1_bits);
        }

        // c~ = H(mu || w1Encode(w1)), c = SampleInBall(c~)
        mldsa_sign_hash_commitment(&state, mu, parameters);
        // in the (practically impossible) case where the sampling of c fails, the attempt is rejected
        rejected = 1u ^ (uint32_t) mldsa_sample_in_ball(&state.c, state.challenge, parameters->challenge_byte_size,
                                                        parameters->tau);
        mldsa_ntt(&state.c);

        // z = y + c * s1, rejected if ||z|| >= gamma1 - beta
        for (uint8_t j = 0; j < l; ++j) {
            mldsa_multiply(&state.t, &state.c, &state.s1[j]);
            for (uint16_t n = 0; n < N; ++n)
                state.z[j].coefficients[n] = mldsa_center(state.y[j].coefficients[n] + state.t.coefficients[n]);
            rejected |= mldsa_check_norm(&state.z[j], parameters->gamma1 - parameters->beta);
        }
        hint_count = 0;
        for (uint8_t i = 0; i < k; ++i) {
            // r = w - c * s2, rejected if ||LowBits(r)|| >= gamma2 - beta
            mldsa_multiply(&state.t, &state.c, &state.s2[i]);
            for (uint16_t n = 0; n < N; ++n) {
                state.r.coefficients[n] = mldsa_freeze(state.w[i].coefficients[n] - state.t.coefficients[n]);
                mldsa_decompose(&state.t.coefficients[n], state.r.coefficients[n], gamma2);
            }
            rejected |= mldsa_check_norm(&state.t, gamma2 - parameters->beta);

            // rejected if ||c * t0|| >= gamma2
            mldsa_multiply(&state.t, &state.c, &state.t0[i]);
            for (uint16_t n = 0; n < N; ++n)
                state.t.coefficients[n] = mldsa_center(state.t.coefficients[n]);
            rejected |= mldsa_check_norm(&state.t, gamma2);

            // h = MakeHint(-c * t0, w - c * s2 + c * t0): the hint is computed, and its ones are counted,
            // even if the attempt is already known to be rejected
            for (uint16_t n = 0; n < N; ++n) {
                hint_bit = mldsa_make_hint(state.r.coefficients[n],
                                           mldsa_freeze(state.r.coefficients[n] + state.t.coefficients[n]), gamma2);
                state.hint[i][n] = (uint8_t) hint_bit;
                hint_count += hint_bit;
            }
        }
        // rejected if the hint has more than omega ones
        rejected |= (uint32_t) utils_is_less_than_uint32_t(parameters->omega, hint_count);

        // the only branch on a secret-dependent value: see the comment before the loop
        if (rejected == 0) {
            mldsa_sign_encode(signature, &state, parameters);
            status = SUCCESS;
            break;
        }
    }

    mldsa_secure_zero(&state, sizeof(state));
    return status;
}

// NOT CONSTANT TIME: the same signature as mldsa_sign_mu (byte for byte), written as the reference
// implementations do. It calls the variable-time siblings (%, /, branches on secret coefficients, secret
// indices in SampleInBall), and an attempt is abandoned at the FIRST rejection condition which fails, inside
// a norm check which itself stops at the first large coefficient. The execution time of a rejected attempt
// thus reveals which condition failed and at which coefficient, i.e. information on y + c * s1 and on
// w - c * s2 for a (y, c) which was supposed to stay hidden.
static uint8_t mldsa_sign_mu_not_constant_time(uint8_t *signature, const uint8_t *secret_key,
                                               const uint8_t mu[MLDSA_HASH_BYTE_SIZE],
                                               const uint8_t random_bytes[MLDSA_RANDOM_BYTE_SIZE],
                                               const mldsa_parameters_t *parameters) {
    const uint8_t k = parameters->k, l = parameters->l;
    const uint16_t w1_packed_byte_size = (uint16_t) (N / 8u * parameters->w1_bits);
    const int32_t gamma2 = parameters->gamma2;
    mldsa_signing_state_t state;
    uint32_t hint_count;
    int32_t low_bits;
    uint8_t rejected;
    uint8_t status = FAILURE;

    mldsa_sign_setup(&state, secret_key, mu, random_bytes, parameters);

    for (uint16_t attempt = 0; attempt < MLDSA_MAX_SIGNING_ITERATIONS; ++attempt) {
        mldsa_sign_mask(&state, attempt, parameters);

        for (uint8_t i = 0; i < k; ++i) {
            for (uint16_t n = 0; n < N; ++n) {
                state.w[i].coefficients[n] = mldsa_freeze_not_constant_time(state.w[i].coefficients[n]);
                state.t.coefficients[n] = mldsa_decompose_not_constant_time(&low_bits, state.w[i].coefficients[n], gamma2);
            }
            mldsa_simple_bit_pack(state.w1_packed + i * w1_packed_byte_size, &state.t, parameters->w1_bits);
        }

        mldsa_sign_hash_commitment(&state, mu, parameters);
        mldsa_sample_in_ball_not_constant_time(&state.c, state.challenge, parameters->challenge_byte_size,
                                               parameters->tau);
        mldsa_ntt(&state.c);

        // z = y + c * s1: stop at the first polynomial whose norm is too large
        rejected = 0;
        for (uint8_t j = 0; j < l && !rejected; ++j) {
            mldsa_multiply(&state.t, &state.c, &state.s1[j]);
            for (uint16_t n = 0; n < N; ++n) {
                state.z[j].coefficients[n] = mldsa_center_not_constant_time(
                        state.y[j].coefficients[n] + state.t.coefficients[n]);
            }
            if (mldsa_check_norm_not_constant_time(&state.z[j], parameters->gamma1 - parameters->beta))
                rejected = 1;
        }
        if (rejected)
            continue;

        hint_count = 0;
        for (uint8_t i = 0; i < k && !rejected; ++i) {
            // r = w - c * s2
            mldsa_multiply(&state.t, &state.c, &state.s2[i]);
            for (uint16_t n = 0; n < N; ++n) {
                state.r.coefficients[n] = mldsa_freeze_not_constant_time(
                        state.w[i].coefficients[n] - state.t.coefficients[n]);
                mldsa_decompose_not_constant_time(&state.t.coefficients[n], state.r.coefficients[n], gamma2);
            }
            if (mldsa_check_norm_not_constant_time(&state.t, gamma2 - parameters->beta)) {
                rejected = 1;
                break;
            }

            // c * t0
            mldsa_multiply(&state.t, &state.c, &state.t0[i]);
            for (uint16_t n = 0; n < N; ++n)
                state.t.coefficients[n] = mldsa_center_not_constant_time(state.t.coefficients[n]);
            if (mldsa_check_norm_not_constant_time(&state.t, gamma2)) {
                rejected = 1;
                break;
            }

            for (uint16_t n = 0; n < N; ++n) {
                state.hint[i][n] = (uint8_t) mldsa_make_hint_not_constant_time(
                        state.r.coefficients[n],
                        mldsa_freeze_not_constant_time(state.r.coefficients[n] + state.t.coefficients[n]), gamma2);
                hint_count += state.hint[i][n];
            }
            if (hint_count > parameters->omega)
                rejected = 1;
        }
        if (rejected)
            continue;

        mldsa_sign_encode(signature, &state, parameters);
        status = SUCCESS;
        break;
    }

    // the memory is erased as in the constant-time version: this is not what the pair illustrates
    mldsa_secure_zero(&state, sizeof(state));
    return status;
}

// ML-DSA.Sign_internal: sign the formatted message M'.
// random_bytes is rnd: 32 fresh random bytes (hedged variant) or 32 zero bytes (deterministic variant).
// Return FAILURE if no signature was found after MLDSA_MAX_SIGNING_ITERATIONS attempts.
// Constant time, except for the number of attempts: see mldsa_sign_mu
uint8_t mldsa_sign_internal(uint8_t *signature, const uint8_t *secret_key,
                            const uint8_t *formatted_message, size_t formatted_message_byte_size,
                            const uint8_t random_bytes[MLDSA_RANDOM_BYTE_SIZE],
                            const mldsa_parameters_t *parameters) {
    const uint8_t *tr = secret_key + MLDSA_RHO_BYTE_SIZE + MLDSA_KEY_BYTE_SIZE;
    uint8_t mu[MLDSA_HASH_BYTE_SIZE];

    // mu = H(tr || M')
    mldsa_hash_message(mu, tr, formatted_message, 0, formatted_message, formatted_message_byte_size);
    return mldsa_sign_mu(signature, secret_key, mu, random_bytes, parameters);
}

// NOT CONSTANT TIME: same signature as mldsa_sign_internal, computed by mldsa_sign_mu_not_constant_time.
// The time of each rejected attempt reveals which rejection condition failed and at which coefficient,
// and the arithmetic uses %, / and branches on secret coefficients
uint8_t mldsa_sign_internal_not_constant_time(uint8_t *signature, const uint8_t *secret_key,
                                              const uint8_t *formatted_message, size_t formatted_message_byte_size,
                                              const uint8_t random_bytes[MLDSA_RANDOM_BYTE_SIZE],
                                              const mldsa_parameters_t *parameters) {
    const uint8_t *tr = secret_key + MLDSA_RHO_BYTE_SIZE + MLDSA_KEY_BYTE_SIZE;
    uint8_t mu[MLDSA_HASH_BYTE_SIZE];

    mldsa_hash_message(mu, tr, formatted_message, 0, formatted_message, formatted_message_byte_size);
    return mldsa_sign_mu_not_constant_time(signature, secret_key, mu, random_bytes, parameters);
}

// mu = H(tr || 0 || context_byte_size || context || message), for the "pure" version: return FAILURE if the
// context has more than 255 bytes. M' is not built: its three parts are absorbed one after the other
static uint8_t mldsa_hash_message_with_context(uint8_t mu[MLDSA_HASH_BYTE_SIZE], const uint8_t tr[MLDSA_HASH_BYTE_SIZE],
                                               const uint8_t *message, size_t message_byte_size,
                                               const uint8_t *context, size_t context_byte_size) {
    uint8_t prefix[2 + MLDSA_MAX_CONTEXT_BYTE_SIZE];
    size_t prefix_byte_size;

    if (context_byte_size > MLDSA_MAX_CONTEXT_BYTE_SIZE)
        return FAILURE;
    prefix_byte_size = mldsa_format_prefix(prefix, context, context_byte_size);
    mldsa_hash_message(mu, tr, prefix, prefix_byte_size, message, message_byte_size);
    return SUCCESS;
}

// ML-DSA.Sign ("pure" version, without pre-hash), with the randomness as an argument:
// sign M' = 0 || context_byte_size || context || message. The context has at most 255 bytes
uint8_t mldsa_sign(uint8_t *signature, const uint8_t *secret_key,
                   const uint8_t *message, size_t message_byte_size,
                   const uint8_t *context, size_t context_byte_size,
                   const uint8_t random_bytes[MLDSA_RANDOM_BYTE_SIZE],
                   const mldsa_parameters_t *parameters) {
    const uint8_t *tr = secret_key + MLDSA_RHO_BYTE_SIZE + MLDSA_KEY_BYTE_SIZE;
    uint8_t mu[MLDSA_HASH_BYTE_SIZE];

    if (mldsa_hash_message_with_context(mu, tr, message, message_byte_size, context, context_byte_size) != SUCCESS)
        return FAILURE;
    return mldsa_sign_mu(signature, secret_key, mu, random_bytes, parameters);
}

// NOT CONSTANT TIME: same signature as mldsa_sign, computed by mldsa_sign_mu_not_constant_time (same leaks
// as mldsa_sign_internal_not_constant_time)
uint8_t mldsa_sign_not_constant_time(uint8_t *signature, const uint8_t *secret_key,
                                     const uint8_t *message, size_t message_byte_size,
                                     const uint8_t *context, size_t context_byte_size,
                                     const uint8_t random_bytes[MLDSA_RANDOM_BYTE_SIZE],
                                     const mldsa_parameters_t *parameters) {
    const uint8_t *tr = secret_key + MLDSA_RHO_BYTE_SIZE + MLDSA_KEY_BYTE_SIZE;
    uint8_t mu[MLDSA_HASH_BYTE_SIZE];

    if (mldsa_hash_message_with_context(mu, tr, message, message_byte_size, context, context_byte_size) != SUCCESS)
        return FAILURE;
    return mldsa_sign_mu_not_constant_time(signature, secret_key, mu, random_bytes, parameters);
}

// Verification
//
// Everything is public here: the verification has no constant-time requirement.

// the verification of a signature of the message representative mu, given tr = H(pk) through mu
static uint8_t mldsa_verify_mu(const uint8_t *signature, const uint8_t *public_key,
                               const uint8_t mu[MLDSA_HASH_BYTE_SIZE], const mldsa_parameters_t *parameters) {
    const uint8_t k = parameters->k, l = parameters->l;
    const uint16_t z_packed_byte_size = (uint16_t) (N / 8u * parameters->gamma1_bits);
    const uint16_t w1_packed_byte_size = (uint16_t) (N / 8u * parameters->w1_bits);
    const uint8_t *challenge = signature;
    sha3_context_t context;
    mldsa_polynomial_t a[MLDSA_MAX_K][MLDSA_MAX_L];
    mldsa_polynomial_t z[MLDSA_MAX_L], w[MLDSA_MAX_K];
    mldsa_polynomial_t c, t;
    uint8_t hint[MLDSA_MAX_K][N];
    uint8_t w1_packed[MLDSA_MAX_W1_PACKED_BYTE_SIZE];
    uint8_t expected_challenge[MLDSA_MAX_CHALLENGE_BYTE_SIZE];

    // sigDecode
    for (uint8_t j = 0; j < l; ++j) {
        mldsa_bit_unpack(&z[j], signature + parameters->challenge_byte_size + j * z_packed_byte_size,
                         parameters->gamma1_bits, parameters->gamma1);
    }
    if (mldsa_hint_unpack_not_constant_time(hint, signature + parameters->challenge_byte_size + l * z_packed_byte_size,
                                            parameters) != SUCCESS)
        return FAILURE;
    // ||z|| < gamma1 - beta (the unpacked coefficients are in (-gamma1, gamma1])
    for (uint8_t j = 0; j < l; ++j) {
        if (mldsa_check_norm(&z[j], parameters->gamma1 - parameters->beta) != 0)
            return FAILURE;
    }

    mldsa_expand_a(a, public_key, parameters);
    if (mldsa_sample_in_ball(&c, challenge, parameters->challenge_byte_size, parameters->tau) != SUCCESS)
        return FAILURE;
    mldsa_ntt(&c);

    // w' = A * z - c * t1 * 2^d, and w1' = UseHint(h, w')
    mldsa_matrix_multiply(w, (const mldsa_polynomial_t (*)[MLDSA_MAX_L]) a, z, parameters);
    for (uint8_t i = 0; i < k; ++i) {
        // pkDecode: the coefficients of t1 are in [0, 2^10), so that t1 * 2^d is in [0, q)
        mldsa_simple_bit_unpack(&t, public_key + MLDSA_RHO_BYTE_SIZE + i * MLDSA_T1_PACKED_BYTE_SIZE, MLDSA_T1_BITS);
        for (uint16_t n = 0; n < N; ++n)
            t.coefficients[n] *= 1 << D;
        mldsa_ntt(&t);
        mldsa_multiply(&t, &c, &t);
        for (uint16_t n = 0; n < N; ++n) {
            t.coefficients[n] = mldsa_use_hint_not_constant_time(
                    hint[i][n], mldsa_freeze(w[i].coefficients[n] - t.coefficients[n]), parameters->gamma2);
        }
        mldsa_simple_bit_pack(w1_packed + i * w1_packed_byte_size, &t, parameters->w1_bits);
    }

    // the signature is valid if c~ = H(mu || w1Encode(w1'))
    sha3_init(&context, SHA3_SHAKE256_RATE);
    sha3_absorb(&context, mu, MLDSA_HASH_BYTE_SIZE);
    sha3_absorb(&context, w1_packed, (size_t) k * w1_packed_byte_size);
    sha3_finalize(&context, SHA3_DOMAIN_SHAKE);
    sha3_squeeze(&context, expected_challenge, parameters->challenge_byte_size);

    if (constant_time_memcmp(challenge, expected_challenge, parameters->challenge_byte_size) != 0)
        return FAILURE;
    return SUCCESS;
}

// ML-DSA.Verify_internal: return SUCCESS if the signature of the formatted message M' is valid, FAILURE otherwise
uint8_t mldsa_verify_internal(const uint8_t *signature, const uint8_t *public_key,
                              const uint8_t *formatted_message, size_t formatted_message_byte_size,
                              const mldsa_parameters_t *parameters) {
    uint8_t tr[MLDSA_HASH_BYTE_SIZE], mu[MLDSA_HASH_BYTE_SIZE];

    // tr = H(pk), mu = H(tr || M')
    sha3_shake256(tr, MLDSA_HASH_BYTE_SIZE, public_key, parameters->public_key_byte_size);
    mldsa_hash_message(mu, tr, formatted_message, 0, formatted_message, formatted_message_byte_size);
    return mldsa_verify_mu(signature, public_key, mu, parameters);
}

// ML-DSA.Verify ("pure" version): return SUCCESS if the signature is valid, FAILURE otherwise
uint8_t mldsa_verify(const uint8_t *signature, const uint8_t *public_key,
                     const uint8_t *message, size_t message_byte_size,
                     const uint8_t *context, size_t context_byte_size,
                     const mldsa_parameters_t *parameters) {
    uint8_t tr[MLDSA_HASH_BYTE_SIZE], mu[MLDSA_HASH_BYTE_SIZE];

    sha3_shake256(tr, MLDSA_HASH_BYTE_SIZE, public_key, parameters->public_key_byte_size);
    if (mldsa_hash_message_with_context(mu, tr, message, message_byte_size, context, context_byte_size) != SUCCESS)
        return FAILURE;
    return mldsa_verify_mu(signature, public_key, mu, parameters);
}
