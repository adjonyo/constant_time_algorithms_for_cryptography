from spec import target

H = ['ctw_sqisign.h']
NCT = '_not_constant_time'
BRANCH = ['control-flow']

# declarations: an element of GF(p) is 11 words, of GF(p^2) 22 words, a point or a curve 44 words
FP = 'uint32_t %s[11] = {0}'
FP2 = 'uint32_t %s[22] = {0}'
PT = 'uint32_t %s[44] = {0}'
SCALAR = 'uint32_t %s[11] = {0}'
BIT = 'uint32_t sq_bit'

DEPTH = 'Binsec: the path is longer than the maximal depth of the configuration, 1 000 000 instructions (unknown). '
EXPONENT = ('Timecop only. ' + DEPTH + 'The function is dominated by the exponentiation a^((p - 3) / 4), 323 squarings and '
            '12 multiplications of GF(p), about 3400 instructions each. The exponent is a constant of the parameter set: '
            'the sequence of operations is fixed, and sqisign_fp_mul is verified by Binsec.')
EXP = dict(tools=('timecop',), note=EXPONENT)
SHORT = ('Same function and same wrapper as %s, with a scalar of %d bits instead of %d: the number of bits is a public '
         'parameter, and with this one the path fits in the maximal depth of Binsec.')
FULL = 'Timecop only, with the %d bits of the parameter set. ' + DEPTH + 'The same function is verified by Binsec on %s.'
PUBLIC_BASIS = 'The curve and the points are public (ctw_sqisign_data.h); the scalar is secret. '

TARGETS = []


def t(name, expect, args, decl, secret, **kw):
    TARGETS.append(target(name, expect, 'ctw_%s(%s);' % (name, args), decl, secret, includes=H, **kw))


def pair(name, args, decl, secret, reason, classes=BRANCH, ct_kw=None, nct_kw=None, **kw):
    t(name, 'ct', args, decl, secret, **dict(kw, **(ct_kw or {})))
    TARGETS.append(target(name + NCT, 'leak', 'ctw_%s%s(%s);' % (name, NCT, args), decl, secret, includes=H, classes=classes,
                          reason=reason, **dict(kw, **(nct_kw or {}))))


def sized_pair(name, size, args, decl, secret, reason, **kw):
    """the variant of the wrappers of `name` with a reduced public size: ctw_<name>_<size>[_not_constant_time]"""
    t(name + size, 'ct', args, decl, secret, **kw)
    TARGETS.append(target(name + size + NCT, 'leak', 'ctw_%s%s%s(%s);' % (name, size, NCT, args), decl, secret, includes=H,
                          classes=BRANCH, reason=reason, **kw))


C, A, B = FP % 'sq_c', FP % 'sq_a', FP % 'sq_b'
C2, A2, B2 = FP2 % 'sq_c', FP2 % 'sq_a', FP2 % 'sq_b'

# GF(p)
pair('sqisign_fp_add', 'sq_c, sq_a, sq_b', [C, A, B], ['sq_a', 'sq_b'], 'the subtraction of p is executed only if needed')
pair('sqisign_fp_sub', 'sq_c, sq_a, sq_b', [C, A, B], ['sq_a', 'sq_b'], 'the addition of p is executed only if needed')
pair('sqisign_fp_neg', 'sq_c, sq_a', [C, A], ['sq_a'], 'branch on a = 0, with an early exit of the test')
pair('sqisign_fp_mul', 'sq_c, sq_a, sq_b', [C, A, B], ['sq_a', 'sq_b'], 'the final subtraction is executed only if needed')
t('sqisign_fp_sqr', 'ct', 'sq_c, sq_a', [C, A], ['sq_a'])
t('sqisign_fp_to_montgomery', 'ct', 'sq_c, sq_a', [C, A], ['sq_a'])
t('sqisign_fp_from_montgomery', 'ct', 'sq_c, sq_a', [C, A], ['sq_a'])
t('sqisign_fp_set_small', 'ct', 'sq_c, sq_small', [C, 'uint32_t sq_small'], ['sq_small'])
t('sqisign_fp_encode', 'ct', 'sq_bytes, sq_a', ['uint8_t sq_bytes[41] = {0}', A], ['sq_a'])
t('sqisign_fp_decode', 'ct', 'sq_a, sq_bytes', [A, 'uint8_t sq_bytes[41] = {0}'], ['sq_bytes'],
  note='The bytes are secret, and so is the validity bit which is returned: the comparison with p is a subtraction, '
       'and the invalid value is cleared with a mask.')
pair('sqisign_fp_is_zero', 'sq_a', [A], ['sq_a'], 'early exit at the first nonzero word')
pair('sqisign_fp_are_equal', 'sq_a, sq_b', [A, B], ['sq_a', 'sq_b'], 'early exit at the first difference')
pair('sqisign_fp_conditional_copy', 'sq_a, sq_b, sq_bit', [A, B, BIT], ['sq_a', 'sq_b', 'sq_bit'], 'branch on the secret bit')
pair('sqisign_fp_conditional_swap', 'sq_a, sq_b, sq_bit', [A, B, BIT], ['sq_a', 'sq_b', 'sq_bit'], 'branch on the secret bit')
t('sqisign_fp_exp3div4', 'ct', 'sq_c, sq_a', [C, A], ['sq_a'], **EXP)
pair('sqisign_fp_inv', 'sq_c, sq_a', [C, A], ['sq_a'],
     'binary extended Euclidean algorithm: number of iterations and branches on the parities and on the comparisons',
     ct_kw=EXP)
pair('sqisign_fp_is_square', 'sq_a', [A], ['sq_a'],
     'binary algorithm for the Jacobi symbol: number of iterations and branches on the parities and on the comparisons',
     ct_kw=EXP)
t('sqisign_fp_sqrt', 'ct', 'sq_c, sq_a', [C, A], ['sq_a'], **EXP)

# GF(p^2)
for name in ('add', 'sub', 'mul'):
    t('sqisign_fp2_' + name, 'ct', 'sq_c, sq_a, sq_b', [C2, A2, B2], ['sq_a', 'sq_b'])
for name in ('neg', 'conjugate', 'sqr'):
    t('sqisign_fp2_' + name, 'ct', 'sq_c, sq_a', [C2, A2], ['sq_a'])
t('sqisign_fp2_inv', 'ct', 'sq_c, sq_a', [C2, A2], ['sq_a'], **EXP)
t('sqisign_fp2_set_small', 'ct', 'sq_c, sq_small', [C2, 'uint32_t sq_small'], ['sq_small'])
t('sqisign_fp2_is_zero', 'ct', 'sq_a', [A2], ['sq_a'])
t('sqisign_fp2_are_equal', 'ct', 'sq_a, sq_b', [A2, B2], ['sq_a', 'sq_b'])
t('sqisign_fp2_conditional_copy', 'ct', 'sq_a, sq_b, sq_bit', [A2, B2, BIT], ['sq_a', 'sq_b', 'sq_bit'])
t('sqisign_fp2_conditional_swap', 'ct', 'sq_a, sq_b, sq_bit', [A2, B2, BIT], ['sq_a', 'sq_b', 'sq_bit'])
t('sqisign_fp2_is_square', 'ct', 'sq_a', [A2], ['sq_a'], **EXP)
pair('sqisign_fp2_sqrt', 'sq_c, sq_a', [C2, A2], ['sq_a'],
     'the two tests of the algorithm are branches: on a zero imaginary part (the first exponentiation is skipped), '
     'and on the form of the root',
     ct_kw=dict(tools=('timecop',), note='Timecop only. ' + DEPTH + 'The function is three exponentiations of GF(p) '
                '(sqisign_fp_sqrt, sqisign_fp_exp3div4, each verified by Binsec) and two masked selections.'))
pair('sqisign_fp2_is_less_than', 'sq_a, sq_b', [A2, B2], ['sq_a', 'sq_b'],
     'comparison from the most significant word, with early exit',
     nct_kw=dict(tools=('timecop',), note='Timecop only. Binsec has to decide whether the first branch, a comparison of two '
                 'values which come out of a Montgomery multiplication, depends on the secret: the query is not always solved '
                 'within the timeout of the solver. In three complete runs it answered insecure (control-flow) twice and unknown '
                 'once, on a loaded machine. The result of the run recorded here is given below, ungated.'))
t('sqisign_fp2_encode', 'ct', 'sq_bytes, sq_a', ['uint8_t sq_bytes[82] = {0}', A2], ['sq_a'])
t('sqisign_fp2_decode', 'ct', 'sq_a, sq_bytes', [A2, 'uint8_t sq_bytes[82] = {0}'], ['sq_bytes'])

# discrete logarithm of g^a, for a secret a
DLOG = 'branch on each bit of the logarithm: the multiplications which remove the bit are executed only if it is 1'
DLOG_NOTE = ('The wrapper computes f = g^a for the secret a (with masked copies), then the logarithm of f: f is in the '
             'group generated by g, as in the scheme. ')
pair('sqisign_fp2_dlog_2e', 'sq_scalar, sq_secret', [SCALAR % 'sq_scalar', SCALAR % 'sq_secret'], ['sq_secret'], DLOG,
     ct_kw=dict(note=DLOG_NOTE + FULL % (324, 'sqisign_fp2_dlog_2e_6_bits')), nct_kw=dict(note=DLOG_NOTE), tools=('timecop',))
sized_pair('sqisign_fp2_dlog_2e', '_6_bits', 'sq_scalar, sq_secret', [SCALAR % 'sq_scalar', SCALAR % 'sq_secret'], ['sq_secret'],
           DLOG, note=DLOG_NOTE + SHORT % ('sqisign_fp2_dlog_2e', 6, 324))

# curves and points
CURVE, P, Q, R = PT % 'sq_curve', PT % 'sq_p', PT % 'sq_q', PT % 'sq_r'
t('sqisign_curve_from_a', 'ct', 'sq_curve, sq_a', [CURVE, A2], ['sq_a'])
t('sqisign_curve_to_a', 'ct', 'sq_a, sq_curve', [A2, CURVE], ['sq_curve'], **EXP)
t('sqisign_curve_normalize', 'ct', 'sq_curve', [CURVE], ['sq_curve'], **EXP)
pair('sqisign_curve_is_valid', 'sq_a', [A2], ['sq_a'], 'early exits of the comparisons with 2 and -2')
t('sqisign_curve_j_invariant', 'ct', 'sq_c, sq_curve', [C2, CURVE], ['sq_curve'], **EXP)
t('sqisign_curve_has_point_with_x', 'ct', 'sq_curve, sq_a', [CURVE, A2], ['sq_curve', 'sq_a'], **EXP)
t('sqisign_point_from_x', 'ct', 'sq_p, sq_a', [P, A2], ['sq_a'])
t('sqisign_point_normalize', 'ct', 'sq_p', [P], ['sq_p'], **EXP)
t('sqisign_point_is_infinity', 'ct', 'sq_p', [P], ['sq_p'])
pair('sqisign_point_are_equal', 'sq_p, sq_q', [P, Q], ['sq_p', 'sq_q'],
     'branches on the points at infinity, then comparisons with early exit')
t('sqisign_point_conditional_copy', 'ct', 'sq_q, sq_p, sq_bit', [Q, P, BIT], ['sq_q', 'sq_p', 'sq_bit'])
t('sqisign_point_conditional_swap', 'ct', 'sq_p, sq_q, sq_bit', [P, Q, BIT], ['sq_p', 'sq_q', 'sq_bit'])
t('sqisign_point_has_order_two', 'ct', 'sq_p, sq_curve', [P, CURVE], ['sq_p', 'sq_curve'])
t('sqisign_point_has_order_four', 'ct', 'sq_p, sq_curve', [P, CURVE], ['sq_p', 'sq_curve'])
t('sqisign_xdbl', 'ct', 'sq_q, sq_p, sq_curve', [Q, P, CURVE], ['sq_p', 'sq_curve'])
t('sqisign_xadd', 'ct', 'sq_r, sq_p, sq_q, sq_d', [R, P, Q, PT % 'sq_d'], ['sq_p', 'sq_q', 'sq_d'])
t('sqisign_xdbladd', 'ct', 'sq_r, sq_s, sq_p, sq_q, sq_d, sq_curve', [R, PT % 'sq_s', P, Q, PT % 'sq_d', CURVE],
  ['sq_p', 'sq_q', 'sq_d', 'sq_curve'])
t('sqisign_xdbl_iter', 'ct', 'sq_q, sq_p, sq_curve', [Q, P, CURVE], ['sq_p', 'sq_curve'],
  note='Five doublings: the number of doublings is public.')

# scalar multiplications
LADDER = 'branch on each bit of the scalar'
BISCALAR = ('Euclidean chain: number of iterations, comparisons and parities of the two scalars, then a variable-time '
            'ladder')
for name, size, args, decl, secret, reason in (
        ('sqisign_ladder', 4, 'sq_q, sq_scalar', [Q, SCALAR % 'sq_scalar'], ['sq_scalar'], LADDER),
        ('sqisign_ladder3pt', 4, 'sq_r, sq_scalar', [R, SCALAR % 'sq_scalar'], ['sq_scalar'], LADDER),
        ('sqisign_biscalar_mul', 2, 'sq_r, sq_m, sq_n', [R, SCALAR % 'sq_m', SCALAR % 'sq_n'], ['sq_m', 'sq_n'], BISCALAR)):
    short = '_%d_bits' % size
    pair(name, args, decl, secret, reason, tools=('timecop',),
         ct_kw=dict(note=PUBLIC_BASIS + FULL % (324, name + short)), nct_kw=dict(note=PUBLIC_BASIS))
    sized_pair(name, short, args, decl, secret, reason, note=PUBLIC_BASIS + SHORT % (name, size, 324))

# isogenies
ISOGENY = 'uint32_t sq_isogeny[66] = {0}'
t('sqisign_isogeny2_codomain', 'ct', 'sq_curve, sq_p', [CURVE, P], ['sq_p'])
t('sqisign_isogeny2_eval', 'ct', 'sq_r, sq_p, sq_q', [R, P, Q], ['sq_p', 'sq_q'])
t('sqisign_isogeny4_codomain', 'ct', 'sq_curve, sq_isogeny, sq_p', [CURVE, ISOGENY, P], ['sq_p'])
t('sqisign_isogeny4_eval', 'ct', 'sq_r, sq_p, sq_isogeny', [R, P, ISOGENY], ['sq_p', 'sq_isogeny'])
pair('sqisign_normalize_montgomery', 'sq_a, sq_p', [A2, P], ['sq_p'],
     'early exit on a zero denominator; the maximum is found with early-exit comparisons and a branch on each result',
     ct_kw=dict(tools=('timecop',), note='The three inversions are batched into one. ' + EXPONENT))
t('sqisign_curve_move_four_torsion', 'ct', 'sq_curve, sq_p, sq_q, sq_r', [CURVE, P, Q, R], ['sq_p', 'sq_q', 'sq_r'])
CHAIN_NOTE = ('The kernel is generated by the secret point K = P + [2 s] Q, computed by the wrapper with the '
              'constant-time three-point ladder from the secret scalar s; P and Q are public. ')
pair('sqisign_isogeny_chain', 'sq_a, sq_curve, sq_scalar', [A2, CURVE, SCALAR % 'sq_scalar'], ['sq_scalar'],
     'early exits on the validity of the kernel; variable-time choice of the canonical coefficient', tools=('timecop',),
     ct_kw=dict(note=CHAIN_NOTE + 'Timecop only. ' + DEPTH + 'Its steps (sqisign_xdbl, sqisign_isogeny4_codomain, '
                'sqisign_isogeny4_eval, sqisign_normalize_montgomery) are verified by Binsec separately; the strategy '
                'depends on the length only.'),
     nct_kw=dict(note=CHAIN_NOTE))

NOT_TESTED = {
    'sqisign_not_constant_time_operation_count': 'instrumentation of the examples: counter of the operations done by the variable-time functions, no input',
    'sqisign_point_set_to_infinity': 'no input: the function writes the constants 1 and 0',
    'sqisign_fp_print': 'printing',
    'sqisign_fp2_print': 'printing',
}
