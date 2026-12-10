from spec import target

HW = ['ctw_polynomial_ring.h']
HL = ['src/polynomial_ring/polynomial_ring.h']
C = 'int16_t c[256] = {0}'
A = 'int16_t a[256] = {0}'
B = 'int16_t b[256] = {0}'
DIV = "the operator % on a secret value"
DEPTH = 'Binsec: the exploration is cut at the maximal depth of the toolchain (1000000 instructions) before the end (unknown).'


def w(name, expect, args, decl, secret, **kw):
    return target(name, expect, 'ctw_%s(%s);' % (name, args), decl, secret, includes=HW, **kw)


def d(name, expect, args, decl, secret, **kw):
    return target(name, expect, '%s(%s);' % (name, args), decl, secret, includes=HL, **kw)


TARGETS = [
    # reductions of a coefficient
    d('polynomial_ring_montgomery_reduce', 'ct', 'x', ['int32_t x'], ['x'], ret='int16_t'),
    d('polynomial_ring_montgomery_reduce_not_constant_time', 'no-leak-in-this-build', 'x', ['int32_t x'], ['x'], ret='int16_t', classes=['variable-latency'], reason=DIV),
    d('polynomial_ring_barrett_reduce', 'ct', 'y', ['int16_t y'], ['y'], ret='int16_t'),
    d('polynomial_ring_barrett_reduce_not_constant_time', 'leak', 'y', ['int16_t y'], ['y'], ret='int16_t',
      classes=['control-flow'], reason=DIV + ', and branches on the remainder',
      note='In this build the operator % is compiled as a multiplication: the tools report the two branches on the remainder only.'),
    d('polynomial_ring_to_positive', 'ct', 'y', ['int16_t y'], ['y'], ret='int16_t'),
    d('polynomial_ring_to_positive_not_constant_time', 'no-leak-in-this-build', 'y', ['int16_t y'], ['y'], ret='int16_t', classes=['control-flow'],
      reason='branch on the sign of the secret coefficient'),
    d('polynomial_ring_coefficient_mul', 'ct', 'y, z', ['int16_t y', 'int16_t z'], ['y', 'z'], ret='int16_t'),
    d('polynomial_ring_coefficient_mul_not_constant_time', 'no-leak-in-this-build', 'y, z', ['int16_t y', 'int16_t z'], ['y', 'z'], ret='int16_t',
      classes=['variable-latency'], reason=DIV),
    # polynomials: naturally constant time
    w('polynomial_ring_add', 'ct', 'c, a, b', [C, A, B], ['a', 'b']),
    w('polynomial_ring_sub', 'ct', 'c, a, b', [C, A, B], ['a', 'b']),
    w('polynomial_ring_reduce', 'ct', 'a', [A], ['a']),
    w('polynomial_ring_to_canonical', 'ct', 'a', [A], ['a']),
    w('polynomial_ring_ntt', 'ct', 'a', [A], ['a']),
    w('polynomial_ring_inverse_ntt', 'ct', 'a', [A], ['a']),
    w('polynomial_ring_mul_ntt_domain', 'ct', 'c, a, b', [C, A, B], ['a', 'b']),
    w('polynomial_ring_mul', 'ct', 'c, a, b', [C, A, B], ['a', 'b']),
    # comparison and school book multiplication
    w('polynomial_ring_are_equal', 'ct', 'a, b', [A, B], ['a', 'b']),
    w('polynomial_ring_are_equal_not_constant_time', 'leak', 'a, b', [A, B], ['a', 'b'], classes=['control-flow'],
      reason='early exit at the first difference'),
    w('polynomial_ring_mul_schoolbook', 'ct', 'c, a, b', [C, A, B], ['a', 'b'], tools=('timecop',), note=DEPTH),
    w('polynomial_ring_mul_schoolbook_not_constant_time', 'leak', 'c, a, b', [C, A, B], ['a', 'b'], classes=['control-flow'],
      reason='the products by the zero coefficients are skipped; reductions with the operator %'),
    # binary cyclic ring
    w('polynomial_ring_cyclic_mul', 'ct', 'p, q', ['uint64_t p', 'uint64_t q'], ['p', 'q'], ret='uint64_t'),
    w('polynomial_ring_cyclic_mul_not_constant_time', 'no-leak-in-this-build', 'p, q', ['uint64_t p', 'uint64_t q'], ['p', 'q'], ret='uint64_t',
      classes=['control-flow'], reason='branch on each coefficient of an operand'),
    w('polynomial_ring_cyclic_mul_sparse_not_constant_time', 'no-leak-in-this-build', 'p, positions', ['uint64_t p', 'uint8_t positions[5] = {0}'],
      ['p', 'positions'], ret='uint64_t', classes=[], reason='the secret positions are used as amounts of a rotation',
      note='A rotation by a secret amount is a single instruction on this processor: neither tool is expected to report it. '
           'The leak exists on processors without a barrel shifter, and for polynomials of several words, where the positions become memory offsets.'),
]

NOT_TESTED = {'polynomial_ring_print_element': 'printing',
              'polynomial_ring_not_constant_time_operation_count': 'instrumentation of the tests: counter of the operations done by the variable-time functions, no input'}
