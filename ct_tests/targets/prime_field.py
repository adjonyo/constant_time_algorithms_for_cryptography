from spec import target

H = ['ctw_prime_field.h']
C = 'uint32_t c[8] = {0}'
A = 'uint32_t a[8] = {0}'
B = 'uint32_t b[8] = {0}'
BRANCH = ['control-flow']
DEPTH = 'Binsec: the exploration is cut at the maximal depth of the toolchain (1000000 instructions) before the end (unknown).'


def t(name, expect, args, decl, secret, **kw):
    return target(name, expect, 'ctw_%s(%s);' % (name, args), decl, secret, includes=H, **kw)


def pair(name, args, decl, secret, reason, classes=BRANCH, **kw):
    return [t(name, 'ct', args, decl, secret, **kw),
            t(name + '_not_constant_time', 'leak', args, decl, secret, classes=classes, reason=reason, **kw)]


TARGETS = (
    # naturally constant time
    [t('prime_field_add_words', 'ct', 'c, a, b', [C, A, B], ['a', 'b'], ret='uint32_t'),
     t('prime_field_sub_words', 'ct', 'c, a, b', [C, A, B], ['a', 'b'], ret='uint32_t'),
     t('prime_field_from_bytes', 'ct', 'a, bytes', [A, 'uint8_t bytes[32] = {0}'], ['bytes']),
     t('prime_field_to_bytes', 'ct', 'bytes, a', ['uint8_t bytes[32] = {0}', A], ['a'])]
    + pair('prime_field_conditional_copy', 'a, b, bit', [A, B, 'uint32_t bit'], ['a', 'b', 'bit'], 'branch on the secret bit')
    + pair('prime_field_conditional_swap', 'a, b, bit', [A, B, 'uint32_t bit'], ['a', 'b', 'bit'], 'branch on the secret bit')
    + pair('prime_field_is_zero', 'a', [A], ['a'], 'early exit at the first nonzero word')
    + pair('prime_field_are_equal', 'a, b', [A, B], ['a', 'b'], 'early exit at the first difference')
    + [t('prime_field_is_less_than_not_constant_time', 'leak', 'a, b', [A, B], ['a', 'b'], classes=BRANCH,
         reason='comparison from the most significant word, with early exit')]
    # generic prime
    + pair('prime_field_p256_add', 'c, a, b', [C, A, B], ['a', 'b'], 'the subtraction of p is executed only if needed')
    + pair('prime_field_p256_sub', 'c, a, b', [C, A, B], ['a', 'b'], 'the addition of p is executed only if needed')
    + pair('prime_field_p256_montgomery_mul', 'c, a, b', [C, A, B], ['a', 'b'], 'the final subtraction is executed only if needed')
    + pair('prime_field_p256_mul', 'c, a, b', [C, A, B], ['a', 'b'], 'variable-time Montgomery multiplication')
    + [t('prime_field_p256_to_montgomery', 'ct', 'c, a', [C, A], ['a']),
       t('prime_field_p256_from_montgomery', 'ct', 'c, a', [C, A], ['a']),
       t('prime_field_p256_inv', 'ct', 'c, a', [C, A], ['a'],
         note='The exponent p - 2 is public: the branches on its bits are not secret-dependent.')]
    # special prime
    + pair('prime_field_25519_add', 'c, a, b', [C, A, B], ['a', 'b'], 'the carry is folded while there is one')
    + pair('prime_field_25519_sub', 'c, a, b', [C, A, B], ['a', 'b'], 'the borrow is folded while there is one')
    + pair('prime_field_25519_mul', 'c, a, b', [C, A, B], ['a', 'b'], 'the carry is folded while there is one')
    + pair('prime_field_25519_reduce', 'c, a', [C, A], ['a'], 'p is subtracted while the value is not smaller than p')
    + [t('prime_field_25519_inv', 'ct', 'c, a', [C, A], ['a'],
         note='The exponent p - 2 is public: the branches on its bits are not secret-dependent.')]
    + pair('prime_field_25519_pow', 'c, a, b', [C, A, B], ['a', 'b'], 'branch on each bit of the secret exponent')
    # division steps (Bernstein-Yang): gcd and modular inversion, the modulus is public
    + pair('prime_field_gcd', 'c, a, b', [C, A, B], ['a', 'b'], 'the division steps stop when g = 0, and each step branches on delta and on the parity of g')
    + pair('prime_field_divsteps_inv', 'c, a', [C, A], ['a'], 'the division steps stop when g = 0, and each step branches on delta and on the parity of g')
    + pair('prime_field_jump_divsteps_inv', 'c, a', [C, A], ['a'], 'the division steps stop when g = 0, and each step branches on delta and on the parity of g')
    + pair('prime_field_p256_divsteps_inv', 'c, a', [C, A], ['a'], 'the division steps stop when g = 0, and each step branches on delta and on the parity of g')
    + pair('prime_field_25519_divsteps_inv', 'c, a', [C, A], ['a'], 'the division steps stop when g = 0, and each step branches on delta and on the parity of g')
    # scalar multiplication: the scalar is secret, the point is public
    + [target('prime_field_x25519', 'ct', 'prime_field_x25519(output, scalar, point);',
              ['uint8_t output[32] = {0}', 'uint8_t scalar[32] = {0}', 'uint8_t point[32] = {9}'], ['scalar'],
              includes=['src/prime_field/prime_field.h'], tools=('timecop',), note=DEPTH),
       target('prime_field_x25519_not_constant_time', 'leak', 'prime_field_x25519_not_constant_time(output, scalar, point);',
              ['uint8_t output[32] = {0}', 'uint8_t scalar[32] = {0}', 'uint8_t point[32] = {9}'], ['scalar'],
              includes=['src/prime_field/prime_field.h'], classes=BRANCH,
              reason='the swap is a branch on a bit of the scalar; variable-time field operations')]
    # conditional move and swap with arithmetic blinding
    + [t('prime_field_conditional_copy_blinded', 'ct', 'a, b, bit', [A, B, 'uint32_t bit'], ['a', 'b', 'bit'], note='Hardened against power analysis (Santos and Scott, ePrint 2025/935): Timecop and Binsec test the timing only.'),
       t('prime_field_conditional_swap_blinded', 'ct', 'a, b, bit', [A, B, 'uint32_t bit'], ['a', 'b', 'bit'], note='Hardened against power analysis (Santos and Scott, ePrint 2025/935): Timecop and Binsec test the timing only.'),
       target('prime_field_x25519_blinded', 'ct', 'prime_field_x25519_blinded(output, scalar, point);',
              ['uint8_t output[32] = {0}', 'uint8_t scalar[32] = {0}', 'uint8_t point[32] = {9}'], ['scalar'],
              includes=['src/prime_field/prime_field.h'], tools=('timecop',), note=DEPTH)]
)

NOT_TESTED = {
    'prime_field_not_constant_time_operation_count': 'instrumentation of the tests: counter of the operations done by the variable-time functions, no input',
    'prime_field_print_element': 'printing',
}
