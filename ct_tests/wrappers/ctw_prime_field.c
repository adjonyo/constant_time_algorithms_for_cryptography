#include "ctw_prime_field.h"
#include "src/prime_field/prime_field.h"

#define E(x) ((prime_field_element_t *) (x))
// the functions modulo the prime of P-256 take their inputs in [0, p): the most significant bit is cleared
// (the mask is public), so that the input is smaller than 2^255 < p
#define BELOW_P(x) ((x)[7] &= 0x7fffffffu)

#define P256_BINARY(f) CTW_PF_BINARY(f) { BELOW_P(a); BELOW_P(b); return f(E(c), E(a), E(b)); }
#define P256_UNARY(f) CTW_PF_UNARY(f) { BELOW_P(a); return f(E(c), E(a)); }
#define ANY_BINARY(f) CTW_PF_BINARY(f) { return f(E(c), E(a), E(b)); }
#define ANY_UNARY(f) CTW_PF_UNARY(f) { return f(E(c), E(a)); }
#define ANY_TEST1(f) CTW_PF_TEST1(f) { return f(E(a)); }
#define ANY_TEST2(f) CTW_PF_TEST2(f) { return f(E(a), E(b)); }
#define ANY_COND(f) CTW_PF_COND(f) { return f(E(a), E(b), bit); }

uint32_t ctw_prime_field_add_words(uint32_t c[8], uint32_t a[8], uint32_t b[8]) { return prime_field_add_words(E(c), E(a), E(b)); }
uint32_t ctw_prime_field_sub_words(uint32_t c[8], uint32_t a[8], uint32_t b[8]) { return prime_field_sub_words(E(c), E(a), E(b)); }
ANY_COND(prime_field_conditional_copy)
ANY_COND(prime_field_conditional_copy_not_constant_time)
ANY_COND(prime_field_conditional_swap)
ANY_COND(prime_field_conditional_swap_not_constant_time)
ANY_TEST1(prime_field_is_zero)
ANY_TEST1(prime_field_is_zero_not_constant_time)
ANY_TEST2(prime_field_are_equal)
ANY_TEST2(prime_field_are_equal_not_constant_time)
ANY_TEST2(prime_field_is_less_than_not_constant_time)
uint8_t ctw_prime_field_from_bytes(uint32_t a[8], uint8_t bytes[32]) { return prime_field_from_bytes(E(a), bytes); }
uint8_t ctw_prime_field_to_bytes(uint8_t bytes[32], uint32_t a[8]) { return prime_field_to_bytes(bytes, E(a)); }
P256_BINARY(prime_field_p256_add)
P256_BINARY(prime_field_p256_add_not_constant_time)
P256_BINARY(prime_field_p256_sub)
P256_BINARY(prime_field_p256_sub_not_constant_time)
P256_BINARY(prime_field_p256_montgomery_mul)
P256_BINARY(prime_field_p256_montgomery_mul_not_constant_time)
P256_BINARY(prime_field_p256_mul)
P256_BINARY(prime_field_p256_mul_not_constant_time)
P256_UNARY(prime_field_p256_to_montgomery)
P256_UNARY(prime_field_p256_from_montgomery)
P256_UNARY(prime_field_p256_inv)
ANY_BINARY(prime_field_25519_add)
ANY_BINARY(prime_field_25519_add_not_constant_time)
ANY_BINARY(prime_field_25519_sub)
ANY_BINARY(prime_field_25519_sub_not_constant_time)
ANY_BINARY(prime_field_25519_mul)
ANY_BINARY(prime_field_25519_mul_not_constant_time)
ANY_UNARY(prime_field_25519_reduce)
ANY_UNARY(prime_field_25519_reduce_not_constant_time)
ANY_UNARY(prime_field_25519_inv)
ANY_BINARY(prime_field_25519_pow)
ANY_BINARY(prime_field_25519_pow_not_constant_time)

// division steps (Bernstein-Yang): the modulus is public (the prime of P-256), a is odd for the gcd
static const prime_field_element_t ctw_p256_modulus = {
        {0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000001u, 0xFFFFFFFFu}
};
#define GCD(f) CTW_PF_BINARY(f) { a[0] |= 0x1u; return f(E(c), E(a), E(b)); }
#define MODULAR_INV(f) CTW_PF_UNARY(f) { BELOW_P(a); return f(E(c), E(a), &ctw_p256_modulus); }
GCD(prime_field_gcd)
GCD(prime_field_gcd_not_constant_time)
MODULAR_INV(prime_field_divsteps_inv)
MODULAR_INV(prime_field_divsteps_inv_not_constant_time)
MODULAR_INV(prime_field_jump_divsteps_inv)
MODULAR_INV(prime_field_jump_divsteps_inv_not_constant_time)
P256_UNARY(prime_field_p256_divsteps_inv)
P256_UNARY(prime_field_p256_divsteps_inv_not_constant_time)
ANY_UNARY(prime_field_25519_divsteps_inv)
ANY_UNARY(prime_field_25519_divsteps_inv_not_constant_time)

// blinded conditional move and swap (Santos-Scott)
ANY_COND(prime_field_conditional_copy_blinded)
ANY_COND(prime_field_conditional_swap_blinded)
