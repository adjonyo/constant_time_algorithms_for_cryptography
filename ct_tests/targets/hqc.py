from spec import target

H = ['src/hqc/hqc.h', 'ctw_hqc.h']
NCT = '_not_constant_time'
TABLES = 'tables of logarithms read at secret addresses'

# declarations
VEC = 'uint64_t %s[277] = {0}'
SEED = 'uint8_t hq_seed[32] = {0}'

TARGETS = []
NOT_TESTED = {}

REJECTION = ('Rejection sampling of the secret vectors x and y, as specified by HQC: the condition of the loop is the '
             'accept bit of the current candidate. Each candidate is made of fresh output of SHAKE256, and a rejected '
             'candidate is discarded, so that the number of iterations is independent of the positions which are finally '
             'accepted. The candidate itself is reduced, compared and written without any branch or secret address.')
# the only declassified value: the accept bit of hqc_sample_fixed_weight_with_rejection, in every target that calls it
SUPPRESSIONS = [
    {'id': 'S-hqc-1', 'tool': 'timecop', 'target': 'hqc_*', 'leak_class': 'control-flow',
     'function': 'hqc_sample_fixed_weight_with_rejection', 'reason': REJECTION, 'reviewed_by': 'library authors'},
]
DEPTH = 'Binsec: the path was cut at the maximal depth of the configuration, 1 000 000 instructions (unknown). '
SCHEME_NOTE = ('Timecop only. Binsec did not complete (no status after the 300 s of its exploration timeout): a single '
               'multiplication in GF(2)[x]/(x^n - 1) is already longer than its maximal path depth of 1 000 000 instructions, '
               'and the samplers branch on, or index memory with, the output of SHAKE256 on a symbolic seed.')
SCHEME_DEPTH_NOTE = ('Timecop only. ' + DEPTH + 'A single multiplication in GF(2)[x]/(x^n - 1) is already longer than that.')
REJECTION_NOTE = ('Timecop reports one branch, the condition of the rejection loop (suppression S-hqc-1). '
                  'Binsec: the exploration did not complete within its timeout of 300 s (empty log, no status): each iteration forks on a '
                  'condition on the output of SHAKE256 with a symbolic seed, and the number of iterations is unbounded.')
KEYGEN_NOTE = 'Timecop reports only the condition of the rejection loop of the sampler of x and y (suppression S-hqc-1). ' + SCHEME_NOTE


def pair(name, call, decl, secret, classes, reason, ret='uint8_t', random=None, ct_kw=None, nct_kw=None, wrapper=False, **kw):
    """the constant-time function `name` and its sibling, tested with the same harness"""
    prefix = 'ctw_' if wrapper else ''
    TARGETS.append(target(name, 'ct', prefix + name + call, decl, secret, random=random, ret=ret, includes=H,
                          **dict(kw, **(ct_kw or {}))))
    TARGETS.append(target(name + NCT, 'leak', prefix + name + NCT + call, decl, secret, random=random, ret=ret, includes=H,
                          classes=classes, reason=reason, **dict(kw, **(nct_kw or {}))))


# GF(2^8)
pair('hqc_gf256_multiply', '(hq_a, hq_b);', ['uint8_t hq_a', 'uint8_t hq_b'], ['hq_a', 'hq_b'],
     ['memory-access', 'control-flow'], TABLES + '; branch on a zero operand')
pair('hqc_gf256_inverse', '(hq_a);', ['uint8_t hq_a'], ['hq_a'],
     ['memory-access', 'control-flow'], TABLES + '; branch on zero')

# GF(2)[x] / (x^n - 1)
pair('hqc_carryless_multiply_word', '(hq_result, hq_a, hq_b);', ['uint64_t hq_result[2] = {0}', 'uint64_t hq_a', 'uint64_t hq_b'],
     ['hq_a', 'hq_b'], ['control-flow'], 'one branch per bit of the first operand')
TARGETS.append(target('hqc_vector_add', 'ct', 'ctw_hqc_vector_add(hq_c, hq_a, hq_b);', [VEC % 'hq_c', VEC % 'hq_a', VEC % 'hq_b'],
                      ['hq_a', 'hq_b'], includes=H))
pair('hqc_vector_multiply', '(hq_c, hq_a, hq_b);', [VEC % 'hq_c', VEC % 'hq_a', VEC % 'hq_b'], ['hq_a'],
     ['control-flow'], 'branch on each coefficient of the secret operand: the additions, whose addresses and shift amounts are the '
     'position of the coefficient, are done or not (the tools see the branch; the addresses are functions of the loop counter)',
     random=['hq_a', 'hq_b'], wrapper=True,
     ct_kw=dict(tools=('timecop',), note=DEPTH + 'The multiplication of two words, hqc_carryless_multiply_word, on which it is built, '
                'is verified by Binsec; the rest is a recursion on the public size.'))
TARGETS.append(target('hqc_vector_from_bytes', 'ct', 'ctw_hqc_vector_from_bytes(hq_a, hq_bytes);', [VEC % 'hq_a', 'uint8_t hq_bytes[2209] = {0}'],
                      ['hq_bytes'], includes=H))
TARGETS.append(target('hqc_vector_to_bytes', 'ct', 'ctw_hqc_vector_to_bytes(hq_bytes, hq_a);', ['uint8_t hq_bytes[2209] = {0}', VEC % 'hq_a'],
                      ['hq_a'], includes=H))

# sampling
TARGETS.append(target('hqc_reduce_modulo_n', 'ct', 'hqc_reduce_modulo_n(hq_x);', ['uint32_t hq_x'], ['hq_x'], ret='uint32_t', includes=H))
TARGETS.append(target('hqc_reduce_modulo_n_not_constant_time', 'no-leak-in-this-build', 'hqc_reduce_modulo_n_not_constant_time(hq_x);',
                      ['uint32_t hq_x'], ['hq_x'], ret='uint32_t', includes=H, classes=['variable-latency'],
                      reason='operator % on the secret: the divisor is a constant, and the compiler replaces the division by a '
                             'multiplication and shifts; nothing in the language guarantees it'))
pair('hqc_vector_from_support', '(hq_a, hq_positions);', [VEC % 'hq_a', 'uint32_t hq_positions[76] = {0}'], ['hq_positions'],
     ['memory-access'], 'secret positions used as addresses', wrapper=True)
pair('hqc_sample_fixed_weight_with_rejection', '(hq_a, hq_seed);', [VEC % 'hq_a', SEED], ['hq_seed'],
     ['memory-access', 'control-flow'], 'early exit of the search of a duplicate; positions used as addresses', wrapper=True,
     tools=('timecop',), note=REJECTION_NOTE)
pair('hqc_sample_fixed_weight', '(hq_a, hq_seed);', [VEC % 'hq_a', SEED], ['hq_seed'],
     ['memory-access', 'control-flow'], 'early exit of the search of a collision; positions used as addresses', wrapper=True,
     ct_kw=dict(note='Sampler run with the weight 40 (a public parameter), so that the path fits in the maximal depth of Binsec; '
                'the weights 76 of the scheme are exercised, with Timecop, by the targets of the encryption.'),
     nct_kw=dict(tools=('timecop',), note='Binsec: the exploration did not complete within its timeout of 300 s (empty log, no status): the '
                 'branches and the addresses depend on the output of SHAKE256 on a symbolic seed.'))

# Reed-Solomon code
pair('hqc_reed_solomon_encode', '(hq_codeword, hq_message);', ['uint8_t hq_codeword[46] = {0}', 'uint8_t hq_message[16] = {0}'], ['hq_message'],
     ['memory-access', 'control-flow'], TABLES + '; branch on a zero feedback')
pair('hqc_reed_solomon_syndromes', '(hq_syndromes, hq_received);', ['uint8_t hq_syndromes[30] = {0}', 'uint8_t hq_received[46] = {0}'], ['hq_received'],
     ['memory-access', 'control-flow'], TABLES)
pair('hqc_reed_solomon_error_locator', '(hq_sigma, hq_syndromes);', ['uint8_t hq_sigma[16] = {0}', 'uint8_t hq_syndromes[30] = {0}'], ['hq_syndromes'],
     ['memory-access', 'control-flow'], 'branches on the discrepancies; ' + TABLES)
pair('hqc_reed_solomon_decode', '(hq_message, hq_received);', ['uint8_t hq_message[16] = {0}', 'uint8_t hq_received[46] = {0}'], ['hq_received'],
     ['memory-access', 'control-flow'], 'early exits and branches on the errors; ' + TABLES)

# Reed-Muller code and concatenated code
pair('hqc_reed_muller_encode', '(hq_codeword, hq_message);', [VEC % 'hq_codeword', 'uint8_t hq_message[46] = {0}'], ['hq_message'],
     ['control-flow'], 'one branch per bit of the message', wrapper=True)
pair('hqc_reed_muller_decode', '(hq_message, hq_received);', ['uint8_t hq_message[46] = {0}', VEC % 'hq_received'], ['hq_received'],
     ['control-flow'], 'search of the maximum with branches', wrapper=True)
pair('hqc_code_encode', '(hq_codeword, hq_message);', [VEC % 'hq_codeword', 'uint8_t hq_message[16] = {0}'], ['hq_message'],
     ['memory-access', 'control-flow'], 'variable-time encoders', wrapper=True)
pair('hqc_code_decode', '(hq_message, hq_received);', ['uint8_t hq_message[16] = {0}', VEC % 'hq_received'], ['hq_received'],
     ['memory-access', 'control-flow'], 'variable-time decoders', wrapper=True,
     ct_kw=dict(tools=('timecop',), note=DEPTH + 'Its two stages, hqc_reed_muller_decode (730 168 instructions) and '
                'hqc_reed_solomon_decode (950 697 instructions), are verified by Binsec separately.'),
     nct_kw=dict(binsec_classes=['control-flow'], note='Binsec reports the branches of the first stage (search of the maximum in '
                 'hqc_reed_muller_decode_not_constant_time) and its exploration stops (timeout) before a path reaches the tables '
                 'of the Reed-Solomon decoder: the memory-access leak is seen by Timecop, and by Binsec on '
                 'hqc_reed_solomon_decode_not_constant_time alone.'))

# public key encryption
KEYS = ['uint8_t hq_public_key[2241] = {0}', 'uint8_t hq_secret_key[32] = {0}', SEED]
pair('hqc_pke_keygen', '(hq_public_key, hq_secret_key, hq_seed);', KEYS, ['hq_seed'],
     ['memory-access', 'control-flow'], 'variable-time sampler and multiplication',
     ct_kw=dict(note=KEYGEN_NOTE), tools=('timecop',), nct_kw=dict(note=SCHEME_NOTE))
pair('hqc_pke_encrypt', '(hq_u, hq_v, hq_message, hq_theta);', [VEC % 'hq_u', VEC % 'hq_v', 'uint8_t hq_message[16] = {0}', 'uint8_t hq_theta[32] = {0}'],
     ['hq_message', 'hq_theta'], ['memory-access', 'control-flow'], 'variable-time sampler, multiplication and encoder', wrapper=True,
     ct_kw=dict(note=SCHEME_DEPTH_NOTE), tools=('timecop',), nct_kw=dict(note=SCHEME_NOTE))
pair('hqc_pke_decrypt', '(hq_message, hq_secret_key);', ['uint8_t hq_message[16] = {0}', 'uint8_t hq_secret_key[32] = {0}'], ['hq_secret_key'],
     ['memory-access', 'control-flow'], 'variable-time sampler, multiplication and decoders', wrapper=True,
     ct_kw=dict(note=KEYGEN_NOTE), tools=('timecop',), nct_kw=dict(note=SCHEME_NOTE))

# key encapsulation mechanism
pair('hqc_kem_keygen', '(hq_public_key, hq_secret_key, hq_seed);', KEYS, ['hq_seed'],
     ['memory-access', 'control-flow'], 'variable-time sampler and multiplication',
     ct_kw=dict(note=KEYGEN_NOTE), tools=('timecop',), nct_kw=dict(note=SCHEME_NOTE))
pair('hqc_kem_encapsulate', '(hq_shared_secret, hq_ciphertext, hq_message, hq_salt);',
     ['uint8_t hq_shared_secret[32] = {0}', 'uint8_t hq_ciphertext[4433] = {0}', 'uint8_t hq_message[16] = {0}', 'uint8_t hq_salt[16] = {0}'],
     ['hq_message', 'hq_salt'], ['memory-access', 'control-flow'], 'variable-time sampler, multiplication and encoder', wrapper=True,
     ct_kw=dict(note=SCHEME_DEPTH_NOTE), tools=('timecop',), nct_kw=dict(note=SCHEME_DEPTH_NOTE))
pair('hqc_kem_decapsulate', '(hq_shared_secret, hq_rejected, hq_seed);',
     ['uint8_t hq_shared_secret[32] = {0}', 'uint8_t hq_rejected[32] = {0}', SEED],
     ['hq_seed'], ['memory-access', 'control-flow'], 'variable-time first part, then memcmp and branch on its result', wrapper=True,
     ct_kw=dict(note=KEYGEN_NOTE), tools=('timecop',), nct_kw=dict(note=SCHEME_NOTE))
