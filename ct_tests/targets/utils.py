from spec import target

H = ['src/utils/utils.h']
N = {'LEN': '32'}
BUF = ['uint8_t a[LEN] = {0}', 'uint8_t b[LEN] = {0}', 'uint16_t len = LEN']
W32 = ['uint32_t a', 'uint32_t b']
OPERATOR = 'comparison operator of the language: not guaranteed to be compiled without a branch'

TARGETS = [
    # byte array comparison
    target('constant_time_memcmp', 'ct', 'constant_time_memcmp(a, b, len);', BUF, ['a', 'b'], ret='int8_t', includes=H, macros=N),
    target('utils_memcmp_not_constant_time', 'leak', 'utils_memcmp_not_constant_time(a, b, len);', BUF, ['a', 'b'],
           ret='int8_t', includes=H, macros=N, classes=['control-flow'], reason='early exit at the first difference'),
    # mask and selection
    target('utils_value_barrier_uint32_t', 'ct', 'utils_value_barrier_uint32_t(a);', ['uint32_t a'], ['a'], ret='uint32_t', includes=H),
    target('utils_mask_uint32_t', 'ct', 'utils_mask_uint32_t(a);', ['uint32_t a'], ['a'], ret='uint32_t', includes=H),
    target('utils_mask_uint32_t_not_constant_time', 'no-leak-in-this-build', 'utils_mask_uint32_t_not_constant_time(a);', ['uint32_t a'], ['a'],
           ret='uint32_t', includes=H, classes=['control-flow'], reason='conditional expression on the secret'),
    target('utils_select_uint32_t', 'ct', 'utils_select_uint32_t(a, b, bit);', W32 + ['uint32_t bit'], ['a', 'b', 'bit'], ret='uint32_t', includes=H),
    target('utils_select_uint32_t_not_constant_time', 'no-leak-in-this-build', 'utils_select_uint32_t_not_constant_time(a, b, bit);', W32 + ['uint32_t bit'],
           ['a', 'b', 'bit'], ret='uint32_t', includes=H, classes=['control-flow'], reason='branch on the secret bit'),
    # comparisons
    target('utils_is_zero_uint16_t', 'ct', 'utils_is_zero_uint16_t(a);', ['uint16_t a'], ['a'], ret='int8_t', includes=H),
    target('utils_is_zero_uint16_t_not_constant_time', 'no-leak-in-this-build', 'utils_is_zero_uint16_t_not_constant_time(a);', ['uint16_t a'], ['a'],
           ret='int8_t', includes=H, classes=['control-flow'], reason=OPERATOR),
    target('utils_is_zero_uint32_t', 'ct', 'utils_is_zero_uint32_t(a);', ['uint32_t a'], ['a'], ret='int8_t', includes=H),
    target('utils_is_zero_uint32_t_not_constant_time', 'no-leak-in-this-build', 'utils_is_zero_uint32_t_not_constant_time(a);', ['uint32_t a'], ['a'],
           ret='int8_t', includes=H, classes=['control-flow'], reason=OPERATOR),
    target('utils_are_equal_uint32_t', 'ct', 'utils_are_equal_uint32_t(a, b);', W32, ['a', 'b'], ret='int8_t', includes=H),
    target('utils_are_equal_uint32_t_not_constant_time', 'no-leak-in-this-build', 'utils_are_equal_uint32_t_not_constant_time(a, b);', W32, ['a', 'b'],
           ret='int8_t', includes=H, classes=['control-flow'], reason=OPERATOR),
    target('utils_is_less_than_uint32_t', 'ct', 'utils_is_less_than_uint32_t(a, b);', W32, ['a', 'b'], ret='int8_t', includes=H),
    target('utils_is_less_than_uint32_t_not_constant_time', 'no-leak-in-this-build', 'utils_is_less_than_uint32_t_not_constant_time(a, b);', W32, ['a', 'b'],
           ret='int8_t', includes=H, classes=['control-flow'], reason=OPERATOR),
    target('utils_is_greater_than_uint8_t', 'ct', 'utils_is_greater_than_uint8_t(a, b);', ['uint8_t a', 'uint8_t b'], ['a', 'b'], ret='int8_t', includes=H),
    target('utils_is_greater_than_uint8_t_not_constant_time', 'no-leak-in-this-build', 'utils_is_greater_than_uint8_t_not_constant_time(a, b);',
           ['uint8_t a', 'uint8_t b'], ['a', 'b'], ret='int8_t', includes=H, classes=['control-flow'], reason=OPERATOR),
    target('utils_is_greater_than_uint16_t', 'ct', 'utils_is_greater_than_uint16_t(a, b);', ['uint16_t a', 'uint16_t b'], ['a', 'b'], ret='int8_t', includes=H),
    target('utils_is_greater_than_uint16_t_not_constant_time', 'no-leak-in-this-build', 'utils_is_greater_than_uint16_t_not_constant_time(a, b);',
           ['uint16_t a', 'uint16_t b'], ['a', 'b'], ret='int8_t', includes=H, classes=['control-flow'], reason=OPERATOR),
    # conditional assignment, copy and swap (the position j of the tested bit is public)
    target('utils_constant_time_conditional_assignment', 'ct', 'utils_constant_time_conditional_assignment(a, b, c, j);',
           ['uint8_t a', 'uint8_t b', 'uint8_t c', 'uint8_t j = 3'], ['a', 'b', 'c'], ret='int8_t', includes=H),
    target('utils_conditional_assignment', 'no-leak-in-this-build', 'utils_conditional_assignment(a, b, c, j);',
           ['uint8_t a', 'uint8_t b', 'uint8_t c', 'uint8_t j = 3'], ['a', 'b', 'c'], ret='int8_t', includes=H,
           classes=['control-flow'], reason='branch on a bit of the secret'),
    target('utils_conditional_copy', 'ct', 'utils_conditional_copy(a, b, len, bit);', BUF + ['uint8_t bit'], ['a', 'b', 'bit'], ret='void', includes=H, macros=N),
    target('utils_conditional_copy_not_constant_time', 'leak', 'utils_conditional_copy_not_constant_time(a, b, len, bit);', BUF + ['uint8_t bit'],
           ['a', 'b', 'bit'], ret='void', includes=H, macros=N, classes=['control-flow'], reason='branch on the secret bit'),
    target('utils_conditional_swap', 'ct', 'utils_conditional_swap(a, b, len, bit);', BUF + ['uint8_t bit'], ['a', 'b', 'bit'], ret='void', includes=H, macros=N),
    target('utils_conditional_swap_not_constant_time', 'leak', 'utils_conditional_swap_not_constant_time(a, b, len, bit);', BUF + ['uint8_t bit'],
           ['a', 'b', 'bit'], ret='void', includes=H, macros=N, classes=['control-flow'], reason='branch on the secret bit'),
    # lookup: the table is public, the index (8 bits, always in range) is secret
    target('utils_lookup_uint8_t', 'ct', 'utils_lookup_uint8_t(table, table_len, idx);', ['uint8_t table[256] = {0}', 'uint16_t table_len = 256', 'uint8_t idx'],
           ['idx'], random=['table', 'idx'], ret='uint8_t', includes=H),
    target('utils_lookup_uint8_t_not_constant_time', 'leak', 'utils_lookup_uint8_t_not_constant_time(table, table_len, idx);',
           ['uint8_t table[256] = {0}', 'uint16_t table_len = 256', 'uint8_t idx'], ['idx'], random=['table', 'idx'], ret='uint8_t', includes=H,
           classes=['memory-access'], reason='secret index used as an address'),
    # cleaning: the counterpart is not a timing issue (the compiler may remove it), both are constant time
    target('utils_secure_zero', 'ct', 'utils_secure_zero(a, len);', BUF[:1] + BUF[2:], ['a'], ret='void', includes=H, macros=N),
    target('utils_zero_not_secure', 'ct', 'utils_zero_not_secure(a, len);', BUF[:1] + BUF[2:], ['a'], ret='void', includes=H, macros=N,
           note='The weakness of this function is not its execution time: the compiler may remove it. Both tools are expected to report it as secure.'),
]

NOT_TESTED = {
    'utils_memcmp_not_constant_time_bytes_read': 'instrumentation of the tests: number of bytes read by the last call of utils_memcmp_not_constant_time, no input',
}
