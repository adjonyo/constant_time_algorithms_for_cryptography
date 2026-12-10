from spec import target

H = ['src/mldsa/mldsa.h', 'ctw_mldsa.h']
POLY = 'int32_t pa[256] = {0}'
OPERATOR = 'operator % by a constant and comparison of the language: not guaranteed to be compiled without a division or a branch'

# secret key of the signature targets: a constant valid test key, XORed inside the wrapper with a zero mask
# which is marked as secret (not random). The message and the context are public and fixed.
SIGN_MACROS = {'SIG_LEN': '3309', 'MASK_LEN': '4000', 'MSG_LEN': '32', 'CTX_LEN': '8'}
SIGN_DECL = ['uint8_t sig[SIG_LEN] = {0}', 'uint8_t sk_mask[MASK_LEN] = {0}', 'uint8_t msg[MSG_LEN] = {0}',
             'uint8_t rnd[32] = {0}']
SIGN_CTX_DECL = SIGN_DECL[:3] + ['uint8_t ctx[CTX_LEN] = {0}', 'uint8_t rnd[32] = {0}']
KEYGEN_MACROS = {'PK_LEN': '1952', 'SK_LEN': '4032'}
KEYGEN_DECL = ['uint8_t pk[PK_LEN] = {0}', 'uint8_t sk[SK_LEN] = {0}', 'uint8_t seed[32] = {0}']

BINSEC_KEYGEN = ('Binsec: not run. The key generation contains two declassified rejection samplings on the output of SHAKE256 '
                 '(ExpandA and ExpandS): the exploration did not complete within 300 s (no status reported).')
BINSEC_SIGN = ('Binsec: exploration did not complete (unknown): the path is cut at the maximal depth of the toolchain '
               '(-sse-depth 1000000 instructions) after about 6 s, for ML-DSA-65 and also for ML-DSA-44 with a concrete message and '
               'rnd and only the key secret; no leak was reported on the explored part.')
LEAK_SIGN = ['control-flow', 'memory-access', 'variable-latency']
REASON_SIGN = ('early exit at the first failed rejection condition, variable-time siblings '
               '(division, branches on coefficients, secret indices in SampleInBall)')

TARGETS = [
    # arithmetic modulo q
    target('mldsa_montgomery_reduce', 'ct', 'mldsa_montgomery_reduce(va);', ['int64_t va'], ['va'], ret='int32_t', includes=H),
    target('mldsa_reduce', 'ct', 'mldsa_reduce(va);', ['int32_t va'], ['va'], ret='int32_t', includes=H),
    target('mldsa_freeze', 'ct', 'mldsa_freeze(va);', ['int32_t va'], ['va'], ret='int32_t', includes=H),
    target('mldsa_freeze_not_constant_time', 'no-leak-in-this-build', 'mldsa_freeze_not_constant_time(va);', ['int32_t va'], ['va'],
           ret='int32_t', includes=H, classes=['control-flow'], reason=OPERATOR),
    target('mldsa_center', 'ct', 'mldsa_center(va);', ['int32_t va'], ['va'], ret='int32_t', includes=H),
    target('mldsa_center_not_constant_time', 'no-leak-in-this-build', 'mldsa_center_not_constant_time(va);', ['int32_t va'], ['va'],
           ret='int32_t', includes=H, classes=['control-flow'], reason=OPERATOR),
    # number theoretic transform
    target('mldsa_ntt', 'ct', 'ctw_mldsa_ntt(pa);', [POLY], ['pa'], includes=H),
    target('mldsa_inverse_ntt', 'ct', 'ctw_mldsa_inverse_ntt(pa);', [POLY], ['pa'], includes=H),
    target('mldsa_pointwise_multiply', 'ct', 'ctw_mldsa_pointwise_multiply(pc, pa, pb);',
           ['int32_t pc[256] = {0}', POLY, 'int32_t pb[256] = {0}'], ['pa', 'pb'], includes=H),
    # rounding
    target('mldsa_power2round', 'ct', 'mldsa_power2round(low, va);', ['int32_t low[1] = {0}', 'int32_t va'], ['va'], ret='int32_t', includes=H),
    target('mldsa_power2round_not_constant_time', 'leak', 'mldsa_power2round_not_constant_time(low, va);',
           ['int32_t low[1] = {0}', 'int32_t va'], ['va'], ret='int32_t', includes=H, classes=['control-flow'],
           reason='branch on the secret remainder'),
    target('mldsa_decompose', 'ct', 'ctw_mldsa_decompose(low, va);', ['int32_t low[2] = {0}', 'int32_t va'], ['va'], ret='int32_t', includes=H,
           note='Both values of gamma2 are exercised by the wrapper.'),
    target('mldsa_decompose_not_constant_time', 'leak', 'ctw_mldsa_decompose_not_constant_time(low, va);',
           ['int32_t low[2] = {0}', 'int32_t va'], ['va'], ret='int32_t', includes=H, classes=['variable-latency', 'control-flow'],
           reason='division instruction on the secret coefficient, branches on the remainder'),
    target('mldsa_make_hint', 'ct', 'ctw_mldsa_make_hint(va, vb);', ['int32_t va', 'int32_t vb'], ['va', 'vb'], ret='uint32_t', includes=H),
    target('mldsa_make_hint_not_constant_time', 'leak', 'ctw_mldsa_make_hint_not_constant_time(va, vb);', ['int32_t va', 'int32_t vb'],
           ['va', 'vb'], ret='uint32_t', includes=H, classes=['variable-latency', 'control-flow'],
           reason='division instruction on the secret coefficients (mldsa_decompose_not_constant_time)'),
    target('mldsa_check_norm', 'ct', 'ctw_mldsa_check_norm(pa, bound);', [POLY, 'int32_t bound = 524092'], ['pa'], ret='uint32_t', includes=H),
    target('mldsa_check_norm_not_constant_time', 'leak', 'ctw_mldsa_check_norm_not_constant_time(pa, bound);',
           [POLY, 'int32_t bound = 524092'], ['pa'], ret='uint32_t', includes=H, classes=['control-flow'],
           reason='early exit at the first large coefficient'),
    # sampling
    target('mldsa_mod_5', 'ct', 'mldsa_mod_5(vb);', ['uint32_t vb'], ['vb'], ret='uint32_t', includes=H),
    target('mldsa_mod_5_not_constant_time', 'no-leak-in-this-build', 'mldsa_mod_5_not_constant_time(vb);', ['uint32_t vb'], ['vb'],
           ret='uint32_t', includes=H, classes=['variable-latency'], reason=OPERATOR,
           note='gcc replaces the division by the constant 5 by a multiplication even without optimisation: the leak does not appear at -O0 either.'),
    target('mldsa_coefficient_from_half_byte', 'ct', 'ctw_mldsa_coefficient_from_half_byte(vb);', ['uint32_t vb'], ['vb'], ret='int32_t', includes=H),
    target('mldsa_coefficient_from_half_byte_not_constant_time', 'no-leak-in-this-build',
           'ctw_mldsa_coefficient_from_half_byte_not_constant_time(vb);', ['uint32_t vb'], ['vb'], ret='int32_t', includes=H,
           classes=['variable-latency'], reason=OPERATOR,
           note='gcc replaces the division by the constant 5 by a multiplication even without optimisation: the leak does not appear at -O0 either.'),
    target('mldsa_sample_in_ball', 'ct', 'ctw_mldsa_sample_in_ball(pc, chash);', ['int32_t pc[256] = {0}', 'uint8_t chash[48] = {0}'],
           ['chash'], includes=H),
    target('mldsa_sample_in_ball_not_constant_time', 'leak', 'ctw_mldsa_sample_in_ball_not_constant_time(pc, chash);',
           ['int32_t pc[256] = {0}', 'uint8_t chash[48] = {0}'], ['chash'], includes=H, classes=['control-flow', 'memory-access'],
           binsec_classes=['control-flow'], reason='secret index used as an address, number of bytes drawn',
           note='Binsec reports the secret-dependent loop (control flow); the query about the secret-indexed accesses, '
                'which goes through SHAKE256, is not solved within the solver timeout, so the memory-access leak is only seen by Timecop.'),
    # key generation (ML-DSA-65): the seed is secret
    target('mldsa_keygen_internal', 'ct', 'ctw_mldsa_keygen_internal(pk, sk, seed);', KEYGEN_DECL, ['seed'], includes=H, macros=KEYGEN_MACROS,
           tools=('timecop',), note=BINSEC_KEYGEN),
    target('mldsa_keygen_internal_not_constant_time', 'leak', 'ctw_mldsa_keygen_internal_not_constant_time(pk, sk, seed);', KEYGEN_DECL,
           ['seed'], includes=H, macros=KEYGEN_MACROS, classes=['control-flow'], tools=('timecop',),
           reason='branch on the secret coefficients of t in mldsa_power2round_not_constant_time',
           note='In this build the operators % of the variable-time mapping of s1, s2 and of the reduction of t are compiled without '
                'division: the report which distinguishes this target from mldsa_keygen_internal is the branch of '
                'mldsa_power2round_not_constant_time. ' + BINSEC_KEYGEN),
    # signature (ML-DSA-65): the secret key (everything but rho) and rnd are secret, the message and the context are public
    target('mldsa_sign_internal', 'ct', 'ctw_mldsa_sign_internal(sig, sk_mask, msg, rnd);', SIGN_DECL, ['sk_mask', 'rnd'], random=['rnd'],
           includes=H, macros=SIGN_MACROS, tools=('timecop',), note=BINSEC_SIGN),
    target('mldsa_sign_internal_not_constant_time', 'leak', 'ctw_mldsa_sign_internal_not_constant_time(sig, sk_mask, msg, rnd);', SIGN_DECL,
           ['sk_mask', 'rnd'], random=['rnd'], includes=H, macros=SIGN_MACROS, classes=LEAK_SIGN, tools=('timecop',),
           reason=REASON_SIGN, note=BINSEC_SIGN),
    target('mldsa_sign', 'ct', 'ctw_mldsa_sign(sig, sk_mask, msg, ctx, rnd);', SIGN_CTX_DECL, ['sk_mask', 'rnd'], random=['rnd'],
           includes=H, macros=SIGN_MACROS, tools=('timecop',), note=BINSEC_SIGN),
    target('mldsa_sign_not_constant_time', 'leak', 'ctw_mldsa_sign_not_constant_time(sig, sk_mask, msg, ctx, rnd);', SIGN_CTX_DECL,
           ['sk_mask', 'rnd'], random=['rnd'], includes=H, macros=SIGN_MACROS, classes=LEAK_SIGN, tools=('timecop',),
           reason=REASON_SIGN, note=BINSEC_SIGN),
]


def suppression(identifier, target_name, function, reason):
    return {'id': identifier, 'tool': 'timecop', 'target': target_name, 'function': function, 'leak_class': 'control-flow',
            'reason': reason, 'reviewed_by': 'library authors'}


REJECTED = ('Fiat-Shamir with aborts: the single bit "rejected" (the OR of the four rejection conditions, all of them evaluated '
            'in constant time) decides whether the attempt is output or the loop continues. Each attempt uses a fresh mask, '
            'and the number of attempts is public by design of the scheme.')
HINT = ('The hint h is part of the signature: it is encoded (HintBitPack) only once the attempt is accepted, and is then public.')

SUPPRESSIONS = [
    suppression('mldsa-sign-internal-rejected', 'mldsa_sign_internal', 'mldsa_sign_mu', REJECTED),
    suppression('mldsa-sign-internal-hint', 'mldsa_sign_internal', 'mldsa_hint_pack_not_constant_time', HINT),
    suppression('mldsa-sign-rejected', 'mldsa_sign', 'mldsa_sign_mu', REJECTED),
    suppression('mldsa-sign-hint', 'mldsa_sign', 'mldsa_hint_pack_not_constant_time', HINT),
    suppression('mldsa-keygen-expand-s', 'mldsa_keygen_internal', 'mldsa_sample_bounded',
                'RejBoundedPoly: rejection sampling of the half bytes of SHAKE256(rho\' || nonce). The accept/reject bit of a '
                'half byte is declassified; a rejected half byte is discarded and is independent of the accepted ones, which '
                'are mapped to the coefficients of s1 and s2 without branch.'),
    suppression('mldsa-keygen-expand-a', 'mldsa_keygen_internal', 'mldsa_sample_uniform_not_constant_time',
                'ExpandA: the matrix A is expanded from rho, which is derived from the secret seed but is published in the '
                'public key. Rejection sampling on public data.'),
]


NOT_TESTED = {
    'mldsa_use_hint_not_constant_time': 'public data only (verification)',
    'mldsa_verify_internal': 'public data only',
    'mldsa_verify': 'public data only',
}
