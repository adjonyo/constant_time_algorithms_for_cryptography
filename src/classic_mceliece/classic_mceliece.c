#include <string.h>
#include <main/constants.h>

#include "classic_mceliece.h"
#include "../utils/utils.h"
#include "../sha3/sha3.h"

#define M CLASSIC_MCELIECE_M
#define Q CLASSIC_MCELIECE_Q
#define N CLASSIC_MCELIECE_N
#define T CLASSIC_MCELIECE_T
#define ROWS CLASSIC_MCELIECE_PUBLIC_KEY_ROWS
#define ROW_BYTE_SIZE CLASSIC_MCELIECE_PUBLIC_KEY_ROW_BYTE_SIZE

// Helpers

// utils_secure_zero takes a 16-bit length: larger buffers are erased in chunks
static void classic_mceliece_secure_zero(void *buffer, size_t len) {
    uint8_t *p = buffer;

    while (len > 0x4000u) {
        utils_secure_zero(p, 0x4000u);
        p += 0x4000u;
        len -= 0x4000u;
    }
    utils_secure_zero(p, (uint16_t) len);
}

// a field element is stored in two bytes, in little-endian order; the four upper bits are ignored
static classic_mceliece_gf_t classic_mceliece_gf_load(const uint8_t *in) {
    return (classic_mceliece_gf_t) (((uint32_t) in[0] | ((uint32_t) in[1] << 8u)) & CLASSIC_MCELIECE_FIELD_MASK);
}

static void classic_mceliece_gf_store(uint8_t *out, classic_mceliece_gf_t a) {
    out[0] = (uint8_t) (a & 0xFFu);
    out[1] = (uint8_t) (a >> 8u);
}

// reverse the order of the m = 12 bits of a
static classic_mceliece_gf_t classic_mceliece_bit_reverse(uint16_t a) {
    uint16_t r = 0;

    for (uint8_t i = 0; i < M; ++i)
        r |= (uint16_t) (((a >> i) & 0x1u) << (M - 1u - i));
    return r;
}

// Arithmetic in GF(2^12) = GF(2)[z] / (z^12 + z^3 + 1)

// reduce a polynomial of degree at most 22 modulo z^12 + z^3 + 1: z^k = z^(k-9) + z^(k-12) for k >= 12
static classic_mceliece_gf_t classic_mceliece_gf_reduce(uint32_t a) {
    uint32_t high;

    // the terms of degree 14 to 22 are moved to the degrees 2 to 13
    high = a & 0x7FC000u;
    a ^= (high >> 9u) ^ (high >> 12u);
    // the terms of degree 12 and 13 (old and new ones) are moved to the degrees 0 to 4
    high = a & 0x3000u;
    a ^= (high >> 9u) ^ (high >> 12u);
    return (classic_mceliece_gf_t) (a & CLASSIC_MCELIECE_FIELD_MASK);
}

// No table of logarithms here: its index would be a secret field element.
// Carryless multiplication: for each bit of b, a shifted copy of a is added or not, according to a mask.
classic_mceliece_gf_t classic_mceliece_gf_multiply(classic_mceliece_gf_t a, classic_mceliece_gf_t b) {
    uint32_t product = 0;

    for (uint8_t i = 0; i < M; ++i) {
        // mask = 0xFFFFFFFF if the bit i of b is 1, and 0 otherwise
        uint32_t mask = 0u - (((uint32_t) b >> i) & 0x1u);
        product ^= ((uint32_t) a << i) & mask;
    }
    return classic_mceliece_gf_reduce(product);
}

// squaring is linear in characteristic 2: the bit i of a goes to the bit 2i, and the result is reduced
classic_mceliece_gf_t classic_mceliece_gf_square(classic_mceliece_gf_t a) {
    uint32_t x = a;

    x = (x | (x << 8u)) & 0x00FF00FFu;
    x = (x | (x << 4u)) & 0x0F0F0F0Fu;
    x = (x | (x << 2u)) & 0x33333333u;
    x = (x | (x << 1u)) & 0x55555555u;
    return classic_mceliece_gf_reduce(x);
}

// a^(-1) = a^(2^12 - 2): the same 11 squarings and 5 multiplications for every a (Fermat's little theorem),
// instead of the extended Euclidean algorithm, whose number of steps depends on a
classic_mceliece_gf_t classic_mceliece_gf_inverse(classic_mceliece_gf_t a) {
    classic_mceliece_gf_t a3, a15, r;

    // exponent 2^2 - 1
    a3 = classic_mceliece_gf_multiply(classic_mceliece_gf_square(a), a);
    // exponent 2^4 - 1
    r = classic_mceliece_gf_square(classic_mceliece_gf_square(a3));
    a15 = classic_mceliece_gf_multiply(r, a3);
    // exponent 2^8 - 1
    r = a15;
    for (uint8_t i = 0; i < 4; ++i)
        r = classic_mceliece_gf_square(r);
    r = classic_mceliece_gf_multiply(r, a15);
    // exponent 2^10 - 1
    r = classic_mceliece_gf_square(classic_mceliece_gf_square(r));
    r = classic_mceliece_gf_multiply(r, a3);
    // exponent 2^11 - 1
    r = classic_mceliece_gf_multiply(classic_mceliece_gf_square(r), a);
    // exponent 2^12 - 2
    return classic_mceliece_gf_square(r);
}

// return 0xFFFF if a = 0, and 0 otherwise
static uint16_t classic_mceliece_gf_zero_mask(classic_mceliece_gf_t a) {
    return (uint16_t) (0u - (uint16_t) utils_is_zero_uint32_t(a));
}

// Polynomials over GF(2^12)

// out = a * b in GF(2^12)[y] / (y^64 + y^3 + y + z); out may be a or b
uint8_t classic_mceliece_extension_multiply(classic_mceliece_gf_t out[T], const classic_mceliece_gf_t a[T],
                                            const classic_mceliece_gf_t b[T]) {
    classic_mceliece_gf_t product[2 * T - 1];

    for (uint16_t i = 0; i < 2 * T - 1; ++i)
        product[i] = 0;
    // schoolbook multiplication: all the t^2 products are computed, whatever the coefficients
    for (uint16_t i = 0; i < T; ++i)
        for (uint16_t j = 0; j < T; ++j)
            product[i + j] ^= classic_mceliece_gf_multiply(a[i], b[j]);
    // y^i = y^(i-64) * (y^3 + y + z) for i >= 64, and z is the field element 2
    for (uint16_t i = 2 * T - 2; i >= T; --i) {
        product[i - T + 3] ^= product[i];
        product[i - T + 1] ^= product[i];
        product[i - T] ^= classic_mceliece_gf_multiply(product[i], 2);
    }
    for (uint16_t i = 0; i < T; ++i)
        out[i] = product[i];
    utils_secure_zero(product, sizeof(product));
    return SUCCESS;
}

// return f(a), where f = f[0] + f[1] y + ... + f[t] y^t, with Horner's rule: t multiplications for every a
classic_mceliece_gf_t classic_mceliece_polynomial_evaluate(const classic_mceliece_gf_t f[T + 1], classic_mceliece_gf_t a) {
    classic_mceliece_gf_t r = f[T];

    for (uint16_t i = T; i > 0; --i)
        r = classic_mceliece_gf_multiply(r, a) ^ f[i - 1];
    return r;
}

// Sorting

// if *b < *a then exchange them: the comparison gives a mask, and the exchange is done with this mask
static void classic_mceliece_compare_exchange(uint64_t *a, uint64_t *b) {
    uint64_t x = *a, y = *b;
    // the most significant bit of the expression is the borrow of the subtraction y - x
    uint64_t mask = 0u - ((y ^ ((y ^ x) | ((y - x) ^ x))) >> 63u);
    uint64_t difference = (x ^ y) & mask;

    *a = x ^ difference;
    *b = y ^ difference;
}

// Batcher's merge exchange sort (Knuth, The Art of Computer Programming, volume 3, algorithm 5.2.2 M).
// The loops and the tests below only involve the indices: the positions which are compared are the same
// for all the inputs of length len, so that the execution does not depend on the values which are sorted
// (unlike qsort, whose comparisons and memory accesses follow the order of the secret values).
uint8_t classic_mceliece_sort(uint64_t *values, uint16_t len) {
    uint32_t top = 1, p, q, r, d;

    if (len < 2)
        return SUCCESS;
    // top = largest power of two which is smaller than len
    while (2 * top < len)
        top *= 2;
    for (p = top; p > 0; p >>= 1u) {
        q = top;
        r = 0;
        d = p;
        while (1) {
            for (uint32_t i = 0; i + d < len; ++i)
                if ((i & p) == r)
                    classic_mceliece_compare_exchange(&values[i], &values[i + d]);
            if (q == p)
                break;
            d = q - p;
            q >>= 1u;
            r = p;
        }
    }
    return SUCCESS;
}

// Control bits of the Benes network

// working memory of classic_mceliece_control_bits
typedef struct {
    uint64_t sort[Q];
    uint16_t p[Q];
    uint16_t q[Q];
    uint16_t c[Q];
    uint16_t pi_inverse[Q];
    uint16_t tmp[Q];
    // the two permutations of half size, for each level of the recursion: n + n/2 + n/4 + ... < 2n
    uint16_t half_size_permutations[2 * Q];
    // TRUE: sorting networks and masks; FALSE: variable-time version, with secret indices and branches
    uint8_t constant_time;
} classic_mceliece_control_bits_workspace_t;

// out[x] = c[pi^(-1)[x]], for a permutation pi of {0, ..., n-1}; out may be c or pi.
// A secret permutation cannot be inverted or composed by using its values as indices:
// instead, the pairs (pi[x], c[x]) are sorted by their first component with the sorting network.
// (The variable-time version does exactly this: buffer[pi[x]] = c[x].)
static void classic_mceliece_compose_inverse(uint16_t *out, const uint16_t *c, const uint16_t *pi, uint16_t n,
                                             classic_mceliece_control_bits_workspace_t *ws) {
    uint64_t *buffer = ws->sort;

    if (!ws->constant_time) {
        // NOT CONSTANT TIME: the secret value pi[x] is the address of a memory access
        for (uint16_t x = 0; x < n; ++x)
            buffer[pi[x]] = c[x];
        for (uint16_t x = 0; x < n; ++x)
            out[x] = (uint16_t) buffer[x];
        return;
    }
    for (uint16_t x = 0; x < n; ++x)
        buffer[x] = ((uint64_t) pi[x] << 16u) | c[x];
    classic_mceliece_sort(buffer, n);
    for (uint16_t x = 0; x < n; ++x)
        out[x] = (uint16_t) (buffer[x] & 0xFFFFu);
}

// (p, q) = (p o q^(-1), q o p^(-1))
static void classic_mceliece_compose_inverse_pair(classic_mceliece_control_bits_workspace_t *w, uint16_t n) {
    classic_mceliece_compose_inverse(w->tmp, w->p, w->q, n, w);
    classic_mceliece_compose_inverse(w->q, w->q, w->p, n, w);
    memcpy(w->p, w->tmp, n * sizeof(uint16_t));
}

// return min(a, b), without branch if constant_time is TRUE
static uint16_t classic_mceliece_min(uint16_t a, uint16_t b, uint8_t constant_time) {
    if (!constant_time)
        return a < b ? a : b;
    return (uint16_t) utils_select_uint32_t(a, b, (uint32_t) utils_is_less_than_uint32_t(a, b));
}

// Control bits of a permutation pi of {0, ..., n-1}, n = 2^w, following
// D. J. Bernstein, "Verified fast formulas for control bits for permutation networks" (2020), figure 5.1:
// first layer f, last layer l, and recursively the control bits of the two permutations of size n/2
// induced on the even and on the odd positions by M = F o pi o L.
// The control bits are written at the bit positions position, position + step, position + 2 * step, ...
// which depend only on w. Everything else is secret and is computed with sorting networks and masks.
static void classic_mceliece_control_bits_recursion(uint8_t *out, uint32_t position, uint32_t step,
                                                    const uint16_t *pi, uint8_t w, uint16_t *half_size_permutations,
                                                    classic_mceliece_control_bits_workspace_t *ws) {
    const uint16_t n = (uint16_t) (1u << w);
    uint32_t last_layer;
    uint16_t bit;

    if (w == 1) {
        // a permutation of two elements is the identity (bit 0) or the exchange (bit 1)
        out[position >> 3u] ^= (uint8_t) (pi[0] << (position & 7u));
        return;
    }

    // p = pi o xor1 o pi^(-1) and q = its inverse, where xor1 exchanges 2j and 2j + 1
    for (uint16_t x = 0; x < n; ++x) {
        ws->p[x] = pi[x ^ 1u];
        ws->q[x] = pi[x] ^ 1u;
        ws->tmp[x] = x;
    }
    classic_mceliece_compose_inverse(ws->pi_inverse, ws->tmp, pi, n, ws);
    classic_mceliece_compose_inverse_pair(ws, n);
    // c[x] = smallest element of the cycle of x for the permutation generated by xor1 and p:
    // minimum over growing parts of the cycle, whose size doubles at each step
    for (uint16_t x = 0; x < n; ++x)
        ws->c[x] = classic_mceliece_min(x, ws->p[x], ws->constant_time);
    classic_mceliece_compose_inverse_pair(ws, n);
    for (uint8_t i = 1; i + 1 < w; ++i) {
        // tmp = c o p, with the current power p
        classic_mceliece_compose_inverse(ws->tmp, ws->c, ws->q, n, ws);
        for (uint16_t x = 0; x < n; ++x)
            ws->c[x] = classic_mceliece_min(ws->c[x], ws->tmp[x], ws->constant_time);
        // (p, q) = (p^2, q^2); not needed after the last step
        if (i + 2 < w)
            classic_mceliece_compose_inverse_pair(ws, n);
    }

    // first layer: f[j] = c[2j] mod 2, and F exchanges 2j and 2j + 1 if f[j] = 1
    for (uint16_t j = 0; j < n / 2; ++j) {
        bit = ws->c[2 * j] & 0x1u;
        out[position >> 3u] ^= (uint8_t) (bit << (position & 7u));
        position += step;
        ws->tmp[2 * j] = (uint16_t) (2 * j) ^ bit;
        ws->tmp[2 * j + 1] = (uint16_t) (2 * j + 1) ^ bit;
    }
    // p = F o pi
    classic_mceliece_compose_inverse(ws->p, ws->tmp, ws->pi_inverse, n, ws);
    // last layer: l[k] = (F o pi)[2k] mod 2, and L exchanges 2k and 2k + 1 if l[k] = 1.
    // It is stored after the (2w - 3) layers of the two networks of half size.
    last_layer = position + (2u * w - 3u) * step * (n / 2u);
    for (uint16_t k = 0; k < n / 2; ++k) {
        bit = ws->p[2 * k] & 0x1u;
        out[last_layer >> 3u] ^= (uint8_t) (bit << (last_layer & 7u));
        last_layer += step;
        ws->q[2 * k] = (uint16_t) (2 * k) ^ bit;
        ws->q[2 * k + 1] = (uint16_t) (2 * k + 1) ^ bit;
    }
    // c = M = F o pi o L: it maps even integers to even integers, and odd ones to odd ones
    classic_mceliece_compose_inverse(ws->c, ws->p, ws->q, n, ws);
    for (uint16_t j = 0; j < n / 2; ++j) {
        half_size_permutations[j] = ws->c[2 * j] >> 1u;
        half_size_permutations[n / 2 + j] = ws->c[2 * j + 1] >> 1u;
    }
    // the control bits of the two permutations of half size are interleaved
    classic_mceliece_control_bits_recursion(out, position, 2 * step, half_size_permutations,
                                            (uint8_t) (w - 1), half_size_permutations + n, ws);
    classic_mceliece_control_bits_recursion(out, position + step, 2 * step, half_size_permutations + n / 2,
                                            (uint8_t) (w - 1), half_size_permutations + n, ws);
}

static uint8_t classic_mceliece_control_bits_internal(uint8_t control_bits[CLASSIC_MCELIECE_CONTROL_BITS_BYTE_SIZE],
                                                      const uint16_t pi[Q], uint8_t constant_time) {
    classic_mceliece_control_bits_workspace_t workspace;

    workspace.constant_time = constant_time;
    memset(control_bits, 0, CLASSIC_MCELIECE_CONTROL_BITS_BYTE_SIZE);
    classic_mceliece_control_bits_recursion(control_bits, 0, 1, pi, M, workspace.half_size_permutations, &workspace);
    classic_mceliece_secure_zero(&workspace, sizeof(workspace));
    return SUCCESS;
}

// Control bits of the Benes network which computes the permutation pi of {0, ..., 4095}.
// The permutations are inverted and composed by sorting pairs with the sorting network, and the minima
// are selections with masks: no branch and no memory address depends on pi.
uint8_t classic_mceliece_control_bits(uint8_t control_bits[CLASSIC_MCELIECE_CONTROL_BITS_BYTE_SIZE], const uint16_t pi[Q]) {
    return classic_mceliece_control_bits_internal(control_bits, pi, TRUE);
}

// Apply the Benes network to an array of 4096 values:
// if the control bits are the ones of pi then the new values[i] is the old values[pi[i]].
// The network is made of 2m - 1 = 23 layers of 2048 conditional exchanges, between positions at distance
// 2^0, 2^1, ..., 2^11, ..., 2^1, 2^0. Each exchange is done with a mask made from one control bit:
// the memory accesses are the same for all the permutations.
uint8_t classic_mceliece_apply_control_bits(uint16_t values[Q], const uint8_t control_bits[CLASSIC_MCELIECE_CONTROL_BITS_BYTE_SIZE]) {
    uint32_t index = 0;
    uint16_t mask, difference;

    for (uint8_t layer = 0; layer < CLASSIC_MCELIECE_BENES_LAYERS; ++layer) {
        const uint8_t log_distance = (uint8_t) (layer < M ? layer : 2u * M - 2u - layer);
        const uint16_t distance = (uint16_t) (1u << log_distance);

        for (uint16_t i = 0; i < Q; i = (uint16_t) (i + 2 * distance)) {
            for (uint16_t j = i; j < i + distance; ++j) {
                mask = (uint16_t) (0u - (uint16_t) ((control_bits[index >> 3u] >> (index & 7u)) & 0x1u));
                difference = (values[j] ^ values[j + distance]) & mask;
                values[j] ^= difference;
                values[j + distance] ^= difference;
                index++;
            }
        }
    }
    return SUCCESS;
}

// Support (alpha_0, ..., alpha_(n-1)) of the Goppa code, from the control bits stored in the secret key:
// alpha_i = bit reversal of pi[i]. Reading the array of all the field elements at the secret index pi[i]
// would reveal pi[i] through the cache: the whole array is permuted by the Benes network instead.
uint8_t classic_mceliece_support(classic_mceliece_gf_t alpha[N], const uint8_t control_bits[CLASSIC_MCELIECE_CONTROL_BITS_BYTE_SIZE]) {
    uint16_t values[Q];

    for (uint16_t i = 0; i < Q; ++i)
        values[i] = classic_mceliece_bit_reverse(i);
    classic_mceliece_apply_control_bits(values, control_bits);
    memcpy(alpha, values, N * sizeof(classic_mceliece_gf_t));
    utils_secure_zero(values, sizeof(values));
    return SUCCESS;
}

// Parts of the key generation

// Irreducible: g_0, ..., g_(t-1) such that y^t + g_(t-1) y^(t-1) + ... + g_0 is the minimal polynomial of
// the element beta of GF(2^12)[y] / (y^64 + y^3 + y + z) defined by the random bytes.
// The linear system 1 * x_0 + beta * x_1 + ... + beta^(t-1) * x_(t-1) = beta^t is solved by Gaussian elimination:
// it has a unique solution, which is (g_0, ..., g_(t-1)), exactly when the minimal polynomial is of degree t.
// return FAILURE if this is not the case. The elimination is always done until the end, with masks:
// the returned bit is the only information which the caller may reveal (see classic_mceliece_keygen).
uint8_t classic_mceliece_irreducible(classic_mceliece_gf_t g[T], const uint8_t random_bytes[CLASSIC_MCELIECE_IRREDUCIBLE_RANDOM_BYTE_SIZE]) {
    // powers[j][i] = coefficient of y^i in beta^j: the row i of the system is (powers[0][i], ..., powers[t][i])
    classic_mceliece_gf_t powers[T + 1][T];
    classic_mceliece_gf_t inverse, factor;
    uint16_t mask, failure = 0;

    powers[0][0] = 1;
    for (uint16_t i = 1; i < T; ++i)
        powers[0][i] = 0;
    for (uint16_t i = 0; i < T; ++i)
        powers[1][i] = classic_mceliece_gf_load(random_bytes + 2 * i);
    for (uint16_t j = 2; j <= T; ++j)
        classic_mceliece_extension_multiply(powers[j], powers[j - 1], powers[1]);

    for (uint16_t pivot = 0; pivot < T; ++pivot) {
        // while the pivot is zero, add the next rows to the row of the pivot
        for (uint16_t k = pivot + 1; k < T; ++k) {
            mask = classic_mceliece_gf_zero_mask(powers[pivot][pivot]);
            for (uint16_t c = pivot; c <= T; ++c)
                powers[c][pivot] ^= powers[c][k] & mask;
        }
        // no pivot: the failure is recorded, and the same operations go on (the inverse of 0 is 0)
        failure |= classic_mceliece_gf_zero_mask(powers[pivot][pivot]);
        inverse = classic_mceliece_gf_inverse(powers[pivot][pivot]);
        for (uint16_t c = pivot; c <= T; ++c)
            powers[c][pivot] = classic_mceliece_gf_multiply(powers[c][pivot], inverse);
        // clear the column of the pivot in all the other rows
        for (uint16_t k = 0; k < T; ++k) {
            if (k == pivot)
                continue;
            factor = powers[pivot][k];
            for (uint16_t c = pivot; c <= T; ++c)
                powers[c][k] ^= classic_mceliece_gf_multiply(powers[c][pivot], factor);
        }
    }
    for (uint16_t i = 0; i < T; ++i)
        g[i] = powers[T][i];
    utils_secure_zero(powers, sizeof(powers));
    return (uint8_t) (SUCCESS ^ (failure & 0x1u));
}

// FieldOrdering: the q integers a_i of 32 bits defined by the random bytes are sorted,
// and pi[i] is the initial position of the i-th smallest one.
// The pairs (a_i, i) are packed in 64-bit words and sorted by the sorting network.
// return FAILURE if two of the a_i are equal: the adjacent values are all compared, without early exit.
uint8_t classic_mceliece_field_ordering(uint16_t pi[Q], const uint8_t random_bytes[CLASSIC_MCELIECE_FIELD_ORDERING_RANDOM_BYTE_SIZE]) {
    uint64_t pairs[Q];
    uint32_t a, previous = 0;
    uint8_t failure = 0;

    for (uint16_t i = 0; i < Q; ++i) {
        a = (uint32_t) random_bytes[4 * i]
            | ((uint32_t) random_bytes[4 * i + 1] << 8u)
            | ((uint32_t) random_bytes[4 * i + 2] << 16u)
            | ((uint32_t) random_bytes[4 * i + 3] << 24u);
        pairs[i] = ((uint64_t) a << 16u) | i;
    }
    classic_mceliece_sort(pairs, Q);
    for (uint16_t i = 0; i < Q; ++i) {
        a = (uint32_t) (pairs[i] >> 16u);
        if (i > 0)
            failure |= (uint8_t) utils_are_equal_uint32_t(a, previous);
        previous = a;
        pi[i] = (uint16_t) (pairs[i] & 0xFFFFu);
    }
    classic_mceliece_secure_zero(pairs, sizeof(pairs));
    return (uint8_t) (SUCCESS ^ failure);
}

// number of 64-bit words of the left part (the first m*t = 768 columns) of a row of the parity check matrix
#define LEFT_WORDS (ROWS / 64u)
// the right part of a row (2720 bits = 340 bytes) is processed as 42 words of 64 bits and 4 bytes
#define RIGHT_WORDS (ROW_BYTE_SIZE / 8u)

// row = row + (source & mask), on the left words from first_word, and on the whole right part.
// The mask is 0 or 0xFF...FF, so the bytes of the right part can be processed eight at a time,
// whatever the byte order of the processor (memcpy of 8 bytes is compiled as one load or one store).
static void classic_mceliece_row_add(uint64_t *left, uint8_t *right, const uint64_t *source_left,
                                     const uint8_t *source_right, uint64_t mask, uint16_t first_word) {
    uint64_t x, y;

    for (uint16_t c = first_word; c < LEFT_WORDS; ++c)
        left[c] ^= source_left[c] & mask;
    for (uint16_t c = 0; c < RIGHT_WORDS; ++c) {
        memcpy(&x, right + 8 * c, 8);
        memcpy(&y, source_right + 8 * c, 8);
        x ^= y & mask;
        memcpy(right + 8 * c, &x, 8);
    }
    for (uint16_t c = 8 * RIGHT_WORDS; c < ROW_BYTE_SIZE; ++c)
        right[c] ^= (uint8_t) (source_right[c] & (uint8_t) mask);
}

// Parity check matrix H of the Goppa code defined by g and by the support alpha_i = bit reversal of pi[i]:
// the 768 first columns are written in left, and the 2720 other ones in the buffer of the public key.
// This is a fixed sequence of operations on secret data (the entries of pi are read in order,
// never used as indices): it is shared by the constant-time and by the variable-time elimination.
static void classic_mceliece_parity_check_matrix(uint64_t left[ROWS][LEFT_WORDS], uint8_t *public_key,
                                                 const classic_mceliece_gf_t g[T], const uint16_t pi[Q]) {
    classic_mceliece_gf_t alpha[N], h[N];
    classic_mceliece_gf_t monic[T + 1];
    uint8_t byte;

    memcpy(monic, g, T * sizeof(classic_mceliece_gf_t));
    monic[T] = 1;
    // h[j] = 1 / g(alpha_j): g(alpha_j) is not zero when g is irreducible
    for (uint16_t j = 0; j < N; ++j) {
        alpha[j] = classic_mceliece_bit_reverse(pi[j]);
        h[j] = classic_mceliece_gf_inverse(classic_mceliece_polynomial_evaluate(monic, alpha[j]));
    }
    memset(left, 0, ROWS * LEFT_WORDS * sizeof(uint64_t));
    for (uint16_t i = 0; i < T; ++i) {
        // rows i * m to i * m + m - 1: the bits of h[j] = alpha_j^i / g(alpha_j)
        for (uint16_t k = 0; k < M; ++k) {
            const uint16_t row = (uint16_t) (i * M + k);
            for (uint16_t b = 0; b < N / 8; ++b) {
                byte = 0;
                for (uint8_t u = 0; u < 8; ++u)
                    byte |= (uint8_t) (((h[8 * b + u] >> k) & 0x1u) << u);
                if (b < ROWS / 8)
                    left[row][b / 8] |= (uint64_t) byte << (8u * (b % 8));
                else
                    public_key[(uint32_t) row * ROW_BYTE_SIZE + b - ROWS / 8] = byte;
            }
        }
        for (uint16_t j = 0; j < N; ++j)
            h[j] = classic_mceliece_gf_multiply(h[j], alpha[j]);
    }
    utils_secure_zero(alpha, sizeof(alpha));
    utils_secure_zero(h, sizeof(h));
    utils_secure_zero(monic, sizeof(monic));
}

// MatGen: public key T such that (I | T) is the systematic form of the parity check matrix H of the Goppa code
// defined by g and by the support alpha_i = bit reversal of pi[i]. The entry (i, j) of H is alpha_j^i / g(alpha_j),
// for 0 <= i < t, and each of these field elements gives a column of m = 12 bits.
// The matrix is not on the stack: its 2720 last columns are computed in the buffer of the public key,
// where they become T, and only its 768 first columns (74 kilobytes) are kept here.
// return FAILURE if the 768 first columns are not invertible (H has no systematic form).
// The Gaussian elimination is a fixed sequence of row additions with masks, done until the end even
// when a pivot is missing: the returned bit is the only information which the caller may reveal.
uint8_t classic_mceliece_matrix_generation(uint8_t public_key[CLASSIC_MCELIECE_PUBLIC_KEY_BYTE_SIZE],
                                           const classic_mceliece_gf_t g[T], const uint16_t pi[Q]) {
    uint64_t left[ROWS][LEFT_WORDS];
    uint64_t mask, failure = 0;

    classic_mceliece_parity_check_matrix(left, public_key, g, pi);

    for (uint16_t pivot = 0; pivot < ROWS; ++pivot) {
        // the columns before the pivot are already zero in the rows which are read below
        const uint16_t word = pivot / 64;
        const uint8_t shift = pivot % 64;
        uint8_t *pivot_right = public_key + (uint32_t) pivot * ROW_BYTE_SIZE;

        // while the bit of the pivot is 0, add the next rows to the row of the pivot.
        // All the rows are read, and the mask says whether the addition has an effect.
        for (uint16_t k = pivot + 1; k < ROWS; ++k) {
            mask = ((left[pivot][word] >> shift) & 0x1u) - 1u;
            classic_mceliece_row_add(left[pivot], pivot_right, left[k], public_key + (uint32_t) k * ROW_BYTE_SIZE, mask, word);
        }
        // no pivot: the failure is recorded, and the same operations go on
        failure |= ((left[pivot][word] >> shift) & 0x1u) ^ 0x1u;
        // clear the column of the pivot in all the other rows
        for (uint16_t k = 0; k < ROWS; ++k) {
            if (k == pivot)
                continue;
            mask = 0u - ((left[k][word] >> shift) & 0x1u);
            classic_mceliece_row_add(left[k], public_key + (uint32_t) k * ROW_BYTE_SIZE, left[pivot], pivot_right, mask, word);
        }
    }

    classic_mceliece_secure_zero(left, sizeof(left));
    return (uint8_t) (SUCCESS ^ (uint8_t) failure);
}

// Parts of the encapsulation and of the decapsulation

// FixedWeight, one attempt: tau = 2t integers of m = 12 bits are read from the random bytes, the ones which are
// smaller than n are kept, and the t first ones are the positions of the bits 1 of e.
// return FAILURE, and e = 0, if fewer than t integers are kept or if two positions are equal.
// The positions are secret. The specification rejects and samples again: here the caller does it.
// The only information revealed by the caller is the returned bit. For a rejected attempt, the random bytes
// are thrown away and the next attempt uses new ones; for the accepted attempt, the bit only says that the
// positions are valid, which is known. (The selection of the integers smaller than n is done with masks,
// so that even the places of the rejected integers among the 2t ones are not revealed.)
uint8_t classic_mceliece_fixed_weight(uint8_t e[CLASSIC_MCELIECE_ERROR_BYTE_SIZE],
                                      const uint8_t random_bytes[CLASSIC_MCELIECE_FIXED_WEIGHT_RANDOM_BYTE_SIZE]) {
    uint16_t positions[T] = {0};
    uint16_t d, mask;
    uint32_t count = 0, in_range, duplicate = 0, accept;
    uint8_t byte;

    for (uint16_t i = 0; i < 2 * T; ++i) {
        d = classic_mceliece_gf_load(random_bytes + 2 * i);
        in_range = (uint32_t) utils_is_less_than_uint32_t(d, N);
        // positions[count] = d, if d < n and count < t: all the entries are written, since count is secret
        for (uint16_t j = 0; j < T; ++j) {
            mask = (uint16_t) utils_mask_uint32_t(in_range & (uint32_t) utils_are_equal_uint32_t(j, count));
            positions[j] ^= (positions[j] ^ d) & mask;
        }
        count += in_range;
    }
    // all the pairs of positions are compared
    for (uint16_t i = 1; i < T; ++i)
        for (uint16_t j = 0; j < i; ++j)
            duplicate |= (uint32_t) utils_are_equal_uint32_t(positions[i], positions[j]);
    accept = (0x1u ^ (uint32_t) utils_is_less_than_uint32_t(count, T)) & (0x1u ^ duplicate);

    // each byte of e is built by scanning all the positions: no memory access at a secret position
    for (uint16_t i = 0; i < CLASSIC_MCELIECE_ERROR_BYTE_SIZE; ++i) {
        byte = 0;
        for (uint16_t j = 0; j < T; ++j) {
            mask = (uint16_t) utils_mask_uint32_t((uint32_t) utils_are_equal_uint32_t(i, positions[j] >> 3u));
            byte |= (uint8_t) ((1u << (positions[j] & 7u)) & mask);
        }
        e[i] = (uint8_t) (byte & (uint8_t) utils_mask_uint32_t(accept));
    }
    utils_secure_zero(positions, sizeof(positions));
    return (uint8_t) accept;
}

// Encode: syndrome = (I | T) e. The bit i of the syndrome is e_i plus the parity of (row i of T) & (rest of e):
// the public key is read entirely and in order, e is only used as a mask.
uint8_t classic_mceliece_encode(uint8_t syndrome[CLASSIC_MCELIECE_CIPHERTEXT_BYTE_SIZE],
                                const uint8_t e[CLASSIC_MCELIECE_ERROR_BYTE_SIZE],
                                const uint8_t public_key[CLASSIC_MCELIECE_PUBLIC_KEY_BYTE_SIZE]) {
    const uint8_t *row = public_key;
    uint8_t parity;

    memcpy(syndrome, e, CLASSIC_MCELIECE_CIPHERTEXT_BYTE_SIZE);
    for (uint16_t i = 0; i < ROWS; ++i) {
        parity = 0;
        for (uint16_t j = 0; j < ROW_BYTE_SIZE; ++j)
            parity ^= (uint8_t) (row[j] & e[ROWS / 8 + j]);
        parity ^= (uint8_t) (parity >> 4u);
        parity ^= (uint8_t) (parity >> 2u);
        parity ^= (uint8_t) (parity >> 1u);
        syndrome[i / 8] ^= (uint8_t) ((parity & 0x1u) << (i % 8));
        row += ROW_BYTE_SIZE;
    }
    return SUCCESS;
}

// Berlekamp-Massey: C is the shortest connection polynomial of the 2t syndromes, i.e. the polynomial of
// smallest degree L such that s[k] + C[1] s[k-1] + ... + C[L] s[k-L] = 0 for all k >= L, and C[0] = 1.
// When the syndromes come from at most t errors, locator = y^t * C(1/y) vanishes at the support elements
// of the errors. The textbook algorithm tests whether the discrepancy d is zero and whether the length L has
// to grow: here there are always 2t iterations, each one over all the coefficients, and both tests are masks.
uint8_t classic_mceliece_berlekamp_massey(classic_mceliece_gf_t locator[T + 1], const classic_mceliece_gf_t syndromes[2 * T]) {
    // B = previous connection polynomial, multiplied by the right power of y; b = its discrepancy
    classic_mceliece_gf_t C[T + 1] = {0}, B[T + 1] = {0}, previous[T + 1];
    classic_mceliece_gf_t b = 1, d, factor;
    uint16_t L = 0, nonzero, grow;

    C[0] = 1;
    B[1] = 1;
    for (uint16_t k = 0; k < 2 * T; ++k) {
        // discrepancy between s[k] and the value predicted by C
        d = 0;
        for (uint16_t i = 0; i <= k && i <= T; ++i)
            d ^= classic_mceliece_gf_multiply(C[i], syndromes[k - i]);

        // masks: is d nonzero? does the length grow (d nonzero and 2L <= k)?
        nonzero = (uint16_t) ~classic_mceliece_gf_zero_mask(d);
        grow = nonzero & (uint16_t) (0u - (uint16_t) (0x1u ^ (uint8_t) utils_is_less_than_uint32_t(k, 2u * L)));

        // C = C + (d / b) * B; b is never zero, and nothing changes if d = 0
        factor = classic_mceliece_gf_multiply(d, classic_mceliece_gf_inverse(b));
        for (uint16_t i = 0; i <= T; ++i) {
            previous[i] = C[i];
            C[i] ^= classic_mceliece_gf_multiply(factor, B[i]) & nonzero;
        }
        // if the length grows then L = k + 1 - L, B = previous C, b = d
        L = (uint16_t) ((L & ~grow) | ((k + 1u - L) & grow));
        b = (classic_mceliece_gf_t) ((b & ~grow) | (d & grow));
        for (uint16_t i = 0; i <= T; ++i)
            B[i] = (classic_mceliece_gf_t) ((B[i] & ~grow) | (previous[i] & grow));
        // B = y * B
        for (uint16_t i = T; i > 0; --i)
            B[i] = B[i - 1];
        B[0] = 0;
    }
    for (uint16_t i = 0; i <= T; ++i)
        locator[i] = C[T - i];
    utils_secure_zero(C, sizeof(C));
    utils_secure_zero(B, sizeof(B));
    utils_secure_zero(previous, sizeof(previous));
    return SUCCESS;
}

// syndromes[j] = sum of v_i * alpha_i^j / g(alpha_i)^2 over the bits v_i of the vector, for 0 <= j < 2t
// (the parity check matrix of the same Goppa code, written with g^2: it corrects t errors).
// The bits of the vector are used as masks: all the n positions cost the same.
static void classic_mceliece_syndromes(classic_mceliece_gf_t syndromes[2 * T], const uint8_t vector[CLASSIC_MCELIECE_ERROR_BYTE_SIZE],
                                       const classic_mceliece_gf_t alpha[N], const classic_mceliece_gf_t inverse_squares[N]) {
    classic_mceliece_gf_t term;

    for (uint16_t j = 0; j < 2 * T; ++j)
        syndromes[j] = 0;
    for (uint16_t i = 0; i < N; ++i) {
        term = inverse_squares[i] & (classic_mceliece_gf_t) (0u - (uint16_t) ((vector[i / 8] >> (i % 8)) & 0x1u));
        for (uint16_t j = 0; j < 2 * T; ++j) {
            syndromes[j] ^= term;
            term = classic_mceliece_gf_multiply(term, alpha[i]);
        }
    }
}

// Decode: vector e of weight t such that (I | T) e = syndrome, from the Goppa polynomial and the control bits.
// return 1 if such a vector was found and 0 otherwise: this bit is SECRET, the caller must not branch on it.
// Nothing here depends on the number of errors or on their positions:
// - the support is rebuilt by the Benes network (classic_mceliece_support);
// - Berlekamp-Massey has a fixed number of iterations;
// - the roots of the locator are found by evaluating it at all the n support elements, with Horner's rule;
// - the weight of e and the equality of the syndromes of e and of the ciphertext are accumulated in a mask.
uint8_t classic_mceliece_decode(uint8_t e[CLASSIC_MCELIECE_ERROR_BYTE_SIZE],
                                const uint8_t syndrome[CLASSIC_MCELIECE_CIPHERTEXT_BYTE_SIZE],
                                const uint8_t goppa_polynomial[CLASSIC_MCELIECE_GOPPA_POLYNOMIAL_BYTE_SIZE],
                                const uint8_t control_bits[CLASSIC_MCELIECE_CONTROL_BITS_BYTE_SIZE]) {
    classic_mceliece_gf_t alpha[N], inverse_squares[N];
    classic_mceliece_gf_t g[T + 1], locator[T + 1];
    classic_mceliece_gf_t s[2 * T], s_check[2 * T];
    uint8_t v[CLASSIC_MCELIECE_ERROR_BYTE_SIZE] = {0};
    classic_mceliece_gf_t value;
    uint32_t weight = 0, check, is_root;

    for (uint16_t i = 0; i < T; ++i)
        g[i] = classic_mceliece_gf_load(goppa_polynomial + 2 * i);
    g[T] = 1;
    classic_mceliece_support(alpha, control_bits);
    // 1 / g(alpha_i)^2, used by the two computations of syndromes
    for (uint16_t i = 0; i < N; ++i) {
        value = classic_mceliece_polynomial_evaluate(g, alpha[i]);
        inverse_squares[i] = classic_mceliece_gf_inverse(classic_mceliece_gf_square(value));
    }

    // v = (syndrome, 0, ..., 0) has the same syndrome as e
    memcpy(v, syndrome, CLASSIC_MCELIECE_CIPHERTEXT_BYTE_SIZE);
    classic_mceliece_syndromes(s, v, alpha, inverse_squares);
    classic_mceliece_berlekamp_massey(locator, s);

    // e_i = 1 if and only if alpha_i is a root of the locator
    memset(e, 0, CLASSIC_MCELIECE_ERROR_BYTE_SIZE);
    for (uint16_t i = 0; i < N; ++i) {
        is_root = (uint32_t) utils_is_zero_uint32_t(classic_mceliece_polynomial_evaluate(locator, alpha[i]));
        e[i / 8] |= (uint8_t) (is_root << (i % 8));
        weight += is_root;
    }

    // e is accepted if its weight is t and if it has the same 2t syndromes as v (then (I | T) e = syndrome)
    classic_mceliece_syndromes(s_check, e, alpha, inverse_squares);
    check = weight ^ T;
    for (uint16_t i = 0; i < 2 * T; ++i)
        check |= (uint32_t) (s[i] ^ s_check[i]);

    utils_secure_zero(alpha, sizeof(alpha));
    utils_secure_zero(inverse_squares, sizeof(inverse_squares));
    utils_secure_zero(g, sizeof(g));
    utils_secure_zero(locator, sizeof(locator));
    utils_secure_zero(s, sizeof(s));
    utils_secure_zero(s_check, sizeof(s_check));
    return (uint8_t) utils_is_zero_uint32_t(check);
}

// Key encapsulation mechanism

// length of the output of the pseudorandom generator: n + 32 q + 16 t + 256 bits
#define EXPANDED_SEED_BYTE_SIZE (CLASSIC_MCELIECE_ERROR_BYTE_SIZE + CLASSIC_MCELIECE_FIELD_ORDERING_RANDOM_BYTE_SIZE \
                                 + CLASSIC_MCELIECE_IRREDUCIBLE_RANDOM_BYTE_SIZE + CLASSIC_MCELIECE_SEED_BYTE_SIZE)
// input of the hash function: one byte, a vector of n bits, and the ciphertext
#define HASH_INPUT_BYTE_SIZE (1u + CLASSIC_MCELIECE_ERROR_BYTE_SIZE + CLASSIC_MCELIECE_CIPHERTEXT_BYTE_SIZE)

// SeededKeyGen: E = SHAKE256(64 | delta) = s | random bytes of FieldOrdering | random bytes of Irreducible | delta'.
// If Irreducible, FieldOrdering or MatGen fails, the whole computation starts again with the seed delta'.
//
// The loop below is the only place where the execution depends on secret data: it reveals how many seeds
// were rejected (about 2.4 on average, as a random binary matrix of 768 x 768 bits is invertible with
// probability 0.29). This is the behaviour required by the specification, and it is harmless:
// a rejected attempt only used the bytes s, a, beta of its own E, which are thrown away, while the next
// attempt only depends on delta', which is a different part of the output of SHAKE256. So the fact
// that an attempt was rejected says nothing about the key which is finally returned.
// The three parts are always computed completely and their results are combined before the test,
// so that the test reveals one bit per attempt and not, for instance, the row of the missing pivot.
//
// constant_time = FALSE gives the variable-time version, made of the variable-time parts.
static uint8_t classic_mceliece_keygen_internal(uint8_t public_key[CLASSIC_MCELIECE_PUBLIC_KEY_BYTE_SIZE],
                                                uint8_t secret_key[CLASSIC_MCELIECE_SECRET_KEY_BYTE_SIZE],
                                                const uint8_t seed[CLASSIC_MCELIECE_SEED_BYTE_SIZE], uint8_t constant_time) {
    uint8_t expanded[EXPANDED_SEED_BYTE_SIZE];
    uint8_t hash_input[1 + CLASSIC_MCELIECE_SEED_BYTE_SIZE];
    const uint8_t *s = expanded;
    const uint8_t *a = s + CLASSIC_MCELIECE_ERROR_BYTE_SIZE;
    const uint8_t *beta = a + CLASSIC_MCELIECE_FIELD_ORDERING_RANDOM_BYTE_SIZE;
    const uint8_t *next_seed = beta + CLASSIC_MCELIECE_IRREDUCIBLE_RANDOM_BYTE_SIZE;
    classic_mceliece_gf_t g[T];
    uint16_t pi[Q];
    uint8_t success;

    hash_input[0] = 64;
    memcpy(hash_input + 1, seed, CLASSIC_MCELIECE_SEED_BYTE_SIZE);
    do {
        sha3_shake256(expanded, EXPANDED_SEED_BYTE_SIZE, hash_input, sizeof(hash_input));
        // the secret key contains the seed of the attempt which succeeds
        memcpy(secret_key, hash_input + 1, CLASSIC_MCELIECE_SEED_BYTE_SIZE);
        memcpy(hash_input + 1, next_seed, CLASSIC_MCELIECE_SEED_BYTE_SIZE);

        if (constant_time) {
            success = classic_mceliece_irreducible(g, beta);
            success &= classic_mceliece_field_ordering(pi, a);
            success &= classic_mceliece_matrix_generation(public_key, g, pi);
        } else {
            // natural version: stop at the first part which fails
            success = classic_mceliece_irreducible_not_constant_time(g, beta) == SUCCESS
                      && classic_mceliece_field_ordering_not_constant_time(pi, a) == SUCCESS
                      && classic_mceliece_matrix_generation_not_constant_time(public_key, g, pi) == SUCCESS;
        }
    } while (success == FAILURE);

    // pivots: the 64-bit integer 2^32 - 1 (the columns of the pivots are the 768 first ones)
    for (uint8_t i = 0; i < 8; ++i)
        secret_key[CLASSIC_MCELIECE_SECRET_KEY_PIVOTS_OFFSET + i] = (uint8_t) (i < 4 ? 0xFFu : 0x00u);
    for (uint16_t i = 0; i < T; ++i)
        classic_mceliece_gf_store(secret_key + CLASSIC_MCELIECE_SECRET_KEY_GOPPA_OFFSET + 2 * i, g[i]);
    classic_mceliece_control_bits_internal(secret_key + CLASSIC_MCELIECE_SECRET_KEY_CONTROL_BITS_OFFSET, pi, constant_time);
    memcpy(secret_key + CLASSIC_MCELIECE_SECRET_KEY_S_OFFSET, s, CLASSIC_MCELIECE_ERROR_BYTE_SIZE);

    classic_mceliece_secure_zero(expanded, sizeof(expanded));
    utils_secure_zero(hash_input, sizeof(hash_input));
    utils_secure_zero(g, sizeof(g));
    utils_secure_zero(pi, sizeof(pi));
    return SUCCESS;
}

// SeededKeyGen: key pair defined by the seed delta, see classic_mceliece_keygen_internal
uint8_t classic_mceliece_keygen(uint8_t public_key[CLASSIC_MCELIECE_PUBLIC_KEY_BYTE_SIZE],
                                uint8_t secret_key[CLASSIC_MCELIECE_SECRET_KEY_BYTE_SIZE],
                                const uint8_t seed[CLASSIC_MCELIECE_SEED_BYTE_SIZE]) {
    return classic_mceliece_keygen_internal(public_key, secret_key, seed, TRUE);
}

// shared secret = SHAKE256(first_byte | vector | ciphertext): hashing is a fixed sequence of operations
static void classic_mceliece_hash(uint8_t shared_secret[CLASSIC_MCELIECE_SHARED_SECRET_BYTE_SIZE], uint8_t first_byte,
                                  const uint8_t vector[CLASSIC_MCELIECE_ERROR_BYTE_SIZE],
                                  const uint8_t ciphertext[CLASSIC_MCELIECE_CIPHERTEXT_BYTE_SIZE]) {
    uint8_t hash_input[HASH_INPUT_BYTE_SIZE];

    hash_input[0] = first_byte;
    memcpy(hash_input + 1, vector, CLASSIC_MCELIECE_ERROR_BYTE_SIZE);
    memcpy(hash_input + 1 + CLASSIC_MCELIECE_ERROR_BYTE_SIZE, ciphertext, CLASSIC_MCELIECE_CIPHERTEXT_BYTE_SIZE);
    sha3_shake256(shared_secret, CLASSIC_MCELIECE_SHARED_SECRET_BYTE_SIZE, hash_input, HASH_INPUT_BYTE_SIZE);
    utils_secure_zero(hash_input, sizeof(hash_input));
}

// Encap, one attempt: e = FixedWeight(), ciphertext = Encode(e, T), shared secret = SHAKE256(1 | e | ciphertext).
// return FAILURE if the random bytes are rejected by FixedWeight: the caller has to try again with new random
// bytes (it may branch on this bit, see classic_mceliece_fixed_weight).
// There is no branch here, even on this bit: when the random bytes are rejected, e is zero, the same
// operations are done, and the ciphertext and the shared secret are set to zero with a mask.
uint8_t classic_mceliece_encapsulate(uint8_t ciphertext[CLASSIC_MCELIECE_CIPHERTEXT_BYTE_SIZE],
                                     uint8_t shared_secret[CLASSIC_MCELIECE_SHARED_SECRET_BYTE_SIZE],
                                     const uint8_t public_key[CLASSIC_MCELIECE_PUBLIC_KEY_BYTE_SIZE],
                                     const uint8_t random_bytes[CLASSIC_MCELIECE_FIXED_WEIGHT_RANDOM_BYTE_SIZE]) {
    uint8_t hash_input[HASH_INPUT_BYTE_SIZE];
    uint8_t *e = hash_input + 1;
    uint8_t accepted, mask;

    accepted = classic_mceliece_fixed_weight(e, random_bytes);
    mask = (uint8_t) utils_mask_uint32_t(accepted);
    classic_mceliece_encode(ciphertext, e, public_key);
    hash_input[0] = 1;
    memcpy(e + CLASSIC_MCELIECE_ERROR_BYTE_SIZE, ciphertext, CLASSIC_MCELIECE_CIPHERTEXT_BYTE_SIZE);
    sha3_shake256(shared_secret, CLASSIC_MCELIECE_SHARED_SECRET_BYTE_SIZE, hash_input, HASH_INPUT_BYTE_SIZE);
    for (uint16_t i = 0; i < CLASSIC_MCELIECE_CIPHERTEXT_BYTE_SIZE; ++i)
        ciphertext[i] &= mask;
    for (uint16_t i = 0; i < CLASSIC_MCELIECE_SHARED_SECRET_BYTE_SIZE; ++i)
        shared_secret[i] &= mask;

    utils_secure_zero(hash_input, sizeof(hash_input));
    return accepted;
}

// Decap: e = Decode(ciphertext); shared secret = SHAKE256(1 | e | ciphertext) if the decoding succeeds,
// and SHAKE256(0 | s | ciphertext) otherwise (implicit rejection, s is a random string of the secret key).
// The decoding is never done again and nothing is sampled: the error vector is recovered, or it is not.
// Whether the decoding succeeded is secret: the first byte and the vector which are hashed are selected
// with a mask, and the same hash computation is done in both cases.
uint8_t classic_mceliece_decapsulate(uint8_t shared_secret[CLASSIC_MCELIECE_SHARED_SECRET_BYTE_SIZE],
                                     const uint8_t ciphertext[CLASSIC_MCELIECE_CIPHERTEXT_BYTE_SIZE],
                                     const uint8_t secret_key[CLASSIC_MCELIECE_SECRET_KEY_BYTE_SIZE]) {
    uint8_t hash_input[HASH_INPUT_BYTE_SIZE];
    uint8_t e[CLASSIC_MCELIECE_ERROR_BYTE_SIZE];
    uint8_t decoded;

    decoded = classic_mceliece_decode(e, ciphertext, secret_key + CLASSIC_MCELIECE_SECRET_KEY_GOPPA_OFFSET,
                                      secret_key + CLASSIC_MCELIECE_SECRET_KEY_CONTROL_BITS_OFFSET);

    // hash_input = (0 | s | ciphertext), then the first byte and s are replaced if decoded = 1
    hash_input[0] = (uint8_t) (utils_mask_uint32_t(decoded) & 0x1u);
    memcpy(hash_input + 1, secret_key + CLASSIC_MCELIECE_SECRET_KEY_S_OFFSET, CLASSIC_MCELIECE_ERROR_BYTE_SIZE);
    utils_conditional_copy(hash_input + 1, e, CLASSIC_MCELIECE_ERROR_BYTE_SIZE, decoded);
    memcpy(hash_input + 1 + CLASSIC_MCELIECE_ERROR_BYTE_SIZE, ciphertext, CLASSIC_MCELIECE_CIPHERTEXT_BYTE_SIZE);
    sha3_shake256(shared_secret, CLASSIC_MCELIECE_SHARED_SECRET_BYTE_SIZE, hash_input, HASH_INPUT_BYTE_SIZE);

    utils_secure_zero(hash_input, sizeof(hash_input));
    utils_secure_zero(e, sizeof(e));
    return SUCCESS;
}

// ---------------------------------------------------------------------------------------------------------
// Variable-time versions
//
// Each function below computes the same thing as the function of the same name without the suffix, written
// in the natural way. They are here to be compared with the constant-time versions: do not use them on secrets.
// ---------------------------------------------------------------------------------------------------------

// Arithmetic in GF(2^12)

// NOT CONSTANT TIME: the bits of b are tested one by one, and a is added only when the bit is 1 (branch):
// the number of additions is the Hamming weight of b. The reduction is also a branch on the secret product.
classic_mceliece_gf_t classic_mceliece_gf_multiply_not_constant_time(classic_mceliece_gf_t a, classic_mceliece_gf_t b) {
    uint16_t r = 0;

    for (int8_t i = M - 1; i >= 0; --i) {
        // r = r * z, reduced modulo z^12 + z^3 + 1
        r = (uint16_t) (r << 1u);
        if (r & Q)
            r ^= Q | 0x9u;
        if ((b >> i) & 0x1u)
            r ^= a;
    }
    return r;
}

// degree of a polynomial over GF(2); the degree of 0 is -1
static int8_t classic_mceliece_degree_not_constant_time(uint32_t a) {
    int8_t degree = -1;

    while (a != 0) {
        a >>= 1u;
        degree++;
    }
    return degree;
}

// NOT CONSTANT TIME: extended Euclidean algorithm on the polynomials a and z^12 + z^3 + 1.
// The number of iterations of the loop, the branches and the shift amounts depend on the degrees of the
// successive remainders, hence on the secret a; a = 0 is a separate early exit.
classic_mceliece_gf_t classic_mceliece_gf_inverse_not_constant_time(classic_mceliece_gf_t a) {
    // invariants: g1 * a = u and g2 * a = v modulo z^12 + z^3 + 1
    uint32_t u = a, v = Q | 0x9u, g1 = 1, g2 = 0, tmp;
    int8_t shift;

    if (a == 0)
        return 0;
    while (u != 1) {
        shift = (int8_t) (classic_mceliece_degree_not_constant_time(u) - classic_mceliece_degree_not_constant_time(v));
        if (shift < 0) {
            tmp = u; u = v; v = tmp;
            tmp = g1; g1 = g2; g2 = tmp;
            shift = (int8_t) -shift;
        }
        u ^= v << shift;
        g1 ^= g2 << shift;
    }
    return (classic_mceliece_gf_t) g1;
}

// Horner's rule with the variable-time multiplication
static classic_mceliece_gf_t classic_mceliece_polynomial_evaluate_not_constant_time(const classic_mceliece_gf_t f[T + 1], classic_mceliece_gf_t a) {
    classic_mceliece_gf_t r = f[T];

    for (uint16_t i = T; i > 0; --i)
        r = classic_mceliece_gf_multiply_not_constant_time(r, a) ^ f[i - 1];
    return r;
}

// Sorting and permutations

// NOT CONSTANT TIME: insertion sort. The inner loop stops as soon as the element is at its place (branch on
// a comparison of secret values): the number of moves is the number of inversions of the input, and the
// memory addresses which are written follow the order of the secret values.
uint8_t classic_mceliece_sort_not_constant_time(uint64_t *values, uint16_t len) {
    uint64_t value;
    uint16_t j;

    for (uint16_t i = 1; i < len; ++i) {
        value = values[i];
        for (j = i; j > 0 && values[j - 1] > value; --j)
            values[j] = values[j - 1];
        values[j] = value;
    }
    return SUCCESS;
}

// NOT CONSTANT TIME: same formulas as classic_mceliece_control_bits, but the permutations are inverted and
// composed by using their secret values as array indices (out[pi[x]] = c[x]): the memory addresses which
// are accessed reveal pi through the cache. The minimum is a branch.
uint8_t classic_mceliece_control_bits_not_constant_time(uint8_t control_bits[CLASSIC_MCELIECE_CONTROL_BITS_BYTE_SIZE], const uint16_t pi[Q]) {
    return classic_mceliece_control_bits_internal(control_bits, pi, FALSE);
}

// NOT CONSTANT TIME: two values are exchanged only if the control bit is 1 (branch on a bit of the secret key).
uint8_t classic_mceliece_apply_control_bits_not_constant_time(uint16_t values[Q], const uint8_t control_bits[CLASSIC_MCELIECE_CONTROL_BITS_BYTE_SIZE]) {
    uint32_t index = 0;
    uint16_t tmp;

    for (uint8_t layer = 0; layer < CLASSIC_MCELIECE_BENES_LAYERS; ++layer) {
        const uint8_t log_distance = (uint8_t) (layer < M ? layer : 2u * M - 2u - layer);
        const uint16_t distance = (uint16_t) (1u << log_distance);

        for (uint16_t i = 0; i < Q; i = (uint16_t) (i + 2 * distance)) {
            for (uint16_t j = i; j < i + distance; ++j) {
                if ((control_bits[index >> 3u] >> (index & 7u)) & 0x1u) {
                    tmp = values[j];
                    values[j] = values[j + distance];
                    values[j + distance] = tmp;
                }
                index++;
            }
        }
    }
    return SUCCESS;
}

// NOT CONSTANT TIME: the Benes network is applied with a branch on each control bit
// (classic_mceliece_apply_control_bits_not_constant_time).
uint8_t classic_mceliece_support_not_constant_time(classic_mceliece_gf_t alpha[N], const uint8_t control_bits[CLASSIC_MCELIECE_CONTROL_BITS_BYTE_SIZE]) {
    uint16_t values[Q];

    for (uint16_t i = 0; i < Q; ++i)
        values[i] = classic_mceliece_bit_reverse(i);
    classic_mceliece_apply_control_bits_not_constant_time(values, control_bits);
    memcpy(alpha, values, N * sizeof(classic_mceliece_gf_t));
    return SUCCESS;
}

// Parts of the key generation

// NOT CONSTANT TIME: the elimination looks for a nonzero pivot and stops at the first column without pivot
// (early exit: the time reveals the rank), multiples of rows are added only when the factor is not zero
// (branches on secret field elements), and the field operations are the variable-time ones.
// When it returns FAILURE, g is not written.
uint8_t classic_mceliece_irreducible_not_constant_time(classic_mceliece_gf_t g[T], const uint8_t random_bytes[CLASSIC_MCELIECE_IRREDUCIBLE_RANDOM_BYTE_SIZE]) {
    classic_mceliece_gf_t powers[T + 1][T];
    classic_mceliece_gf_t inverse, factor;
    uint16_t k;

    powers[0][0] = 1;
    for (uint16_t i = 1; i < T; ++i)
        powers[0][i] = 0;
    for (uint16_t i = 0; i < T; ++i)
        powers[1][i] = classic_mceliece_gf_load(random_bytes + 2 * i);
    // the products of polynomials are a fixed sequence of operations: the same function is used
    for (uint16_t j = 2; j <= T; ++j)
        classic_mceliece_extension_multiply(powers[j], powers[j - 1], powers[1]);

    for (uint16_t pivot = 0; pivot < T; ++pivot) {
        if (powers[pivot][pivot] == 0) {
            // first row below with a nonzero entry in this column
            for (k = pivot + 1; k < T && powers[pivot][k] == 0; ++k);
            if (k == T)
                return FAILURE;
            for (uint16_t c = pivot; c <= T; ++c)
                powers[c][pivot] ^= powers[c][k];
        }
        inverse = classic_mceliece_gf_inverse_not_constant_time(powers[pivot][pivot]);
        for (uint16_t c = pivot; c <= T; ++c)
            powers[c][pivot] = classic_mceliece_gf_multiply_not_constant_time(powers[c][pivot], inverse);
        for (k = 0; k < T; ++k) {
            factor = powers[pivot][k];
            if (k == pivot || factor == 0)
                continue;
            for (uint16_t c = pivot; c <= T; ++c)
                powers[c][k] ^= classic_mceliece_gf_multiply_not_constant_time(powers[c][pivot], factor);
        }
    }
    for (uint16_t i = 0; i < T; ++i)
        g[i] = powers[T][i];
    return SUCCESS;
}

// NOT CONSTANT TIME: the pairs are sorted by insertion (see classic_mceliece_sort_not_constant_time),
// and the function returns as soon as two equal integers are found (early exit).
// When it returns FAILURE, pi is only partially written.
uint8_t classic_mceliece_field_ordering_not_constant_time(uint16_t pi[Q], const uint8_t random_bytes[CLASSIC_MCELIECE_FIELD_ORDERING_RANDOM_BYTE_SIZE]) {
    uint64_t pairs[Q];
    uint32_t a;

    for (uint16_t i = 0; i < Q; ++i) {
        a = (uint32_t) random_bytes[4 * i]
            | ((uint32_t) random_bytes[4 * i + 1] << 8u)
            | ((uint32_t) random_bytes[4 * i + 2] << 16u)
            | ((uint32_t) random_bytes[4 * i + 3] << 24u);
        pairs[i] = ((uint64_t) a << 16u) | i;
    }
    classic_mceliece_sort_not_constant_time(pairs, Q);
    for (uint16_t i = 0; i < Q; ++i) {
        if (i > 0 && (pairs[i] >> 16u) == (pairs[i - 1] >> 16u))
            return FAILURE;
        pi[i] = (uint16_t) (pairs[i] & 0xFFFFu);
    }
    return SUCCESS;
}

// NOT CONSTANT TIME: Gaussian elimination as in a textbook. A row is added to another one only when the bit
// to clear is 1 (branch on a bit of the secret matrix), the pivot is searched until a row with a 1 is found
// (loop count), and the function returns at the first column without pivot (early exit: the time reveals
// the index of this column). When it returns FAILURE, the buffer of the public key contains a partially
// reduced matrix.
uint8_t classic_mceliece_matrix_generation_not_constant_time(uint8_t public_key[CLASSIC_MCELIECE_PUBLIC_KEY_BYTE_SIZE],
                                                             const classic_mceliece_gf_t g[T], const uint16_t pi[Q]) {
    uint64_t left[ROWS][LEFT_WORDS];
    uint16_t k;

    // the matrix is filled by the same function as in the constant-time version
    classic_mceliece_parity_check_matrix(left, public_key, g, pi);

    for (uint16_t pivot = 0; pivot < ROWS; ++pivot) {
        const uint16_t word = pivot / 64;
        const uint8_t shift = pivot % 64;
        uint8_t *pivot_right = public_key + (uint32_t) pivot * ROW_BYTE_SIZE;

        if (((left[pivot][word] >> shift) & 0x1u) == 0) {
            // first row below with a 1 in this column
            for (k = pivot + 1; k < ROWS && ((left[k][word] >> shift) & 0x1u) == 0; ++k);
            if (k == ROWS)
                return FAILURE;
            classic_mceliece_row_add(left[pivot], pivot_right, left[k], public_key + (uint32_t) k * ROW_BYTE_SIZE, ~0ull, word);
        }
        for (k = 0; k < ROWS; ++k)
            if (k != pivot && ((left[k][word] >> shift) & 0x1u))
                classic_mceliece_row_add(left[k], public_key + (uint32_t) k * ROW_BYTE_SIZE, left[pivot], pivot_right, ~0ull, word);
    }
    return SUCCESS;
}

// Parts of the encapsulation and of the decapsulation

// NOT CONSTANT TIME: FixedWeight as it is written in the specification. The integers are kept or dropped
// by a branch, the loops stop as soon as t positions are found or two positions are equal (early exits),
// and the bits of e are written at the secret positions (memory addresses e[position / 8]).
uint8_t classic_mceliece_fixed_weight_not_constant_time(uint8_t e[CLASSIC_MCELIECE_ERROR_BYTE_SIZE],
                                                        const uint8_t random_bytes[CLASSIC_MCELIECE_FIXED_WEIGHT_RANDOM_BYTE_SIZE]) {
    uint16_t positions[T], count = 0, d;

    memset(e, 0, CLASSIC_MCELIECE_ERROR_BYTE_SIZE);
    for (uint16_t i = 0; i < 2 * T && count < T; ++i) {
        d = classic_mceliece_gf_load(random_bytes + 2 * i);
        if (d < N)
            positions[count++] = d;
    }
    if (count < T)
        return FAILURE;
    for (uint16_t i = 1; i < T; ++i)
        for (uint16_t j = 0; j < i; ++j)
            if (positions[i] == positions[j])
                return FAILURE;
    for (uint16_t i = 0; i < T; ++i)
        e[positions[i] / 8] |= (uint8_t) (1u << (positions[i] % 8));
    return SUCCESS;
}

// NOT CONSTANT TIME: the syndrome is the sum of the columns of (I | T) at the positions of the errors.
// The bits of e are tested (branch), and only the columns of the errors are read in the public key
// (memory addresses): both reveal the positions of the errors.
uint8_t classic_mceliece_encode_not_constant_time(uint8_t syndrome[CLASSIC_MCELIECE_CIPHERTEXT_BYTE_SIZE],
                                                  const uint8_t e[CLASSIC_MCELIECE_ERROR_BYTE_SIZE],
                                                  const uint8_t public_key[CLASSIC_MCELIECE_PUBLIC_KEY_BYTE_SIZE]) {
    uint16_t column;

    memset(syndrome, 0, CLASSIC_MCELIECE_CIPHERTEXT_BYTE_SIZE);
    for (uint16_t j = 0; j < N; ++j) {
        if (!((e[j / 8] >> (j % 8)) & 0x1u))
            continue;
        if (j < ROWS) {
            // column of the identity
            syndrome[j / 8] ^= (uint8_t) (1u << (j % 8));
        } else {
            column = (uint16_t) (j - ROWS);
            for (uint16_t i = 0; i < ROWS; ++i)
                syndrome[i / 8] ^= (uint8_t) (((public_key[(uint32_t) i * ROW_BYTE_SIZE + column / 8] >> (column % 8)) & 0x1u) << (i % 8));
        }
    }
    return SUCCESS;
}

// NOT CONSTANT TIME: Berlekamp-Massey as in a textbook. Nothing is done when the discrepancy d is zero, and
// the length changes only if 2L <= k (branches): the sequence of branches reveals the number of errors and
// information on the syndromes. The field operations are the variable-time ones.
uint8_t classic_mceliece_berlekamp_massey_not_constant_time(classic_mceliece_gf_t locator[T + 1], const classic_mceliece_gf_t syndromes[2 * T]) {
    classic_mceliece_gf_t C[T + 1] = {0}, B[T + 1] = {0}, previous[T + 1];
    classic_mceliece_gf_t b = 1, d, factor;
    uint16_t L = 0;

    C[0] = 1;
    B[1] = 1;
    for (uint16_t k = 0; k < 2 * T; ++k) {
        d = 0;
        for (uint16_t i = 0; i <= k && i <= T; ++i)
            d ^= classic_mceliece_gf_multiply_not_constant_time(C[i], syndromes[k - i]);

        if (d != 0) {
            memcpy(previous, C, sizeof(C));
            factor = classic_mceliece_gf_multiply_not_constant_time(d, classic_mceliece_gf_inverse_not_constant_time(b));
            for (uint16_t i = 0; i <= T; ++i)
                C[i] ^= classic_mceliece_gf_multiply_not_constant_time(factor, B[i]);
            if (2 * L <= k) {
                L = (uint16_t) (k + 1 - L);
                memcpy(B, previous, sizeof(B));
                b = d;
            }
        }
        // B = y * B
        for (uint16_t i = T; i > 0; --i)
            B[i] = B[i - 1];
        B[0] = 0;
    }
    for (uint16_t i = 0; i <= T; ++i)
        locator[i] = C[T - i];
    return SUCCESS;
}

// syndromes of a vector, computed only from its nonzero bits (branch on each bit of the vector)
static void classic_mceliece_syndromes_not_constant_time(classic_mceliece_gf_t syndromes[2 * T], const uint8_t vector[CLASSIC_MCELIECE_ERROR_BYTE_SIZE],
                                                         const classic_mceliece_gf_t alpha[N], const classic_mceliece_gf_t g[T + 1]) {
    classic_mceliece_gf_t term;

    for (uint16_t j = 0; j < 2 * T; ++j)
        syndromes[j] = 0;
    for (uint16_t i = 0; i < N; ++i) {
        if (!((vector[i / 8] >> (i % 8)) & 0x1u))
            continue;
        // 1 / g(alpha_i)^2
        term = classic_mceliece_polynomial_evaluate_not_constant_time(g, alpha[i]);
        term = classic_mceliece_gf_inverse_not_constant_time(classic_mceliece_gf_multiply_not_constant_time(term, term));
        for (uint16_t j = 0; j < 2 * T; ++j) {
            syndromes[j] ^= term;
            term = classic_mceliece_gf_multiply_not_constant_time(term, alpha[i]);
        }
    }
}

// NOT CONSTANT TIME: the decoder of a textbook. The search of the roots of the locator stops when t roots
// are found (loop count: reveals the position of the last error), the syndromes are computed only from the
// nonzero bits (branches on the bits of e), the function returns as soon as a check fails (early exits),
// and all the parts are the variable-time ones. The returned bit and e are the same as the ones of
// classic_mceliece_decode.
uint8_t classic_mceliece_decode_not_constant_time(uint8_t e[CLASSIC_MCELIECE_ERROR_BYTE_SIZE],
                                                  const uint8_t syndrome[CLASSIC_MCELIECE_CIPHERTEXT_BYTE_SIZE],
                                                  const uint8_t goppa_polynomial[CLASSIC_MCELIECE_GOPPA_POLYNOMIAL_BYTE_SIZE],
                                                  const uint8_t control_bits[CLASSIC_MCELIECE_CONTROL_BITS_BYTE_SIZE]) {
    classic_mceliece_gf_t alpha[N];
    classic_mceliece_gf_t g[T + 1], locator[T + 1];
    classic_mceliece_gf_t s[2 * T], s_check[2 * T];
    uint8_t v[CLASSIC_MCELIECE_ERROR_BYTE_SIZE] = {0};
    uint16_t weight = 0;

    for (uint16_t i = 0; i < T; ++i)
        g[i] = classic_mceliece_gf_load(goppa_polynomial + 2 * i);
    g[T] = 1;
    classic_mceliece_support_not_constant_time(alpha, control_bits);

    memcpy(v, syndrome, CLASSIC_MCELIECE_CIPHERTEXT_BYTE_SIZE);
    classic_mceliece_syndromes_not_constant_time(s, v, alpha, g);
    classic_mceliece_berlekamp_massey_not_constant_time(locator, s);

    // the locator is of degree t: it has at most t roots
    memset(e, 0, CLASSIC_MCELIECE_ERROR_BYTE_SIZE);
    for (uint16_t i = 0; i < N && weight < T; ++i) {
        if (classic_mceliece_polynomial_evaluate_not_constant_time(locator, alpha[i]) == 0) {
            e[i / 8] |= (uint8_t) (1u << (i % 8));
            weight++;
        }
    }
    if (weight != T)
        return 0;
    classic_mceliece_syndromes_not_constant_time(s_check, e, alpha, g);
    if (memcmp(s, s_check, sizeof(s)) != 0)
        return 0;
    return 1;
}

// Key encapsulation mechanism

// NOT CONSTANT TIME: the same key pair as classic_mceliece_keygen, from the variable-time parts.
// An attempt stops at the first part which fails, and inside it at the first missing pivot (early exits),
// and the secret permutation and the secret matrix drive branches and memory addresses (see the parts).
uint8_t classic_mceliece_keygen_not_constant_time(uint8_t public_key[CLASSIC_MCELIECE_PUBLIC_KEY_BYTE_SIZE],
                                                  uint8_t secret_key[CLASSIC_MCELIECE_SECRET_KEY_BYTE_SIZE],
                                                  const uint8_t seed[CLASSIC_MCELIECE_SEED_BYTE_SIZE]) {
    return classic_mceliece_keygen_internal(public_key, secret_key, seed, FALSE);
}

// NOT CONSTANT TIME: the error vector e, which is the secret of the sender, is sampled and encoded
// by the variable-time functions (branches and memory addresses depending on the positions of the errors).
uint8_t classic_mceliece_encapsulate_not_constant_time(uint8_t ciphertext[CLASSIC_MCELIECE_CIPHERTEXT_BYTE_SIZE],
                                                       uint8_t shared_secret[CLASSIC_MCELIECE_SHARED_SECRET_BYTE_SIZE],
                                                       const uint8_t public_key[CLASSIC_MCELIECE_PUBLIC_KEY_BYTE_SIZE],
                                                       const uint8_t random_bytes[CLASSIC_MCELIECE_FIXED_WEIGHT_RANDOM_BYTE_SIZE]) {
    uint8_t e[CLASSIC_MCELIECE_ERROR_BYTE_SIZE];

    if (classic_mceliece_fixed_weight_not_constant_time(e, random_bytes) == FAILURE)
        return FAILURE;
    classic_mceliece_encode_not_constant_time(ciphertext, e, public_key);
    classic_mceliece_hash(shared_secret, 1, e, ciphertext);
    return SUCCESS;
}

// NOT CONSTANT TIME: besides the variable-time decoder, the choice between the two shared secrets is an
// if/else on the result of the decoding. An attacker who sees which branch is taken learns whether a
// ciphertext of his choice is valid, which is exactly what the implicit rejection is meant to hide.
uint8_t classic_mceliece_decapsulate_not_constant_time(uint8_t shared_secret[CLASSIC_MCELIECE_SHARED_SECRET_BYTE_SIZE],
                                                       const uint8_t ciphertext[CLASSIC_MCELIECE_CIPHERTEXT_BYTE_SIZE],
                                                       const uint8_t secret_key[CLASSIC_MCELIECE_SECRET_KEY_BYTE_SIZE]) {
    uint8_t e[CLASSIC_MCELIECE_ERROR_BYTE_SIZE];

    if (classic_mceliece_decode_not_constant_time(e, ciphertext, secret_key + CLASSIC_MCELIECE_SECRET_KEY_GOPPA_OFFSET,
                                                  secret_key + CLASSIC_MCELIECE_SECRET_KEY_CONTROL_BITS_OFFSET))
        classic_mceliece_hash(shared_secret, 1, e, ciphertext);
    else
        classic_mceliece_hash(shared_secret, 0, secret_key + CLASSIC_MCELIECE_SECRET_KEY_S_OFFSET, ciphertext);
    return SUCCESS;
}
