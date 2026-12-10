from spec import target

HW = ['ctw_binary_vector_space.h']
HL = ['src/binary_vector_space/binary_vector_space.h']
MAT = 'uint16_t matrix[12] = {0}'
M8 = ['uint8_t matrix8[6] = {0}', 'uint8_t number_of_rows = 6']
ELIM = 'textbook Gaussian elimination: pivot search with early exit, conditional swaps and row additions'
BOTH = ['control-flow']


def w(name, expect, args, decl, secret, **kw):
    kw.setdefault('ret', 'int16_t')
    return target(name, expect, 'ctw_%s(%s);' % (name, args), decl, secret, includes=HW, **kw)


def d(name, expect, args, decl, secret, **kw):
    kw.setdefault('ret', 'int16_t')
    return target(name, expect, '%s(%s);' % (name, args), decl, secret, includes=HL, **kw)


SUP = ['uint32_t support[8] = {0}', 'uint16_t weight = 8', 'uint32_t length = 64', 'uint32_t random_words[8] = {0}']
VEC = ['uint8_t vector[8] = {0}', 'uint32_t random_words[8] = {0}']

TARGETS = [
    # Gaussian elimination on a matrix with 6 rows and 23 columns
    w('binary_vector_space_to_row_echelon_form', 'ct', 'matrix', [MAT], ['matrix']),
    w('binary_vector_space_to_row_echelon_form_not_constant_time', 'leak', 'matrix', [MAT], ['matrix'], classes=BOTH, reason=ELIM),
    w('binary_vector_space_to_reduced_row_echelon_form', 'ct', 'matrix', [MAT], ['matrix']),
    w('binary_vector_space_to_reduced_row_echelon_form_not_constant_time', 'leak', 'matrix', [MAT], ['matrix'], classes=BOTH, reason=ELIM),
    w('binary_vector_space_to_systematic_form', 'ct', 'matrix', [MAT], ['matrix']),
    w('binary_vector_space_to_systematic_form_not_constant_time', 'leak', 'matrix', [MAT], ['matrix'], classes=BOTH, reason=ELIM),
    w('binary_vector_space_rank', 'ct', 'matrix', [MAT], ['matrix']),
    w('binary_vector_space_rank_not_constant_time', 'leak', 'matrix', [MAT], ['matrix'], classes=BOTH, reason=ELIM),
    # the same, on matrices with 6 rows and 8 columns
    d('binary_vector_space_to_row_echelon_form_uint8_t', 'ct', 'matrix8, number_of_rows', M8, ['matrix8']),
    d('binary_vector_space_to_reduced_row_echelon_form_uint8_t', 'ct', 'matrix8, number_of_rows', M8, ['matrix8']),
    d('binary_vector_space_to_systematic_form_uint8_t', 'ct', 'matrix8, number_of_rows', M8, ['matrix8']),
    # checks of the form of a matrix: they exist only in a variable-time version
    w('binary_vector_space_has_row_echelon_form_not_constant_time', 'leak', 'matrix', [MAT], ['matrix'], classes=BOTH, reason='branches on the entries'),
    w('binary_vector_space_has_reduced_row_echelon_form_not_constant_time', 'leak', 'matrix', [MAT], ['matrix'], classes=BOTH, reason='branches on the entries'),
    w('binary_vector_space_is_systematic_not_constant_time', 'leak', 'matrix', [MAT], ['matrix'], classes=BOTH, reason='branches on the entries'),
    # product of two matrices
    w('binary_vector_space_matrix_mul', 'ct', 'matrix, a, b', [MAT, 'uint16_t a[12] = {0}', 'uint16_t b[12] = {0}'], ['a', 'b']),
    w('binary_vector_space_matrix_mul_not_constant_time', 'leak', 'matrix, a, b', [MAT, 'uint16_t a[12] = {0}', 'uint16_t b[12] = {0}'],
      ['a', 'b'], classes=BOTH, reason='a row is added only where the entry is 1'),
    # Zassenhaus
    w('binary_vector_space_zassenhaus', 'ct', 'u, w', ['uint16_t u[3] = {0}', 'uint16_t w[3] = {0}'], ['u', 'w']),
    w('binary_vector_space_zassenhaus_not_constant_time', 'leak', 'u, w', ['uint16_t u[3] = {0}', 'uint16_t w[3] = {0}'], ['u', 'w'],
      classes=BOTH, reason='variable-time elimination; loops bounded by the secret dimensions'),
    # vectors of given weight: the random words are secret
    d('binary_vector_space_fixed_weight_support', 'ct', 'support, weight, length, random_words', SUP, ['random_words']),
    d('binary_vector_space_fixed_weight_support_not_constant_time', 'leak', 'support, weight, length, random_words', SUP,
      ['random_words'], classes=BOTH, reason='the search of a repeated position stops at the first match'),
    w('binary_vector_space_fixed_weight_support_by_rejection_not_constant_time', 'leak', 'rejection_words',
      ['uint32_t rejection_words[32] = {0}'], ['rejection_words'], classes=['control-flow', 'variable-latency'],
      binsec_classes=['control-flow'],
      reason='rejection of the repeated positions: the number of random words consumed depends on them; remainder computed with a division'),
    w('binary_vector_space_support_to_vector', 'ct', 'vector, random_words', VEC, ['random_words']),
    w('binary_vector_space_support_to_vector_not_constant_time', 'leak', 'vector, random_words', VEC, ['random_words'],
      classes=['memory-access'], reason='the secret positions are used as memory addresses'),
    d('binary_vector_space_hamming_weight', 'ct', 'vector, length', ['uint8_t vector[8] = {0}', 'uint32_t length = 64'], ['vector'], ret='uint32_t'),
    d('binary_vector_space_hamming_weight_not_constant_time', 'leak', 'vector, length', ['uint8_t vector[8] = {0}', 'uint32_t length = 64'],
      ['vector'], ret='uint32_t', classes=BOTH, reason='loop which clears the lowest set bit: its length is the weight'),
]

NOT_TESTED = {
    'binary_vector_space_to_reduced_row_echelon_form_uint8_t_not_constant_time': 'declared in the header, but its definition is commented out in the source',
    'binary_vector_space_random_matrix_of_rank_not_secure': 'uses the non-cryptographic generator of the C library; its two building '
                                                            'blocks, the rank and the product, are tested',
    'binary_vector_space_print_binary_matrix': 'printing',
    'binary_vector_space_print_binary_matrix_uint8_t': 'printing',
    'binary_vector_space_has_row_echelon_form_not_constant_time_uint8_t': 'same as the version for 23 columns, which is tested',
    'binary_vector_space_has_reduced_row_echelon_form_not_constant_time_uint8_t': 'same as the version for 23 columns, which is tested',
    'binary_vector_space_is_systematic_not_constant_time_uint8_t': 'same as the version for 23 columns, which is tested',
}
