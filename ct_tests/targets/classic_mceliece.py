from spec import target

H = ['src/classic_mceliece/classic_mceliece.h']
W = ['ctw_classic_mceliece.h']
GF = 'uint16_t'
EXT = ['uint16_t out[64] = {0}', 'uint16_t a[64] = {0}', 'uint16_t b[64] = {0}']
SORT = ['uint64_t values[64] = {0}', 'uint16_t len = 64']
BENES = ['uint16_t values[4096] = {0}', 'uint8_t cbits[5888] = {0}']
SUPPORT = ['uint16_t alpha[3488] = {0}', 'uint8_t cbits[5888] = {0}']
CB = ['uint8_t cbits[5888] = {0}', 'uint8_t rnd[16384] = {0}']
IRR = ['uint16_t g[64] = {0}', 'uint8_t rnd[128] = {0}']
FO = ['uint16_t pi[4096] = {0}', 'uint8_t rnd[16384] = {0}']
MAT = ['uint8_t rndg[128] = {0}', 'uint8_t rndpi[16384] = {0}']
FW = ['uint8_t e[436] = {0}', 'uint8_t rnd[256] = {0}']
ENC = ['uint8_t syndrome[96] = {0}', 'uint8_t e[436] = {0}']
BM = ['uint16_t locator[65] = {0}', 'uint16_t syndromes[128] = {0}']
DEC = ['uint8_t e[436] = {0}', 'uint8_t skmask[6492] = {0}']
KG = ['uint8_t sk[6492] = {0}', 'uint8_t seed[32] = {0}']
ENCAP = ['uint8_t ct[96] = {0}', 'uint8_t ss[32] = {0}', 'uint8_t rnd[256] = {0}']
DECAP = ['uint8_t ss[64] = {0}', 'uint8_t skmask[6492] = {0}']

BINSEC_LARGE = ('Binsec: exploration did not complete (unknown): the execution path is longer than the limit of '
                '1000000 instructions set by the toolchain (-sse-depth)')
T1 = ('timecop',)
# These targets have no argument in `random` (the mask stays at zero for Timecop and Binsec). For the statistical
# tools the mask is in `stat_random`: the class 'static' is the valid key (or the accepted random bytes), the class
# 'random' is the key xored with a random mask, on which the decoding fails. The functions read every field element
# of a key through classic_mceliece_gf_load, which keeps 12 bits, and any control bits describe a permutation: they
# are defined on any key (checked under AddressSanitizer and UBSan with random masks).
VALID_KEY = ('The secret key is a valid key, generated in the wrapper from a fixed seed, xored with a secret mask '
             'equal to zero: all its bytes are secret. The ciphertext is public and valid')

TARGETS = [
    # arithmetic in GF(2^12)
    target('classic_mceliece_gf_multiply', 'ct', 'classic_mceliece_gf_multiply(a, b);', ['uint16_t a', 'uint16_t b'], ['a', 'b'], ret=GF, includes=H),
    target('classic_mceliece_gf_multiply_not_constant_time', 'no-leak-in-this-build', 'classic_mceliece_gf_multiply_not_constant_time(a, b);',
           ['uint16_t a', 'uint16_t b'], ['a', 'b'], ret=GF, includes=H, classes=['control-flow'],
           reason='branch on each bit of b, and on the bit of the product which is reduced: '
                  'the compiler turns these short branches into conditional moves or masks'),
    target('classic_mceliece_gf_square', 'ct', 'classic_mceliece_gf_square(a);', ['uint16_t a'], ['a'], ret=GF, includes=H),
    target('classic_mceliece_gf_inverse', 'ct', 'classic_mceliece_gf_inverse(a);', ['uint16_t a'], ['a'], ret=GF, includes=H),
    target('classic_mceliece_gf_inverse_not_constant_time', 'leak', 'ctw_classic_mceliece_gf_inverse_not_constant_time(a);',
           ['uint16_t a'], ['a'], ret=GF, includes=W, classes=['control-flow'],
           reason='extended Euclidean algorithm: the loops and branches depend on the degrees of the remainders',
           note='The wrapper keeps the 12 low bits of the argument: the function is defined on the field elements, and its '
                'loop does not terminate on the 15 non-zero multiples of the field polynomial'),
    # polynomials
    target('classic_mceliece_extension_multiply', 'ct', 'classic_mceliece_extension_multiply(out, a, b);', EXT, ['a', 'b'], includes=H),
    target('classic_mceliece_polynomial_evaluate', 'ct', 'classic_mceliece_polynomial_evaluate(f, a);',
           ['uint16_t f[65] = {0}', 'uint16_t a'], ['f', 'a'], ret=GF, includes=H),
    # sorting and permutations
    target('classic_mceliece_sort', 'ct', 'classic_mceliece_sort(values, len);', SORT, ['values'], includes=H),
    target('classic_mceliece_sort_not_constant_time', 'leak', 'classic_mceliece_sort_not_constant_time(values, len);', SORT, ['values'],
           includes=H, classes=['control-flow'], reason='insertion sort: the inner loop stops according to a comparison of secret values'),
    target('classic_mceliece_control_bits', 'ct', 'ctw_classic_mceliece_control_bits(cbits, rnd);', CB, ['rnd'], includes=W,
           note='The secret permutation is built in the wrapper from secret random bytes with classic_mceliece_field_ordering'),
    target('classic_mceliece_control_bits_not_constant_time', 'leak', 'ctw_classic_mceliece_control_bits_not_constant_time(cbits, rnd);', CB, ['rnd'],
           includes=W, classes=['memory-access'], reason='the values of the secret permutation are used as array indices'),
    target('classic_mceliece_apply_control_bits', 'ct', 'classic_mceliece_apply_control_bits(values, cbits);', BENES, ['values', 'cbits'], includes=H),
    target('classic_mceliece_apply_control_bits_not_constant_time', 'leak', 'classic_mceliece_apply_control_bits_not_constant_time(values, cbits);',
           BENES, ['values', 'cbits'], includes=H, classes=['control-flow'], reason='branch on each control bit'),
    target('classic_mceliece_support', 'ct', 'classic_mceliece_support(alpha, cbits);', SUPPORT, ['cbits'], includes=H),
    target('classic_mceliece_support_not_constant_time', 'leak', 'classic_mceliece_support_not_constant_time(alpha, cbits);', SUPPORT, ['cbits'],
           includes=H, classes=['control-flow'], reason='branch on each control bit'),
    # parts of the key generation
    target('classic_mceliece_irreducible', 'ct', 'classic_mceliece_irreducible(g, rnd);', IRR, ['rnd'], includes=H),
    target('classic_mceliece_irreducible_not_constant_time', 'leak', 'classic_mceliece_irreducible_not_constant_time(g, rnd);', IRR, ['rnd'],
           includes=H, classes=['control-flow'], reason='pivot search, early exit and skipped rows in the Gaussian elimination'),
    target('classic_mceliece_field_ordering', 'ct', 'classic_mceliece_field_ordering(pi, rnd);', FO, ['rnd'], includes=H),
    target('classic_mceliece_field_ordering_not_constant_time', 'leak', 'classic_mceliece_field_ordering_not_constant_time(pi, rnd);', FO, ['rnd'],
           includes=H, classes=['control-flow'], reason='insertion sort and early exit on equal values'),
    target('classic_mceliece_matrix_generation', 'ct', 'ctw_classic_mceliece_matrix_generation(rndg, rndpi);', MAT, ['rndg', 'rndpi'], includes=W,
           note='g and pi are built in the wrapper from secret random bytes with the constant-time Irreducible and FieldOrdering'),
    target('classic_mceliece_matrix_generation_not_constant_time', 'leak', 'ctw_classic_mceliece_matrix_generation_not_constant_time(rndg, rndpi);',
           MAT, ['rndg', 'rndpi'], includes=W, classes=['control-flow'],
           reason='rows added only when a bit of the secret matrix is 1, pivot search, early exit'),
    # parts of the encapsulation and of the decapsulation
    target('classic_mceliece_fixed_weight', 'ct', 'classic_mceliece_fixed_weight(e, rnd);', FW, ['rnd'], includes=H,
           note='The returned accept/reject bit is public (rejection sampling on fresh randomness)'),
    target('classic_mceliece_fixed_weight_not_constant_time', 'leak', 'ctw_classic_mceliece_fixed_weight_not_constant_time(e, rnd);', FW, ['rnd'],
           random=[], stat_random=['rnd'], includes=W, classes=['control-flow', 'memory-access'], binsec_classes=['control-flow'],
           reason='branches on the sampled integers, early exits, and bits of e written at secret positions',
           note='The random bytes are fixed bytes which are accepted, xored with a secret mask equal to zero. '
                'Binsec reports the branches; its exploration stops at the timeout before a path reaches the writes at secret positions'),
    target('classic_mceliece_encode', 'ct', 'ctw_classic_mceliece_encode(syndrome, e);', ENC, ['e'], includes=W,
           note='The public matrix T is filled with a few pseudo-random bytes in the wrapper'),
    target('classic_mceliece_encode_not_constant_time', 'leak', 'ctw_classic_mceliece_encode_not_constant_time(syndrome, e);', ENC, ['e'],
           includes=W, classes=['control-flow'], reason='branch on each bit of e'),
    target('classic_mceliece_berlekamp_massey', 'ct', 'classic_mceliece_berlekamp_massey(locator, syndromes);', BM, ['syndromes'], includes=H),
    target('classic_mceliece_berlekamp_massey_not_constant_time', 'leak', 'classic_mceliece_berlekamp_massey_not_constant_time(locator, syndromes);',
           BM, ['syndromes'], includes=H, classes=['control-flow'], reason='branches on the discrepancy and on the length'),
    target('classic_mceliece_decode', 'ct', 'ctw_classic_mceliece_decode(e, skmask);', DEC, ['skmask'], random=[], stat_random=['skmask'], includes=W, note=VALID_KEY),
    target('classic_mceliece_decode_not_constant_time', 'leak', 'ctw_classic_mceliece_decode_not_constant_time(e, skmask);', DEC, ['skmask'],
           random=[], stat_random=['skmask'], includes=W, classes=['control-flow'], reason='variable-time parts, root search stopped after t roots, early exits',
           note=VALID_KEY),
    # key encapsulation mechanism
    target('classic_mceliece_keygen', 'ct', 'ctw_classic_mceliece_keygen(sk, seed);', KG, ['seed'], includes=W,
           note='One accept/retry bit per attempt is public (see the suppression)'),
    target('classic_mceliece_keygen_not_constant_time', 'leak', 'ctw_classic_mceliece_keygen_not_constant_time(sk, seed);', KG, ['seed'],
           includes=W, classes=['control-flow'], reason='variable-time parts and early exits',
           note='The secret-indexed accesses of the variable-time control bits are not reported here: the permutation comes '
                'out of the insertion sort as public indices moved by secret-dependent branches, which a tool that follows '
                'the data flow only (Valgrind) does not see as secret. They are reported on the target '
                'classic_mceliece_control_bits_not_constant_time'),
    target('classic_mceliece_encapsulate', 'ct', 'ctw_classic_mceliece_encapsulate(ct, ss, rnd);', ENCAP, ['rnd'], includes=W,
           note='The public matrix T is filled with a few pseudo-random bytes in the wrapper. The returned accept/reject bit is public'),
    target('classic_mceliece_encapsulate_not_constant_time', 'leak', 'ctw_classic_mceliece_encapsulate_not_constant_time(ct, ss, rnd);', ENCAP,
           ['rnd'], includes=W, classes=['control-flow'], reason='variable-time FixedWeight and Encode'),
    target('classic_mceliece_decapsulate', 'ct', 'ctw_classic_mceliece_decapsulate(ss, skmask);', DECAP, ['skmask'], random=[], stat_random=['skmask'], includes=W,
           note=VALID_KEY + ', then modified in one bit (implicit rejection)'),
    target('classic_mceliece_decapsulate_not_constant_time', 'leak', 'ctw_classic_mceliece_decapsulate_not_constant_time(ss, skmask);', DECAP,
           ['skmask'], random=[], stat_random=['skmask'], includes=W, classes=['control-flow'],
           reason='variable-time decoder, and if/else on the result of the decoding', note=VALID_KEY + ', then modified in one bit'),
]

# targets whose execution path is too long for the symbolic execution: Timecop only
BINSEC_UNKNOWN = [
    'classic_mceliece_control_bits', 'classic_mceliece_control_bits_not_constant_time', 'classic_mceliece_support',
    'classic_mceliece_irreducible', 'classic_mceliece_irreducible_not_constant_time', 'classic_mceliece_field_ordering',
    'classic_mceliece_matrix_generation', 'classic_mceliece_matrix_generation_not_constant_time',
    'classic_mceliece_fixed_weight', 'classic_mceliece_berlekamp_massey',
    'classic_mceliece_decode', 'classic_mceliece_decode_not_constant_time',
    'classic_mceliece_keygen', 'classic_mceliece_keygen_not_constant_time', 'classic_mceliece_encapsulate',
    'classic_mceliece_decapsulate', 'classic_mceliece_decapsulate_not_constant_time',
]
for _t in TARGETS:
    if _t['name'] in BINSEC_UNKNOWN:
        _t['tools'] = ['timecop']
        _t['note'] = (_t['note'] + '. ' if _t['note'] else '') + BINSEC_LARGE
assert all(any(_t['name'] == n for _t in TARGETS) for n in BINSEC_UNKNOWN)

SUPPRESSIONS = [
    {'id': 'classic-mceliece-keygen-retry',
     'tool': 'timecop', 'target': 'classic_mceliece_keygen', 'function': 'classic_mceliece_keygen_internal',
     'leak_class': 'control-flow',
     'reason': 'Loop of SeededKeyGen required by the specification: one accept/retry bit per attempt. Irreducible, '
               'FieldOrdering and MatGen are computed completely and their three results are combined before this '
               'single test. A rejected attempt only used the parts s, a, beta of its own SHAKE256 output, which are '
               'thrown away; the next attempt depends only on delta\', a disjoint part of that output. The bit says '
               'nothing about the key pair which is finally returned.',
     'reviewed_by': 'library authors'},
]

NOT_TESTED = {}
