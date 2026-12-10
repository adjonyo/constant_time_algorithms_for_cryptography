from spec import target

H = ['src/bike/bike.h', 'ctw_bike.h']
N = {'WORDS': '193', 'BLOCK_BYTES': '1541', 'D': '71', 'T': '134', 'PK_BYTES': '1541', 'SK_BYTES': '5223', 'CT_BYTES': '1573'}
A = 'uint64_t pa[WORDS] = {0}'
B = 'uint64_t pb[WORDS] = {0}'
C = 'uint64_t pc[WORDS] = {0}'
SEED = ['uint8_t kseed[32] = {0}', 'uint8_t ksigma[32] = {0}', 'uint8_t kmsg[32] = {0}']
CF = ['control-flow']
MA = ['memory-access']
BOTH = ['control-flow', 'memory-access']


def t(name, expect, call, decl, secret, **kw):
    kw.setdefault('includes', H)
    kw.setdefault('macros', N)
    return target(name, expect, call, decl, secret, **kw)


RAW_TARGETS = [
    # arithmetic in GF(2)[x] / (x^r - 1)
    t('bike_polynomial_from_bytes', 'ct', 'ctw_bike_polynomial_from_bytes(pa, pbytes);', [A, 'uint8_t pbytes[BLOCK_BYTES] = {0}'], ['pbytes']),
    t('bike_polynomial_to_bytes', 'ct', 'ctw_bike_polynomial_to_bytes(pbytes, pa);', ['uint8_t pbytes[BLOCK_BYTES] = {0}', A], ['pa']),
    t('bike_polynomial_add', 'ct', 'ctw_bike_polynomial_add(pc, pa, pb);', [C, A, B], ['pa', 'pb']),
    t('bike_word_multiply', 'ct', 'bike_word_multiply(wproduct, wa, wb);', ['uint64_t wproduct[2] = {0}', 'uint64_t wa', 'uint64_t wb'], ['wa', 'wb']),
    t('bike_word_multiply_not_constant_time', 'leak', 'bike_word_multiply_not_constant_time(wproduct, wa, wb);',
      ['uint64_t wproduct[2] = {0}', 'uint64_t wa', 'uint64_t wb'], ['wa', 'wb'], classes=CF, reason='branch on each bit of b'),
    t('bike_polynomial_multiply', 'ct', 'ctw_bike_polynomial_multiply(pc, pa, pb);', [C, A, B], ['pa', 'pb']),
    t('bike_polynomial_multiply_not_constant_time', 'leak', 'ctw_bike_polynomial_multiply_not_constant_time(pc, pa, pb);', [C, A, B], ['pa', 'pb'],
      classes=CF, reason='one addition of a shifted copy of b for each nonzero coefficient of a'),
    t('bike_polynomial_k_square', 'ct', 'ctw_bike_polynomial_k_square(pc, pa, ksq);', [C, A, 'uint16_t ksq = 5'], ['pa'],
      note='The positions i * 2^k mod r read and written are public (k = 5 here); only the bits moved are secret.'),
    t('bike_polynomial_invert', 'ct', 'ctw_bike_polynomial_invert(pc, pa);', [C, A], ['pa']),
    t('bike_polynomial_invert_not_constant_time', 'leak', 'ctw_bike_polynomial_invert_not_constant_time(pc, pa);', [C, A], ['pa'],
      classes=CF, reason='extended Euclidean algorithm: iterations, swaps and shifts driven by the degrees of the remainders'),
    t('bike_polynomial_weight', 'ct', 'ctw_bike_polynomial_weight(pa);', [A], ['pa'], ret='uint32_t'),
    t('bike_polynomial_weight_not_constant_time', 'leak', 'ctw_bike_polynomial_weight_not_constant_time(pa);', [A], ['pa'], ret='uint32_t',
      classes=CF, reason='one loop iteration per nonzero coefficient'),
    # sampling
    t('bike_sample_indices', 'ct', 'ctw_bike_sample_indices(sidx, sseed);', ['uint32_t sidx[D] = {0}', 'uint8_t sseed[32] = {0}'], ['sseed']),
    t('bike_sample_indices_not_constant_time', 'leak', 'ctw_bike_sample_indices_not_constant_time(sidx, sseed);',
      ['uint32_t sidx[D] = {0}', 'uint8_t sseed[32] = {0}'], ['sseed'], classes=CF, reason='early exit of the search of duplicates'),
    t('bike_polynomial_set_bits', 'ct', 'ctw_bike_polynomial_set_bits(pa, sidx);', [A, 'uint32_t sidx[16] = {0}'], ['sidx'],
      note='Run with 16 secret positions (the number of positions is public): with the 134 positions of an error the path exceeds '
           'the maximal depth explored by Binsec in the toolchain (10^6 instructions).'),
    t('bike_polynomial_set_bits_not_constant_time', 'leak', 'ctw_bike_polynomial_set_bits_not_constant_time(pa, sidx);', [A, 'uint32_t sidx[T] = {0}'], ['sidx'],
      classes=MA, reason='secret positions used as addresses'),
    # hash functions
    t('bike_hash_h', 'ct', 'ctw_bike_hash_h(pa, pb, kmsg);', [A, B, 'uint8_t kmsg[32] = {0}'], ['kmsg']),
    t('bike_hash_h_not_constant_time', 'leak', 'ctw_bike_hash_h_not_constant_time(pa, pb, kmsg);', [A, B, 'uint8_t kmsg[32] = {0}'], ['kmsg'],
      classes=BOTH, reason='variable-time sampler and direct writing of the bits'),
    t('bike_hash_l', 'ct', 'ctw_bike_hash_l(hout, pa, pb);', ['uint8_t hout[32] = {0}', A, B], ['pa', 'pb']),
    t('bike_hash_k', 'ct', 'bike_hash_k(hout, kmsg, hct);', ['uint8_t hout[32] = {0}', 'uint8_t kmsg[32] = {0}', 'uint8_t hct[CT_BYTES] = {0}'], ['kmsg']),
    # decoder
    t('bike_decoder_threshold', 'ct', 'ctw_bike_decoder_threshold(sweight);', ['uint32_t sweight'], ['sweight'], ret='uint32_t'),
    t('bike_decoder_threshold_not_constant_time', 'no-leak-in-this-build', 'ctw_bike_decoder_threshold_not_constant_time(sweight);', ['uint32_t sweight'],
      ['sweight'], ret='uint32_t', classes=CF,
      reason='division by a constant and conditional for the maximum: the compiler emits a multiplication and a conditional move'),
    t('bike_decoder_counters_at_least', 'ct', 'ctw_bike_decoder_counters_at_least(pc, pa, sidx, sthreshold);',
      [C, A, 'uint32_t sidx[D] = {0}', 'uint32_t sthreshold'], ['pa', 'sidx', 'sthreshold']),
    t('bike_decoder_counters_at_least_not_constant_time', 'leak', 'ctw_bike_decoder_counters_at_least_not_constant_time(pc, pa, sidx, sthreshold);',
      [C, A, 'uint32_t sidx[D] = {0}', 'uint32_t sthreshold'], ['pa', 'sidx', 'sthreshold'], classes=BOTH,
      reason='syndrome read at the secret positions, branch on each counter'),
    t('bike_decode', 'ct', 'ctw_bike_decode(pa, pb, kseed, ksigma, kmsg);', [A, B] + SEED, ['kseed', 'ksigma', 'kmsg']),
    t('bike_decode_not_constant_time', 'leak', 'ctw_bike_decode_not_constant_time(pa, pb, kseed, ksigma, kmsg);', [A, B] + SEED,
      ['kseed', 'ksigma', 'kmsg'], classes=BOTH, reason='early exit, branch on each counter, one syndrome update per flip'),
    # key encapsulation mechanism
    t('bike_keygen', 'ct', 'bike_keygen(kpk, ksk, kseed, ksigma);', ['uint8_t kpk[PK_BYTES] = {0}', 'uint8_t ksk[SK_BYTES] = {0}'] + SEED[:2],
      ['kseed', 'ksigma']),
    t('bike_keygen_not_constant_time', 'leak', 'bike_keygen_not_constant_time(kpk, ksk, kseed, ksigma);',
      ['uint8_t kpk[PK_BYTES] = {0}', 'uint8_t ksk[SK_BYTES] = {0}'] + SEED[:2], ['kseed', 'ksigma'], classes=BOTH,
      reason='variable-time sampler, Euclidean inversion and sparse multiplication'),
    t('bike_encapsulate', 'ct', 'ctw_bike_encapsulate(kct, kss, kmsg);', ['uint8_t kct[CT_BYTES] = {0}', 'uint8_t kss[32] = {0}', SEED[2]], ['kmsg']),
    t('bike_encapsulate_not_constant_time', 'leak', 'ctw_bike_encapsulate_not_constant_time(kct, kss, kmsg);',
      ['uint8_t kct[CT_BYTES] = {0}', 'uint8_t kss[32] = {0}', SEED[2]], ['kmsg'], classes=BOTH,
      reason='variable-time sampling of the error and sparse multiplication'),
    t('bike_decapsulate', 'ct', 'ctw_bike_decapsulate(kss2, kseed, ksigma, kmsg);', ['uint8_t kss2[64] = {0}'] + SEED, ['kseed', 'ksigma', 'kmsg'],
      note='Key pair and ciphertext derived from the secret inputs; a valid ciphertext, then a modified one, are decapsulated.'),
    t('bike_decapsulate_not_constant_time', 'leak', 'ctw_bike_decapsulate_not_constant_time(kss2, kseed, ksigma, kmsg);', ['uint8_t kss2[64] = {0}'] + SEED,
      ['kseed', 'ksigma', 'kmsg'], classes=BOTH, reason='variable-time decoder, memcmp and branch on the result of the comparison'),
]

# targets on which Binsec could not conclude: they are checked with Timecop only
BINSEC_INCONCLUSIVE = {
    'bike_polynomial_multiply':
        'Binsec: exploration did not complete within 300 s (unknown)',
    'bike_polynomial_invert':
        'Binsec: exploration did not complete within 300 s (unknown)',
    'bike_hash_h':
        'Binsec: the single path to explore is longer than the maximal depth set by the toolchain (-sse-depth 1000000 instructions); the exploration was cut (unknown)',
    'bike_hash_l':
        'Binsec: the single path to explore is longer than the maximal depth set by the toolchain (-sse-depth 1000000 instructions); the exploration was cut (unknown)',
    'bike_decoder_counters_at_least':
        'Binsec: the single path to explore is longer than the maximal depth set by the toolchain (-sse-depth 1000000 instructions); the exploration was cut (unknown)',
    'bike_sample_indices_not_constant_time':
        'Binsec: exploration incomplete (unknown): one control-flow check, on a branch which depends on the SHAKE256 output of the symbolic seed, could not be decided by the solver',
    'bike_hash_h_not_constant_time':
        'Binsec: exploration incomplete (unknown): one control-flow check, on a branch which depends on the SHAKE256 output of the symbolic seed, could not be decided by the solver',
    'bike_decode':
        'Binsec: the single path to explore is longer than the maximal depth set by the toolchain (-sse-depth 1000000 instructions); the exploration was cut (unknown)',
    'bike_decode_not_constant_time':
        'Binsec: the single path to explore is longer than the maximal depth set by the toolchain (-sse-depth 1000000 instructions); the exploration was cut (unknown) before reaching the decoder (the wrapper first generates the key pair and the ciphertext)',
    'bike_keygen':
        'Binsec: the single path to explore is longer than the maximal depth set by the toolchain (-sse-depth 1000000 instructions); the exploration was cut (unknown)',
    'bike_keygen_not_constant_time':
        'Binsec: exploration incomplete (unknown): one control-flow check, on a branch which depends on the SHAKE256 output of the symbolic seed, could not be decided by the solver',
    'bike_encapsulate':
        'Binsec: the single path to explore is longer than the maximal depth set by the toolchain (-sse-depth 1000000 instructions); the exploration was cut (unknown)',
    'bike_encapsulate_not_constant_time':
        'Binsec: exploration incomplete (unknown): one control-flow check, on a branch which depends on the SHAKE256 output of the symbolic seed, could not be decided by the solver',
    'bike_decapsulate':
        'Binsec: the single path to explore is longer than the maximal depth set by the toolchain (-sse-depth 1000000 instructions); the exploration was cut (unknown)',
    'bike_decapsulate_not_constant_time':
        'Binsec: the single path to explore is longer than the maximal depth set by the toolchain (-sse-depth 1000000 instructions); the exploration was cut (unknown) before reaching the decapsulation (the wrapper first generates the key pair and the ciphertext)',
}

TARGETS = []
for _t in RAW_TARGETS:
    if _t['name'] in BINSEC_INCONCLUSIVE:
        _t['tools'] = ['timecop']
        _t['note'] = (_t['note'] + ' ' + BINSEC_INCONCLUSIVE[_t['name']]).strip()
    TARGETS.append(_t)

NOT_TESTED = {}
