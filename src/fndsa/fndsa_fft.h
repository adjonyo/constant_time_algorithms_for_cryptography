#ifndef CT_ALGO_FNDSA_FFT_H
#define CT_ALGO_FNDSA_FFT_H

#include <stdint.h>
#include "fndsa_fpr.h"

// Fast Fourier transform of the polynomials of R[x] / (x^n + 1), n = 2^logn, with emulated doubles.
//
// The roots of x^n + 1 are n complex numbers which come in conjugate pairs. Since the polynomials have
// real coefficients, f(conj(z)) = conj(f(z)): it is enough to keep the values of f at n / 2 roots, one per pair.
// The FFT representation of f is therefore an array of n doubles, like its coefficient representation:
//   f[k] is the real part and f[k + n / 2] the imaginary part of f(z_k), for 0 <= k < n / 2.
// For n = 1, both representations are the single real coefficient.
//
// The order of the roots is the one of the binary tree of the factors of x^n + 1:
//   x^n + 1 = (x^(n/2) - i)(x^(n/2) + i),    x^(2m) - w = (x^m - s)(x^m + s) with s^2 = w,
// so that z_(2k+1) = -z_(2k), and the squares z_(2k)^2 are the roots used for the degree n / 2, in the same order.
// This is what makes the splitting f(x) = f0(x^2) + x f1(x^2) of Falcon a local operation.
//
// All the loops have public bounds; the values are secret and are only handled by the fndsa_fpr functions.

// DEFINITIONS

// number of entries of the table of roots, for n up to 512
#define FNDSA_FFT_ROOTS_COUNT 384u

// Transforms, in place

uint8_t fndsa_fft(fndsa_fpr_t *f, uint8_t logn);
uint8_t fndsa_inverse_fft(fndsa_fpr_t *f, uint8_t logn);

// Operations on polynomials in FFT representation (they are done value by value)

// a = a + b
uint8_t fndsa_fft_add(fndsa_fpr_t *a, const fndsa_fpr_t *b, uint8_t logn);
// a = a - b
uint8_t fndsa_fft_sub(fndsa_fpr_t *a, const fndsa_fpr_t *b, uint8_t logn);
// a = -a
uint8_t fndsa_fft_neg(fndsa_fpr_t *a, uint8_t logn);
// a = adj(a), where adj(a)(x) = a(1/x): its values are the complex conjugates of the values of a
uint8_t fndsa_fft_adjoint(fndsa_fpr_t *a, uint8_t logn);
// a = a * b
uint8_t fndsa_fft_mul(fndsa_fpr_t *a, const fndsa_fpr_t *b, uint8_t logn);
// a = a * adj(b)
uint8_t fndsa_fft_mul_adjoint(fndsa_fpr_t *a, const fndsa_fpr_t *b, uint8_t logn);
// a = a * c, where c is a real constant
uint8_t fndsa_fft_mul_constant(fndsa_fpr_t *a, fndsa_fpr_t c, uint8_t logn);
// a = a / b, where b is self-adjoint (its values are real: only their real part is read)
uint8_t fndsa_fft_div_self_adjoint(fndsa_fpr_t *a, const fndsa_fpr_t *b, uint8_t logn);

// LDL decomposition of the self-adjoint matrix [[g00, g01], [adj(g01), g11]] = L D adj(L),
// with L = [[1, 0], [l10, 1]] and D = diag(g00, d11). On output g01 contains l10 and g11 contains d11.
uint8_t fndsa_fft_ldl(const fndsa_fpr_t *g00, fndsa_fpr_t *g01, fndsa_fpr_t *g11, uint8_t logn);

// f(x) = f0(x^2) + x f1(x^2): f has degree n, f0 and f1 have degree n / 2 (logn >= 1)
uint8_t fndsa_fft_split(fndsa_fpr_t *f0, fndsa_fpr_t *f1, const fndsa_fpr_t *f, uint8_t logn);
// inverse of fndsa_fft_split
uint8_t fndsa_fft_merge(fndsa_fpr_t *f, const fndsa_fpr_t *f0, const fndsa_fpr_t *f1, uint8_t logn);

#endif //CT_ALGO_FNDSA_FFT_H
