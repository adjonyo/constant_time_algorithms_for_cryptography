#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../../main/constants.h"
#include "test_fndsa.h"

#define N FNDSA_DEGREE
#define Q FNDSA_MODULUS

// Official test vectors (see test_fndsa_vectors.c for their source)

extern const uint8_t fndsa_vectors_kat_0_public_key[897];
extern const uint8_t fndsa_vectors_kat_0_message[33];
extern const uint8_t fndsa_vectors_kat_0_signed_message[691];
extern const uint8_t fndsa_vectors_kat_0_secret_key[1281];
extern const uint8_t fndsa_vectors_kat_1_public_key[897];
extern const uint8_t fndsa_vectors_kat_1_message[66];
extern const uint8_t fndsa_vectors_kat_1_signed_message[725];
extern const uint8_t fndsa_vectors_trace_secret_key[1281];
extern const uint8_t fndsa_vectors_trace_nonce[40];
extern const uint8_t fndsa_vectors_trace_message[5];
extern const uint8_t fndsa_vectors_trace_random_bytes[19651];
extern const uint16_t fndsa_vectors_trace_long_iterations[5];
extern const uint8_t fndsa_vectors_trace_signature_digest[32];
extern const int16_t fndsa_vectors_trace_s2_start[8];
extern const uint8_t fndsa_vectors_trace_G_digest[32];
extern const int8_t fndsa_vectors_trace_G_start[8];
extern const uint8_t fndsa_vectors_trace_hashed_message_digest[32];
extern const uint16_t fndsa_vectors_trace_hashed_message_start[8];

#define TRACE_ITERATIONS 1786u
#define TRACE_LONG_ITERATIONS 5u
// 9 bytes for the base sampler, 1 byte for the sign, 8 bytes for the Bernoulli sampler
#define SAMPLER_BYTES_PER_ITERATION 18u

// Helpers

static double to_double(fndsa_fpr_t x) {
    double d;

    memcpy(&d, &x, sizeof(d));
    return d;
}

static fndsa_fpr_t from_double(double d) {
    fndsa_fpr_t x;

    memcpy(&x, &d, sizeof(x));
    return x;
}

static uint64_t random_uint64_not_secure(void) {
    uint64_t r = 0;

    for (uint8_t i = 0; i < 5; ++i)
        r = (r << 15u) ^ (uint64_t) rand();
    return r;
}

// random double whose exponent is at most spread away from the one of 1.0,
// with a good proportion of special mantissas (all zeros, all ones, trailing zeros, trailing ones)
static fndsa_fpr_t random_fpr_not_secure(uint32_t spread) {
    uint64_t mantissa = random_uint64_not_secure() & 0x000FFFFFFFFFFFFFull;
    uint64_t exponent = 1023u + (uint64_t) ((uint32_t) rand() % (2u * spread + 1u)) - spread;
    uint32_t kind = (uint32_t) rand() % 8u;

    if (kind == 0)
        mantissa = 0;
    if (kind == 1)
        mantissa = 0x000FFFFFFFFFFFFFull;
    if (kind == 2)
        mantissa &= ~((1ull << ((uint32_t) rand() % 52u)) - 1u);
    if (kind == 3)
        mantissa |= (1ull << ((uint32_t) rand() % 52u)) - 1u;
    return ((uint64_t) ((uint32_t) rand() & 1u) << 63u) | (exponent << 52u) | mantissa;
}

static void random_bytes_not_secure(uint8_t *bytes, size_t len) {
    for (size_t i = 0; i < len; ++i)
        bytes[i] = (uint8_t) rand();
}

// signature of the library format from an entry of the known-answer tests:
// sm = signature length (2 bytes) || nonce || message || 0x29 || compressed s2
// becomes 0x39 || nonce || compressed s2; return its length
static size_t signature_from_kat(uint8_t *signature, const uint8_t *signed_message, size_t message_len) {
    size_t kat_signature_len = ((size_t) signed_message[0] << 8u) | signed_message[1];

    signature[0] = FNDSA_SIGNATURE_HEADER;
    memcpy(signature + 1, signed_message + 2, FNDSA_NONCE_BYTE_SIZE);
    memcpy(signature + 1 + FNDSA_NONCE_BYTE_SIZE, signed_message + 2 + FNDSA_NONCE_BYTE_SIZE + message_len + 1,
           kat_signature_len - 1);
    return FNDSA_NONCE_BYTE_SIZE + kat_signature_len;
}

// Emulated floating point

// the four operations on random operands and on special cases, against the processor (bit for bit)
int8_t test_fndsa_fpr_arithmetic_equals_native() {
    static const uint32_t spreads[3] = {2, 60, 300};
    fndsa_fpr_t x, y;

    for (uint32_t i = 0; i < 300000; ++i) {
        x = random_fpr_not_secure(spreads[i % 3u]);
        y = random_fpr_not_secure(spreads[i % 3u]);
        // cancellations, equal operands, zeros of both signs
        if (i % 100u == 0)
            y = fndsa_fpr_neg(x);
        if (i % 100u == 1)
            y = x;
        if (i % 100u == 2)
            x = FNDSA_FPR_ZERO;
        if (i % 100u == 3)
            y = FNDSA_FPR_ZERO;
        if (i % 100u == 4)
            y = fndsa_fpr_neg(FNDSA_FPR_ZERO);
        if (i % 1000u == 5) {
            x = FNDSA_FPR_ZERO;
            y = fndsa_fpr_neg(FNDSA_FPR_ZERO);
        }
        // operands that differ by one unit in the last place
        if (i % 100u == 6)
            y = x + 1u;
        if (fndsa_fpr_add(x, y) != from_double(to_double(x) + to_double(y))
            || fndsa_fpr_sub(x, y) != from_double(to_double(x) - to_double(y))
            || fndsa_fpr_mul(x, y) != from_double(to_double(x) * to_double(y))
            || fndsa_fpr_sqr(x) != from_double(to_double(x) * to_double(x))) {
            printf("\nx = %016llx, y = %016llx\n", (unsigned long long) x, (unsigned long long) y);
            return TEST_FAILURE;
        }
        // no division by zero
        if ((y << 1u) != 0 && fndsa_fpr_div(x, y) != from_double(to_double(x) / to_double(y))) {
            printf("\ndivision: x = %016llx, y = %016llx\n", (unsigned long long) x, (unsigned long long) y);
            return TEST_FAILURE;
        }
    }
    return TEST_SUCCESS;
}

// 128-bit product of two 64-bit integers
static void mul_uint64_t(uint64_t *high, uint64_t *low, uint64_t a, uint64_t b) {
    uint64_t a0 = a & 0xFFFFFFFFu, a1 = a >> 32u, b0 = b & 0xFFFFFFFFu, b1 = b >> 32u;
    uint64_t middle = a0 * b1 + ((a0 * b0) >> 32u);
    uint64_t middle_2 = a1 * b0 + (middle & 0xFFFFFFFFu);

    *high = a1 * b1 + (middle >> 32u) + (middle_2 >> 32u);
    *low = (middle_2 << 32u) | ((a0 * b0) & 0xFFFFFFFFu);
}

// r = m_r 2^e_r is the correctly rounded square root of x = m_x 2^e_x if and only if
// (m_r - 1/2) 2^e_r < sqrt(x) < (m_r + 1/2) 2^e_r, i.e. (2 m_r - 1)^2 < m_x 2^(e_x - 2 e_r + 2) < (2 m_r + 1)^2.
// This is checked with integers, without the square root of the mathematical library.
int8_t test_fndsa_fpr_sqrt_is_correctly_rounded() {
    static const uint32_t spreads[3] = {2, 60, 300};
    fndsa_fpr_t x, r;
    uint64_t m_x, m_r, x_high, x_low, lower_high, lower_low, upper_high, upper_low;
    int32_t shift;

    if (fndsa_fpr_sqrt(FNDSA_FPR_ZERO) != FNDSA_FPR_ZERO || fndsa_fpr_sqrt(from_double(4.0)) != from_double(2.0)
        || fndsa_fpr_sqrt(from_double(2.25)) != from_double(1.5)
        // sqrt(2) = 1.4142135623730951
        || fndsa_fpr_sqrt(from_double(2.0)) != 0x3FF6A09E667F3BCDull)
        return TEST_FAILURE;
    for (uint32_t i = 0; i < 100000; ++i) {
        x = random_fpr_not_secure(spreads[i % 3u]) & 0x7FFFFFFFFFFFFFFFull;
        r = fndsa_fpr_sqrt(x);
        m_x = (x & 0x000FFFFFFFFFFFFFull) | (1ull << 52u);
        m_r = (r & 0x000FFFFFFFFFFFFFull) | (1ull << 52u);
        // the exponents are biased by 1075: e_x - 2 e_r + 2 = biased(x) - 2 biased(r) + 1075 + 2
        shift = (int32_t) (x >> 52u) - 2 * (int32_t) (r >> 52u) + 1077;
        if (shift < 1 || shift > 63)
            return TEST_FAILURE;
        x_high = m_x >> (64 - shift);
        x_low = m_x << shift;
        mul_uint64_t(&lower_high, &lower_low, 2u * m_r - 1u, 2u * m_r - 1u);
        mul_uint64_t(&upper_high, &upper_low, 2u * m_r + 1u, 2u * m_r + 1u);
        if (!(lower_high < x_high || (lower_high == x_high && lower_low < x_low))
            || !(x_high < upper_high || (x_high == upper_high && x_low < upper_low))) {
            printf("\nx = %016llx, sqrt(x) = %016llx\n", (unsigned long long) x, (unsigned long long) r);
            return TEST_FAILURE;
        }
    }
    return TEST_SUCCESS;
}

// references computed with the processor, without the mathematical library
static int64_t native_floor(double x) {
    int64_t t = (int64_t) x;

    if ((double) t > x)
        t--;
    return t;
}

// round to nearest, ties to even
static int64_t native_rint(double x) {
    int64_t f;
    double fraction;

    // integers
    if (x >= 4503599627370496.0 || x <= -4503599627370496.0)
        return (int64_t) x;
    f = native_floor(x);
    fraction = x - (double) f;
    if (fraction > 0.5 || (fraction == 0.5 && (f & 1)))
        f++;
    return f;
}

int8_t test_fndsa_fpr_conversions_equal_native() {
    static const uint32_t spreads[3] = {2, 30, 61};
    fndsa_fpr_t x, y;
    double d, scaled;
    int64_t i64;
    int32_t scale;

    for (uint32_t i = 0; i < 300000; ++i) {
        // |x| < 2^62
        x = random_fpr_not_secure(spreads[i % 3u]);
        y = random_fpr_not_secure(spreads[i % 3u]);
        if (i % 100u == 0)
            x = FNDSA_FPR_ZERO;
        if (i % 100u == 1)
            x = fndsa_fpr_neg(FNDSA_FPR_ZERO);
        if (i % 100u == 2)
            y = x;
        // multiples of 1/4, to exercise the ties of the rounding
        if (i % 4u == 3)
            x = from_double((double) ((int32_t) (i % 4001u) - 2000) * 0.25);
        d = to_double(x);
        if (fndsa_fpr_rint(x) != native_rint(d) || fndsa_fpr_floor(x) != native_floor(d)
            || fndsa_fpr_trunc(x) != (int64_t) d) {
            printf("\nx = %016llx\n", (unsigned long long) x);
            return TEST_FAILURE;
        }
        if (fndsa_fpr_half(x) != from_double(d * 0.5) || fndsa_fpr_double(x) != from_double(d * 2.0)
            || fndsa_fpr_neg(x) != from_double(-d)
            || fndsa_fpr_is_less_than(x, y) != (uint8_t) (d < to_double(y))
            || fndsa_fpr_is_less_than(y, x) != (uint8_t) (to_double(y) < d)) {
            printf("\nx = %016llx, y = %016llx\n", (unsigned long long) x, (unsigned long long) y);
            return TEST_FAILURE;
        }

        // integers of all sizes, including those that need a rounding (more than 53 bits)
        i64 = (int64_t) random_uint64_not_secure() >> ((uint32_t) rand() % 64u);
        if (i % 100u == 0)
            i64 = INT64_MIN;
        if (i % 100u == 1)
            i64 = 0;
        if (i % 100u == 2)
            i64 = INT64_MAX;
        scale = (int32_t) ((uint32_t) rand() % 201u) - 100;
        scaled = (double) i64;
        for (int32_t j = 0; j < scale; ++j)
            scaled *= 2.0;
        for (int32_t j = 0; j > scale; --j)
            scaled *= 0.5;
        if (fndsa_fpr_of(i64) != from_double((double) i64) || fndsa_fpr_scaled(i64, scale) != from_double(scaled)) {
            printf("\ni = %lld, scale = %d\n", (long long) i64, scale);
            return TEST_FAILURE;
        }
    }
    return TEST_SUCCESS;
}

// Fast Fourier transform

static void random_small_polynomial_not_secure(int32_t *a, uint16_t n, int32_t bound) {
    for (uint16_t i = 0; i < n; ++i)
        a[i] = (int32_t) ((uint32_t) rand() % (uint32_t) (2 * bound + 1)) - bound;
}

static void polynomial_to_fft(fndsa_fpr_t *a_fft, const int32_t *a, uint8_t logn) {
    for (uint16_t i = 0; i < (1u << logn); ++i)
        a_fft[i] = fndsa_fpr_of(a[i]);
    fndsa_fft(a_fft, logn);
}

// return 1 if the inverse FFT of a_fft, rounded, is the polynomial a
static uint8_t fft_is_polynomial(fndsa_fpr_t *a_fft, const int64_t *a, uint8_t logn) {
    fndsa_inverse_fft(a_fft, logn);
    for (uint16_t i = 0; i < (1u << logn); ++i) {
        if (fndsa_fpr_rint(a_fft[i]) != a[i])
            return 0;
    }
    return 1;
}

int8_t test_fndsa_fft_round_trip() {
    int32_t a[N];
    int64_t expected[N];
    fndsa_fpr_t a_fft[N];

    for (uint8_t logn = 1; logn <= FNDSA_LOG_DEGREE; ++logn) {
        for (uint8_t i = 0; i < 5; ++i) {
            random_small_polynomial_not_secure(a, (uint16_t) (1u << logn), 10000);
            for (uint16_t j = 0; j < (1u << logn); ++j)
                expected[j] = a[j];
            polynomial_to_fft(a_fft, a, logn);
            if (!fft_is_polynomial(a_fft, expected, logn))
                return TEST_FAILURE;
        }
    }
    return TEST_SUCCESS;
}

// the product computed with the FFT is the product modulo x^n + 1 computed with the schoolbook algorithm
int8_t test_fndsa_fft_multiplication() {
    int32_t a[N], b[N];
    int64_t expected[N];
    fndsa_fpr_t a_fft[N], b_fft[N];
    uint16_t n;

    for (uint8_t logn = 1; logn <= FNDSA_LOG_DEGREE; ++logn) {
        n = (uint16_t) (1u << logn);
        random_small_polynomial_not_secure(a, n, 200);
        random_small_polynomial_not_secure(b, n, 200);
        for (uint16_t i = 0; i < n; ++i)
            expected[i] = 0;
        for (uint16_t i = 0; i < n; ++i) {
            for (uint16_t j = 0; j < n; ++j) {
                if (i + j >= n)
                    expected[i + j - n] -= (int64_t) a[i] * b[j];
                else
                    expected[i + j] += (int64_t) a[i] * b[j];
            }
        }
        polynomial_to_fft(a_fft, a, logn);
        polynomial_to_fft(b_fft, b, logn);
        fndsa_fft_mul(a_fft, b_fft, logn);
        if (!fft_is_polynomial(a_fft, expected, logn))
            return TEST_FAILURE;
    }
    return TEST_SUCCESS;
}

int8_t test_fndsa_fft_split_merge_adjoint() {
    int32_t a[N];
    int64_t expected[N];
    fndsa_fpr_t a_fft[N], even[N / 2], odd[N / 2], merged[N];
    uint16_t n;

    for (uint8_t logn = 1; logn <= FNDSA_LOG_DEGREE; ++logn) {
        n = (uint16_t) (1u << logn);
        random_small_polynomial_not_secure(a, n, 10000);
        polynomial_to_fft(a_fft, a, logn);

        // a(x) = even(x^2) + x odd(x^2)
        fndsa_fft_split(even, odd, a_fft, logn);
        fndsa_fft_merge(merged, even, odd, logn);
        for (uint16_t i = 0; i < n / 2u; ++i)
            expected[i] = a[2u * i];
        if (!fft_is_polynomial(even, expected, (uint8_t) (logn - 1u)))
            return TEST_FAILURE;
        for (uint16_t i = 0; i < n / 2u; ++i)
            expected[i] = a[2u * i + 1u];
        if (!fft_is_polynomial(odd, expected, (uint8_t) (logn - 1u)))
            return TEST_FAILURE;
        for (uint16_t i = 0; i < n; ++i)
            expected[i] = a[i];
        if (!fft_is_polynomial(merged, expected, logn))
            return TEST_FAILURE;

        // adj(a)(x) = a(1/x) = a_0 - a_(n-1) x - ... - a_1 x^(n-1)
        fndsa_fft_adjoint(a_fft, logn);
        expected[0] = a[0];
        for (uint16_t i = 1; i < n; ++i)
            expected[i] = -a[n - i];
        if (!fft_is_polynomial(a_fft, expected, logn))
            return TEST_FAILURE;
    }
    return TEST_SUCCESS;
}

// Arithmetic modulo q

// pair fndsa_mod_q_reduce / fndsa_mod_q_reduce_not_constant_time (the operator %):
// all the products of two integers modulo q, and the largest inputs
int8_t test_fndsa_mod_q_reduce_equals_division() {
    for (uint32_t x = 0; x < Q * Q; ++x) {
        if (fndsa_mod_q_reduce(x) != fndsa_mod_q_reduce_not_constant_time(x)) {
            printf("\nx = %u\n", x);
            return TEST_FAILURE;
        }
    }
    for (uint32_t x = (1u << 28u) - 100000u; x < (1u << 28u); ++x) {
        if (fndsa_mod_q_reduce(x) != fndsa_mod_q_reduce_not_constant_time(x) || fndsa_mod_q_reduce(x) != x % Q)
            return TEST_FAILURE;
    }
    return TEST_SUCCESS;
}

int8_t test_fndsa_mod_q_arithmetic() {
    uint16_t b;
    int32_t centered;

    // all the values of a, with some values of b
    for (uint32_t a = 0; a < Q; ++a) {
        for (uint32_t i = 0; i < 50; ++i) {
            b = (uint16_t) ((i < 4) ? (i < 2 ? i : Q - 4u + i) : (uint32_t) rand() % Q);
            if (fndsa_mod_q_add((uint16_t) a, b) != (a + b) % Q || fndsa_mod_q_sub((uint16_t) a, b) != (a + Q - b) % Q
                || fndsa_mod_q_mul((uint16_t) a, b) != (a * b) % Q)
                return TEST_FAILURE;
        }
        if (a != 0 && fndsa_mod_q_mul((uint16_t) a, fndsa_mod_q_inverse((uint16_t) a)) != 1)
            return TEST_FAILURE;
        centered = fndsa_mod_q_center((uint16_t) a);
        if (centered < -(int32_t) (Q / 2u) || centered > (int32_t) (Q / 2u) || (uint32_t) (centered + (int32_t) Q) % Q != a)
            return TEST_FAILURE;
    }
    if (fndsa_mod_q_inverse(0) != 0)
        return TEST_FAILURE;
    return TEST_SUCCESS;
}

// the product computed with the NTT is the product modulo (x^n + 1, q) computed with the schoolbook algorithm
int8_t test_fndsa_ntt_multiplication() {
    static uint16_t a[N], b[N], a_ntt[N], b_ntt[N];
    static uint32_t expected[N];

    for (uint8_t iteration = 0; iteration < 3; ++iteration) {
        for (uint16_t i = 0; i < N; ++i) {
            a[i] = (uint16_t) ((uint32_t) rand() % Q);
            b[i] = (uint16_t) ((uint32_t) rand() % Q);
            a_ntt[i] = a[i];
            b_ntt[i] = b[i];
            expected[i] = 0;
        }
        for (uint16_t i = 0; i < N; ++i) {
            for (uint16_t j = 0; j < N; ++j) {
                if (i + j >= N)
                    expected[i + j - N] = (expected[i + j - N] + Q - ((uint32_t) a[i] * b[j]) % Q) % Q;
                else
                    expected[i + j] = (expected[i + j] + (uint32_t) a[i] * b[j]) % Q;
            }
        }
        fndsa_ntt(a_ntt);
        fndsa_ntt(b_ntt);
        // the transform is a bijection
        fndsa_inverse_ntt(b_ntt);
        if (memcmp(b, b_ntt, sizeof(b)) != 0)
            return TEST_FAILURE;
        fndsa_ntt(b_ntt);
        for (uint16_t i = 0; i < N; ++i)
            a_ntt[i] = fndsa_mod_q_mul(a_ntt[i], b_ntt[i]);
        fndsa_inverse_ntt(a_ntt);
        for (uint16_t i = 0; i < N; ++i) {
            if (a_ntt[i] != expected[i])
                return TEST_FAILURE;
        }
    }
    return TEST_SUCCESS;
}

// Encodings

int8_t test_fndsa_public_key_encoding() {
    uint16_t h[N];
    uint8_t public_key[FNDSA_PUBLIC_KEY_BYTE_SIZE];

    // decoding then encoding an official public key gives the same bytes
    if (fndsa_decode_public_key(h, fndsa_vectors_kat_0_public_key) != SUCCESS
        || fndsa_encode_public_key(public_key, h) != SUCCESS
        || memcmp(public_key, fndsa_vectors_kat_0_public_key, sizeof(public_key)) != 0)
        return TEST_FAILURE;
    for (uint16_t i = 0; i < N; ++i) {
        if (h[i] >= Q)
            return TEST_FAILURE;
    }
    // wrong header
    public_key[0] ^= 0x01u;
    if (fndsa_decode_public_key(h, public_key) != FAILURE)
        return TEST_FAILURE;
    public_key[0] ^= 0x01u;
    // first coefficient equal to 2^14 - 1 >= q
    public_key[1] = 0xFF;
    public_key[2] |= 0xFC;
    if (fndsa_decode_public_key(h, public_key) != FAILURE)
        return TEST_FAILURE;
    // a coefficient which is not reduced is not encoded
    fndsa_decode_public_key(h, fndsa_vectors_kat_0_public_key);
    h[N - 1] = Q;
    if (fndsa_encode_public_key(public_key, h) != FAILURE)
        return TEST_FAILURE;
    return TEST_SUCCESS;
}

int8_t test_fndsa_secret_key_encoding() {
    int8_t f[N], g[N], F[N];
    uint8_t secret_key[FNDSA_SECRET_KEY_BYTE_SIZE];

    // decoding then encoding an official secret key gives the same bytes
    if (fndsa_decode_secret_key(f, g, F, fndsa_vectors_kat_0_secret_key) != SUCCESS
        || fndsa_encode_secret_key(secret_key, f, g, F) != SUCCESS
        || memcmp(secret_key, fndsa_vectors_kat_0_secret_key, sizeof(secret_key)) != 0)
        return TEST_FAILURE;
    for (uint16_t i = 0; i < N; ++i) {
        if (f[i] < -31 || f[i] > 31 || g[i] < -31 || g[i] > 31 || F[i] == -128)
            return TEST_FAILURE;
    }
    // wrong header
    secret_key[0] ^= 0x01u;
    if (fndsa_decode_secret_key(f, g, F, secret_key) != FAILURE)
        return TEST_FAILURE;
    secret_key[0] ^= 0x01u;
    // first coefficient of f equal to -32, which is not a valid value on 6 bits
    secret_key[1] = (uint8_t) ((secret_key[1] & 0x03u) | 0x80u);
    if (fndsa_decode_secret_key(f, g, F, secret_key) != FAILURE)
        return TEST_FAILURE;
    // last coefficient of F equal to -128
    memcpy(secret_key, fndsa_vectors_kat_0_secret_key, sizeof(secret_key));
    secret_key[FNDSA_SECRET_KEY_BYTE_SIZE - 1] = 0x80;
    if (fndsa_decode_secret_key(f, g, F, secret_key) != FAILURE)
        return TEST_FAILURE;
    // coefficients out of range are not encoded
    fndsa_decode_secret_key(f, g, F, fndsa_vectors_kat_0_secret_key);
    g[5] = 32;
    if (fndsa_encode_secret_key(secret_key, f, g, F) != FAILURE)
        return TEST_FAILURE;
    g[5] = -31;
    F[N - 1] = -128;
    if (fndsa_encode_secret_key(secret_key, f, g, F) != FAILURE)
        return TEST_FAILURE;
    F[N - 1] = -127;
    if (fndsa_encode_secret_key(secret_key, f, g, F) != SUCCESS)
        return TEST_FAILURE;
    return TEST_SUCCESS;
}

int8_t test_fndsa_compress_round_trip() {
    int16_t s[N], decoded[N];
    uint8_t buffer[3 * N];
    size_t len;

    for (uint16_t iteration = 0; iteration < 200; ++iteration) {
        // coefficients of a few hundreds, as in a signature; sometimes the extreme values
        for (uint16_t i = 0; i < N; ++i) {
            s[i] = (int16_t) ((rand() % 801) - 400);
            if (iteration % 10 == 9)
                s[i] = (int16_t) ((rand() % 4095) - 2047);
        }
        s[0] = (iteration % 2) ? 2047 : -2047;
        s[1] = 0;
        // at most 1 + 7 + 16 bits per coefficient: always fits
        if (fndsa_compress(buffer, sizeof(buffer), s) != SUCCESS
            || fndsa_decompress(decoded, buffer, sizeof(buffer)) != SUCCESS
            || memcmp(s, decoded, sizeof(s)) != 0)
            return TEST_FAILURE;
        // length without the padding: the encoding of a coefficient ends with a bit 1, so the last byte is not zero
        len = sizeof(buffer);
        while (len > 0 && buffer[len - 1] == 0)
            len--;
        // a buffer of exactly this size is enough, one byte less is not
        if (fndsa_compress(buffer, len, s) != SUCCESS || fndsa_decompress(decoded, buffer, len) != SUCCESS
            || memcmp(s, decoded, sizeof(s)) != 0)
            return TEST_FAILURE;
        if (fndsa_compress(buffer, len - 1, s) != FAILURE || fndsa_decompress(decoded, buffer, len - 1) != FAILURE)
            return TEST_FAILURE;
    }
    // out of range
    s[7] = 2048;
    if (fndsa_compress(buffer, sizeof(buffer), s) != FAILURE)
        return TEST_FAILURE;
    s[7] = -2048;
    if (fndsa_compress(buffer, sizeof(buffer), s) != FAILURE)
        return TEST_FAILURE;
    return TEST_SUCCESS;
}

int8_t test_fndsa_decompress_rejects_invalid_encodings() {
    int16_t s[N] = {0}, decoded[N];
    uint8_t buffer[FNDSA_COMPRESSED_S2_BYTE_SIZE];

    // 512 coefficients equal to zero: 512 times the 9 bits 0 0000000 1, i.e. 576 bytes
    if (fndsa_compress(buffer, sizeof(buffer), s) != SUCCESS || fndsa_decompress(decoded, buffer, sizeof(buffer)) != SUCCESS)
        return TEST_FAILURE;
    if (buffer[0] != 0x00 || buffer[1] != 0x80 || buffer[2] != 0x40 || buffer[575] != 0x01 || buffer[576] != 0x00)
        return TEST_FAILURE;
    // "minus zero": sign bit of the first coefficient
    buffer[0] = 0x80;
    if (fndsa_decompress(decoded, buffer, sizeof(buffer)) != FAILURE)
        return TEST_FAILURE;
    buffer[0] = 0x00;
    // non-zero padding
    buffer[sizeof(buffer) - 1] = 0x01;
    if (fndsa_decompress(decoded, buffer, sizeof(buffer)) != FAILURE)
        return TEST_FAILURE;
    buffer[sizeof(buffer) - 1] = 0x00;
    buffer[576] = 0x80;
    if (fndsa_decompress(decoded, buffer, sizeof(buffer)) != FAILURE)
        return TEST_FAILURE;
    buffer[576] = 0x00;
    // truncated input
    if (fndsa_decompress(decoded, buffer, 575) != FAILURE || fndsa_decompress(decoded, buffer, 576) != SUCCESS)
        return TEST_FAILURE;
    // high part larger than 15: the first coefficient is 0 0000000 followed by 16 zeros and a one
    memset(buffer, 0xFF, sizeof(buffer));
    buffer[0] = 0x00;
    buffer[1] = 0x00;
    buffer[2] = 0x00;
    if (fndsa_decompress(decoded, buffer, sizeof(buffer)) != FAILURE)
        return TEST_FAILURE;
    return TEST_SUCCESS;
}

// Hashing and verification

// hashed message of the official signature trace: first coefficients, and digest of all the coefficients
int8_t test_fndsa_hash_to_point_official_vector() {
    uint16_t c[N];
    uint8_t bytes[2 * N], digest[32];

    fndsa_hash_to_point(c, fndsa_vectors_trace_nonce, fndsa_vectors_trace_message, sizeof(fndsa_vectors_trace_message));
    for (uint16_t i = 0; i < N; ++i) {
        if (c[i] >= Q)
            return TEST_FAILURE;
        bytes[2u * i] = (uint8_t) (c[i] >> 8u);
        bytes[2u * i + 1u] = (uint8_t) c[i];
    }
    if (memcmp(c, fndsa_vectors_trace_hashed_message_start, sizeof(fndsa_vectors_trace_hashed_message_start)) != 0)
        return TEST_FAILURE;
    sha3_256(digest, bytes, sizeof(bytes));
    if (memcmp(digest, fndsa_vectors_trace_hashed_message_digest, sizeof(digest)) != 0)
        return TEST_FAILURE;
    return TEST_SUCCESS;
}

// signatures of the reference implementation (known-answer tests number 0 and 1)
int8_t test_fndsa_verify_official_kat() {
    uint8_t signature[800];
    size_t signature_len;

    signature_len = signature_from_kat(signature, fndsa_vectors_kat_0_signed_message, sizeof(fndsa_vectors_kat_0_message));
    if (fndsa_verify(fndsa_vectors_kat_0_public_key, fndsa_vectors_kat_0_message, sizeof(fndsa_vectors_kat_0_message),
                     signature, signature_len) != SUCCESS)
        return TEST_FAILURE;
    // the same signature, padded with zeros to the fixed size
    memset(signature + signature_len, 0, sizeof(signature) - signature_len);
    if (signature_len > FNDSA_SIGNATURE_BYTE_SIZE
        || fndsa_verify(fndsa_vectors_kat_0_public_key, fndsa_vectors_kat_0_message, sizeof(fndsa_vectors_kat_0_message),
                        signature, FNDSA_SIGNATURE_BYTE_SIZE) != SUCCESS)
        return TEST_FAILURE;

    signature_len = signature_from_kat(signature, fndsa_vectors_kat_1_signed_message, sizeof(fndsa_vectors_kat_1_message));
    if (fndsa_verify(fndsa_vectors_kat_1_public_key, fndsa_vectors_kat_1_message, sizeof(fndsa_vectors_kat_1_message),
                     signature, signature_len) != SUCCESS)
        return TEST_FAILURE;
    return TEST_SUCCESS;
}

int8_t test_fndsa_verify_rejects_tampering() {
    uint8_t signature[800], message[sizeof(fndsa_vectors_kat_0_message)], public_key[FNDSA_PUBLIC_KEY_BYTE_SIZE];
    size_t message_len = sizeof(message);
    size_t signature_len = signature_from_kat(signature, fndsa_vectors_kat_0_signed_message, message_len);

    memcpy(message, fndsa_vectors_kat_0_message, message_len);
    memcpy(public_key, fndsa_vectors_kat_0_public_key, sizeof(public_key));

    // one modified bit in the message
    for (size_t i = 0; i < message_len; ++i) {
        message[i] ^= (uint8_t) (1u << (i % 8u));
        if (fndsa_verify(public_key, message, message_len, signature, signature_len) != FAILURE)
            return TEST_FAILURE;
        message[i] ^= (uint8_t) (1u << (i % 8u));
    }
    // shorter message
    if (fndsa_verify(public_key, message, message_len - 1, signature, signature_len) != FAILURE)
        return TEST_FAILURE;
    // one modified bit in the signature: header, nonce and s2
    for (size_t i = 0; i < signature_len; i += 3) {
        signature[i] ^= (uint8_t) (1u << (i % 8u));
        if (fndsa_verify(public_key, message, message_len, signature, signature_len) != FAILURE) {
            printf("\nmodified byte %u of the signature\n", (unsigned) i);
            return TEST_FAILURE;
        }
        signature[i] ^= (uint8_t) (1u << (i % 8u));
    }
    // signature followed by a zero byte: neither the padded format nor the format without padding
    signature[signature_len] = 0x00;
    if (signature_len + 1 == FNDSA_SIGNATURE_BYTE_SIZE
        || fndsa_verify(public_key, message, message_len, signature, signature_len + 1) != FAILURE)
        return TEST_FAILURE;
    // truncated signature, and signature followed by a non-zero byte
    signature[signature_len] = 0x01;
    if (fndsa_verify(public_key, message, message_len, signature, signature_len - 1) != FAILURE
        || fndsa_verify(public_key, message, message_len, signature, signature_len + 1) != FAILURE
        || fndsa_verify(public_key, message, message_len, signature, FNDSA_NONCE_BYTE_SIZE) != FAILURE)
        return TEST_FAILURE;
    // one modified bit in the public key
    for (size_t i = 0; i < sizeof(public_key); i += 50) {
        public_key[i] ^= 0x04u;
        if (fndsa_verify(public_key, message, message_len, signature, signature_len) != FAILURE)
            return TEST_FAILURE;
        public_key[i] ^= 0x04u;
    }
    // the public key of another known-answer test
    if (fndsa_verify(fndsa_vectors_kat_1_public_key, message, message_len, signature, signature_len) != FAILURE)
        return TEST_FAILURE;
    // nothing was left modified
    if (fndsa_verify(public_key, message, message_len, signature, signature_len) != SUCCESS)
        return TEST_FAILURE;
    return TEST_SUCCESS;
}

// Gaussian sampler

typedef struct {
    double mu;
    double sigma;
    // random bytes of each iteration of SamplerZ, in hexadecimal
    const char *iterations[4];
    int32_t z;
} sampler_vector_t;

// Falcon specification v1.2, table 3.2 "Test vectors for SamplerZ" (the 16 lines)
static const sampler_vector_t sampler_vectors[16] = {
    {-91.90471153063714, 1.7037990414754918, {"0fc5442ff043d66e91d1ea", "cac64ea5450a22941edc6c", NULL, NULL}, -92},
    {-8.322564895434937, 1.7037990414754918, {"f4da0f8d8444d1a77265c2", "ef6f98bbbb4bee7db8d9b3", NULL, NULL}, -8},
    {-19.096516109216804, 1.7035823083824078, {"db47f6d7fb9b19f25c36d6", "b9334d477a8bc0be68145d", NULL, NULL}, -20},
    {-11.335543982423326, 1.7035823083824078, {"ae41b4f5209665c74d00dc", "c1a8168a7bb516b3190cb4", "2c1ded26cd52aed770eca7", "dd334e0547bcc3c163ce0b"}, -12},
    {7.9386734193997555, 1.6984647769450156, {"31054166c1012780c603ae", "9b833cec73f2f41ca5807c", "c89c92158834632f9b1555", NULL}, 8},
    {-28.990850086867255, 1.6984647769450156, {"737e9d68a50a06dbbc6477", NULL, NULL, NULL}, -30},
    {-9.071257914091655, 1.6980782114808988, {"a98ddd14bf0bf22061d632", NULL, NULL, NULL}, -10},
    {-43.88754568839566, 1.6980782114808988, {"3cbf6818a68f7ab9991514", NULL, NULL, NULL}, -41},
    // the second iteration uses two bytes for the Bernoulli sampler
    {-58.17435547946095, 1.7010983419195522, {"6f8633f5bfa5d26848668e", "3d5ddd46958e97630410587c", NULL, NULL}, -61},
    {-43.58664906684732, 1.7010983419195522, {"272bc6c25f5c5ee53f83c4", "3a361fbc7cc91dc783e20a", NULL, NULL}, -46},
    {-34.70565203313315, 1.7009387219711465, {"45443c59574c2c3b07e2e1", "d9071e6d133dbe32754b0a", NULL, NULL}, -34},
    {-44.36009577368896, 1.7009387219711465, {"6ac116ed60c258e2cbaeab", "728c4823e6da36e18d08da", "5d0cc104e21cc7fd1f5ca8", "d9dbb675266c928448059e"}, -44},
    {-21.783037079346236, 1.6958406126012802, {"68163bc1e2cbf3e18e7426", NULL, NULL, NULL}, -23},
    {-39.68827784633828, 1.6958406126012802, {"d6a1b51d76222a705a0259", NULL, NULL, NULL}, -40},
    {-18.488607061056847, 1.6955259305261838, {"f0523bfaa8a394bf4ea5c1", "0f842366fde286d6a30803", NULL, NULL}, -22},
    {-48.39610939101591, 1.6955259305261838, {"87bd87e63374cee62127fc", "6931104aab64f136a0485b", NULL, NULL}, -50}
};

static uint8_t hexadecimal_digit(char c) {
    return (uint8_t) ((c >= '0' && c <= '9') ? c - '0' : c - 'a' + 10);
}

// The specification compares the random bytes of the Bernoulli sampler with the bytes of a 64-bit integer z, from
// the most significant one, and stops at the first difference: it uses one byte, rarely two. The library always
// draws 8 bytes and compares them with z as a whole, which gives the same result whatever the extra bytes are.
// The official random bytes of an iteration (9 + 1 + the bytes of the Bernoulli sampler) are therefore completed
// with zeros up to 18 bytes.
static void pad_sampler_iteration(uint8_t padded[SAMPLER_BYTES_PER_ITERATION], const uint8_t *official, size_t official_len) {
    memset(padded, 0, SAMPLER_BYTES_PER_ITERATION);
    memcpy(padded, official, official_len);
}

int8_t test_fndsa_sampler_z_official_vectors() {
    uint8_t official[12], random_bytes[4 * SAMPLER_BYTES_PER_ITERATION];
    fndsa_sampler_t sampler;
    size_t official_len, iterations;
    int32_t z;

    for (uint8_t i = 0; i < 16; ++i) {
        iterations = 0;
        while (iterations < 4 && sampler_vectors[i].iterations[iterations] != NULL) {
            official_len = strlen(sampler_vectors[i].iterations[iterations]) / 2;
            for (size_t j = 0; j < official_len; ++j)
                official[j] = (uint8_t) ((hexadecimal_digit(sampler_vectors[i].iterations[iterations][2 * j]) << 4u)
                                         | hexadecimal_digit(sampler_vectors[i].iterations[iterations][2 * j + 1]));
            pad_sampler_iteration(random_bytes + iterations * SAMPLER_BYTES_PER_ITERATION, official, official_len);
            iterations++;
        }
        fndsa_sampler_init_with_random_bytes(&sampler, random_bytes, iterations * SAMPLER_BYTES_PER_ITERATION);
        z = fndsa_sampler_z(&sampler, from_double(sampler_vectors[i].mu),
                            fndsa_fpr_div(FNDSA_FPR_ONE, from_double(sampler_vectors[i].sigma)));
        // the expected sample, obtained with exactly the expected number of iterations
        if (z != sampler_vectors[i].z || sampler.position != iterations * SAMPLER_BYTES_PER_ITERATION) {
            printf("\nvector %d: z = %d, expected %d\n", i + 1, z, sampler_vectors[i].z);
            return TEST_FAILURE;
        }
    }
    return TEST_SUCCESS;
}

#define SAMPLER_BASE_SAMPLES 200000u

// The probability of z0 is (RCDT[z0 - 1] - RCDT[z0]) / 2^72, with RCDT[-1] = 2^72 (Falcon specification, table 3.1).
// Probabilities of 0, ..., 6 and of "7 or more", rounded to 9 digits.
static const double sampler_base_probabilities[8] = {
    0.359497775, 0.309155052, 0.196615057, 0.092473540, 0.032164624, 0.008273700, 0.001573915, 0.000246338
};

// each count must be within 5 standard deviations of its expected value: (count - N p)^2 <= 25 N p (1 - p)
int8_t test_fndsa_sampler_base_distribution() {
    static const uint8_t seed[4] = {0x62, 0x61, 0x73, 0x65};
    uint32_t count[8] = {0};
    fndsa_sampler_t sampler;
    int32_t z0;
    double difference, p;

    fndsa_sampler_init(&sampler, seed, sizeof(seed));
    for (uint32_t i = 0; i < SAMPLER_BASE_SAMPLES; ++i) {
        z0 = fndsa_sampler_base(&sampler);
        if (z0 < 0 || z0 > 18)
            return TEST_FAILURE;
        count[z0 < 7 ? z0 : 7]++;
    }
    for (uint8_t k = 0; k < 8; ++k) {
        p = sampler_base_probabilities[k];
        difference = (double) count[k] - SAMPLER_BASE_SAMPLES * p;
        if (difference * difference > 25.0 * SAMPLER_BASE_SAMPLES * p * (1.0 - p)) {
            printf("\nz0 = %d: %u samples, expected %.0f\n", k, count[k], SAMPLER_BASE_SAMPLES * p);
            return TEST_FAILURE;
        }
    }
    // all zeros: u = 0 is smaller than the 18 entries of the table; all ones: u is larger than all of them
    {
        static const uint8_t zeros[9] = {0};
        static const uint8_t ones[9] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
        // u = RCDT[0] = 3024686241123004913666 = 0xA3F7F42ED3AC391802 is not smaller than RCDT[0], but smaller than u + 1
        static const uint8_t first_entry[9] = {0xA3, 0xF7, 0xF4, 0x2E, 0xD3, 0xAC, 0x39, 0x18, 0x02};
        static const uint8_t first_entry_minus_one[9] = {0xA3, 0xF7, 0xF4, 0x2E, 0xD3, 0xAC, 0x39, 0x18, 0x01};

        fndsa_sampler_init_with_random_bytes(&sampler, zeros, sizeof(zeros));
        if (fndsa_sampler_base(&sampler) != 18)
            return TEST_FAILURE;
        fndsa_sampler_init_with_random_bytes(&sampler, ones, sizeof(ones));
        if (fndsa_sampler_base(&sampler) != 0)
            return TEST_FAILURE;
        fndsa_sampler_init_with_random_bytes(&sampler, first_entry, sizeof(first_entry));
        if (fndsa_sampler_base(&sampler) != 0)
            return TEST_FAILURE;
        fndsa_sampler_init_with_random_bytes(&sampler, first_entry_minus_one, sizeof(first_entry_minus_one));
        if (fndsa_sampler_base(&sampler) != 1)
            return TEST_FAILURE;
    }
    return TEST_SUCCESS;
}

#define SAMPLER_BERNOULLI_SAMPLES 100000u

// The mathematical library is not used: the values of x are multiples of ln(2), for which exp(-x) is a power of 1/2.
int8_t test_fndsa_sampler_bernoulli_exp_probability() {
    static const uint8_t seed[4] = {0x62, 0x65, 0x72, 0x6E};
    // ln(2) = 0.6931471805599453
    const double log_2 = to_double(0x3FE62E42FEFA39EFull);
    const double ccs = 0.75;
    fndsa_sampler_t sampler;
    uint32_t count;
    double p = ccs, difference;

    fndsa_sampler_init(&sampler, seed, sizeof(seed));
    // x = 0, ln(2), 2 ln(2), 3 ln(2): probability ccs, ccs / 2, ccs / 4, ccs / 8
    for (uint8_t k = 0; k < 4; ++k) {
        count = 0;
        for (uint32_t i = 0; i < SAMPLER_BERNOULLI_SAMPLES; ++i)
            count += fndsa_sampler_bernoulli_exp(&sampler, from_double(k * log_2), from_double(ccs));
        difference = (double) count - SAMPLER_BERNOULLI_SAMPLES * p;
        if (difference * difference > 25.0 * SAMPLER_BERNOULLI_SAMPLES * p * (1.0 - p)) {
            printf("\nx = %d ln(2): %u, expected %.0f\n", k, count, SAMPLER_BERNOULLI_SAMPLES * p);
            return TEST_FAILURE;
        }
        p *= 0.5;
    }
    // x = 100: exp(-x) is smaller than 2^-64 * 2^63, the sampler never accepts
    for (uint32_t i = 0; i < 1000; ++i) {
        if (fndsa_sampler_bernoulli_exp(&sampler, from_double(100.0), from_double(ccs)) != 0)
            return TEST_FAILURE;
    }
    return TEST_SUCCESS;
}

#define SAMPLER_Z_SAMPLES 50000u

// For N samples of a Gaussian of center mu and standard deviation sigma, the empirical mean is within 5 sigma / sqrt(N)
// of mu, and the empirical variance within 5 sigma^2 sqrt(2 / N) of sigma^2, except with a negligible probability.
int8_t test_fndsa_sampler_z_mean_and_variance() {
    static const uint8_t seed[4] = {0x73, 0x61, 0x6D, 0x70};
    static const double mu[5] = {0.0, 0.3, -7.77, 100.5, 12288.999};
    // the two bounds of the range of the sampler, and values inside
    static const double sigma[5] = {1.2778336969128337, 1.5, 1.8205, 1.7, 1.3};
    // 5 sqrt(2 / N) for N = 50000
    const double variance_tolerance = 0.0317;
    fndsa_sampler_t sampler;
    fndsa_fpr_t inverse_sigma;
    double sum, sum_of_squares, centered, mean, variance;

    fndsa_sampler_init(&sampler, seed, sizeof(seed));
    for (uint8_t k = 0; k < 5; ++k) {
        inverse_sigma = fndsa_fpr_div(FNDSA_FPR_ONE, from_double(sigma[k]));
        sum = 0;
        sum_of_squares = 0;
        for (uint32_t i = 0; i < SAMPLER_Z_SAMPLES; ++i) {
            centered = (double) fndsa_sampler_z(&sampler, from_double(mu[k]), inverse_sigma) - mu[k];
            sum += centered;
            sum_of_squares += centered * centered;
        }
        mean = sum / SAMPLER_Z_SAMPLES;
        variance = sum_of_squares / SAMPLER_Z_SAMPLES - mean * mean;
        if (mean * mean * SAMPLER_Z_SAMPLES > 25.0 * sigma[k] * sigma[k]
            || variance > (1.0 + variance_tolerance) * sigma[k] * sigma[k]
            || variance < (1.0 - variance_tolerance) * sigma[k] * sigma[k]) {
            printf("\nmu = %f, sigma = %f: mean error = %f, variance = %f\n", mu[k], sigma[k], mean, variance);
            return TEST_FAILURE;
        }
    }
    return TEST_SUCCESS;
}

// Signature

// G of the official signature trace, recomputed from f, g and F
int8_t test_fndsa_complete_secret_key_official_vector() {
    int8_t f[N], g[N], F[N], G[N];
    uint8_t digest[32];

    if (fndsa_decode_secret_key(f, g, F, fndsa_vectors_trace_secret_key) != SUCCESS
        || fndsa_complete_secret_key(G, f, g, F) != SUCCESS)
        return TEST_FAILURE;
    if (memcmp(G, fndsa_vectors_trace_G_start, sizeof(fndsa_vectors_trace_G_start)) != 0)
        return TEST_FAILURE;
    sha3_256(digest, (const uint8_t *) G, sizeof(G));
    if (memcmp(digest, fndsa_vectors_trace_G_digest, sizeof(digest)) != 0)
        return TEST_FAILURE;
    // f = 0 is not invertible
    memset(f, 0, sizeof(f));
    if (fndsa_complete_secret_key(G, f, g, F) != FAILURE)
        return TEST_FAILURE;
    return TEST_SUCCESS;
}

// Complete signature against the official trace: with the key, the nonce, the message and the random bytes of the
// trace (1024 calls to SamplerZ, 1786 iterations), the library must produce the signature of the trace.
// Since each sample depends on the previous ones, this checks the whole chain: completion of the key, FFT,
// Gram matrix, LDL tree, fast Fourier sampling, sampler over the integers, rounding and compression.
int8_t test_fndsa_sign_official_vector() {
    static uint8_t random_bytes[TRACE_ITERATIONS * SAMPLER_BYTES_PER_ITERATION];
    uint8_t signature[FNDSA_SIGNATURE_BYTE_SIZE], digest[32];
    int16_t s2[N];
    fndsa_sampler_t sampler;
    size_t position = 0, official_len;
    uint16_t next_long_iteration = 0;

    // see pad_sampler_iteration: 11 official bytes per iteration, 12 for the listed ones
    for (uint16_t i = 0; i < TRACE_ITERATIONS; ++i) {
        official_len = 11;
        if (next_long_iteration < TRACE_LONG_ITERATIONS && fndsa_vectors_trace_long_iterations[next_long_iteration] == i) {
            official_len = 12;
            next_long_iteration++;
        }
        pad_sampler_iteration(random_bytes + (size_t) i * SAMPLER_BYTES_PER_ITERATION,
                              fndsa_vectors_trace_random_bytes + position, official_len);
        position += official_len;
    }
    if (position != sizeof(fndsa_vectors_trace_random_bytes))
        return TEST_FAILURE;

    fndsa_sampler_init_with_random_bytes(&sampler, random_bytes, sizeof(random_bytes));
    if (fndsa_sign_with_sampler(signature, fndsa_vectors_trace_secret_key, fndsa_vectors_trace_message,
                                sizeof(fndsa_vectors_trace_message), fndsa_vectors_trace_nonce, &sampler) != SUCCESS)
        return TEST_FAILURE;
    // all the random bytes were used, and no more
    if (sampler.position != sizeof(random_bytes))
        return TEST_FAILURE;

    if (signature[0] != FNDSA_SIGNATURE_HEADER || memcmp(signature + 1, fndsa_vectors_trace_nonce, FNDSA_NONCE_BYTE_SIZE) != 0
        || fndsa_decompress(s2, signature + 1 + FNDSA_NONCE_BYTE_SIZE, FNDSA_COMPRESSED_S2_BYTE_SIZE) != SUCCESS
        || memcmp(s2, fndsa_vectors_trace_s2_start, sizeof(fndsa_vectors_trace_s2_start)) != 0)
        return TEST_FAILURE;
    sha3_256(digest, signature, sizeof(signature));
    if (memcmp(digest, fndsa_vectors_trace_signature_digest, sizeof(digest)) != 0)
        return TEST_FAILURE;
    return TEST_SUCCESS;
}

// signatures made with the secret key of an official known-answer test are accepted with its public key
int8_t test_fndsa_sign_then_verify_with_official_key() {
    uint8_t signature[FNDSA_SIGNATURE_BYTE_SIZE], message[200], nonce[FNDSA_NONCE_BYTE_SIZE], seed[48];
    size_t message_len;

    for (uint8_t i = 0; i < 8; ++i) {
        message_len = (size_t) (i * 27u);
        random_bytes_not_secure(message, message_len);
        random_bytes_not_secure(nonce, sizeof(nonce));
        random_bytes_not_secure(seed, sizeof(seed));
        if (fndsa_sign(signature, fndsa_vectors_kat_0_secret_key, message, message_len, nonce, seed, sizeof(seed)) != SUCCESS)
            return TEST_FAILURE;
        if (signature[0] != FNDSA_SIGNATURE_HEADER || memcmp(signature + 1, nonce, sizeof(nonce)) != 0)
            return TEST_FAILURE;
        if (fndsa_verify(fndsa_vectors_kat_0_public_key, message, message_len, signature, sizeof(signature)) != SUCCESS)
            return TEST_FAILURE;
        // another key, another message, a modified signature
        if (fndsa_verify(fndsa_vectors_kat_1_public_key, message, message_len, signature, sizeof(signature)) != FAILURE)
            return TEST_FAILURE;
        message[0] ^= 0x01u;
        if (fndsa_verify(fndsa_vectors_kat_0_public_key, message, message_len + 1, signature, sizeof(signature)) != FAILURE)
            return TEST_FAILURE;
        message[0] ^= 0x01u;
        signature[100 + i] ^= 0x10u;
        if (fndsa_verify(fndsa_vectors_kat_0_public_key, message, message_len, signature, sizeof(signature)) != FAILURE)
            return TEST_FAILURE;
    }
    return TEST_SUCCESS;
}

int8_t test_fndsa_sign_is_deterministic() {
    static const uint8_t message[7] = {'m', 'e', 's', 's', 'a', 'g', 'e'};
    uint8_t signature[FNDSA_SIGNATURE_BYTE_SIZE], signature_2[FNDSA_SIGNATURE_BYTE_SIZE];
    uint8_t nonce[FNDSA_NONCE_BYTE_SIZE] = {1, 2, 3}, seed[32] = {4, 5, 6};

    // same inputs, same signature
    if (fndsa_sign(signature, fndsa_vectors_kat_0_secret_key, message, sizeof(message), nonce, seed, sizeof(seed)) != SUCCESS
        || fndsa_sign(signature_2, fndsa_vectors_kat_0_secret_key, message, sizeof(message), nonce, seed, sizeof(seed)) != SUCCESS
        || memcmp(signature, signature_2, sizeof(signature)) != 0)
        return TEST_FAILURE;
    // another seed: another signature of the same hashed message, also valid
    seed[31] ^= 0x01u;
    if (fndsa_sign(signature_2, fndsa_vectors_kat_0_secret_key, message, sizeof(message), nonce, seed, sizeof(seed)) != SUCCESS
        || memcmp(signature, signature_2, sizeof(signature)) == 0
        || fndsa_verify(fndsa_vectors_kat_0_public_key, message, sizeof(message), signature_2, sizeof(signature_2)) != SUCCESS)
        return TEST_FAILURE;
    return TEST_SUCCESS;
}

int8_t test_fndsa_sign_rejects_invalid_secret_key() {
    static const uint8_t message[3] = {1, 2, 3};
    uint8_t signature[FNDSA_SIGNATURE_BYTE_SIZE], secret_key[FNDSA_SECRET_KEY_BYTE_SIZE];
    uint8_t nonce[FNDSA_NONCE_BYTE_SIZE] = {0}, seed[32] = {0};

    // wrong header
    memcpy(secret_key, fndsa_vectors_kat_0_secret_key, sizeof(secret_key));
    secret_key[0] = FNDSA_PUBLIC_KEY_HEADER;
    if (fndsa_sign(signature, secret_key, message, sizeof(message), nonce, seed, sizeof(seed)) != FAILURE)
        return TEST_FAILURE;
    // f = g = F = 0
    memset(secret_key, 0, sizeof(secret_key));
    secret_key[0] = FNDSA_SECRET_KEY_HEADER;
    if (fndsa_sign(signature, secret_key, message, sizeof(message), nonce, seed, sizeof(seed)) != FAILURE)
        return TEST_FAILURE;
    // a modified F: f G - g F = q has no small solution G any more
    memcpy(secret_key, fndsa_vectors_kat_0_secret_key, sizeof(secret_key));
    secret_key[FNDSA_SECRET_KEY_BYTE_SIZE - 7] ^= 0x01u;
    if (fndsa_sign(signature, secret_key, message, sizeof(message), nonce, seed, sizeof(seed)) != FAILURE)
        return TEST_FAILURE;
    return TEST_SUCCESS;
}

#define NORM_SIGNATURES 40u

// (s1, s2) is a Gaussian vector of 2n coordinates of standard deviation sigma = 165.7366171829776:
// its squared norm is 2 n sigma^2 = 28127873 on average, with a standard deviation of 2 sqrt(n) sigma^2 = 1243088.
// The average over 40 signatures must be within 5 standard deviations (5 * 1243088 / sqrt(40) = 982747) of the
// expected value. A wrong standard deviation in the sampler, or a wrong LDL tree, changes this norm.
int8_t test_fndsa_signature_norm_statistics() {
    static const uint8_t message[4] = {'n', 'o', 'r', 'm'};
    uint8_t signature[FNDSA_SIGNATURE_BYTE_SIZE], nonce[FNDSA_NONCE_BYTE_SIZE] = {0}, seed[2] = {0};
    uint16_t h[N], h_ntt[N], c[N], product[N];
    int16_t s2[N];
    int32_t s1;
    uint64_t norm, total = 0;

    fndsa_decode_public_key(h, fndsa_vectors_kat_0_public_key);
    memcpy(h_ntt, h, sizeof(h));
    fndsa_ntt(h_ntt);
    for (uint8_t i = 0; i < NORM_SIGNATURES; ++i) {
        nonce[0] = i;
        seed[0] = i;
        if (fndsa_sign(signature, fndsa_vectors_kat_0_secret_key, message, sizeof(message), nonce, seed, sizeof(seed)) != SUCCESS
            || fndsa_decompress(s2, signature + 1 + FNDSA_NONCE_BYTE_SIZE, FNDSA_COMPRESSED_S2_BYTE_SIZE) != SUCCESS)
            return TEST_FAILURE;
        // s1 = c - s2 h mod q
        fndsa_hash_to_point(c, nonce, message, sizeof(message));
        for (uint16_t j = 0; j < N; ++j)
            product[j] = (uint16_t) (s2[j] < 0 ? s2[j] + (int32_t) Q : s2[j]);
        fndsa_ntt(product);
        for (uint16_t j = 0; j < N; ++j)
            product[j] = fndsa_mod_q_mul(product[j], h_ntt[j]);
        fndsa_inverse_ntt(product);
        norm = 0;
        for (uint16_t j = 0; j < N; ++j) {
            s1 = fndsa_mod_q_center(fndsa_mod_q_sub(c[j], product[j]));
            norm += (uint64_t) (s1 * s1) + (uint64_t) ((int32_t) s2[j] * s2[j]);
        }
        if (norm > FNDSA_NORM_BOUND || fndsa_verify_point(h, c, s2) != SUCCESS)
            return TEST_FAILURE;
        // a point which is not close to the lattice is rejected
        c[0] = (uint16_t) ((c[0] + Q / 2u) % Q);
        if (fndsa_verify_point(h, c, s2) != FAILURE)
            return TEST_FAILURE;
        total += norm;
    }
    if (total < (uint64_t) NORM_SIGNATURES * (28127873u - 982747u) || total > (uint64_t) NORM_SIGNATURES * (28127873u + 982747u)) {
        printf("\naverage squared norm: %llu\n", (unsigned long long) (total / NORM_SIGNATURES));
        return TEST_FAILURE;
    }
    return TEST_SUCCESS;
}

// Key generation

// For the f and g of official keys (known-answer test number 0 and signature trace), the solver of the NTRU equation
// must find the F and G of these keys: the reduced solution is essentially unique, and the reference implementation
// reduces it in the same way.
int8_t test_fndsa_solve_ntru_official_keys() {
    const uint8_t *secret_keys[2] = {fndsa_vectors_kat_0_secret_key, fndsa_vectors_trace_secret_key};
    int8_t f[N], g[N], F[N], G[N], solved_F[N], solved_G[N];

    for (uint8_t i = 0; i < 2; ++i) {
        if (fndsa_decode_secret_key(f, g, F, secret_keys[i]) != SUCCESS || fndsa_complete_secret_key(G, f, g, F) != SUCCESS)
            return TEST_FAILURE;
        if (fndsa_solve_ntru_not_constant_time(solved_F, solved_G, f, g) != SUCCESS)
            return TEST_FAILURE;
        if (memcmp(F, solved_F, sizeof(F)) != 0 || memcmp(G, solved_G, sizeof(G)) != 0)
            return TEST_FAILURE;
    }
    // f with an even sum of coefficients: no solution is searched
    f[0] = (int8_t) (f[0] + 1);
    if (fndsa_solve_ntru_not_constant_time(solved_F, solved_G, f, g) != FAILURE)
        return TEST_FAILURE;
    return TEST_SUCCESS;
}

int8_t test_fndsa_keygen_round_trip() {
    static const uint8_t message[9] = {'r', 'o', 'u', 'n', 'd', 't', 'r', 'i', 'p'};
    uint8_t public_key[FNDSA_PUBLIC_KEY_BYTE_SIZE], secret_key[FNDSA_SECRET_KEY_BYTE_SIZE];
    uint8_t public_key_2[FNDSA_PUBLIC_KEY_BYTE_SIZE], secret_key_2[FNDSA_SECRET_KEY_BYTE_SIZE];
    uint8_t first_public_key[FNDSA_PUBLIC_KEY_BYTE_SIZE];
    uint8_t signature[FNDSA_SIGNATURE_BYTE_SIZE], nonce[FNDSA_NONCE_BYTE_SIZE], seed[32], seed_2[32];
    int8_t f[N], g[N], F[N], G[N];
    uint16_t h[N], f_ntt[N], g_ntt[N];
    int32_t coefficient, sum_f, sum_g;

    memset(seed_2, 2, sizeof(seed_2));
    for (uint8_t i = 0; i < 2; ++i) {
        memset(seed, i + 1, sizeof(seed));
        if (fndsa_keygen_not_constant_time(public_key, secret_key, seed, sizeof(seed)) != SUCCESS)
            return TEST_FAILURE;
        if (i == 0)
            memcpy(first_public_key, public_key, sizeof(public_key));

        // the keys are well formed, and h f = g mod q
        if (fndsa_decode_secret_key(f, g, F, secret_key) != SUCCESS || fndsa_complete_secret_key(G, f, g, F) != SUCCESS
            || fndsa_decode_public_key(h, public_key) != SUCCESS)
            return TEST_FAILURE;
        sum_f = 0;
        sum_g = 0;
        for (uint16_t j = 0; j < N; ++j) {
            f_ntt[j] = (uint16_t) (f[j] < 0 ? f[j] + (int32_t) Q : f[j]);
            g_ntt[j] = (uint16_t) (g[j] < 0 ? g[j] + (int32_t) Q : g[j]);
            sum_f += f[j];
            sum_g += g[j];
        }
        if ((sum_f & 1) == 0 || (sum_g & 1) == 0)
            return TEST_FAILURE;
        fndsa_ntt(f_ntt);
        fndsa_ntt(g_ntt);
        fndsa_ntt(h);
        for (uint16_t j = 0; j < N; ++j) {
            if (fndsa_mod_q_mul(h[j], f_ntt[j]) != g_ntt[j])
                return TEST_FAILURE;
        }
        // f G - g F = q over the integers: constant coefficient (the others are checked modulo q by the signature)
        coefficient = (int32_t) f[0] * G[0] - (int32_t) g[0] * F[0];
        for (uint16_t j = 1; j < N; ++j)
            coefficient -= (int32_t) f[j] * G[N - j] - (int32_t) g[j] * F[N - j];
        if (coefficient != (int32_t) Q)
            return TEST_FAILURE;

        // signatures made with the secret key are accepted with the public key
        for (uint8_t j = 0; j < 3; ++j) {
            memset(nonce, j, sizeof(nonce));
            seed[0] ^= 0x80u;
            if (fndsa_sign(signature, secret_key, message, sizeof(message), nonce, seed, sizeof(seed)) != SUCCESS
                || fndsa_verify(public_key, message, sizeof(message), signature, sizeof(signature)) != SUCCESS)
                return TEST_FAILURE;
            signature[60] ^= 0x01u;
            if (fndsa_verify(public_key, message, sizeof(message), signature, sizeof(signature)) != FAILURE
                || fndsa_verify(fndsa_vectors_kat_0_public_key, message, sizeof(message), signature, sizeof(signature)) != FAILURE)
                return TEST_FAILURE;
        }
    }
    // the key generation is deterministic (seed of the second key), and the two seeds gave two keys
    if (fndsa_keygen_not_constant_time(public_key_2, secret_key_2, seed_2, sizeof(seed_2)) != SUCCESS
        || memcmp(public_key, public_key_2, sizeof(public_key)) != 0 || memcmp(secret_key, secret_key_2, sizeof(secret_key)) != 0
        || memcmp(public_key, first_public_key, sizeof(public_key)) == 0)
        return TEST_FAILURE;
    return TEST_SUCCESS;
}

// Pairs: constant-time function against its variable-time counterpart

int8_t test_fndsa_fpr_shifts_pair() {
    uint64_t x;
    uint32_t shift, shift_2;

    for (uint32_t i = 0; i < 2000; ++i) {
        x = random_uint64_not_secure();
        if (i == 0)
            x = 0;
        if (i == 1)
            x = 0xFFFFFFFFFFFFFFFFull;
        if (i % 4u == 2)
            x <<= (uint32_t) rand() % 64u;
        // all the shift amounts
        for (uint32_t n = 0; n < 64; ++n) {
            if (fndsa_fpr_shift_right(x, n) != fndsa_fpr_shift_right_not_constant_time(x, n) || fndsa_fpr_shift_right(x, n) != x >> n
                || fndsa_fpr_shift_left(x, n) != fndsa_fpr_shift_left_not_constant_time(x, n)
                || fndsa_fpr_shift_right_sticky(x, n) != fndsa_fpr_shift_right_sticky_not_constant_time(x, n)) {
                printf("\nx = %016llx, n = %u\n", (unsigned long long) x, n);
                return TEST_FAILURE;
            }
            // all the numbers of leading zeros
            if (fndsa_fpr_normalize(x >> n, &shift) != fndsa_fpr_normalize_not_constant_time(x >> n, &shift_2) || shift != shift_2)
                return TEST_FAILURE;
        }
    }
    if (fndsa_fpr_normalize(1, &shift) != (1ull << 63u) || shift != 63 || fndsa_fpr_normalize(0, &shift) != 0 || shift != 63)
        return TEST_FAILURE;
    return TEST_SUCCESS;
}

// special operands for the pairs: zeros, equal or opposite values, neighbours
static void special_fpr_operands(fndsa_fpr_t *x, fndsa_fpr_t *y, uint32_t i) {
    if (i % 50u == 0)
        *y = fndsa_fpr_neg(*x);
    if (i % 50u == 1)
        *y = *x;
    if (i % 50u == 2)
        *x = FNDSA_FPR_ZERO;
    if (i % 50u == 3)
        *y = FNDSA_FPR_ZERO;
    if (i % 50u == 4)
        *y = fndsa_fpr_neg(FNDSA_FPR_ZERO);
    if (i % 50u == 5)
        *x = fndsa_fpr_neg(FNDSA_FPR_ZERO);
    if (i % 50u == 6)
        *y = *x + 1u;
    if (i % 50u == 7)
        *y = fndsa_fpr_neg(*x) - 1u;
    if (i % 500u == 8) {
        *x = FNDSA_FPR_ZERO;
        *y = fndsa_fpr_neg(FNDSA_FPR_ZERO);
    }
    // exact quotients and squares: early exit of the variable-time division
    if (i % 50u == 9)
        *x = fndsa_fpr_mul(*y, fndsa_fpr_of((int64_t) (i % 1000u)));
    if (i % 50u == 10)
        *x = fndsa_fpr_sqr(fndsa_fpr_of((int64_t) i));
}

int8_t test_fndsa_fpr_arithmetic_pair() {
    static const uint32_t spreads[4] = {2, 60, 300, 500};
    fndsa_fpr_t x, y, absolute_x;

    for (uint32_t i = 0; i < 300000; ++i) {
        x = random_fpr_not_secure(spreads[i % 4u]);
        y = random_fpr_not_secure(spreads[i % 4u]);
        special_fpr_operands(&x, &y, i);
        absolute_x = x & 0x7FFFFFFFFFFFFFFFull;
        if (fndsa_fpr_add(x, y) != fndsa_fpr_add_not_constant_time(x, y)
            || fndsa_fpr_sub(x, y) != fndsa_fpr_sub_not_constant_time(x, y)
            || fndsa_fpr_mul(x, y) != fndsa_fpr_mul_not_constant_time(x, y)
            || fndsa_fpr_sqr(x) != fndsa_fpr_sqr_not_constant_time(x)
            || fndsa_fpr_sqrt(absolute_x) != fndsa_fpr_sqrt_not_constant_time(absolute_x)
            || fndsa_fpr_half(x) != fndsa_fpr_half_not_constant_time(x)
            || fndsa_fpr_double(x) != fndsa_fpr_double_not_constant_time(x)
            || fndsa_fpr_is_less_than(x, y) != fndsa_fpr_is_less_than_not_constant_time(x, y)
            || fndsa_fpr_is_less_than(y, x) != fndsa_fpr_is_less_than_not_constant_time(y, x)) {
            printf("\nx = %016llx, y = %016llx\n", (unsigned long long) x, (unsigned long long) y);
            return TEST_FAILURE;
        }
        // no division by zero
        if ((y << 1u) != 0 && fndsa_fpr_div(x, y) != fndsa_fpr_div_not_constant_time(x, y)) {
            printf("\ndivision: x = %016llx, y = %016llx\n", (unsigned long long) x, (unsigned long long) y);
            return TEST_FAILURE;
        }
    }
    return TEST_SUCCESS;
}

int8_t test_fndsa_fpr_conversions_pair() {
    static const uint32_t spreads[4] = {2, 30, 61, 70};
    fndsa_fpr_t x;
    int64_t i64;
    int32_t scale;

    for (uint32_t i = 0; i < 300000; ++i) {
        // including values a little larger than 2^63, where both versions clamp in the same way
        x = random_fpr_not_secure(spreads[i % 4u]);
        if (i % 100u == 0)
            x = FNDSA_FPR_ZERO;
        if (i % 100u == 1)
            x = fndsa_fpr_neg(FNDSA_FPR_ZERO);
        if (i % 4u == 3)
            x = from_double((double) ((int32_t) (i % 4001u) - 2000) * 0.25);
        if (fndsa_fpr_rint(x) != fndsa_fpr_rint_not_constant_time(x) || fndsa_fpr_floor(x) != fndsa_fpr_floor_not_constant_time(x)
            || fndsa_fpr_trunc(x) != fndsa_fpr_trunc_not_constant_time(x)) {
            printf("\nx = %016llx\n", (unsigned long long) x);
            return TEST_FAILURE;
        }
        i64 = (int64_t) random_uint64_not_secure() >> ((uint32_t) rand() % 64u);
        if (i % 100u == 0)
            i64 = INT64_MIN;
        if (i % 100u == 1)
            i64 = 0;
        if (i % 100u == 2)
            i64 = INT64_MAX;
        if (i % 100u == 3)
            i64 = -1;
        scale = (int32_t) ((uint32_t) rand() % 201u) - 100;
        if (fndsa_fpr_of(i64) != fndsa_fpr_of_not_constant_time(i64)
            || fndsa_fpr_scaled(i64, scale) != fndsa_fpr_scaled_not_constant_time(i64, scale)) {
            printf("\ni = %lld, scale = %d\n", (long long) i64, scale);
            return TEST_FAILURE;
        }
    }
    return TEST_SUCCESS;
}

// all the values of a (and of b for the inverse and the centered representative), with some values of b
int8_t test_fndsa_mod_q_arithmetic_pair() {
    uint16_t b;

    for (uint32_t a = 0; a < Q; ++a) {
        for (uint32_t i = 0; i < 50; ++i) {
            b = (uint16_t) ((i < 4) ? (i < 2 ? i : Q - 4u + i) : (uint32_t) rand() % Q);
            if (i == 4)
                b = (uint16_t) a;
            if (i == 5)
                b = (uint16_t) ((Q - a) % Q);
            if (fndsa_mod_q_add((uint16_t) a, b) != fndsa_mod_q_add_not_constant_time((uint16_t) a, b)
                || fndsa_mod_q_sub((uint16_t) a, b) != fndsa_mod_q_sub_not_constant_time((uint16_t) a, b)
                || fndsa_mod_q_mul((uint16_t) a, b) != fndsa_mod_q_mul_not_constant_time((uint16_t) a, b)) {
                printf("\na = %u, b = %u\n", a, b);
                return TEST_FAILURE;
            }
        }
        // Fermat's little theorem against the extended Euclidean algorithm, including a = 0
        if (fndsa_mod_q_inverse((uint16_t) a) != fndsa_mod_q_inverse_not_constant_time((uint16_t) a)
            || fndsa_mod_q_center((uint16_t) a) != fndsa_mod_q_center_not_constant_time((uint16_t) a)) {
            printf("\na = %u\n", a);
            return TEST_FAILURE;
        }
    }
    return TEST_SUCCESS;
}

int8_t test_fndsa_secret_key_encoding_pair() {
    int8_t f[N], g[N], F[N], f_2[N], g_2[N], F_2[N];
    uint8_t secret_key[FNDSA_SECRET_KEY_BYTE_SIZE], encoded[FNDSA_SECRET_KEY_BYTE_SIZE], encoded_2[FNDSA_SECRET_KEY_BYTE_SIZE];
    uint8_t status;
    uint32_t valid_keys = 0;
    size_t position;

    // official key
    if (fndsa_decode_secret_key(f, g, F, fndsa_vectors_kat_0_secret_key) != SUCCESS
        || fndsa_decode_secret_key_not_constant_time(f_2, g_2, F_2, fndsa_vectors_kat_0_secret_key) != SUCCESS
        || memcmp(f, f_2, sizeof(f)) != 0 || memcmp(g, g_2, sizeof(g)) != 0 || memcmp(F, F_2, sizeof(F)) != 0)
        return TEST_FAILURE;
    if (fndsa_encode_secret_key(encoded, f, g, F) != SUCCESS || fndsa_encode_secret_key_not_constant_time(encoded_2, f, g, F) != SUCCESS
        || memcmp(encoded, encoded_2, sizeof(encoded)) != 0)
        return TEST_FAILURE;

    // random modifications of the official key: both versions accept the same keys, and decode them identically
    for (uint32_t i = 0; i < 300; ++i) {
        memcpy(secret_key, fndsa_vectors_kat_0_secret_key, sizeof(secret_key));
        for (uint8_t j = 0; j < 1u + i % 3u; ++j) {
            position = (size_t) rand() % sizeof(secret_key);
            secret_key[position] = (i % 2u) ? (uint8_t) rand() : 0x80u;
        }
        if (i == 0)
            secret_key[0] = FNDSA_PUBLIC_KEY_HEADER;
        // -32 as first and last coefficients of f and g, -128 as first and last coefficients of F
        if (i == 1)
            secret_key[1] = 0x80;
        if (i == 2)
            secret_key[384] = (uint8_t) ((secret_key[384] & 0xC0u) | 0x20u);
        if (i == 3)
            secret_key[768] = (uint8_t) ((secret_key[768] & 0xC0u) | 0x20u);
        if (i == 4)
            secret_key[769] = 0x80;
        if (i == 5)
            secret_key[1280] = 0x80;
        status = fndsa_decode_secret_key(f, g, F, secret_key);
        if (status != fndsa_decode_secret_key_not_constant_time(f_2, g_2, F_2, secret_key))
            return TEST_FAILURE;
        if (i < 6 && status != FAILURE)
            return TEST_FAILURE;
        if (status == SUCCESS) {
            valid_keys++;
            if (memcmp(f, f_2, sizeof(f)) != 0 || memcmp(g, g_2, sizeof(g)) != 0 || memcmp(F, F_2, sizeof(F)) != 0)
                return TEST_FAILURE;
        }
    }
    if (valid_keys == 0 || valid_keys > 294)
        return TEST_FAILURE;

    // encoding: coefficients at the bounds and just outside
    fndsa_decode_secret_key(f, g, F, fndsa_vectors_kat_0_secret_key);
    for (uint32_t i = 0; i < 200; ++i) {
        static const int8_t small_values[4] = {31, -31, 32, -32};
        static const int8_t large_values[4] = {127, -127, -128, 0};
        memcpy(f_2, f, sizeof(f));
        memcpy(g_2, g, sizeof(g));
        memcpy(F_2, F, sizeof(F));
        f_2[(uint32_t) rand() % N] = small_values[i % 4u];
        g_2[(uint32_t) rand() % N] = small_values[(i / 4u) % 4u];
        F_2[(uint32_t) rand() % N] = large_values[(i / 16u) % 4u];
        status = fndsa_encode_secret_key(encoded, f_2, g_2, F_2);
        if (status != fndsa_encode_secret_key_not_constant_time(encoded_2, f_2, g_2, F_2))
            return TEST_FAILURE;
        if (status != ((i % 4u < 2 && (i / 4u) % 4u < 2 && (i / 16u) % 4u != 2) ? SUCCESS : FAILURE))
            return TEST_FAILURE;
        if (status == SUCCESS && memcmp(encoded, encoded_2, sizeof(encoded)) != 0)
            return TEST_FAILURE;
    }
    return TEST_SUCCESS;
}

int8_t test_fndsa_complete_secret_key_pair() {
    const uint8_t *secret_keys[2] = {fndsa_vectors_kat_0_secret_key, fndsa_vectors_trace_secret_key};
    int8_t f[N], g[N], F[N], G[N], G_2[N], t;
    uint8_t status;

    for (uint8_t i = 0; i < 2; ++i) {
        // valid keys
        fndsa_decode_secret_key(f, g, F, secret_keys[i]);
        if (fndsa_complete_secret_key(G, f, g, F) != SUCCESS || fndsa_complete_secret_key_not_constant_time(G_2, f, g, F) != SUCCESS
            || memcmp(G, G_2, sizeof(G)) != 0)
            return TEST_FAILURE;
        // (f, g, F, G) valid implies (g, f, G, F) "valid" up to a sign: f G - g F = q becomes g (-F) - f (-G) = q,
        // i.e. the key (g, f, -G) completes to -F: a second valid input, with other values
        for (uint16_t j = 0; j < N; ++j) {
            t = f[j];
            f[j] = g[j];
            g[j] = t;
            t = (int8_t) -G[j];
            G[j] = F[j];
            F[j] = t;
        }
        if (fndsa_complete_secret_key(G_2, f, g, F) != SUCCESS || fndsa_complete_secret_key_not_constant_time(G, f, g, F) != SUCCESS
            || memcmp(G, G_2, sizeof(G)) != 0)
            return TEST_FAILURE;
        // one modified coefficient: G does not fit in 8 bits any more
        for (uint8_t j = 0; j < 20; ++j) {
            fndsa_decode_secret_key(f, g, F, secret_keys[i]);
            F[(uint32_t) rand() % N] ^= 0x01;
            status = fndsa_complete_secret_key(G, f, g, F);
            if (status != FAILURE || fndsa_complete_secret_key_not_constant_time(G_2, f, g, F) != FAILURE)
                return TEST_FAILURE;
        }
    }
    // f = 0 is not invertible modulo q
    memset(f, 0, sizeof(f));
    if (fndsa_complete_secret_key(G, f, g, F) != FAILURE || fndsa_complete_secret_key_not_constant_time(G_2, f, g, F) != FAILURE)
        return TEST_FAILURE;
    f[0] = 1;
    f[1] = 1;
    // f = 1 + x is invertible; G = g F / f is then a random-looking polynomial: both fail on the range, or both succeed
    status = fndsa_complete_secret_key(G, f, g, F);
    if (status != fndsa_complete_secret_key_not_constant_time(G_2, f, g, F))
        return TEST_FAILURE;
    // f = 1 and g = F = 1: G = 1
    memset(f, 0, sizeof(f));
    memset(g, 0, sizeof(g));
    memset(F, 0, sizeof(F));
    f[0] = 1;
    g[0] = 1;
    F[0] = 1;
    if (fndsa_complete_secret_key(G, f, g, F) != SUCCESS || fndsa_complete_secret_key_not_constant_time(G_2, f, g, F) != SUCCESS
        || memcmp(G, G_2, sizeof(G)) != 0 || G[0] != 1 || G[1] != 0)
        return TEST_FAILURE;
    return TEST_SUCCESS;
}

// same 9 random bytes, same sample; the leading bytes are sometimes zero to reach all the values of the sample
int8_t test_fndsa_sampler_base_pair() {
    uint8_t random_bytes[9];
    uint32_t seen = 0;
    fndsa_sampler_t sampler, sampler_2;
    int32_t z0;

    for (uint32_t i = 0; i < 100000; ++i) {
        random_bytes_not_secure(random_bytes, sizeof(random_bytes));
        memset(random_bytes, (i % 20u == 10) ? 0xFF : 0x00, i % 10u);
        // a few bits after the zeros
        if (i % 10u != 0 && i % 3u == 0)
            random_bytes[i % 10u - 1u] = (uint8_t) (1u << (i % 8u));
        fndsa_sampler_init_with_random_bytes(&sampler, random_bytes, sizeof(random_bytes));
        fndsa_sampler_init_with_random_bytes(&sampler_2, random_bytes, sizeof(random_bytes));
        z0 = fndsa_sampler_base(&sampler);
        if (z0 != fndsa_sampler_base_not_constant_time(&sampler_2) || sampler.position != 9 || sampler_2.position != 9) {
            printf("\nz0 = %d\n", z0);
            return TEST_FAILURE;
        }
        seen |= 1u << z0;
    }
    // all the values 0, ..., 18 were sampled
    if (seen != 0x7FFFFu)
        return TEST_FAILURE;
    return TEST_SUCCESS;
}

// ln(2) = 0.6931471805599453
#define LOG_2_BITS 0x3FE62E42FEFA39EFull

// same random bytes, same bit; the variable-time version reads 1 to 8 bytes, the other one always 8
int8_t test_fndsa_sampler_bernoulli_exp_pair() {
    const double log_2 = to_double(LOG_2_BITS);
    uint8_t random_bytes[8];
    uint32_t count_by_length[9] = {0}, accepted = 0;
    fndsa_sampler_t sampler, sampler_2;
    fndsa_fpr_t x, ccs;
    uint8_t bit;

    for (uint32_t i = 0; i < 100000; ++i) {
        // exp(-x) is about 2^(-8 j): the j most significant bytes of the compared value are zero.
        // With j random bytes equal to zero, the lazy comparison needs more than j bytes.
        uint32_t j = i % 9u;
        x = from_double(8.0 * j * log_2 + (double) (rand() % 1000) / 1000.0);
        ccs = from_double(0.5 + (double) (rand() % 501) / 1000.0);
        random_bytes_not_secure(random_bytes, sizeof(random_bytes));
        memset(random_bytes, 0, j < 8 ? j : 8);
        // sometimes all the bytes are equal to those of the compared value (when it is 0 or 1)
        if (i % 90u == 8) {
            x = from_double(100.0);
            random_bytes[7] = (uint8_t) (i % 2u);
        }
        fndsa_sampler_init_with_random_bytes(&sampler, random_bytes, sizeof(random_bytes));
        fndsa_sampler_init_with_random_bytes(&sampler_2, random_bytes, sizeof(random_bytes));
        bit = fndsa_sampler_bernoulli_exp(&sampler, x, ccs);
        if (bit != fndsa_sampler_bernoulli_exp_not_constant_time(&sampler_2, x, ccs)
            || sampler.position != 8 || sampler_2.position < 1 || sampler_2.position > 8) {
            printf("\nx = %f, ccs = %f\n", to_double(x), to_double(ccs));
            return TEST_FAILURE;
        }
        count_by_length[sampler_2.position]++;
        accepted += bit;
    }
    // the test went through all the lengths of the lazy comparison, and through both results
    for (uint8_t k = 1; k <= 8; ++k) {
        if (count_by_length[k] == 0)
            return TEST_FAILURE;
    }
    if (accepted < 1000 || accepted > 99000)
        return TEST_FAILURE;
    return TEST_SUCCESS;
}

// sigma_min = 1.2778336969128337 and 1 / (2 sigma_max^2) = 0.15086504887537272 (constants of the sampler)
#define SIGMA_MIN_BITS 0x3FF47201BF1F7A75ull
#define INVERSE_2_SIGMA_MAX_SQUARED_BITS 0x3FC34F8BC183BBC2ull
#define SAMPLER_Z_PAIR_MAX_ITERATIONS 24u

// From the random bytes read by fndsa_sampler_z (18 per iteration), build the ones that
// fndsa_sampler_z_not_constant_time must read to see the same random values: for each iteration, the 9 + 1 first
// bytes and only the bytes of the Bernoulli sampler that the lazy comparison uses. To know how many, the iteration
// is recomputed here (algorithm 15 of the specification). Return the length of the result.
static size_t lazy_sampler_bytes(uint8_t *lazy, const uint8_t *bytes, size_t iterations, fndsa_fpr_t mu, fndsa_fpr_t inverse_sigma) {
    fndsa_fpr_t r = fndsa_fpr_sub(mu, fndsa_fpr_of(fndsa_fpr_floor(mu)));
    fndsa_fpr_t half_inverse_variance = fndsa_fpr_half(fndsa_fpr_sqr(inverse_sigma));
    fndsa_fpr_t ccs = fndsa_fpr_mul(inverse_sigma, SIGMA_MIN_BITS), x;
    fndsa_sampler_t sampler;
    size_t lazy_len = 0;
    int32_t z0, z;

    for (size_t i = 0; i < iterations; ++i) {
        const uint8_t *iteration = bytes + i * SAMPLER_BYTES_PER_ITERATION;

        fndsa_sampler_init_with_random_bytes(&sampler, iteration, 9);
        z0 = fndsa_sampler_base(&sampler);
        z = (iteration[9] & 1) ? z0 + 1 : -z0;
        x = fndsa_fpr_mul(fndsa_fpr_sqr(fndsa_fpr_sub(fndsa_fpr_of(z), r)), half_inverse_variance);
        x = fndsa_fpr_sub(x, fndsa_fpr_mul(fndsa_fpr_of((int64_t) z0 * z0), INVERSE_2_SIGMA_MAX_SQUARED_BITS));
        fndsa_sampler_init_with_random_bytes(&sampler, iteration + 10, 8);
        fndsa_sampler_bernoulli_exp_not_constant_time(&sampler, x, ccs);
        memcpy(lazy + lazy_len, iteration, 10 + sampler.position);
        lazy_len += 10 + sampler.position;
    }
    return lazy_len;
}

int8_t test_fndsa_sampler_z_pair() {
    uint8_t random_bytes[SAMPLER_Z_PAIR_MAX_ITERATIONS * SAMPLER_BYTES_PER_ITERATION], lazy[sizeof(random_bytes)];
    uint8_t official[4 * 12];
    fndsa_sampler_t sampler, sampler_2;
    fndsa_fpr_t mu, inverse_sigma;
    size_t official_len, iterations, lazy_len;
    uint32_t compared = 0, longer = 0;
    int32_t z;

    // official vectors (table 3.2 of the specification): the variable-time sampler reads the official random bytes
    // as they are, without the padding that the constant-time sampler needs
    for (uint8_t i = 0; i < 16; ++i) {
        official_len = 0;
        for (iterations = 0; iterations < 4 && sampler_vectors[i].iterations[iterations] != NULL; ++iterations) {
            const char *hexadecimal = sampler_vectors[i].iterations[iterations];
            for (size_t j = 0; j < strlen(hexadecimal) / 2; ++j)
                official[official_len++] = (uint8_t) ((hexadecimal_digit(hexadecimal[2 * j]) << 4u) | hexadecimal_digit(hexadecimal[2 * j + 1]));
        }
        fndsa_sampler_init_with_random_bytes(&sampler, official, official_len);
        z = fndsa_sampler_z_not_constant_time(&sampler, from_double(sampler_vectors[i].mu),
                                              fndsa_fpr_div_not_constant_time(FNDSA_FPR_ONE, from_double(sampler_vectors[i].sigma)));
        if (z != sampler_vectors[i].z || sampler.position != official_len) {
            printf("\nvector %d: z = %d, expected %d\n", i + 1, z, sampler_vectors[i].z);
            return TEST_FAILURE;
        }
    }

    // random centers, standard deviations and random bytes
    for (uint32_t i = 0; i < 20000; ++i) {
        mu = from_double((double) (rand() % 2000001 - 1000000) / 5000.0);
        // from sigma_min to sigma_max
        inverse_sigma = fndsa_fpr_div(FNDSA_FPR_ONE, from_double(1.2779 + (double) (rand() % 5426) / 10000.0));
        if (i % 10u == 0)
            mu = fndsa_fpr_of((int64_t) (rand() % 100) - 50);
        random_bytes_not_secure(random_bytes, sizeof(random_bytes));
        // small values of the base sampler and leading zeros in the Bernoulli bytes, to get longer comparisons
        if (i % 4u == 1) {
            for (size_t j = 0; j < SAMPLER_Z_PAIR_MAX_ITERATIONS; ++j)
                memset(random_bytes + j * SAMPLER_BYTES_PER_ITERATION + 10, 0, (j + i) % 4u);
        }
        fndsa_sampler_init_with_random_bytes(&sampler, random_bytes, sizeof(random_bytes));
        z = fndsa_sampler_z(&sampler, mu, inverse_sigma);
        // the sampler did not accept within the available bytes (very rare): the sample is not meaningful
        if (sampler.position == sizeof(random_bytes))
            continue;
        iterations = sampler.position / SAMPLER_BYTES_PER_ITERATION;
        lazy_len = lazy_sampler_bytes(lazy, random_bytes, iterations, mu, inverse_sigma);
        fndsa_sampler_init_with_random_bytes(&sampler_2, lazy, lazy_len);
        if (z != fndsa_sampler_z_not_constant_time(&sampler_2, mu, inverse_sigma)
            || sampler.position != iterations * SAMPLER_BYTES_PER_ITERATION || sampler_2.position != lazy_len) {
            printf("\nmu = %f, 1 / sigma = %f, z = %d\n", to_double(mu), to_double(inverse_sigma), z);
            return TEST_FAILURE;
        }
        compared++;
        if (lazy_len > iterations * 11u)
            longer++;
    }
    // almost all the cases were compared, and some of them with comparisons of more than one byte
    if (compared < 19900 || longer < 10)
        return TEST_FAILURE;
    return TEST_SUCCESS;
}

int8_t test_fndsa_round_and_check_norm_pair() {
    static fndsa_fpr_t v0[N], v1[N];
    uint16_t c[N];
    int16_t s2[N], s2_2[N];
    uint8_t status;
    uint32_t accepted = 0, rejected = 0;

    for (uint32_t i = 0; i < 300; ++i) {
        // coefficients of s1 and s2 around +-290 on average: the squared norm is around the bound,
        // so that both results happen
        for (uint16_t j = 0; j < N; ++j) {
            c[j] = (uint16_t) ((uint32_t) rand() % Q);
            v0[j] = from_double((double) c[j] + (double) (rand() % 631 - 315) + (double) (rand() % 8) / 8.0);
            v1[j] = from_double((double) (rand() % 631 - 315) + (double) (rand() % 8) / 8.0);
        }
        // one coefficient of s1 or of s2 which does not fit in 16 bits, or just fits
        if (i % 10u == 1)
            v0[(uint32_t) rand() % N] = from_double((double) c[0] + 1.0e9);
        if (i % 10u == 2)
            v1[(uint32_t) rand() % N] = from_double(-32769.0);
        if (i % 10u == 3)
            v1[(uint32_t) rand() % N] = from_double(32768.0);
        if (i % 10u == 4)
            v1[N - 1] = from_double(-9.0e18);
        status = fndsa_round_and_check_norm(s2, c, v0, v1);
        if (status != fndsa_round_and_check_norm_not_constant_time(s2_2, c, v0, v1))
            return TEST_FAILURE;
        if (i % 10u >= 1 && i % 10u <= 4 && status != FAILURE)
            return TEST_FAILURE;
        if (status == SUCCESS) {
            accepted++;
            if (memcmp(s2, s2_2, sizeof(s2)) != 0)
                return TEST_FAILURE;
        } else {
            rejected++;
        }
    }
    if (accepted < 20 || rejected < 20)
        return TEST_FAILURE;

    // squared norm exactly equal to the bound, 34034726 = 5833^2 + 104^2 + 4^2 + 2^2 + 1^2: accepted;
    // with one more coefficient equal to 1: rejected
    for (uint16_t j = 0; j < N; ++j) {
        c[j] = 0;
        v0[j] = FNDSA_FPR_ZERO;
        v1[j] = FNDSA_FPR_ZERO;
    }
    v1[3] = fndsa_fpr_of(-5833);
    v1[100] = fndsa_fpr_of(104);
    v0[200] = fndsa_fpr_of(-4);
    v0[300] = fndsa_fpr_of(2);
    v1[N - 1] = fndsa_fpr_of(1);
    if (fndsa_round_and_check_norm(s2, c, v0, v1) != SUCCESS || fndsa_round_and_check_norm_not_constant_time(s2_2, c, v0, v1) != SUCCESS
        || memcmp(s2, s2_2, sizeof(s2)) != 0 || s2[3] != 5833 || s2[N - 1] != -1)
        return TEST_FAILURE;
    v0[0] = fndsa_fpr_of(1);
    if (fndsa_round_and_check_norm(s2, c, v0, v1) != FAILURE || fndsa_round_and_check_norm_not_constant_time(s2_2, c, v0, v1) != FAILURE)
        return TEST_FAILURE;
    return TEST_SUCCESS;
}

// The variable-time signature reads the random bytes exactly as the specification does: with the official random
// bytes of the signature trace, without any padding, it must produce the official signature
// (compare with test_fndsa_sign_official_vector, where the constant-time signature needs padded bytes).
int8_t test_fndsa_sign_not_constant_time_official_vector() {
    uint8_t signature[FNDSA_SIGNATURE_BYTE_SIZE], digest[32];
    fndsa_sampler_t sampler;

    fndsa_sampler_init_with_random_bytes(&sampler, fndsa_vectors_trace_random_bytes, sizeof(fndsa_vectors_trace_random_bytes));
    if (fndsa_sign_with_sampler_not_constant_time(signature, fndsa_vectors_trace_secret_key, fndsa_vectors_trace_message,
                                                  sizeof(fndsa_vectors_trace_message), fndsa_vectors_trace_nonce, &sampler) != SUCCESS)
        return TEST_FAILURE;
    // all the random bytes were used, and no more
    if (sampler.position != sizeof(fndsa_vectors_trace_random_bytes))
        return TEST_FAILURE;
    sha3_256(digest, signature, sizeof(signature));
    if (memcmp(digest, fndsa_vectors_trace_signature_digest, sizeof(digest)) != 0)
        return TEST_FAILURE;
    return TEST_SUCCESS;
}

// The two signature functions accept and reject the same secret keys, and both produce valid signatures.
// (For the same seed the signatures differ, since the two samplers do not read the same number of random bytes;
// with the same random values, they are equal: this is what the two tests on the official trace show.)
int8_t test_fndsa_sign_pair() {
    uint8_t signature[FNDSA_SIGNATURE_BYTE_SIZE], signature_2[FNDSA_SIGNATURE_BYTE_SIZE];
    uint8_t secret_key[FNDSA_SECRET_KEY_BYTE_SIZE], message[100], nonce[FNDSA_NONCE_BYTE_SIZE], seed[32];
    size_t message_len;

    // valid key
    for (uint8_t i = 0; i < 6; ++i) {
        message_len = (size_t) (i * 19u);
        random_bytes_not_secure(message, message_len);
        random_bytes_not_secure(nonce, sizeof(nonce));
        random_bytes_not_secure(seed, sizeof(seed));
        if (fndsa_sign(signature, fndsa_vectors_kat_0_secret_key, message, message_len, nonce, seed, sizeof(seed)) != SUCCESS
            || fndsa_sign_not_constant_time(signature_2, fndsa_vectors_kat_0_secret_key, message, message_len, nonce, seed, sizeof(seed)) != SUCCESS)
            return TEST_FAILURE;
        if (fndsa_verify(fndsa_vectors_kat_0_public_key, message, message_len, signature, sizeof(signature)) != SUCCESS
            || fndsa_verify(fndsa_vectors_kat_0_public_key, message, message_len, signature_2, sizeof(signature_2)) != SUCCESS)
            return TEST_FAILURE;
        // same header and nonce
        if (memcmp(signature, signature_2, 1 + FNDSA_NONCE_BYTE_SIZE) != 0)
            return TEST_FAILURE;
        // the variable-time signature is deterministic too
        if (i == 0) {
            if (fndsa_sign_not_constant_time(signature, fndsa_vectors_kat_0_secret_key, message, message_len, nonce, seed, sizeof(seed)) != SUCCESS
                || memcmp(signature, signature_2, sizeof(signature)) != 0)
                return TEST_FAILURE;
        }
        // and it is rejected like the other one when it is modified
        signature_2[200] ^= 0x02u;
        if (fndsa_verify(fndsa_vectors_kat_0_public_key, message, message_len, signature_2, sizeof(signature_2)) != FAILURE)
            return TEST_FAILURE;
    }

    // invalid keys: wrong header, forbidden value, f = 0, modified F, modified f
    for (uint8_t i = 0; i < 12; ++i) {
        memcpy(secret_key, fndsa_vectors_kat_0_secret_key, sizeof(secret_key));
        if (i == 0)
            secret_key[0] = FNDSA_PUBLIC_KEY_HEADER;
        if (i == 1)
            secret_key[1] = 0x80;
        if (i == 2)
            memset(secret_key + 1, 0, sizeof(secret_key) - 1);
        if (i == 3)
            secret_key[FNDSA_SECRET_KEY_BYTE_SIZE - 1] = 0x80;
        if (i >= 4)
            secret_key[1u + (uint32_t) rand() % (FNDSA_SECRET_KEY_BYTE_SIZE - 1u)] ^= (uint8_t) (1u << (i % 6u));
        if (fndsa_sign(signature, secret_key, message, 10, nonce, seed, sizeof(seed)) != FAILURE
            || fndsa_sign_not_constant_time(signature_2, secret_key, message, 10, nonce, seed, sizeof(seed)) != FAILURE) {
            printf("\ninvalid key %d\n", i);
            return TEST_FAILURE;
        }
    }
    return TEST_SUCCESS;
}
