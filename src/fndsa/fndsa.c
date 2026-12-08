#include <main/constants.h>

#include "fndsa.h"
#include "../utils/utils.h"

// Arithmetic modulo q = 12289

// floor(2^40 / q)
#define FNDSA_MOD_Q_BARRETT_MULTIPLIER 89471204ull
#define FNDSA_MOD_Q_BARRETT_SHIFT 40u
// 1 / n mod q
#define FNDSA_INVERSE_DEGREE 12265u

// return x mod q, for x < 2^28
// The quotient floor(x / q) is estimated with a multiplication and a shift (Barrett reduction):
// the estimate is the exact quotient or one less, hence a final conditional subtraction, done with a mask.
uint16_t fndsa_mod_q_reduce(uint32_t x) {
    uint32_t quotient = (uint32_t) (((uint64_t) x * FNDSA_MOD_Q_BARRETT_MULTIPLIER) >> FNDSA_MOD_Q_BARRETT_SHIFT);
    uint32_t r = x - quotient * FNDSA_MODULUS;

    // r is in [0, 2q): r - q is negative if and only if r < q
    r -= FNDSA_MODULUS;
    r += FNDSA_MODULUS & utils_mask_uint32_t(r >> 31u);
    return (uint16_t) r;
}

uint16_t fndsa_mod_q_add(uint16_t a, uint16_t b) {
    uint32_t r = (uint32_t) a + b - FNDSA_MODULUS;

    r += FNDSA_MODULUS & utils_mask_uint32_t(r >> 31u);
    return (uint16_t) r;
}

uint16_t fndsa_mod_q_sub(uint16_t a, uint16_t b) {
    uint32_t r = (uint32_t) a - b;

    r += FNDSA_MODULUS & utils_mask_uint32_t(r >> 31u);
    return (uint16_t) r;
}

uint16_t fndsa_mod_q_mul(uint16_t a, uint16_t b) {
    return fndsa_mod_q_reduce((uint32_t) a * b);
}

// a^(q-2) by square and multiply: the exponent is public, so the sequence of operations is fixed
uint16_t fndsa_mod_q_inverse(uint16_t a) {
    uint16_t r = 1;

    for (int8_t i = 13; i >= 0; --i) {
        r = fndsa_mod_q_mul(r, r);
        if (((FNDSA_MODULUS - 2u) >> i) & 1u)
            r = fndsa_mod_q_mul(r, a);
    }
    return r;
}

int16_t fndsa_mod_q_center(uint16_t a) {
    // (q - 1) / 2 - a is negative if and only if a > (q - 1) / 2
    uint32_t mask = utils_mask_uint32_t(((FNDSA_MODULUS - 1u) / 2u - (uint32_t) a) >> 31u);

    return (int16_t) ((int32_t) a - (int32_t) (FNDSA_MODULUS & mask));
}

// Variable-time counterparts of the arithmetic modulo q

// NOT CONSTANT TIME: the operator % may be compiled as a division instruction, whose duration depends on the
// value of x (secret when x is a product of coefficients of the secret key).
uint16_t fndsa_mod_q_reduce_not_constant_time(uint32_t x) {
    return (uint16_t) (x % FNDSA_MODULUS);
}

// NOT CONSTANT TIME: branch on the comparison of the secret sum with q.
uint16_t fndsa_mod_q_add_not_constant_time(uint16_t a, uint16_t b) {
    uint32_t r = (uint32_t) a + b;

    if (r >= FNDSA_MODULUS)
        r -= FNDSA_MODULUS;
    return (uint16_t) r;
}

// NOT CONSTANT TIME: branch on the comparison of the secret operands.
uint16_t fndsa_mod_q_sub_not_constant_time(uint16_t a, uint16_t b) {
    if (a < b)
        return (uint16_t) (a + FNDSA_MODULUS - b);
    return (uint16_t) (a - b);
}

// NOT CONSTANT TIME: division instruction on the secret product (see fndsa_mod_q_reduce_not_constant_time).
uint16_t fndsa_mod_q_mul_not_constant_time(uint16_t a, uint16_t b) {
    return (uint16_t) (((uint32_t) a * b) % FNDSA_MODULUS);
}

// Inverse by the extended Euclidean algorithm, the textbook method.
// NOT CONSTANT TIME: the number of iterations of the loop, and the operands of the divisions, depend on a
// (secret: a value of the NTT of f).
uint16_t fndsa_mod_q_inverse_not_constant_time(uint16_t a) {
    // invariant: r0 = t0 a mod q and r1 = t1 a mod q
    int32_t r0 = (int32_t) FNDSA_MODULUS, r1 = a, t0 = 0, t1 = 1, quotient, t;

    if (a == 0)
        return 0;
    while (r1 != 0) {
        quotient = r0 / r1;
        t = r0 - quotient * r1;
        r0 = r1;
        r1 = t;
        t = t0 - quotient * t1;
        t0 = t1;
        t1 = t;
    }
    // q is prime: the last non-zero remainder r0 is 1
    if (t0 < 0)
        t0 += (int32_t) FNDSA_MODULUS;
    return (uint16_t) t0;
}

// NOT CONSTANT TIME: branch on the comparison of the secret value with q / 2.
int16_t fndsa_mod_q_center_not_constant_time(uint16_t a) {
    if (a > (FNDSA_MODULUS - 1u) / 2u)
        return (int16_t) ((int32_t) a - (int32_t) FNDSA_MODULUS);
    return (int16_t) a;
}

// Number theoretic transform
//
// The ring Z_q[x] / (x^n + 1) is split with the same binary tree of factors as in the FFT (see fndsa_fft.h):
//   x^(2m) - w = (x^m - s)(x^m + s) with s^2 = w, starting from x^n + 1 = x^n - psi^n,
// where psi = 49 is a primitive 2n-th root of unity modulo q.
// The node number m of the tree is x^len - w_m with w_1 = -1, w_(2m) = sqrt(w_m), w_(2m+1) = -sqrt(w_m);
// fndsa_ntt_roots[m] = w_(2m) and fndsa_ntt_inverse_roots[m] = 1 / w_(2m). The entry 0 is not used.

static const uint16_t fndsa_ntt_roots[FNDSA_DEGREE] = {
        0, 10810,  7143,  4043, 10984,   722,  5736,  8155,  3542,  8785,  9744,  3621,
    10643,  1212,  3195,  5860,  7468,  2639,  9664, 11340, 11726,  9314,  9283,  9545,
     5728,  7698,  5023,  5828,  8961,  6512,  7311,  1351,  2319, 11119, 11334, 11499,
     9088,  3014,  5086, 10963,  4846,  9542,  9154,  3712,  4805,  8736, 11227,  9995,
     3091, 12208,  7969, 11289,  9326,  7393,  9238,  2366, 11112,  8034, 10654,  9521,
    12149, 10436,  7678, 11563,  1260,  4388,  4632,  6534,  2426,   334,  1428,  1696,
     2013,  9000,   729,  3241,  2881,  3284,  7197, 10200,  8595,  7110, 10530,  8582,
     3382, 11934,  9741,  8058,  3637,  3459,   145,  6747,  9558,  8357,  7399,  6378,
     9447,   480,  1022,     9,  9821,   339,  5791,   544, 10616,  4278,  6958,  7300,
     8112,  8705,  1381,  9764, 11336,  8541,   827,  5767,  2476,   118,  2197,  7222,
     3949,  8993,  4452,  2396,  7935,   130,  2837,  6915,  2401,   442,  7188, 11222,
      390,   773,  8456,  3778,   354,  4861,  9377,  5698,  5012,  9808,  2859, 11244,
     1017,  7404,  1632,  7205,    27,  9223,  8526, 10849,  1537,   242,  4714,  8146,
     9611,  3704,  5019, 11744,  1002,  5011,  5088,  8005,  7313, 10682,  8509, 11414,
     9852,  3646,  6022,  2987,  9723, 10102,  6250,  9867, 11224,  2143, 11885,  7644,
     1168,  5277, 11082,  3248,   493,  8193,  6845,  2381,  7952, 11854,  1378,  1912,
     2166,  3915, 12176,  7370, 12129,  3149, 12286,  4437,  3636,  4938,  5291,  2704,
    10863,  7635,  1663, 10512,  3364,  1689,  4057,  9018,  9442,  7875,  2174,  4372,
     7247,  9984,  4053,  2645,  5195,  9509,  7394,  1484,  9042,  9603,  8311,  9320,
     9919,  2865,  5332,  3510,  1630, 10163,  5407,  3186, 11136,  9405, 10040,  8241,
     9890,  8889,  7098,  9153,  9289,   671,  3016,   243,  6730,   420, 10111,  1544,
     3985,  4905,  3531,   476,    49,  1263,  5915,  1483,  9789, 10800, 10706,  6347,
     1512,   350, 10474,  5383,  5369, 10232,  9087,  4493,  9551,  6421,  6554,  2655,
     9280,  1693,   174,   723, 10314,  8532,   347,  2925,  8974, 11863,  1858,  4754,
     3030,  4115,  2361, 10446,  2908,   218,  3434,  8760,  3963,   576,  6142,  9842,
     1954, 10238,  9407, 10484,  3991,  8320,  9522,   156,  2281,  5876, 10258,  5333,
     3772,   418,  5908, 11836,  5429,  7515,  7552,  1293,   295,  6099,  5766,   652,
     8273,  4077,  8527,  9370,   325, 10885, 11143, 11341,  5990,  1159,  8561,  8240,
     3329,  4298, 12121,  2692,  5961,  7183, 10327,  1594,  6167,  9734,  7105, 11089,
     1360,  3956,  6170,  5297,  8210, 11231,   922,   441,  1958,  4322,  1112,  2078,
     4046,   709,  9139,  1319,  4240,  8719,  6224, 11454,  2459,   683,  3656, 12225,
    10723,  5782,  9341,  9786,  9166, 10542,  9235,  6803,  7856,  6370,  3834,  7032,
     7048,  9369,  8120,  9162,  6821,  1010,  8807,   787,  5057,  4698,  4780,  8844,
    12097,  1321,  4912, 10240,   677,  6415,  6234,  8953,  1323,  9523, 12237,  3174,
     1579, 11858,  9784,  5906,  3957,  9450,   151, 10162, 12231, 12048,  3532, 11286,
     1956,  7280, 11404,  6281,  3477,  6608,   142, 11184,  9445,  3438, 11314,  4212,
     9260,  6695,  4782,  5886,  8076,   504,  2302, 11684, 11868,  8209,  3602,  6068,
     8689,  3263,  6077,  7665,  7822,  7500,  6752,  4749,  4449,  6833, 12142,  8500,
     6118,  8471,  1190,  9606,  3860,  5445,  7753, 11239,  5079,  9027,  2169, 11767,
     7965,  4916,  8214,  5315, 11011,  9945,  1973,  6715,  8775, 11248,  5925, 11271,
      654,  3565,  1702,  1987,  6760,  5206,  3199, 12233,  6136,  6427,  6874,  8646,
     4948,  6152,   400, 10561,  5339,  5446,  3710,  6093,   468,  8301,   316, 11907,
    10256,  8291,  3879,  1922, 10930,  6854,   973, 11035
};

static const uint16_t fndsa_ntt_inverse_roots[FNDSA_DEGREE] = {
        0,  1479,  8246,  5146,  4134,  6553, 11567,  1305,  6429,  9094, 11077,  1646,
     8668,  2545,  3504,  8747, 10938,  4978,  5777,  3328,  6461,  7266,  4591,  6561,
     2744,  3006,  2975,   563,   949,  2625,  9650,  4821,   726,  4611,  1853,   140,
     2768,  1635,  4255,  1177,  9923,  3051,  4896,  2963,  1000,  4320,    81,  9198,
     2294,  1062,  3553,  7484,  8577,  3135,  2747,  7443,  1326,  7203,  9275,  3201,
      790,   955,  1170,  9970,  5374,  9452, 12159,  4354,  9893,  7837,  3296,  8340,
     5067, 10092, 12171,  9813,  6522, 11462,  3748,   953,  2525, 10908,  3584,  4177,
     4989,  5331,  8011,  1673, 11745,  6498, 11950,  2468, 12280, 11267, 11809,  2842,
     5911,  4890,  3932,  2731,  5542, 12144,  8830,  8652,  4231,  2548,   355,  8907,
     3707,  1759,  5179,  3694,  2089,  5092,  9005,  9408,  9048, 11560,  3289, 10276,
    10593, 10861, 11955,  9863,  5755,  7657,  7901, 11029, 11813,  8758,  7384,  8304,
    10745,  2178, 11869,  5559, 12046,  9273, 11618,  3000,  3136,  5191,  3400,  2399,
     4048,  2249,  2884,  1153,  9103,  6882,  2126, 10659,  8779,  6957,  9424,  2370,
     2969,  3978,  2686,  3247, 10805,  4895,  2780,  7094,  9644,  8236,  2305,  5042,
     7917, 10115,  4414,  2847,  3271,  8232, 10600,  8925,  1777, 10626,  4654,  1426,
     9585,  6998,  7351,  8653,  7852,     3,  9140,   160,  4919,   113,  8374, 10123,
    10377, 10911,   435,  4337,  9908,  5444,  4096, 11796,  9041,  1207,  7012, 11121,
     4645,   404, 10146,  1065,  2422,  6039,  2187,  2566,  9302,  6267,  8643,  2437,
      875,  3780,  1607,  4976,  4284,  7201,  7278, 11287,   545,  7270,  8585,  2678,
     4143,  7575, 12047, 10752,  1440,  3763,  3066, 12262,  5084, 10657,  4885, 11272,
     1045,  9430,  2481,  7277,  6591,  2912,  7428, 11935,  8511,  3833, 11516, 11899,
     1067,  5101, 11847,  9888,  1254, 11316,  5435,  1359, 10367,  8410,  3998,  2033,
      382, 11973,  3988, 11821,  6196,  8579,  6843,  6950,  1728, 11889,  6137,  7341,
     3643,  5415,  5862,  6153,    56,  9090,  7083,  5529, 10302, 10587,  8724, 11635,
     1018,  6364,  1041,  3514,  5574, 10316,  2344,  1278,  6974,  4075,  7373,  4324,
      522, 10120,  3262,  7210,  1050,  4536,  6844,  8429,  2683, 11099,  3818,  6171,
     3789,   147,  5456,  7840,  7540,  5537,  4789,  4467,  4624,  6212,  9026,  3600,
     6221,  8687,  4080,   421,   605,  9987, 11785,  4213,  6403,  7507,  5594,  3029,
     8077,   975,  8851,  2844,  1105, 12147,  5681,  8812,  6008,   885,  5009, 10333,
     1003,  8757,   241,    58,  2127, 12138,  2839,  8332,  6383,  2505,   431, 10710,
     9115,    52,  2766, 10966,  3336,  6055,  5874, 11612,  2049,  7377, 10968,   192,
     3445,  7509,  7591,  7232, 11502,  3482, 11279,  5468,  3127,  4169,  2920,  5241,
     5257,  8455,  5919,  4433,  5486,  3054,  1747,  3123,  2503,  2948,  6507,  1566,
       64,  8633, 11606,  9830,   835,  6065,  3570,  8049, 10970,  3150, 11580,  8243,
    10211, 11177,  7967, 10331, 11848, 11367,  1058,  4079,  6992,  6119,  8333, 10929,
     1200,  5184,  2555,  6122, 10695,  1962,  5106,  6328,  9597,   168,  7991,  8960,
     4049,  3728, 11130,  6299,   948,  1146,  1404, 11964,  2919,  3762,  8212,  4016,
    11637,  6523,  6190, 11994, 10996,  4737,  4774,  6860,   453,  6381, 11871,  8517,
     6956,  2031,  6413, 10008, 12133,  2767,  3969,  8298,  1805,  2882,  2051, 10335,
     2447,  6147, 11713,  8326,  3529,  8855, 12071,  9381,  1843,  9928,  8174,  9259,
     7535, 10431,   426,  3315,  9364, 11942,  3757,  1975, 11566, 12115, 10596,  3009,
     9634,  5735,  5868,  2738,  7796,  3202,  2057,  6920,  6906,  1815, 11939, 10777,
     5942,  1583,  1489,  2500, 10806,  6374, 11026, 12240
};

uint8_t fndsa_ntt(uint16_t a[FNDSA_DEGREE]) {
    uint16_t h, s, t;

    // count is the number of nodes of the current level; their numbers are count + k
    for (uint16_t len = FNDSA_DEGREE, count = 1; len > 1; len >>= 1u, count <<= 1u) {
        h = len >> 1u;
        for (uint16_t k = 0; k < count; ++k) {
            s = fndsa_ntt_roots[count + k];
            for (uint16_t j = k * len; j < k * len + h; ++j) {
                t = fndsa_mod_q_mul(a[j + h], s);
                a[j + h] = fndsa_mod_q_sub(a[j], t);
                a[j] = fndsa_mod_q_add(a[j], t);
            }
        }
    }
    return SUCCESS;
}

uint8_t fndsa_inverse_ntt(uint16_t a[FNDSA_DEGREE]) {
    uint16_t h, s, t;

    for (uint16_t len = 2, count = FNDSA_DEGREE >> 1u; len <= FNDSA_DEGREE; len <<= 1u, count >>= 1u) {
        h = len >> 1u;
        for (uint16_t k = 0; k < count; ++k) {
            s = fndsa_ntt_inverse_roots[count + k];
            for (uint16_t j = k * len; j < k * len + h; ++j) {
                t = a[j + h];
                a[j + h] = fndsa_mod_q_mul(fndsa_mod_q_sub(a[j], t), s);
                a[j] = fndsa_mod_q_add(a[j], t);
            }
        }
    }
    // each level doubled the values
    for (uint16_t j = 0; j < FNDSA_DEGREE; ++j)
        a[j] = fndsa_mod_q_mul(a[j], FNDSA_INVERSE_DEGREE);
    return SUCCESS;
}

// Encodings

// The public key is public: branches on its content are allowed.
uint8_t fndsa_decode_public_key(uint16_t h[FNDSA_DEGREE], const uint8_t public_key[FNDSA_PUBLIC_KEY_BYTE_SIZE]) {
    uint32_t accumulator = 0;
    uint8_t accumulator_len = 0;
    uint16_t position = 1;

    if (public_key[0] != FNDSA_PUBLIC_KEY_HEADER)
        return FAILURE;
    // 14 bits per coefficient, most significant bit first
    for (uint16_t i = 0; i < FNDSA_DEGREE; ++i) {
        while (accumulator_len < 14) {
            accumulator = (accumulator << 8u) | public_key[position++];
            accumulator_len += 8;
        }
        accumulator_len -= 14;
        h[i] = (uint16_t) ((accumulator >> accumulator_len) & 0x3FFFu);
        if (h[i] >= FNDSA_MODULUS)
            return FAILURE;
    }
    return SUCCESS;
}

uint8_t fndsa_encode_public_key(uint8_t public_key[FNDSA_PUBLIC_KEY_BYTE_SIZE], const uint16_t h[FNDSA_DEGREE]) {
    uint32_t accumulator = 0;
    uint8_t accumulator_len = 0;
    uint16_t position = 1;

    public_key[0] = FNDSA_PUBLIC_KEY_HEADER;
    for (uint16_t i = 0; i < FNDSA_DEGREE; ++i) {
        if (h[i] >= FNDSA_MODULUS)
            return FAILURE;
        accumulator = (accumulator << 14u) | h[i];
        accumulator_len += 14;
        while (accumulator_len >= 8) {
            accumulator_len -= 8;
            public_key[position++] = (uint8_t) (accumulator >> accumulator_len);
        }
    }
    return SUCCESS;
}

// Decode FNDSA_DEGREE signed integers of the given number of bits (6 or 8), most significant bit first.
// The coefficients are secret: the positions of the bits do not depend on the values, and the validity of the
// encoding (the value -2^(bits-1) is forbidden) is accumulated in a flag instead of stopping at the first error.
// return 0 if the encoding is valid, a non-zero value otherwise
static uint32_t fndsa_decode_small(int8_t a[FNDSA_DEGREE], const uint8_t *input, uint8_t bits) {
    uint32_t accumulator = 0, w, sign, invalid = 0;
    uint8_t accumulator_len = 0;

    for (uint16_t i = 0; i < FNDSA_DEGREE; ++i) {
        while (accumulator_len < bits) {
            accumulator = (accumulator << 8u) | *input++;
            accumulator_len += 8;
        }
        accumulator_len -= bits;
        w = (accumulator >> accumulator_len) & ((1u << bits) - 1u);
        // sign extension
        sign = w >> (bits - 1u);
        w |= (0u - sign) << bits;
        invalid |= (uint32_t) utils_are_equal_uint32_t(w, 0u - (1u << (bits - 1u)));
        a[i] = (int8_t) (int32_t) w;
    }
    return invalid;
}

// return 0 if all the coefficients are in [-(2^(bits-1) - 1), 2^(bits-1) - 1], a non-zero value otherwise
static uint32_t fndsa_encode_small(uint8_t *output, const int8_t a[FNDSA_DEGREE], uint8_t bits) {
    uint32_t accumulator = 0, invalid = 0;
    uint8_t accumulator_len = 0;
    const uint32_t max = (1u << (bits - 1u)) - 1u;

    for (uint16_t i = 0; i < FNDSA_DEGREE; ++i) {
        // a[i] + max must be in [0, 2 max]
        invalid |= (uint32_t) utils_is_less_than_uint32_t(2u * max, (uint32_t) ((int32_t) a[i] + (int32_t) max));
        accumulator = (accumulator << bits) | ((uint32_t) (int32_t) a[i] & ((1u << bits) - 1u));
        accumulator_len += bits;
        while (accumulator_len >= 8) {
            accumulator_len -= 8;
            *output++ = (uint8_t) (accumulator >> accumulator_len);
        }
    }
    return invalid;
}

#define FNDSA_SMALL_BITS 6u
#define FNDSA_LARGE_BITS 8u
#define FNDSA_SMALL_BYTE_SIZE (FNDSA_DEGREE * FNDSA_SMALL_BITS / 8u)

uint8_t fndsa_decode_secret_key(int8_t f[FNDSA_DEGREE], int8_t g[FNDSA_DEGREE], int8_t F[FNDSA_DEGREE],
                                const uint8_t secret_key[FNDSA_SECRET_KEY_BYTE_SIZE]) {
    // the header is not secret
    uint32_t invalid = (uint32_t) (secret_key[0] ^ FNDSA_SECRET_KEY_HEADER);

    invalid |= fndsa_decode_small(f, secret_key + 1u, FNDSA_SMALL_BITS);
    invalid |= fndsa_decode_small(g, secret_key + 1u + FNDSA_SMALL_BYTE_SIZE, FNDSA_SMALL_BITS);
    invalid |= fndsa_decode_small(F, secret_key + 1u + 2u * FNDSA_SMALL_BYTE_SIZE, FNDSA_LARGE_BITS);
    // the only thing revealed is whether the key is well formed
    return (uint8_t) utils_is_zero_uint32_t(invalid);
}

uint8_t fndsa_encode_secret_key(uint8_t secret_key[FNDSA_SECRET_KEY_BYTE_SIZE],
                                const int8_t f[FNDSA_DEGREE], const int8_t g[FNDSA_DEGREE], const int8_t F[FNDSA_DEGREE]) {
    uint32_t invalid;

    secret_key[0] = FNDSA_SECRET_KEY_HEADER;
    invalid = fndsa_encode_small(secret_key + 1u, f, FNDSA_SMALL_BITS);
    invalid |= fndsa_encode_small(secret_key + 1u + FNDSA_SMALL_BYTE_SIZE, g, FNDSA_SMALL_BITS);
    invalid |= fndsa_encode_small(secret_key + 1u + 2u * FNDSA_SMALL_BYTE_SIZE, F, FNDSA_LARGE_BITS);
    return (uint8_t) utils_is_zero_uint32_t(invalid);
}

// same as fndsa_decode_small, returning at the first invalid value; return 0 if the encoding is valid
static uint32_t fndsa_decode_small_not_constant_time(int8_t a[FNDSA_DEGREE], const uint8_t *input, uint8_t bits) {
    uint32_t accumulator = 0;
    uint8_t accumulator_len = 0;
    int32_t w;

    for (uint16_t i = 0; i < FNDSA_DEGREE; ++i) {
        while (accumulator_len < bits) {
            accumulator = (accumulator << 8u) | *input++;
            accumulator_len += 8;
        }
        accumulator_len -= bits;
        w = (int32_t) ((accumulator >> accumulator_len) & ((1u << bits) - 1u));
        // sign extension
        if (w >= (1 << (bits - 1)))
            w -= 1 << bits;
        if (w == -(1 << (bits - 1)))
            return 1;
        a[i] = (int8_t) w;
    }
    return 0;
}

// NOT CONSTANT TIME: branch on the sign of each secret coefficient, and return at the first invalid coefficient
// (the time of a failure reveals the position of the error; for a valid key, only the sign branches leak).
// When it fails, the content of f, g, F is not specified (the constant-time version always fills them).
uint8_t fndsa_decode_secret_key_not_constant_time(int8_t f[FNDSA_DEGREE], int8_t g[FNDSA_DEGREE], int8_t F[FNDSA_DEGREE],
                                                  const uint8_t secret_key[FNDSA_SECRET_KEY_BYTE_SIZE]) {
    if (secret_key[0] != FNDSA_SECRET_KEY_HEADER)
        return FAILURE;
    if (fndsa_decode_small_not_constant_time(f, secret_key + 1u, FNDSA_SMALL_BITS) != 0)
        return FAILURE;
    if (fndsa_decode_small_not_constant_time(g, secret_key + 1u + FNDSA_SMALL_BYTE_SIZE, FNDSA_SMALL_BITS) != 0)
        return FAILURE;
    if (fndsa_decode_small_not_constant_time(F, secret_key + 1u + 2u * FNDSA_SMALL_BYTE_SIZE, FNDSA_LARGE_BITS) != 0)
        return FAILURE;
    return SUCCESS;
}

// same as fndsa_encode_small, returning at the first coefficient which is out of range
static uint32_t fndsa_encode_small_not_constant_time(uint8_t *output, const int8_t a[FNDSA_DEGREE], uint8_t bits) {
    uint32_t accumulator = 0;
    uint8_t accumulator_len = 0;
    const int32_t max = (1 << (bits - 1)) - 1;

    for (uint16_t i = 0; i < FNDSA_DEGREE; ++i) {
        if (a[i] < -max || a[i] > max)
            return 1;
        accumulator = (accumulator << bits) | ((uint32_t) (int32_t) a[i] & ((1u << bits) - 1u));
        accumulator_len += bits;
        while (accumulator_len >= 8) {
            accumulator_len -= 8;
            *output++ = (uint8_t) (accumulator >> accumulator_len);
        }
    }
    return 0;
}

// NOT CONSTANT TIME: comparisons of each secret coefficient with the bounds, compiled as branches, and return at
// the first coefficient which is out of range. When it fails, the content of secret_key is not specified.
uint8_t fndsa_encode_secret_key_not_constant_time(uint8_t secret_key[FNDSA_SECRET_KEY_BYTE_SIZE],
                                                  const int8_t f[FNDSA_DEGREE], const int8_t g[FNDSA_DEGREE], const int8_t F[FNDSA_DEGREE]) {
    secret_key[0] = FNDSA_SECRET_KEY_HEADER;
    if (fndsa_encode_small_not_constant_time(secret_key + 1u, f, FNDSA_SMALL_BITS) != 0)
        return FAILURE;
    if (fndsa_encode_small_not_constant_time(secret_key + 1u + FNDSA_SMALL_BYTE_SIZE, g, FNDSA_SMALL_BITS) != 0)
        return FAILURE;
    if (fndsa_encode_small_not_constant_time(secret_key + 1u + 2u * FNDSA_SMALL_BYTE_SIZE, F, FNDSA_LARGE_BITS) != 0)
        return FAILURE;
    return SUCCESS;
}

#define FNDSA_COMPRESS_LOW_BITS 7u
#define FNDSA_COMPRESS_MAX 2047

// Each coefficient is encoded as: 1 bit of sign, the 7 low bits of the absolute value,
// then the remaining high bits k in unary (k zeros followed by a one).
// NOT CONSTANT TIME, on purpose: the length of the code of a coefficient depends on its value.
// The input is a candidate signature. The signature is public, and a candidate that is rejected because it is
// too long is no more sensitive than a signature: the distribution of the vectors produced by the Gaussian
// sampler does not depend on the secret basis (this is the security argument of the scheme, which is also
// what allows the reference implementation to use a variable-time encoder).
uint8_t fndsa_compress(uint8_t *output, size_t output_len, const int16_t s[FNDSA_DEGREE]) {
    uint32_t accumulator = 0, absolute_value;
    uint8_t accumulator_len = 0;
    size_t position = 0;

    for (uint16_t i = 0; i < FNDSA_DEGREE; ++i) {
        if (s[i] < -FNDSA_COMPRESS_MAX || s[i] > FNDSA_COMPRESS_MAX)
            return FAILURE;
        absolute_value = (uint32_t) (s[i] < 0 ? -s[i] : s[i]);
        // sign and low bits
        accumulator = (accumulator << 1u) | (s[i] < 0 ? 1u : 0u);
        accumulator = (accumulator << FNDSA_COMPRESS_LOW_BITS) | (absolute_value & 0x7Fu);
        // high bits: at most 15 zeros, then a one
        absolute_value >>= FNDSA_COMPRESS_LOW_BITS;
        accumulator = (accumulator << (absolute_value + 1u)) | 1u;
        accumulator_len += (uint8_t) (9u + absolute_value);
        while (accumulator_len >= 8) {
            if (position >= output_len)
                return FAILURE;
            accumulator_len -= 8;
            output[position++] = (uint8_t) (accumulator >> accumulator_len);
        }
    }
    // last partial byte, then padding
    if (accumulator_len > 0) {
        if (position >= output_len)
            return FAILURE;
        output[position++] = (uint8_t) (accumulator << (8u - accumulator_len));
    }
    while (position < output_len)
        output[position++] = 0;
    return SUCCESS;
}

// The signature is public: branches on its content are allowed.
// A given s has exactly one valid encoding: "minus zero" and non-zero padding bits are rejected.
uint8_t fndsa_decompress(int16_t s[FNDSA_DEGREE], const uint8_t *input, size_t input_len) {
    uint32_t accumulator = 0, sign, value;
    uint8_t accumulator_len = 0;
    size_t position = 0;

    for (uint16_t i = 0; i < FNDSA_DEGREE; ++i) {
        // sign and low bits
        if (position >= input_len)
            return FAILURE;
        accumulator = (accumulator << 8u) | input[position++];
        sign = (accumulator >> (accumulator_len + 7u)) & 1u;
        value = (accumulator >> accumulator_len) & 0x7Fu;
        // high bits
        for (;;) {
            if (accumulator_len == 0) {
                if (position >= input_len)
                    return FAILURE;
                accumulator = (accumulator << 8u) | input[position++];
                accumulator_len = 8;
            }
            accumulator_len--;
            if ((accumulator >> accumulator_len) & 1u)
                break;
            value += 1u << FNDSA_COMPRESS_LOW_BITS;
            if (value > FNDSA_COMPRESS_MAX)
                return FAILURE;
        }
        if (sign && value == 0)
            return FAILURE;
        s[i] = (int16_t) (sign ? -(int32_t) value : (int32_t) value);
    }
    // the unused bits of the last byte and the padding bytes must be zero
    if ((accumulator & ((1u << accumulator_len) - 1u)) != 0)
        return FAILURE;
    while (position < input_len) {
        if (input[position++] != 0)
            return FAILURE;
    }
    return SUCCESS;
}

// Hashing

// 16-bit values smaller than 5q = 61445 are reduced modulo q, the others are rejected.
// The nonce and the message are public, so the number of rejections may depend on them.
#define FNDSA_HASH_REJECTION_BOUND (5u * FNDSA_MODULUS)

uint8_t fndsa_hash_to_point(uint16_t c[FNDSA_DEGREE], const uint8_t nonce[FNDSA_NONCE_BYTE_SIZE],
                            const uint8_t *message, size_t message_len) {
    sha3_context_t shake;
    uint8_t buffer[2];
    uint32_t w;
    uint16_t i = 0;

    sha3_init(&shake, SHA3_SHAKE256_RATE);
    sha3_absorb(&shake, nonce, FNDSA_NONCE_BYTE_SIZE);
    sha3_absorb(&shake, message, message_len);
    sha3_finalize(&shake, SHA3_DOMAIN_SHAKE);
    while (i < FNDSA_DEGREE) {
        sha3_squeeze(&shake, buffer, 2);
        w = ((uint32_t) buffer[0] << 8u) | buffer[1];
        if (w < FNDSA_HASH_REJECTION_BOUND)
            c[i++] = fndsa_mod_q_reduce(w);
    }
    return SUCCESS;
}

// Verification

uint8_t fndsa_verify_point(const uint16_t h[FNDSA_DEGREE], const uint16_t c[FNDSA_DEGREE], const int16_t s2[FNDSA_DEGREE]) {
    uint16_t a[FNDSA_DEGREE], b[FNDSA_DEGREE];
    uint64_t norm = 0;
    int32_t s1;

    // a = s2 h mod q, computed in the NTT domain
    for (uint16_t i = 0; i < FNDSA_DEGREE; ++i) {
        // from [-2047, 2047] to [0, q)
        a[i] = (uint16_t) ((int32_t) s2[i] + (int32_t) (FNDSA_MODULUS & utils_mask_uint32_t((uint32_t) s2[i] >> 31u)));
        b[i] = h[i];
    }
    fndsa_ntt(a);
    fndsa_ntt(b);
    for (uint16_t i = 0; i < FNDSA_DEGREE; ++i)
        a[i] = fndsa_mod_q_mul(a[i], b[i]);
    fndsa_inverse_ntt(a);

    // s1 = c - s2 h mod q, centered around zero
    for (uint16_t i = 0; i < FNDSA_DEGREE; ++i) {
        s1 = fndsa_mod_q_center(fndsa_mod_q_sub(c[i], a[i]));
        norm += (uint64_t) (s1 * s1) + (uint64_t) ((int32_t) s2[i] * (int32_t) s2[i]);
    }
    if (norm > FNDSA_NORM_BOUND)
        return FAILURE;
    return SUCCESS;
}

uint8_t fndsa_verify(const uint8_t public_key[FNDSA_PUBLIC_KEY_BYTE_SIZE], const uint8_t *message, size_t message_len,
                     const uint8_t *signature, size_t signature_len) {
    uint16_t h[FNDSA_DEGREE], c[FNDSA_DEGREE];
    int16_t s2[FNDSA_DEGREE];

    if (signature_len < 1u + FNDSA_NONCE_BYTE_SIZE || signature[0] != FNDSA_SIGNATURE_HEADER)
        return FAILURE;
    // Two formats: padded with zeros to the fixed size, or not padded at all. The encoding of s2 ends with a bit 1,
    // so that its last byte is not zero: a signature of another size that ends with a zero byte has extra padding.
    if (signature_len != FNDSA_SIGNATURE_BYTE_SIZE && signature[signature_len - 1u] == 0)
        return FAILURE;
    if (fndsa_decode_public_key(h, public_key) != SUCCESS)
        return FAILURE;
    if (fndsa_decompress(s2, signature + 1u + FNDSA_NONCE_BYTE_SIZE, signature_len - 1u - FNDSA_NONCE_BYTE_SIZE) != SUCCESS)
        return FAILURE;
    fndsa_hash_to_point(c, signature + 1u, message, message_len);
    return fndsa_verify_point(h, c, s2);
}
