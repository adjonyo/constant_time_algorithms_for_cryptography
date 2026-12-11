#ifndef CT_ALGO_PRIME_FIELD_H
#define CT_ALGO_PRIME_FIELD_H

#include <stdint.h>

// DEFINITIONS

#define PRIME_FIELD_UNDERLYING_TYPE_BIT_SIZE 32u
#define PRIME_FIELD_NUMBER_OF_WORDS 8u
#define PRIME_FIELD_ELEMENT_BYTE_SIZE 32u

// Types

// a 256-bit integer, stored as 8 words of 32 bits, least significant word first
typedef struct {
    uint32_t value[PRIME_FIELD_NUMBER_OF_WORDS];
} prime_field_element_t;

// Print functions

void prime_field_print_element(const prime_field_element_t *a);

// Functions common to all the primes

// c = a + b, as 256-bit integers, the carry is returned
uint32_t prime_field_add_words(prime_field_element_t *c, const prime_field_element_t *a, const prime_field_element_t *b);

// c = a - b, as 256-bit integers, the borrow is returned
uint32_t prime_field_sub_words(prime_field_element_t *c, const prime_field_element_t *a, const prime_field_element_t *b);

// if bit != 0 then b = a
uint8_t prime_field_conditional_copy(prime_field_element_t *b, const prime_field_element_t *a, uint32_t bit);

// if bit != 0 then (a, b) = (b, a)
uint8_t prime_field_conditional_swap(prime_field_element_t *a, prime_field_element_t *b, uint32_t bit);

uint8_t prime_field_is_zero(const prime_field_element_t *a);

uint8_t prime_field_are_equal(const prime_field_element_t *a, const prime_field_element_t *b);

uint8_t prime_field_from_bytes(prime_field_element_t *a, const uint8_t bytes[PRIME_FIELD_ELEMENT_BYTE_SIZE]);

uint8_t prime_field_to_bytes(uint8_t bytes[PRIME_FIELD_ELEMENT_BYTE_SIZE], const prime_field_element_t *a);

// Generic prime: Montgomery arithmetic, instantiated with the prime
// p = 2^256 - 2^224 + 2^192 + 2^96 - 1 of the elliptic curve NIST P-256.
// The inputs and the outputs of all the functions are integers in [0, p).

// c = a + b mod p
uint8_t prime_field_p256_add(prime_field_element_t *c, const prime_field_element_t *a, const prime_field_element_t *b);

// c = a - b mod p
uint8_t prime_field_p256_sub(prime_field_element_t *c, const prime_field_element_t *a, const prime_field_element_t *b);

// c = a * b * 2^(-256) mod p
uint8_t prime_field_p256_montgomery_mul(prime_field_element_t *c, const prime_field_element_t *a, const prime_field_element_t *b);

// c = a * 2^256 mod p
uint8_t prime_field_p256_to_montgomery(prime_field_element_t *c, const prime_field_element_t *a);

// c = a * 2^(-256) mod p
uint8_t prime_field_p256_from_montgomery(prime_field_element_t *c, const prime_field_element_t *a);

// c = a * b mod p
uint8_t prime_field_p256_mul(prime_field_element_t *c, const prime_field_element_t *a, const prime_field_element_t *b);

// c = a^(-1) mod p (the inverse of 0 is 0)
uint8_t prime_field_p256_inv(prime_field_element_t *c, const prime_field_element_t *a);

// Special prime: p = 2^255 - 19, the prime of the elliptic curve Curve25519.
// The inputs and the outputs of add, sub, mul and inv are integers in [0, 2^256),
// which are not necessarily the smallest representative of their class modulo p.

// c = a + b mod p
uint8_t prime_field_25519_add(prime_field_element_t *c, const prime_field_element_t *a, const prime_field_element_t *b);

// c = a - b mod p
uint8_t prime_field_25519_sub(prime_field_element_t *c, const prime_field_element_t *a, const prime_field_element_t *b);

// c = a * b mod p
uint8_t prime_field_25519_mul(prime_field_element_t *c, const prime_field_element_t *a, const prime_field_element_t *b);

// c = a mod p, with c in [0, p)
uint8_t prime_field_25519_reduce(prime_field_element_t *c, const prime_field_element_t *a);

// c = a^(-1) mod p (the inverse of 0 is 0)
uint8_t prime_field_25519_inv(prime_field_element_t *c, const prime_field_element_t *a);

// Elliptic curve scalar multiplication: the X25519 function of RFC 7748,
// computed with the Montgomery ladder.
uint8_t prime_field_x25519(uint8_t output[PRIME_FIELD_ELEMENT_BYTE_SIZE],
                           const uint8_t scalar[PRIME_FIELD_ELEMENT_BYTE_SIZE],
                           const uint8_t u_coordinate[PRIME_FIELD_ELEMENT_BYTE_SIZE]);

// Exponentiation with a secret exponent

// c = a^exponent mod 2^255 - 19, for a secret exponent of 256 bits
uint8_t prime_field_25519_pow(prime_field_element_t *c, const prime_field_element_t *a, const prime_field_element_t *exponent);

// Conditional move and swap hardened against power analysis (Santos and Scott, ePrint 2025/935).
// Same results as prime_field_conditional_copy and prime_field_conditional_swap; not thread-safe in the sense
// that they share a counter, which does not affect the result.

// if bit != 0 then b = a
uint8_t prime_field_conditional_copy_blinded(prime_field_element_t *b, const prime_field_element_t *a, uint32_t bit);

// if bit != 0 then (a, b) = (b, a)
uint8_t prime_field_conditional_swap_blinded(prime_field_element_t *a, prime_field_element_t *b, uint32_t bit);

// the X25519 function, with the blinded conditional swap in the ladder
uint8_t prime_field_x25519_blinded(uint8_t output[PRIME_FIELD_ELEMENT_BYTE_SIZE],
                                   const uint8_t scalar[PRIME_FIELD_ELEMENT_BYTE_SIZE],
                                   const uint8_t u_coordinate[PRIME_FIELD_ELEMENT_BYTE_SIZE]);

// Constant-time gcd and modular inversion with division steps (Bernstein and Yang, TCHES 2019)

// c = gcd(a, b), for an odd a
uint8_t prime_field_gcd(prime_field_element_t *c, const prime_field_element_t *a, const prime_field_element_t *b);

// c = a^(-1) mod m, for an odd public modulus m and a secret a in [0, m) coprime to m (the inverse of 0 is 0).
// One division step at a time
uint8_t prime_field_divsteps_inv(prime_field_element_t *c, const prime_field_element_t *a, const prime_field_element_t *m);

// same result, with the division steps executed in batches of 30 on single words
uint8_t prime_field_jump_divsteps_inv(prime_field_element_t *c, const prime_field_element_t *a, const prime_field_element_t *m);

// c = a^(-1) mod p, with the batched division steps, for the prime of P-256 and a in [0, p)
uint8_t prime_field_p256_divsteps_inv(prime_field_element_t *c, const prime_field_element_t *a);

// c = a^(-1) mod p, with the batched division steps, for p = 2^255 - 19 and a in [0, 2^256): c is in [0, p)
uint8_t prime_field_25519_divsteps_inv(prime_field_element_t *c, const prime_field_element_t *a);

// Variable-time counterparts
// Each function below has the same inputs and outputs as the constant-time function with the same name
// (without the suffix), and is written in the natural way. They are here to be compared, not to be used.

uint8_t prime_field_is_less_than_not_constant_time(const prime_field_element_t *a, const prime_field_element_t *b);
uint8_t prime_field_conditional_copy_not_constant_time(prime_field_element_t *b, const prime_field_element_t *a, uint32_t bit);
uint8_t prime_field_conditional_swap_not_constant_time(prime_field_element_t *a, prime_field_element_t *b, uint32_t bit);
uint8_t prime_field_is_zero_not_constant_time(const prime_field_element_t *a);
uint8_t prime_field_are_equal_not_constant_time(const prime_field_element_t *a, const prime_field_element_t *b);
uint8_t prime_field_p256_add_not_constant_time(prime_field_element_t *c, const prime_field_element_t *a, const prime_field_element_t *b);
uint8_t prime_field_p256_sub_not_constant_time(prime_field_element_t *c, const prime_field_element_t *a, const prime_field_element_t *b);
uint8_t prime_field_p256_montgomery_mul_not_constant_time(prime_field_element_t *c, const prime_field_element_t *a, const prime_field_element_t *b);
uint8_t prime_field_p256_mul_not_constant_time(prime_field_element_t *c, const prime_field_element_t *a, const prime_field_element_t *b);
uint8_t prime_field_25519_add_not_constant_time(prime_field_element_t *c, const prime_field_element_t *a, const prime_field_element_t *b);
uint8_t prime_field_25519_sub_not_constant_time(prime_field_element_t *c, const prime_field_element_t *a, const prime_field_element_t *b);
uint8_t prime_field_25519_mul_not_constant_time(prime_field_element_t *c, const prime_field_element_t *a, const prime_field_element_t *b);
uint8_t prime_field_25519_reduce_not_constant_time(prime_field_element_t *c, const prime_field_element_t *a);
uint8_t prime_field_25519_pow_not_constant_time(prime_field_element_t *c, const prime_field_element_t *a, const prime_field_element_t *exponent);
uint8_t prime_field_x25519_not_constant_time(uint8_t output[PRIME_FIELD_ELEMENT_BYTE_SIZE],
                                             const uint8_t scalar[PRIME_FIELD_ELEMENT_BYTE_SIZE],
                                             const uint8_t u_coordinate[PRIME_FIELD_ELEMENT_BYTE_SIZE]);

uint8_t prime_field_gcd_not_constant_time(prime_field_element_t *c, const prime_field_element_t *a, const prime_field_element_t *b);
uint8_t prime_field_divsteps_inv_not_constant_time(prime_field_element_t *c, const prime_field_element_t *a, const prime_field_element_t *m);
uint8_t prime_field_jump_divsteps_inv_not_constant_time(prime_field_element_t *c, const prime_field_element_t *a, const prime_field_element_t *m);
uint8_t prime_field_p256_divsteps_inv_not_constant_time(prime_field_element_t *c, const prime_field_element_t *a);
uint8_t prime_field_25519_divsteps_inv_not_constant_time(prime_field_element_t *c, const prime_field_element_t *a);

// number of data-dependent operations of the last call to one of the variable-time functions (for the examples):
// final subtractions of the Montgomery multiplication, subtractions of the reduction, multiplications of the exponentiation,
// division steps of the gcd and of the inversion
uint16_t prime_field_not_constant_time_operation_count(void);

#endif //CT_ALGO_PRIME_FIELD_H
