#include <main/constants.h>

#include "fndsa.h"
#include "fndsa_fft.h"
#include "../utils/utils.h"

// Key generation (Falcon specification, section 3.8: algorithms 4 Keygen, 5 NTRUGen, 6 NTRUSolve and 7 Reduce).
// The tree of algorithm 4 is not computed: the signature recomputes what it needs from f, g, F, G.
//
// NOT CONSTANT TIME. The whole file works on the secret polynomials f, g, F, G with big integers whose
// operations (comparisons, bit lengths, binary GCD, early exits of the reduction loops) branch on secret values,
// and it restarts for reasons that depend on f and g. Making it constant time requires the much more involved
// techniques of the reference implementation (residue number system, constant-time binary GCD, fixed numbers
// of reduction steps), which are out of the scope of this module. Key generation is done once, usually on a
// device and at a time chosen by the owner of the key; signing is the operation that an attacker can observe
// many times, and it is constant time.

// Big integers
//
// A big integer is an array of 32-bit words, least significant first, in two's complement.
// Its number of words is fixed by the context (it depends only on the depth in the recursion).

#define FNDSA_KEYGEN_DEPTH 9u

// number of words of the coefficients of f, g (and of the reduced F, G) at each depth of the recursion:
// the size roughly doubles at each level, since the coefficients are products of two coefficients of the level above
// (sizes of the reference implementation, MAX_BL_SMALL, with one more word)
static const uint16_t fndsa_keygen_small_size[FNDSA_KEYGEN_DEPTH + 1u] = {2, 2, 3, 3, 5, 8, 15, 28, 54, 107};
// number of words of the coefficients of F, G before their reduction: small_size[d] + small_size[d + 1] + 1
static const uint16_t fndsa_keygen_large_size[FNDSA_KEYGEN_DEPTH] = {5, 6, 7, 9, 14, 24, 44, 83, 162};

#define FNDSA_KEYGEN_MAX_WORDS 162u
// total number of words of the polynomials f (or g) of all the depths: sum of (n >> d) * small_size[d]
#define FNDSA_KEYGEN_TOWER_WORDS 2847u
// (n >> d) * large_size[d] is maximal for d = 0
#define FNDSA_KEYGEN_LARGE_POLYNOMIAL_WORDS (5u * FNDSA_DEGREE)
// (n >> d) * small_size[d] is maximal for d = 0
#define FNDSA_KEYGEN_SMALL_POLYNOMIAL_WORDS (2u * FNDSA_DEGREE)

// (1.17)^2 q: bound on the squared Gram-Schmidt norm of the basis
#define FNDSA_KEYGEN_NORM_BOUND 16822u
#define FNDSA_KEYGEN_NORM_BOUND_FPR 0x40D06D9A5FD8ADACull
// f and g are sampled with standard deviation 1.17 sqrt(q / 2n), as sums of 4096 / n samples
// of standard deviation sigma* = 1.17 sqrt(q / 8192) = 1.43300980528773, which is in the range of the sampler
#define FNDSA_KEYGEN_SAMPLES_PER_COEFFICIENT (4096u / FNDSA_DEGREE)
// 1 / sigma*
#define FNDSA_KEYGEN_INVERSE_SIGMA 0x3FE654A3A1619F33ull
#define FNDSA_KEYGEN_MAX_ATTEMPTS 200u
// number of bits of the quotient computed by one step of the reduction
#define FNDSA_KEYGEN_REDUCE_BITS 30u

// all ones if a is negative, zero otherwise
static uint32_t fndsa_bigint_sign_word(const uint32_t *a, uint16_t len) {
    return 0u - (a[len - 1u] >> 31u);
}

// word number i of a, as if a had an infinite number of words
static uint32_t fndsa_bigint_word(const uint32_t *a, uint16_t len, uint32_t i) {
    return i < len ? a[i] : fndsa_bigint_sign_word(a, len);
}

static void fndsa_bigint_set_zero(uint32_t *a, uint32_t len) {
    for (uint32_t i = 0; i < len; ++i)
        a[i] = 0;
}

// a = a + b
static void fndsa_bigint_add(uint32_t *a, const uint32_t *b, uint16_t len) {
    uint64_t carry = 0;

    for (uint16_t i = 0; i < len; ++i) {
        carry += (uint64_t) a[i] + b[i];
        a[i] = (uint32_t) carry;
        carry >>= 32u;
    }
}

// a = -a
static void fndsa_bigint_negate(uint32_t *a, uint16_t len) {
    uint64_t carry = 1;

    for (uint16_t i = 0; i < len; ++i) {
        carry += (uint32_t) ~a[i];
        a[i] = (uint32_t) carry;
        carry >>= 32u;
    }
}

// a = a - b
static void fndsa_bigint_sub(uint32_t *a, const uint32_t *b, uint16_t len) {
    uint64_t borrow = 0, t;

    for (uint16_t i = 0; i < len; ++i) {
        t = (uint64_t) a[i] - b[i] - borrow;
        a[i] = (uint32_t) t;
        borrow = (t >> 32u) & 1u;
    }
}

// r = a * b, truncated to r_len words: the operands are sign-extended to r_len words,
// and the product modulo 2^(32 r_len) is the two's complement representation of the result
static void fndsa_bigint_mul(uint32_t *r, uint16_t r_len, const uint32_t *a, uint16_t a_len, const uint32_t *b, uint16_t b_len) {
    uint64_t t;
    uint32_t carry, a_word;

    fndsa_bigint_set_zero(r, r_len);
    for (uint16_t i = 0; i < r_len; ++i) {
        a_word = fndsa_bigint_word(a, a_len, i);
        if (a_word == 0)
            continue;
        carry = 0;
        for (uint16_t j = 0; i + j < r_len; ++j) {
            t = (uint64_t) a_word * fndsa_bigint_word(b, b_len, j) + r[i + j] + carry;
            r[i + j] = (uint32_t) t;
            carry = (uint32_t) (t >> 32u);
        }
    }
}

// number of bits of the absolute value of a (of -a - 1 if a is negative)
static uint32_t fndsa_bigint_bit_length(const uint32_t *a, uint16_t len) {
    uint32_t sign = fndsa_bigint_sign_word(a, len), word, bits;

    for (uint16_t i = len; i > 0; --i) {
        word = a[i - 1u] ^ sign;
        if (word != 0) {
            bits = 0;
            while (word != 0) {
                word >>= 1u;
                bits++;
            }
            return 32u * (i - 1u) + bits;
        }
    }
    return 0;
}

// return floor(a / 2^shift), truncated to 64 bits
static int64_t fndsa_bigint_shift_right_to_int64(const uint32_t *a, uint16_t len, uint32_t shift) {
    uint32_t word = shift >> 5u, bit = shift & 31u;
    uint64_t low = fndsa_bigint_word(a, len, word) | ((uint64_t) fndsa_bigint_word(a, len, word + 1u) << 32u);
    uint64_t high = fndsa_bigint_word(a, len, word + 2u);

    if (bit != 0)
        low = (low >> bit) | (high << (64u - bit));
    return (int64_t) low;
}

// r = a * 2^shift, where a is sign-extended to r_len words
static void fndsa_bigint_shift_left(uint32_t *r, uint16_t r_len, const uint32_t *a, uint16_t a_len, uint32_t shift) {
    uint32_t word = shift >> 5u, bit = shift & 31u, low, high;

    for (uint16_t i = 0; i < r_len; ++i) {
        if (i < word) {
            r[i] = 0;
            continue;
        }
        high = fndsa_bigint_word(a, a_len, i - word);
        low = (i > word) ? fndsa_bigint_word(a, a_len, i - word - 1u) : 0u;
        r[i] = bit ? ((high << bit) | (low >> (32u - bit))) : high;
    }
}

// return 1 if a, as an unsigned integer, is smaller than b
static uint8_t fndsa_bigint_is_less_than(const uint32_t *a, const uint32_t *b, uint16_t len) {
    for (uint16_t i = len; i > 0; --i) {
        if (a[i - 1u] != b[i - 1u])
            return a[i - 1u] < b[i - 1u];
    }
    return 0;
}

static uint8_t fndsa_bigint_is_zero(const uint32_t *a, uint16_t len) {
    for (uint16_t i = 0; i < len; ++i) {
        if (a[i] != 0)
            return 0;
    }
    return 1;
}

// a = (a + carry * 2^(32 len)) / 2
static void fndsa_bigint_halve(uint32_t *a, uint16_t len, uint32_t carry) {
    for (uint16_t i = 0; i + 1u < len; ++i)
        a[i] = (a[i] >> 1u) | (a[i + 1u] << 31u);
    a[len - 1u] = (a[len - 1u] >> 1u) | (carry << 31u);
}

// a = a / 2 mod m, for 0 <= a <= m and m odd: if a is odd then a + m is even
static void fndsa_bigint_halve_modulo(uint32_t *a, const uint32_t *m, uint16_t len) {
    uint64_t carry = 0;

    if (a[0] & 1u) {
        for (uint16_t i = 0; i < len; ++i) {
            carry += (uint64_t) a[i] + m[i];
            a[i] = (uint32_t) carry;
            carry >>= 32u;
        }
    }
    fndsa_bigint_halve(a, len, (uint32_t) carry);
}

// a = a - b mod m, for 0 <= a, b <= m
static void fndsa_bigint_sub_modulo(uint32_t *a, const uint32_t *b, const uint32_t *m, uint16_t len) {
    if (fndsa_bigint_is_less_than(a, b, len))
        fndsa_bigint_add(a, m, len);
    fndsa_bigint_sub(a, b, len);
}

static void fndsa_bigint_swap(uint32_t *a, uint32_t *b, uint16_t len) {
    uint32_t t;

    for (uint16_t i = 0; i < len; ++i) {
        t = a[i];
        a[i] = b[i];
        b[i] = t;
    }
}

// Binary extended GCD: for a and b odd and positive, compute u in [0, b] and v in [0, a] such that
// a u - b v = gcd(a, b), and return SUCCESS if this GCD is 1. a and b are overwritten.
// Invariants: x = a u0 - b v0 and y = a u - b v, where x and y are the current values; y is always odd.
static uint8_t fndsa_bigint_bezout(uint32_t *u, uint32_t *v, uint32_t *x, uint32_t *y, uint16_t len) {
    uint32_t a[FNDSA_KEYGEN_MAX_WORDS], b[FNDSA_KEYGEN_MAX_WORDS], u0[FNDSA_KEYGEN_MAX_WORDS], v0[FNDSA_KEYGEN_MAX_WORDS];

    for (uint16_t i = 0; i < len; ++i) {
        a[i] = x[i];
        b[i] = y[i];
        // (u0, v0) = (1, 0) and (u, v) = (b, a - 1): a b - b (a - 1) = b
        u0[i] = 0;
        v0[i] = 0;
        u[i] = y[i];
        v[i] = x[i];
    }
    u0[0] = 1;
    // a is odd
    v[0] -= 1u;

    while (!fndsa_bigint_is_zero(x, len)) {
        if (x[0] & 1u) {
            if (fndsa_bigint_is_less_than(x, y, len)) {
                fndsa_bigint_swap(x, y, len);
                fndsa_bigint_swap(u0, u, len);
                fndsa_bigint_swap(v0, v, len);
            }
            fndsa_bigint_sub(x, y, len);
            fndsa_bigint_sub_modulo(u0, u, b, len);
            fndsa_bigint_sub_modulo(v0, v, a, len);
        }
        // x is even: since a and b are odd, u0 and v0 have the same parity
        fndsa_bigint_halve(x, len, 0);
        fndsa_bigint_halve_modulo(u0, b, len);
        fndsa_bigint_halve_modulo(v0, a, len);
    }
    utils_secure_zero(a, sizeof(a));
    utils_secure_zero(b, sizeof(b));
    utils_secure_zero(u0, sizeof(u0));
    utils_secure_zero(v0, sizeof(v0));
    // y is the GCD
    y[0] ^= 1u;
    return fndsa_bigint_is_zero(y, len);
}

// Polynomials with big integer coefficients, modulo x^n + 1

// r = r + a(x^a_step) * b(x), or r = r - a(x^a_step) * b(x) if subtract = 1, modulo x^n + 1, with the schoolbook
// algorithm. a has a_degree coefficients of a_len words, b has b_degree coefficients of b_len words,
// and r has n coefficients of r_len words.
static void fndsa_keygen_poly_mul_add(uint32_t *r, uint16_t r_len, const uint32_t *a, uint16_t a_len, uint16_t a_degree,
                                      const uint32_t *b, uint16_t b_len, uint16_t b_degree, uint16_t n,
                                      uint8_t a_step, uint8_t subtract) {
    uint32_t product[FNDSA_KEYGEN_MAX_WORDS];
    uint32_t index;

    for (uint16_t i = 0; i < a_degree; ++i) {
        for (uint16_t j = 0; j < b_degree; ++j) {
            fndsa_bigint_mul(product, r_len, a + (uint32_t) i * a_len, a_len, b + (uint32_t) j * b_len, b_len);
            // x^n = -1
            index = (uint32_t) i * a_step + j;
            if (((index >= n) ? 1u : 0u) ^ subtract)
                fndsa_bigint_sub(r + (index % n) * r_len, product, r_len);
            else
                fndsa_bigint_add(r + (index % n) * r_len, product, r_len);
        }
    }
    utils_secure_zero(product, sizeof(product));
}

// Field norm: for f(x) = f0(x^2) + x f1(x^2), N(f)(x) = f0(x)^2 - x f1(x)^2, a polynomial of degree n / 2
// such that N(f)(x^2) = f(x) f(-x). The resultant of f and x^n + 1 is the one of N(f) and x^(n/2) + 1.
// f has n coefficients of f_len words, the result has n / 2 coefficients of r_len words.
static void fndsa_keygen_field_norm(uint32_t *r, uint16_t r_len, const uint32_t *f, uint16_t f_len, uint16_t n) {
    uint32_t product[FNDSA_KEYGEN_MAX_WORDS];
    uint16_t hn = n >> 1u;
    uint32_t index;

    fndsa_bigint_set_zero(r, (uint32_t) hn * r_len);
    for (uint16_t i = 0; i < hn; ++i) {
        for (uint16_t j = 0; j < hn; ++j) {
            // f0_i f0_j x^(i+j)
            fndsa_bigint_mul(product, r_len, f + (uint32_t) (2u * i) * f_len, f_len, f + (uint32_t) (2u * j) * f_len, f_len);
            index = (uint32_t) i + j;
            if (index >= hn)
                fndsa_bigint_sub(r + (index - hn) * r_len, product, r_len);
            else
                fndsa_bigint_add(r + index * r_len, product, r_len);
            // -f1_i f1_j x^(i+j+1)
            fndsa_bigint_mul(product, r_len, f + (uint32_t) (2u * i + 1u) * f_len, f_len, f + (uint32_t) (2u * j + 1u) * f_len, f_len);
            index = (uint32_t) i + j + 1u;
            if (index >= hn)
                fndsa_bigint_add(r + (index - hn) * r_len, product, r_len);
            else
                fndsa_bigint_sub(r + index * r_len, product, r_len);
        }
    }
    utils_secure_zero(product, sizeof(product));
}

// a = FFT of the polynomial whose coefficients are floor(coefficient / 2^shift)
static void fndsa_keygen_poly_to_fft(fndsa_fpr_t *a, const uint32_t *poly, uint16_t len, uint32_t shift, uint8_t logn) {
    for (uint16_t i = 0; i < (1u << logn); ++i)
        a[i] = fndsa_fpr_of(fndsa_bigint_shift_right_to_int64(poly + (uint32_t) i * len, len, shift));
    fndsa_fft(a, logn);
}

static uint32_t fndsa_keygen_poly_bit_length(const uint32_t *poly, uint16_t len, uint16_t n) {
    uint32_t bits, max = 0;

    for (uint16_t i = 0; i < n; ++i) {
        bits = fndsa_bigint_bit_length(poly + (uint32_t) i * len, len);
        if (bits > max)
            max = bits;
    }
    return max;
}

// Babai's reduction of (F, G) with respect to (f, g): replace (F, G) by (F - k f, G - k g), where
//   k = round((F adj(f) + G adj(g)) / (f adj(f) + g adj(g))).
// The quotient is computed in floating point from the 53 most significant bits of the coefficients:
// if F, G are larger than f, g by b bits, the quotient is about 2^b, but only its 30 most significant bits
// (FNDSA_KEYGEN_REDUCE_BITS) are meaningful. Each step therefore computes k' = round(2^-(b - 30) k), subtracts
// 2^(b - 30) k' (f, g), which removes about 30 bits of F and G, and the step is repeated until F and G are as
// small as f and g.
// f, g: n = 2^logn coefficients of small_len words; F, G: n coefficients of large_len words.
static uint8_t fndsa_keygen_reduce(uint32_t *F, uint32_t *G, uint16_t large_len, const uint32_t *f, const uint32_t *g,
                                   uint16_t small_len, uint8_t logn) {
    fndsa_fpr_t f_fft[FNDSA_DEGREE], g_fft[FNDSA_DEGREE], denominator[FNDSA_DEGREE];
    fndsa_fpr_t numerator[FNDSA_DEGREE], tmp[FNDSA_DEGREE];
    int64_t k[FNDSA_DEGREE];
    uint32_t k_words[2], product[FNDSA_KEYGEN_MAX_WORDS], shifted[FNDSA_KEYGEN_MAX_WORDS];
    uint16_t n = (uint16_t) (1u << logn);
    uint32_t small_bits, large_bits, large_bits_g, index, is_zero, precision;
    // each step removes at least a few bits
    uint32_t max_steps = 32u * large_len;
    uint8_t status = FAILURE;

    small_bits = fndsa_keygen_poly_bit_length(f, small_len, n);
    large_bits = fndsa_keygen_poly_bit_length(g, small_len, n);
    if (large_bits > small_bits)
        small_bits = large_bits;
    if (small_bits < 53)
        small_bits = 53;
    fndsa_keygen_poly_to_fft(f_fft, f, small_len, small_bits - 53u, logn);
    fndsa_keygen_poly_to_fft(g_fft, g, small_len, small_bits - 53u, logn);
    // denominator = f adj(f) + g adj(g)
    for (uint16_t i = 0; i < n; ++i) {
        denominator[i] = f_fft[i];
        tmp[i] = g_fft[i];
    }
    fndsa_fft_mul_adjoint(denominator, f_fft, logn);
    fndsa_fft_mul_adjoint(tmp, g_fft, logn);
    fndsa_fft_add(denominator, tmp, logn);

    for (uint32_t step = 0; step < max_steps && status == FAILURE; ++step) {
        large_bits = fndsa_keygen_poly_bit_length(F, large_len, n);
        large_bits_g = fndsa_keygen_poly_bit_length(G, large_len, n);
        if (large_bits_g > large_bits)
            large_bits = large_bits_g;
        if (large_bits < 53)
            large_bits = 53;
        if (large_bits < small_bits) {
            status = SUCCESS;
            break;
        }

        // numerator = F adj(f) + G adj(g)
        fndsa_keygen_poly_to_fft(numerator, F, large_len, large_bits - 53u, logn);
        fndsa_keygen_poly_to_fft(tmp, G, large_len, large_bits - 53u, logn);
        fndsa_fft_mul_adjoint(numerator, f_fft, logn);
        fndsa_fft_mul_adjoint(tmp, g_fft, logn);
        fndsa_fft_add(numerator, tmp, logn);
        fndsa_fft_div_self_adjoint(numerator, denominator, logn);
        // the two sides were scaled to 53 bits: the real quotient is 2^(large_bits - small_bits) times this one
        precision = large_bits - small_bits;
        if (precision > FNDSA_KEYGEN_REDUCE_BITS)
            precision = FNDSA_KEYGEN_REDUCE_BITS;
        fndsa_fft_mul_constant(numerator, fndsa_fpr_scaled(1, (int32_t) precision), logn);
        fndsa_inverse_fft(numerator, logn);
        is_zero = 1;
        for (uint16_t i = 0; i < n; ++i) {
            k[i] = fndsa_fpr_rint(numerator[i]);
            if (k[i] != 0)
                is_zero = 0;
        }
        if (is_zero) {
            status = SUCCESS;
            break;
        }

        // (F, G) = (F, G) - 2^(large_bits - small_bits - precision) k (f, g)
        for (uint16_t i = 0; i < n; ++i) {
            if (k[i] == 0)
                continue;
            k_words[0] = (uint32_t) (uint64_t) k[i];
            k_words[1] = (uint32_t) ((uint64_t) k[i] >> 32u);
            for (uint16_t j = 0; j < n; ++j) {
                index = (uint32_t) i + j;
                fndsa_bigint_mul(product, small_len + 3u, f + (uint32_t) j * small_len, small_len, k_words, 2);
                fndsa_bigint_shift_left(shifted, large_len, product, small_len + 3u, large_bits - small_bits - precision);
                if (index >= n)
                    fndsa_bigint_add(F + (index - n) * large_len, shifted, large_len);
                else
                    fndsa_bigint_sub(F + index * large_len, shifted, large_len);
                fndsa_bigint_mul(product, small_len + 3u, g + (uint32_t) j * small_len, small_len, k_words, 2);
                fndsa_bigint_shift_left(shifted, large_len, product, small_len + 3u, large_bits - small_bits - precision);
                if (index >= n)
                    fndsa_bigint_add(G + (index - n) * large_len, shifted, large_len);
                else
                    fndsa_bigint_sub(G + index * large_len, shifted, large_len);
            }
        }
    }
    utils_secure_zero(f_fft, sizeof(f_fft));
    utils_secure_zero(g_fft, sizeof(g_fft));
    utils_secure_zero(denominator, sizeof(denominator));
    utils_secure_zero(numerator, sizeof(numerator));
    utils_secure_zero(tmp, sizeof(tmp));
    utils_secure_zero(k, sizeof(k));
    utils_secure_zero(product, sizeof(product));
    utils_secure_zero(shifted, sizeof(shifted));
    return status;
}

// copy a polynomial to a smaller coefficient size; FAILURE if a coefficient does not fit
static uint8_t fndsa_keygen_poly_shrink(uint32_t *r, uint16_t r_len, const uint32_t *a, uint16_t a_len, uint16_t n) {
    const uint32_t *coefficient;
    uint32_t sign;

    for (uint16_t i = 0; i < n; ++i) {
        coefficient = a + (uint32_t) i * a_len;
        sign = 0u - (coefficient[r_len - 1u] >> 31u);
        for (uint16_t j = 0; j < a_len; ++j) {
            if (j < r_len)
                r[(uint32_t) i * r_len + j] = coefficient[j];
            else if (coefficient[j] != sign)
                return FAILURE;
        }
    }
    return SUCCESS;
}

// Solve the NTRU equation f G - g F = q modulo x^n + 1 (NTRUSolve), for f and g with odd resultants.
// FAILURE if there is no solution, or none with coefficients in [-127, 127].
// The field norm maps the equation to the same equation in degree n / 2, down to degree 1 where it is an
// equation over the integers, solved with the extended GCD. A solution (F', G') for (N(f), N(g)) is lifted to the
// solution (F, G) = (F'(x^2) g(-x), G'(x^2) f(-x)) for (f, g), which is then reduced.
uint8_t fndsa_solve_ntru_not_constant_time(int8_t F[FNDSA_DEGREE], int8_t G[FNDSA_DEGREE],
                                           const int8_t f[FNDSA_DEGREE], const int8_t g[FNDSA_DEGREE]) {
    // f and g at all the depths
    uint32_t f_tower[FNDSA_KEYGEN_TOWER_WORDS], g_tower[FNDSA_KEYGEN_TOWER_WORDS];
    uint32_t offset[FNDSA_KEYGEN_DEPTH + 1u];
    // solution of the level below, and solution of the current level before its reduction
    uint32_t F_small[FNDSA_KEYGEN_SMALL_POLYNOMIAL_WORDS], G_small[FNDSA_KEYGEN_SMALL_POLYNOMIAL_WORDS];
    uint32_t F_large[FNDSA_KEYGEN_LARGE_POLYNOMIAL_WORDS], G_large[FNDSA_KEYGEN_LARGE_POLYNOMIAL_WORDS];
    uint32_t u[FNDSA_KEYGEN_MAX_WORDS], v[FNDSA_KEYGEN_MAX_WORDS], x[FNDSA_KEYGEN_MAX_WORDS], y[FNDSA_KEYGEN_MAX_WORDS];
    uint32_t modulus = FNDSA_MODULUS, f_sign, g_sign;
    uint16_t n, small_len, large_len, next_len;
    uint8_t status = FAILURE;
    int32_t value;

    // tower of field norms
    offset[0] = 0;
    for (uint16_t i = 0; i < FNDSA_DEGREE; ++i) {
        f_tower[2u * i] = (uint32_t) (int32_t) f[i];
        f_tower[2u * i + 1u] = 0u - ((uint32_t) (int32_t) f[i] >> 31u);
        g_tower[2u * i] = (uint32_t) (int32_t) g[i];
        g_tower[2u * i + 1u] = 0u - ((uint32_t) (int32_t) g[i] >> 31u);
    }
    for (uint8_t depth = 0; depth < FNDSA_KEYGEN_DEPTH; ++depth) {
        n = (uint16_t) (FNDSA_DEGREE >> depth);
        offset[depth + 1u] = offset[depth] + (uint32_t) n * fndsa_keygen_small_size[depth];
        fndsa_keygen_field_norm(f_tower + offset[depth + 1u], fndsa_keygen_small_size[depth + 1u],
                                f_tower + offset[depth], fndsa_keygen_small_size[depth], n);
        fndsa_keygen_field_norm(g_tower + offset[depth + 1u], fndsa_keygen_small_size[depth + 1u],
                                g_tower + offset[depth], fndsa_keygen_small_size[depth], n);
    }

    // deepest level: f and g are integers (the resultants of the original f and g with x^n + 1).
    // |f| u - |g| v = 1 gives f G - g F = q with G = q u sign(f) and F = q v sign(g).
    small_len = fndsa_keygen_small_size[FNDSA_KEYGEN_DEPTH];
    f_sign = fndsa_bigint_sign_word(f_tower + offset[FNDSA_KEYGEN_DEPTH], small_len);
    g_sign = fndsa_bigint_sign_word(g_tower + offset[FNDSA_KEYGEN_DEPTH], small_len);
    // absolute values
    for (uint16_t i = 0; i < small_len; ++i) {
        x[i] = f_tower[offset[FNDSA_KEYGEN_DEPTH] + i];
        y[i] = g_tower[offset[FNDSA_KEYGEN_DEPTH] + i];
    }
    if (f_sign)
        fndsa_bigint_negate(x, small_len);
    if (g_sign)
        fndsa_bigint_negate(y, small_len);
    // the binary GCD needs two odd integers
    if ((x[0] & y[0] & 1u) == 0)
        goto cleanup;
    if (fndsa_bigint_bezout(u, v, x, y, small_len) != SUCCESS)
        goto cleanup;
    fndsa_bigint_mul(G_small, small_len, u, small_len, &modulus, 1);
    fndsa_bigint_mul(F_small, small_len, v, small_len, &modulus, 1);
    if (f_sign)
        fndsa_bigint_negate(G_small, small_len);
    if (g_sign)
        fndsa_bigint_negate(F_small, small_len);

    // back to the top
    for (uint8_t depth = FNDSA_KEYGEN_DEPTH; depth-- > 0;) {
        n = (uint16_t) (FNDSA_DEGREE >> depth);
        small_len = fndsa_keygen_small_size[depth];
        next_len = fndsa_keygen_small_size[depth + 1u];
        large_len = fndsa_keygen_large_size[depth];

        // conjugates g(-x) and f(-x): negate the coefficients of odd degree, in place (undone below)
        for (uint16_t i = 1; i < n; i += 2) {
            fndsa_bigint_negate(f_tower + offset[depth] + (uint32_t) i * small_len, small_len);
            fndsa_bigint_negate(g_tower + offset[depth] + (uint32_t) i * small_len, small_len);
        }
        // F = F'(x^2) g(-x) and G = G'(x^2) f(-x)
        fndsa_bigint_set_zero(F_large, (uint32_t) n * large_len);
        fndsa_bigint_set_zero(G_large, (uint32_t) n * large_len);
        fndsa_keygen_poly_mul_add(F_large, large_len, F_small, next_len, n >> 1u,
                                  g_tower + offset[depth], small_len, n, n, 2, 0);
        fndsa_keygen_poly_mul_add(G_large, large_len, G_small, next_len, n >> 1u,
                                  f_tower + offset[depth], small_len, n, n, 2, 0);
        for (uint16_t i = 1; i < n; i += 2) {
            fndsa_bigint_negate(f_tower + offset[depth] + (uint32_t) i * small_len, small_len);
            fndsa_bigint_negate(g_tower + offset[depth] + (uint32_t) i * small_len, small_len);
        }

        if (fndsa_keygen_reduce(F_large, G_large, large_len, f_tower + offset[depth], g_tower + offset[depth],
                                small_len, (uint8_t) (FNDSA_LOG_DEGREE - depth)) != SUCCESS)
            goto cleanup;
        if (fndsa_keygen_poly_shrink(F_small, small_len, F_large, large_len, n) != SUCCESS)
            goto cleanup;
        if (fndsa_keygen_poly_shrink(G_small, small_len, G_large, large_len, n) != SUCCESS)
            goto cleanup;
    }

    // the coefficients of F and G must fit in 8 bits
    status = SUCCESS;
    for (uint16_t i = 0; i < FNDSA_DEGREE; ++i) {
        value = (int32_t) F_small[2u * i];
        if (F_small[2u * i + 1u] != (0u - (F_small[2u * i] >> 31u)) || value < -127 || value > 127)
            status = FAILURE;
        F[i] = (int8_t) value;
        value = (int32_t) G_small[2u * i];
        if (G_small[2u * i + 1u] != (0u - (G_small[2u * i] >> 31u)) || value < -127 || value > 127)
            status = FAILURE;
        G[i] = (int8_t) value;
    }

cleanup:
    utils_secure_zero(f_tower, sizeof(f_tower));
    utils_secure_zero(g_tower, sizeof(g_tower));
    utils_secure_zero(F_small, sizeof(F_small));
    utils_secure_zero(G_small, sizeof(G_small));
    utils_secure_zero(F_large, sizeof(F_large));
    utils_secure_zero(G_large, sizeof(G_large));
    utils_secure_zero(u, sizeof(u));
    utils_secure_zero(v, sizeof(v));
    utils_secure_zero(x, sizeof(x));
    utils_secure_zero(y, sizeof(y));
    return status;
}

// return SUCCESS if f G - g F = q in Z[x] / (x^n + 1), computed exactly with small integers
static uint8_t fndsa_keygen_check_ntru_equation(const int8_t f[FNDSA_DEGREE], const int8_t g[FNDSA_DEGREE],
                                                const int8_t F[FNDSA_DEGREE], const int8_t G[FNDSA_DEGREE]) {
    int32_t r[FNDSA_DEGREE] = {0};
    int32_t product;
    uint8_t status = SUCCESS;

    for (uint16_t i = 0; i < FNDSA_DEGREE; ++i) {
        for (uint16_t j = 0; j < FNDSA_DEGREE; ++j) {
            product = (int32_t) f[i] * G[j] - (int32_t) g[i] * F[j];
            if (i + j >= FNDSA_DEGREE)
                r[i + j - FNDSA_DEGREE] -= product;
            else
                r[i + j] += product;
        }
    }
    if (r[0] != (int32_t) FNDSA_MODULUS)
        status = FAILURE;
    for (uint16_t i = 1; i < FNDSA_DEGREE; ++i) {
        if (r[i] != 0)
            status = FAILURE;
    }
    utils_secure_zero(r, sizeof(r));
    return status;
}

// sample one coefficient: sum of 4096 / n samples of standard deviation sigma*
static int32_t fndsa_keygen_sample_coefficient(fndsa_sampler_t *sampler) {
    int32_t coefficient = 0;

    for (uint8_t j = 0; j < FNDSA_KEYGEN_SAMPLES_PER_COEFFICIENT; ++j)
        coefficient += fndsa_sampler_z(sampler, FNDSA_FPR_ZERO, FNDSA_KEYGEN_INVERSE_SIGMA);
    return coefficient;
}

// Sample a polynomial with Gaussian coefficients of standard deviation 1.17 sqrt(q / 2n), such that the sum of
// its coefficients is odd: its resultant with x^n + 1 is then odd, which the binary GCD requires.
// Instead of sampling whole polynomials until the sum is odd, only the last coefficient is sampled again:
// for this standard deviation, a coefficient is even with probability 1/2 up to a negligible difference,
// so the two methods give the same distribution.
static void fndsa_keygen_sample_small(int32_t a[FNDSA_DEGREE], fndsa_sampler_t *sampler) {
    int32_t parity = 0;

    for (uint16_t i = 0; i < FNDSA_DEGREE - 1u; ++i) {
        a[i] = fndsa_keygen_sample_coefficient(sampler);
        parity ^= a[i] & 1;
    }
    do {
        a[FNDSA_DEGREE - 1u] = fndsa_keygen_sample_coefficient(sampler);
    } while (((parity ^ a[FNDSA_DEGREE - 1u]) & 1) == 0);
}

// return SUCCESS if the Gram-Schmidt norm of the basis [[g, -f], [G, -F]] is at most 1.17 sqrt(q): the squared norms
// of (g, -f) and of (q adj(f) / (f adj(f) + g adj(g)), q adj(g) / (f adj(f) + g adj(g))) are at most (1.17)^2 q.
// This is what makes the standard deviations given to the sampler, during a signature, larger than sigma_min.
static uint8_t fndsa_keygen_check_norm(const int8_t f[FNDSA_DEGREE], const int8_t g[FNDSA_DEGREE]) {
    fndsa_fpr_t f_fft[FNDSA_DEGREE], g_fft[FNDSA_DEGREE];
    fndsa_fpr_t sum = FNDSA_FPR_ZERO;
    uint32_t norm = 0;

    for (uint16_t i = 0; i < FNDSA_DEGREE; ++i) {
        norm += (uint32_t) ((int32_t) f[i] * f[i] + (int32_t) g[i] * g[i]);
        f_fft[i] = fndsa_fpr_of(f[i]);
        g_fft[i] = fndsa_fpr_of(g[i]);
    }
    if (norm > FNDSA_KEYGEN_NORM_BOUND)
        return FAILURE;

    // The squared norm of a polynomial is 2 / n times the sum of the squared moduli of its n / 2 FFT values.
    // For the second vector, each value contributes q^2 (|f|^2 + |g|^2) / (|f|^2 + |g|^2)^2 = q^2 / (|f|^2 + |g|^2).
    fndsa_fft(f_fft, FNDSA_LOG_DEGREE);
    fndsa_fft(g_fft, FNDSA_LOG_DEGREE);
    for (uint16_t i = 0; i < FNDSA_DEGREE / 2u; ++i) {
        fndsa_fpr_t modulus = fndsa_fpr_add(
                fndsa_fpr_add(fndsa_fpr_sqr(f_fft[i]), fndsa_fpr_sqr(f_fft[i + FNDSA_DEGREE / 2u])),
                fndsa_fpr_add(fndsa_fpr_sqr(g_fft[i]), fndsa_fpr_sqr(g_fft[i + FNDSA_DEGREE / 2u])));
        sum = fndsa_fpr_add(sum, fndsa_fpr_div(FNDSA_FPR_ONE, modulus));
    }
    // 2 q^2 / n, with n = 2^9
    sum = fndsa_fpr_mul(sum, fndsa_fpr_scaled((int64_t) 2 * FNDSA_MODULUS * FNDSA_MODULUS, -(int32_t) FNDSA_LOG_DEGREE));
    utils_secure_zero(f_fft, sizeof(f_fft));
    utils_secure_zero(g_fft, sizeof(g_fft));
    return fndsa_fpr_is_less_than(sum, FNDSA_KEYGEN_NORM_BOUND_FPR);
}

uint8_t fndsa_keygen_not_constant_time(uint8_t public_key[FNDSA_PUBLIC_KEY_BYTE_SIZE], uint8_t secret_key[FNDSA_SECRET_KEY_BYTE_SIZE],
                                       const uint8_t *seed, size_t seed_len) {
    int8_t f[FNDSA_DEGREE], g[FNDSA_DEGREE], F[FNDSA_DEGREE], G[FNDSA_DEGREE];
    uint16_t a[FNDSA_DEGREE], h[FNDSA_DEGREE];
    int32_t f_sample[FNDSA_DEGREE], g_sample[FNDSA_DEGREE];
    fndsa_sampler_t sampler;
    uint8_t status = FAILURE, invertible, in_range;

    fndsa_sampler_init(&sampler, seed, seed_len);
    for (uint16_t attempt = 0; attempt < FNDSA_KEYGEN_MAX_ATTEMPTS && status == FAILURE; ++attempt) {
        fndsa_keygen_sample_small(f_sample, &sampler);
        fndsa_keygen_sample_small(g_sample, &sampler);
        // the coefficients of f and g must fit in 6 bits (a larger value has a negligible probability)
        in_range = 1;
        for (uint16_t i = 0; i < FNDSA_DEGREE; ++i) {
            if (f_sample[i] < -31 || f_sample[i] > 31 || g_sample[i] < -31 || g_sample[i] > 31)
                in_range = 0;
        }
        if (!in_range)
            continue;
        for (uint16_t i = 0; i < FNDSA_DEGREE; ++i) {
            f[i] = (int8_t) f_sample[i];
            g[i] = (int8_t) g_sample[i];
        }
        if (fndsa_keygen_check_norm(f, g) != SUCCESS)
            continue;

        // h = g / f mod q, which requires f to be invertible modulo q
        invertible = 1;
        for (uint16_t i = 0; i < FNDSA_DEGREE; ++i) {
            a[i] = (uint16_t) (f[i] < 0 ? f[i] + (int32_t) FNDSA_MODULUS : f[i]);
            h[i] = (uint16_t) (g[i] < 0 ? g[i] + (int32_t) FNDSA_MODULUS : g[i]);
        }
        fndsa_ntt(a);
        fndsa_ntt(h);
        for (uint16_t i = 0; i < FNDSA_DEGREE; ++i) {
            if (a[i] == 0)
                invertible = 0;
            h[i] = fndsa_mod_q_mul(h[i], fndsa_mod_q_inverse(a[i]));
        }
        fndsa_inverse_ntt(h);
        if (!invertible)
            continue;

        if (fndsa_solve_ntru_not_constant_time(F, G, f, g) != SUCCESS)
            continue;
        if (fndsa_keygen_check_ntru_equation(f, g, F, G) != SUCCESS)
            continue;
        status = fndsa_encode_secret_key(secret_key, f, g, F);
        status &= fndsa_encode_public_key(public_key, h);
    }

    utils_secure_zero(f, sizeof(f));
    utils_secure_zero(g, sizeof(g));
    utils_secure_zero(F, sizeof(F));
    utils_secure_zero(G, sizeof(G));
    utils_secure_zero(a, sizeof(a));
    utils_secure_zero(f_sample, sizeof(f_sample));
    utils_secure_zero(g_sample, sizeof(g_sample));
    utils_secure_zero(&sampler, sizeof(sampler));
    return status;
}
