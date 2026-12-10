from spec import target

H = ['ctw_binary_field.h']
C = 'uint16_t c[2] = {0}'
A = 'uint16_t a[2] = {0}'
B = 'uint16_t b[2] = {0}'
C4 = 'uint16_t c[4] = {0}'
A4 = 'uint16_t a[4] = {0}'
POS = 'uint8_t bit_position = 9'      # position of a coefficient: public
BRANCH = ['control-flow']


def t(name, expect, args, decl, secret, **kw):
    return target(name, expect, 'ctw_%s(%s);' % (name, args), decl, secret, includes=H, **kw)


TARGETS = [
    # comparisons
    t('binary_field_is_zero', 'ct', 'a', [A], ['a']),
    t('binary_field_is_zero_not_constant_time', 'leak', 'a', [A], ['a'], classes=BRANCH, reason='early exit at the first nonzero word'),
    t('binary_field_are_equal', 'ct', 'a, b', [A, B], ['a', 'b']),
    t('binary_field_are_equal_not_constant_time', 'leak', 'a, b', [A, B], ['a', 'b'], classes=BRANCH,
      reason='the operator && does not evaluate its second operand'),
    # masks and conditional assignment
    t('binary_field_set_mask', 'ct', 'c, bit', [C, 'uint8_t bit'], ['bit']),
    t('binary_field_compute_mask', 'ct', 'c, a, bit_position', [C, A, POS], ['a']),
    t('binary_field_compute_mask_inverse', 'ct', 'c, a, bit_position', [C, A, POS], ['a']),
    t('binary_field_ith_coefficient', 'ct', 'a, bit_position', [A, POS], ['a']),
    t('binary_field_conditional_assignment', 'ct', 'c, a, b, bit_position', [C, A, B, POS], ['c', 'a', 'b']),
    t('binary_field_conditional_assignment_not_constant_time', 'leak', 'c, a, b, bit_position', [C, A, B, POS], ['c', 'a', 'b'],
      classes=BRANCH, reason='branch on a bit of the secret'),
    # naturally constant time
    t('binary_field_and', 'ct', 'c, a, b', [C, A, B], ['a', 'b']),
    t('binary_field_add', 'ct', 'c, a, b', [C, A, B], ['a', 'b']),
    # multiplication
    t('binary_field_carryless_multiplication_schoolbook', 'ct', 'c, a, b', [C4, A, B], ['a', 'b']),
    t('binary_field_carryless_multiplication_schoolbook_not_constant_time', 'no-leak-in-this-build', 'c, a, b', [C4, A, B], ['a', 'b'],
      classes=BRANCH, reason='branch on each bit of an operand: the optimising compiler replaces it with a conditional move'),
    t('binary_field_carryless_multiplication_karatsuba', 'ct', 'c, a, b', [C4, A, B], ['a', 'b']),
    t('binary_field_red', 'ct', 'c, a', [C, A4], ['a']),
    t('binary_field_red_not_constant_time', 'leak', 'c, a', [C, A4], ['a'], classes=BRANCH,
      reason='branch on each coefficient of degree 23 or more'),
    t('binary_field_mul', 'ct', 'c, a, b', [C, A, B], ['a', 'b']),
    t('binary_field_mul_not_constant_time', 'leak', 'c, a, b', [C, A, B], ['a', 'b'], classes=BRANCH,
      reason='variable-time multiplication and reduction'),
    t('binary_field_mul_generator', 'ct', 'c, a', [C, A], ['a']),
    # squaring
    t('binary_field_carryless_squaring', 'ct', 'c, a', [C4, A], ['a']),
    t('binary_field_carryless_squaring_not_constant_time', 'leak', 'c, a', [C4, A], ['a'], classes=['memory-access'],
      reason='table indexed by the bytes of the secret'),
    t('binary_field_sqr', 'ct', 'c, a', [C, A], ['a']),
    t('binary_field_sqr_not_constant_time', 'leak', 'c, a', [C, A], ['a'], classes=['memory-access'],
      binsec_classes=['memory-access', 'control-flow'],
      reason='table indexed by the bytes of the secret, variable-time reduction',
      note='Timecop reports the secret-indexed lookup only: Valgrind considers a value read from initialised memory as '
           'defined, even when the address was secret, so that the taint is lost after the lookup and the branches of '
           'the reduction which follows are not reported. Binsec reports both.'),
    # exponentiation and inversion
    t('binary_field_square_multiply', 'ct', 'c, a, d', [C, A, 'uint32_t d'], ['a', 'd']),
    t('binary_field_square_multiply_not_constant_time', 'leak', 'c, a, d', [C, A, 'uint32_t d'], ['a', 'd'], classes=BRANCH,
      reason='branch on each bit of the secret exponent'),
    t('binary_field_ac_inv', 'ct', 'c, a', [C, A], ['a']),
    t('binary_field_exponentiation_inv', 'ct', 'c, a', [C, A], ['a']),
    t('binary_field_exponentiation_inv_not_constant_time', 'ct', 'c, a', [C, A], ['a'],
      note='The exponent 2^23 - 2 of this exponentiation is a public constant: the branches on its bits do not depend '
           'on a secret, and both tools are expected to report the function as secure.'),
    t('binary_field_gcd_inv', 'ct', 'c, a', [C, A], ['a']),
    t('binary_field_gcd_inv_not_constant_time', 'leak', 'c, a', [C, A], ['a'], classes=BRANCH,
      reason='extended Euclidean algorithm: loop count, branches and shift amounts depend on the input'),
    t('binary_field_deg', 'ct', 'a', [A], ['a']),
    t('binary_field_deg_not_constant_time', 'leak', 'a', [A], ['a'], classes=BRANCH, reason='the scan stops at the first nonzero coefficient'),
]

NOT_TESTED = {
    'binary_field_not_constant_time_operation_count': 'instrumentation of the tests: counter of the operations done by the variable-time functions, no input',
    'binary_field_print_element': 'printing',
    'binary_field_print_element_binary': 'printing',
    'binary_field_print_double_element': 'printing',
    'binary_field_print_double_element_binary': 'printing',
    'binary_field_set_to_zero': 'no secret input',
    'binary_field_set_to_one': 'no secret input',
    'binary_field_set_to_all_ones': 'no secret input',
    'binary_field_set_word_to_all_ones': 'no secret input',
    'binary_field_copy': 'plain copy',
    'binary_field_set_to_primitive_element': 'no input',
    'binary_field_random_element_not_secure': 'not a cryptographic function',
    'binary_field_set_from_hex_string': 'parsing of public test data',
    'binary_field_double_set_from_hex_string': 'parsing of public test data',
    'binary_field_are_equal_double': 'used on public test data only',
}
