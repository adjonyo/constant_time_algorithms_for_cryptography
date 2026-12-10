from spec import target

H = ['src/fndsa/fndsa.h', 'src/fndsa/fndsa_fft.h', 'ctw_fndsa.h']
SK = {'N': '512', 'SK_LEN': '1281', 'SIG_LEN': '666', 'PK_LEN': '897', 'SEED_LEN': '32'}

BRANCH = 'branches on the secret operands (signs, exponents, special cases, rounding)'
TIMECOP_ONLY = ('timecop',)

TARGETS = []
SUPPRESSIONS = []


def add(*args, **kwargs):
    kwargs.setdefault('includes', H)
    TARGETS.append(target(*args, **kwargs))


def pair(name, call, decl, secret, ret, leak, classes=('control-flow',), reason=BRANCH, **kwargs):
    """a constant-time function and its variable-time counterpart, called in the same way"""
    add(name, 'ct', call.replace('@', name), decl, secret, ret=ret, **kwargs)
    sibling = name + '_not_constant_time'
    if leak:
        add(sibling, 'leak', call.replace('@', sibling), decl, secret, ret=ret, classes=list(classes), reason=reason, **kwargs)
    else:
        add(sibling, 'no-leak-in-this-build', call.replace('@', sibling), decl, secret, ret=ret, classes=list(classes),
            reason=reason, **kwargs)


# ---------------------------------------------------------------------------------------------------------------
# Emulated floating point: the operands (bit patterns of doubles) are secret
# ---------------------------------------------------------------------------------------------------------------
X = ['uint64_t x']
XY = ['uint64_t x', 'uint64_t y']
SHIFT = ['uint64_t x', 'uint32_t n']
SHIFT_REASON = 'shift instruction with a secret amount: constant time on this processor, not on all of them'

pair('fndsa_fpr_shift_right', 'ctw_@(x, n);', SHIFT, ['x', 'n'], 'uint64_t', leak=False, reason=SHIFT_REASON)
pair('fndsa_fpr_shift_left', 'ctw_@(x, n);', SHIFT, ['x', 'n'], 'uint64_t', leak=False, reason=SHIFT_REASON)
pair('fndsa_fpr_shift_right_sticky', 'ctw_@(x, n);', SHIFT, ['x', 'n'], 'uint64_t', leak=True,
     reason='branches on the secret amount and on the bits that are shifted out')
pair('fndsa_fpr_normalize', 'ctw_@(x);', X, ['x'], 'uint64_t', leak=True,
     reason='loop whose number of iterations is the number of leading zeros of the secret')
pair('fndsa_fpr_of', '@(x);', ['int64_t x'], ['x'], 'uint64_t', leak=True)
pair('fndsa_fpr_scaled', '@(x, scale);', ['int64_t x', 'int32_t scale = -8'], ['x'], 'uint64_t', leak=True)
pair('fndsa_fpr_rint', '@(x);', X, ['x'], 'int64_t', leak=True)
pair('fndsa_fpr_floor', '@(x);', X, ['x'], 'int64_t', leak=True)
pair('fndsa_fpr_trunc', '@(x);', X, ['x'], 'int64_t', leak=True)
add('fndsa_fpr_neg', 'ct', 'fndsa_fpr_neg(x);', X, ['x'], ret='uint64_t',
    note='Naturally constant time: one exclusive or. No variable-time counterpart.')
pair('fndsa_fpr_half', '@(x);', X, ['x'], 'uint64_t', leak=True, reason='branch on x = 0')
pair('fndsa_fpr_double', '@(x);', X, ['x'], 'uint64_t', leak=True, reason='branch on x = 0')
pair('fndsa_fpr_add', '@(x, y);', XY, ['x', 'y'], 'uint64_t', leak=True)
pair('fndsa_fpr_sub', '@(x, y);', XY, ['x', 'y'], 'uint64_t', leak=True)
pair('fndsa_fpr_mul', '@(x, y);', XY, ['x', 'y'], 'uint64_t', leak=True)
pair('fndsa_fpr_sqr', '@(x);', X, ['x'], 'uint64_t', leak=True)
pair('fndsa_fpr_div', '@(x, y);', XY, ['x', 'y'], 'uint64_t', leak=True)
pair('fndsa_fpr_sqrt', '@(x);', X, ['x'], 'uint64_t', leak=True)
pair('fndsa_fpr_is_less_than', '@(x, y);', XY, ['x', 'y'], 'uint8_t', leak=True)

# ---------------------------------------------------------------------------------------------------------------
# FFT on emulated doubles: naturally constant time (fixed sequences of fndsa_fpr operations, public degree).
# The degree is public: the tests use n = 2^LOGN = 16 to keep the symbolic execution short.
# ---------------------------------------------------------------------------------------------------------------
FFT = {'FFT_N': '16', 'FFT_HN': '8', 'FFT_LOGN': '4'}
FA = ['uint64_t fa[FFT_N] = {0}', 'uint8_t logn = FFT_LOGN']
FAB = ['uint64_t fa[FFT_N] = {0}', 'uint64_t fb[FFT_N] = {0}', 'uint8_t logn = FFT_LOGN']
FFT_NOTE = 'Naturally constant time: fixed sequence of constant-time floating-point operations. Run with the public degree n = 16.'
for f in ('fndsa_fft', 'fndsa_inverse_fft', 'fndsa_fft_neg', 'fndsa_fft_adjoint'):
    add(f, 'ct', f + '(fa, logn);', FA, ['fa'], macros=FFT, note=FFT_NOTE)
for f in ('fndsa_fft_add', 'fndsa_fft_sub', 'fndsa_fft_mul', 'fndsa_fft_mul_adjoint', 'fndsa_fft_div_self_adjoint'):
    add(f, 'ct', f + '(fa, fb, logn);', FAB, ['fa', 'fb'], macros=FFT, note=FFT_NOTE)
add('fndsa_fft_mul_constant', 'ct', 'fndsa_fft_mul_constant(fa, x, logn);', ['uint64_t fa[FFT_N] = {0}', 'uint64_t x', 'uint8_t logn = FFT_LOGN'],
    ['fa', 'x'], macros=FFT, note=FFT_NOTE)
add('fndsa_fft_ldl', 'ct', 'fndsa_fft_ldl(fa, fb, fc, logn);', FAB[:2] + ['uint64_t fc[FFT_N] = {0}', 'uint8_t logn = FFT_LOGN'],
    ['fa', 'fb', 'fc'], macros=FFT, note=FFT_NOTE)
add('fndsa_fft_split', 'ct', 'fndsa_fft_split(fh0, fh1, fa, logn);',
    ['uint64_t fh0[FFT_HN] = {0}', 'uint64_t fh1[FFT_HN] = {0}', 'uint64_t fa[FFT_N] = {0}', 'uint8_t logn = FFT_LOGN'],
    ['fa'], macros=FFT, note=FFT_NOTE)
add('fndsa_fft_merge', 'ct', 'fndsa_fft_merge(fa, fh0, fh1, logn);',
    ['uint64_t fa[FFT_N] = {0}', 'uint64_t fh0[FFT_HN] = {0}', 'uint64_t fh1[FFT_HN] = {0}', 'uint8_t logn = FFT_LOGN'],
    ['fh0', 'fh1'], macros=FFT, note=FFT_NOTE)

# ---------------------------------------------------------------------------------------------------------------
# Arithmetic modulo q
# ---------------------------------------------------------------------------------------------------------------
A = ['uint16_t a']
AB = ['uint16_t a', 'uint16_t b']
DIV = 'operator % by the constant q: this compiler replaces it by a multiplication'
CMP = 'comparison and conditional: this compiler does not emit a branch'
pair('fndsa_mod_q_reduce', 'ctw_@(x);', ['uint32_t x'], ['x'], 'uint16_t', leak=False, classes=('variable-latency',), reason=DIV)
pair('fndsa_mod_q_add', 'ctw_@(a, b);', AB, ['a', 'b'], 'uint16_t', leak=False, reason=CMP)
pair('fndsa_mod_q_sub', 'ctw_@(a, b);', AB, ['a', 'b'], 'uint16_t', leak=False, reason=CMP)
pair('fndsa_mod_q_mul', 'ctw_@(a, b);', AB, ['a', 'b'], 'uint16_t', leak=False, classes=('variable-latency',), reason=DIV)
pair('fndsa_mod_q_inverse', 'ctw_@(a);', A, ['a'], 'uint16_t', leak=True, classes=('control-flow', 'variable-latency'),
     reason='extended Euclidean algorithm: loop count and divisions depend on the secret')
pair('fndsa_mod_q_center', 'ctw_@(a);', A, ['a'], 'int16_t', leak=False, reason=CMP)
NTT_NOTE = 'Naturally constant time: fixed sequence of constant-time operations modulo q. No variable-time counterpart.'
add('fndsa_ntt', 'ct', 'ctw_fndsa_ntt(pa);', ['uint16_t pa[N] = {0}'], ['pa'], macros=SK, note=NTT_NOTE)
add('fndsa_inverse_ntt', 'ct', 'ctw_fndsa_inverse_ntt(pa);', ['uint16_t pa[N] = {0}'], ['pa'], macros=SK, note=NTT_NOTE)

# ---------------------------------------------------------------------------------------------------------------
# Secret key: decoding, encoding, completion. The validity bit (the return value) is public.
# ---------------------------------------------------------------------------------------------------------------
POLYS = ['int8_t kf[N] = {0}', 'int8_t kg[N] = {0}', 'int8_t kF[N] = {0}']
pair('fndsa_decode_secret_key', '@(kf, kg, kF, sk);', POLYS + ['uint8_t sk[SK_LEN] = {0}'], ['sk'], 'uint8_t', leak=True,
     reason='branch on the sign of each coefficient and return at the first invalid value', macros=SK)
pair('fndsa_encode_secret_key', '@(sk, kf, kg, kF);', ['uint8_t sk[SK_LEN] = {0}'] + POLYS, ['kf', 'kg', 'kF'], 'uint8_t', leak=True,
     reason='return at the first coefficient which is out of range', macros=SK)
add('fndsa_complete_secret_key', 'ct', 'fndsa_complete_secret_key(kG, kf, kg, kF);', ['int8_t kG[N] = {0}'] + POLYS, ['kf', 'kg', 'kF'],
    macros=SK, tools=TIMECOP_ONLY,
    note='Binsec: exploration did not complete (unknown): the single path, three NTT and 512 modular inversions on symbolic '
         'data, is cut at the maximal depth of the symbolic execution. Its components (fndsa_ntt, fndsa_mod_q_*) are verified '
         'by Binsec separately.')
add('fndsa_complete_secret_key_not_constant_time', 'leak', 'fndsa_complete_secret_key_not_constant_time(kG, kf, kg, kF);',
    ['int8_t kG[N] = {0}'] + POLYS, ['kf', 'kg', 'kF'], macros=SK, classes=['control-flow', 'variable-latency'],
    binsec_classes=['control-flow'],
    reason='branches on the signs, Euclidean inversion, return at the first value which is not invertible or out of range',
    note='Binsec stops at the first early return (f not invertible for a symbolic key) and reports the control-flow leak; '
         'the secret-dependent divisions of the Euclidean inversion are reported by Timecop.')

# ---------------------------------------------------------------------------------------------------------------
# Sampler: the random bytes, the center and the standard deviation are secret
# ---------------------------------------------------------------------------------------------------------------
add('fndsa_sampler_init', 'ct', 'ctw_fndsa_sampler_init(seed);', ['uint8_t seed[SEED_LEN] = {0}'], ['seed'], macros=SK,
    note='Naturally constant time: absorption of the seed by SHAKE256.')
add('fndsa_sampler_init_with_random_bytes', 'ct', 'ctw_fndsa_sampler_init_with_random_bytes(rb);',
    ['uint8_t rb[CTW_FNDSA_SAMPLER_BYTES] = {0}'], ['rb'], note='Naturally constant time: it only stores a pointer and a length.')
pair('fndsa_sampler_base', 'ctw_@(rb);', ['uint8_t rb[9] = {0}'], ['rb'], 'int32_t', leak=True,
     reason='table search which stops at the first entry not larger than the secret random value')
pair('fndsa_sampler_bernoulli_exp', 'ctw_@(rb, xfp, ccsoff);', ['uint8_t rb[8] = {0}', 'uint16_t xfp', 'uint8_t ccsoff'],
     ['rb', 'xfp', 'ccsoff'], 'uint8_t', leak=True,
     reason='variable-time floating point, branch on s > 63, lazy comparison which stops at the first different byte')
ACCEPT = ('The loop of SamplerZ is a rejection loop: the single bit "this attempt is accepted" is public. Each attempt uses '
          'fresh random bytes and the factor ccs makes the acceptance probability independent of the center, of the standard '
          'deviation and of the sample (Howe, Prest, Ricosset, Rossi, Isochronous Gaussian Sampling, 2020).')
add('fndsa_sampler_z', 'ct', 'ctw_fndsa_sampler_z(rb, mufp, sigoff);',
    ['uint8_t rb[CTW_FNDSA_SAMPLER_BYTES] = {0}', 'int16_t mufp', 'uint8_t sigoff'], ['rb', 'mufp', 'sigoff'], ret='int32_t',
    note='The branch on the accept bit of the rejection loop is the documented declassification (suppression).')
add('fndsa_sampler_z_not_constant_time', 'leak', 'ctw_fndsa_sampler_z_not_constant_time(rb, mufp, sigoff);',
    ['uint8_t rb[CTW_FNDSA_SAMPLER_BYTES] = {0}', 'int16_t mufp', 'uint8_t sigoff'], ['rb', 'mufp', 'sigoff'], ret='int32_t',
    classes=['control-flow'], reason='variable-time base sampler, Bernoulli sampler and floating point; branch on the bit b')
SUPPRESSIONS.append({
    'id': 'fndsa-sampler-z-accept-bit', 'target': 'fndsa_sampler_z', 'function': 'fndsa_sampler_z',
    'leak_class': 'control-flow', 'reason': ACCEPT, 'reviewed_by': 'library authors'})

# ---------------------------------------------------------------------------------------------------------------
# Signature
# ---------------------------------------------------------------------------------------------------------------
NORM = ['int16_t s2[N] = {0}', 'uint16_t hc[N] = {0}', 'uint64_t v0[N] = {0}', 'uint64_t v1[N] = {0}']
pair('fndsa_round_and_check_norm', '@(s2, hc, v0, v1);', NORM, ['v0', 'v1'], 'uint8_t', leak=True,
     reason='variable-time rounding; return at the first coefficient out of range or when the partial norm exceeds the bound',
     random=['hc', 'v0', 'v1'], macros=SK)

# The secret key is the one of the official known-answer test number 0, made secret inside the wrapper; the seed of
# the sampler is secret; the message and the nonce are public constants of the wrapper.
SIGN = ['uint8_t sig[SIG_LEN] = {0}', 'uint8_t keymask[SK_LEN] = {0}', 'uint8_t seed[SEED_LEN] = {0}']
BINSEC_SIGN = ('Binsec is not run: a signature is about 10^9 instructions on symbolic data (emulated floating point, SHAKE256 '
               'of a symbolic seed), far beyond what the symbolic execution completes; its components are verified separately.')
for f in ('fndsa_sign', 'fndsa_sign_with_sampler'):
    add(f, 'ct', 'ctw_%s(sig, keymask, seed);' % f, SIGN, ['keymask', 'seed'], macros=SK, tools=TIMECOP_ONLY, note=BINSEC_SIGN)
    add(f + '_not_constant_time', 'leak', 'ctw_%s_not_constant_time(sig, keymask, seed);' % f, SIGN, ['keymask', 'seed'], macros=SK,
        tools=TIMECOP_ONLY, classes=['control-flow', 'variable-latency'], note=BINSEC_SIGN,
        reason='variable-time key decoding, completion of G, sampler over the integers, rounding and norm test')

# ---------------------------------------------------------------------------------------------------------------
# Key generation: only a variable-time version exists
# ---------------------------------------------------------------------------------------------------------------
BINSEC_KEYGEN = 'Binsec is not run: the big-integer computations (thousands of bits, data-dependent loops) do not terminate symbolically.'
add('fndsa_solve_ntru_not_constant_time', 'leak', 'ctw_fndsa_solve_ntru_not_constant_time(kF, kG, keymask);',
    ['int8_t kF[N] = {0}', 'int8_t kG[N] = {0}', 'uint8_t keymask[SK_LEN] = {0}'], ['keymask'], macros=SK, tools=TIMECOP_ONLY,
    classes=['control-flow'], note=BINSEC_KEYGEN,
    reason='big-integer comparisons, bit lengths, binary GCD and reduction loops depend on the secret f and g')
add('fndsa_keygen_not_constant_time', 'leak', 'fndsa_keygen_not_constant_time(pk, sk, seed, seedlen);',
    ['uint8_t pk[PK_LEN] = {0}', 'uint8_t sk[SK_LEN] = {0}', 'uint8_t seed[SEED_LEN] = {0}', 'uint64_t seedlen = SEED_LEN'], ['seed'],
    macros=SK, tools=TIMECOP_ONLY, classes=['control-flow'], note=BINSEC_KEYGEN,
    reason='rejection of f and g on secret-dependent tests, variable-time NTRU solver')

NOT_TESTED = {
    'fndsa_decode_public_key': 'public data only',
    'fndsa_encode_public_key': 'public data only',
    'fndsa_decompress': 'public data only (signature)',
    'fndsa_compress': 'public data only: it encodes the signature, or a candidate that passed the norm test and is no more '
                      'sensitive than a signature (documented in fndsa.c); variable time by design',
    'fndsa_hash_to_point': 'public data only (nonce and message)',
    'fndsa_verify_point': 'public data only',
    'fndsa_verify': 'public data only',
}

# Documented declassifications inside a signature (Timecop; the secret key and the seed are secret)
for f in ('fndsa_sign', 'fndsa_sign_with_sampler'):
    SUPPRESSIONS.append({
        'id': f + '-sampler-accept-bit', 'tool': 'timecop', 'target': f, 'function': 'fndsa_sampler_z',
        'leak_class': 'control-flow', 'reason': ACCEPT, 'reviewed_by': 'library authors'})
    SUPPRESSIONS.append({
        'id': f + '-key-validity-and-attempt-accept-bits', 'tool': 'timecop', 'target': f, 'function': 'fndsa_sign_core',
        'leak_class': 'control-flow', 'reviewed_by': 'library authors',
        'reason': 'Two public bits, each computed without branch before being tested: (1) the validity of the secret key '
                  '(well-formed encoding, f invertible, G in range), which is the return value of the signature for an invalid '
                  'key; (2) the accept bit of a signature attempt (norm and range test of fndsa_round_and_check_norm). '
                  'An attempt uses fresh randomness and the distribution of the sampled vector does not depend on the secret '
                  'basis, so the number of attempts is public.'})
    SUPPRESSIONS.append({
        'id': f + '-compress-signature', 'tool': 'timecop', 'target': f, 'function': 'fndsa_compress',
        'leak_class': 'control-flow', 'reviewed_by': 'library authors',
        'reason': 'fndsa_compress encodes s2 once the attempt has passed the norm test: s2 is then the signature, which is '
                  'public, or a candidate rejected only because its encoding is too long, which is no more sensitive than a '
                  'signature (the distribution of the sampled vectors does not depend on the secret basis). The encoding is '
                  'variable time by design, as in the reference implementation.'})
