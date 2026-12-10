#include "ctw_binary_field.h"
#include "src/binary_field/binary_field.h"

#define E(x) ((binary_field_element_t *) (x))
#define D(x) ((binary_field_double_element_t *) (x))
// an element of the field has 23 bits: the 9 upper bits of the second word are cleared (the mask is public)
#define REDUCE(x) ((x)[1] &= BINARY_FIELD_MASK_MOST_SIGNIFICANT_WORD)
// a product of two elements has degree at most 44: the upper bits are cleared
#define REDUCE_DOUBLE(x) do { (x)[2] &= 0x1FFFu; (x)[3] = 0; } while (0)

#define DEF_TEST1(f) CTW_BF_TEST1(f) { REDUCE(a); return f(E(a)); }
#define DEF_TEST2(f) CTW_BF_TEST2(f) { REDUCE(a); REDUCE(b); return f(E(a), E(b)); }
#define DEF_UNARY(f) CTW_BF_UNARY(f) { REDUCE(a); return f(E(c), E(a)); }
#define DEF_BINARY(f) CTW_BF_BINARY(f) { REDUCE(a); REDUCE(b); return f(E(c), E(a), E(b)); }
#define DEF_WIDE(f) CTW_BF_WIDE(f) { REDUCE(a); REDUCE(b); return f(D(c), E(a), E(b)); }
#define DEF_WIDE1(f) CTW_BF_WIDE1(f) { REDUCE(a); return f(D(c), E(a)); }
#define DEF_NARROW(f) CTW_BF_NARROW(f) { REDUCE_DOUBLE(a); return f(E(c), D(a)); }
#define DEF_BIT(f) CTW_BF_BIT(f) { REDUCE(a); return f(E(c), E(a), bit_position); }
#define DEF_COND(f) CTW_BF_COND(f) { REDUCE(a); REDUCE(b); REDUCE(c); return f(E(c), E(a), E(b), bit_position); }
#define DEF_POW(f) CTW_BF_POW(f) { REDUCE(a); return f(E(c), E(a), d); }

DEF_TEST1(binary_field_is_zero)
DEF_TEST1(binary_field_is_zero_not_constant_time)
DEF_TEST2(binary_field_are_equal)
DEF_TEST2(binary_field_are_equal_not_constant_time)
DEF_BINARY(binary_field_and)
DEF_BINARY(binary_field_add)
DEF_BIT(binary_field_compute_mask)
DEF_BIT(binary_field_compute_mask_inverse)
DEF_COND(binary_field_conditional_assignment)
DEF_COND(binary_field_conditional_assignment_not_constant_time)
DEF_WIDE(binary_field_carryless_multiplication_schoolbook)
DEF_WIDE(binary_field_carryless_multiplication_schoolbook_not_constant_time)
DEF_WIDE(binary_field_carryless_multiplication_karatsuba)
DEF_NARROW(binary_field_red)
DEF_NARROW(binary_field_red_not_constant_time)
DEF_BINARY(binary_field_mul)
DEF_BINARY(binary_field_mul_not_constant_time)
DEF_WIDE1(binary_field_carryless_squaring)
DEF_WIDE1(binary_field_carryless_squaring_not_constant_time)
DEF_UNARY(binary_field_sqr)
DEF_UNARY(binary_field_sqr_not_constant_time)
DEF_UNARY(binary_field_mul_generator)
DEF_POW(binary_field_square_multiply)
DEF_POW(binary_field_square_multiply_not_constant_time)
DEF_UNARY(binary_field_ac_inv)
DEF_UNARY(binary_field_exponentiation_inv)
DEF_UNARY(binary_field_exponentiation_inv_not_constant_time)
DEF_UNARY(binary_field_gcd_inv)
DEF_UNARY(binary_field_gcd_inv_not_constant_time)

uint8_t ctw_binary_field_deg(uint16_t a[2]) {
    uint8_t deg;
    REDUCE(a);
    binary_field_deg(&deg, E(a));
    return deg;
}

uint8_t ctw_binary_field_deg_not_constant_time(uint16_t a[2]) {
    uint8_t deg;
    REDUCE(a);
    binary_field_deg_not_constant_time(&deg, E(a));
    return deg;
}

uint8_t ctw_binary_field_ith_coefficient(uint16_t a[2], uint8_t bit_position) {
    REDUCE(a);
    return binary_field_ith_coefficient(E(a), bit_position);
}

uint8_t ctw_binary_field_set_mask(uint16_t c[2], uint8_t bit) {
    return binary_field_set_mask(E(c), (uint8_t) (bit & 0x1u));
}
