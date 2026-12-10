from spec import target

# SLH-DSA-SHAKE-128f. The wrappers (wrappers/ctw_slhdsa.c) take the secret values as arguments;
# the public values (PK.seed, addresses, message, message digest, indices) are constants of the wrappers.
H = ['ctw_slhdsa.h']
N = {'N': '16', 'WOTS': '560', 'XMSS': '608', 'HT': '13376', 'FORS': '3696', 'SIG': '17088'}
SEED = 'uint8_t sk_seed[N] = {0}'
PRF = 'uint8_t sk_prf[N] = {0}'
OUT = 'uint8_t out[N] = {0}'


def ct(name, call, decl, secret, **kw):
    return target(name, 'ct', call, decl, secret, includes=H, macros=N, **kw)



# One hash call is about 42000 instructions for Binsec, and the toolchain cuts a path after 10^6 instructions:
# Binsec can conclude on the functions which make at most about 20 hash calls. The smallest WOTS+ operation makes more.
DEPTH = ('Binsec: exploration did not complete (the path is cut at the limit of 1000000 instructions of the toolchain, '
         'after about 7 s, with all the checks passed so far: status unknown). %s')
PIECES = 'Its building blocks slhdsa_prf, slhdsa_f, slhdsa_t and slhdsa_chain are verified by Binsec.'

SIGN_NOTE = ('Timecop reports the branches on the values which the signature publishes (chain lengths, sides of the '
             'authentication paths): accepted declassification (see the suppressions). ' + DEPTH % '')

TARGETS = [
    # hash functions: the secret is an input of SHAKE256
    ct('slhdsa_prf', 'ctw_slhdsa_prf(out, sk_seed);', [OUT, SEED], ['sk_seed']),
    ct('slhdsa_f', 'ctw_slhdsa_f(out, secret_in);', [OUT, 'uint8_t secret_in[N] = {0}'], ['secret_in']),
    ct('slhdsa_h', 'ctw_slhdsa_h(out, left, right);', [OUT, 'uint8_t left[N] = {0}', 'uint8_t right[N] = {0}'], ['left', 'right']),
    ct('slhdsa_t', 'ctw_slhdsa_t(out, secret_in);', [OUT, 'uint8_t secret_in[WOTS] = {0}'], ['secret_in']),
    # conversions: they are applied to public values in the scheme; they are tested with a secret input anyway
    ct('slhdsa_base_2b', 'slhdsa_base_2b(digits, secret_in, b, digits_len);',
       ['uint16_t digits[33] = {0}', 'uint8_t secret_in[25] = {0}', 'uint8_t b = 6', 'uint16_t digits_len = 33'], ['secret_in'],
       note='b = 6 and 33 outputs: the FORS indices of SLH-DSA-SHAKE-128f.'),
    ct('slhdsa_base_2b_reference', 'slhdsa_base_2b_reference(digits, secret_in, b, digits_len);',
       ['uint16_t digits[33] = {0}', 'uint8_t secret_in[25] = {0}', 'uint8_t b = 6', 'uint16_t digits_len = 33'], ['secret_in'],
       note='Reference of the tests: its divisions are on the public bit counter, not on the input.'),
    ct('slhdsa_wots_message_to_digits', 'ctw_slhdsa_wots_message_to_digits(digits, secret_in);',
       ['uint16_t digits[35] = {0}', 'uint8_t secret_in[N] = {0}'], ['secret_in']),
    # WOTS+
    ct('slhdsa_chain', 'ctw_slhdsa_chain(out, secret_in);', [OUT, 'uint8_t secret_in[N] = {0}'], ['secret_in'],
       note='Secret start value, public start position 0 and public number of steps 15.'),
    ct('slhdsa_wots_pk_gen', 'ctw_slhdsa_wots_pk_gen(out, sk_seed);', [OUT, SEED], ['sk_seed'], tools=('timecop',),
       note=DEPTH % PIECES),
    ct('slhdsa_wots_sign', 'ctw_slhdsa_wots_sign(sig, sk_seed);', ['uint8_t sig[WOTS] = {0}', SEED], ['sk_seed'],
       tools=('timecop',),
       note='Public message whose digits take all the values from 0 to 15: the chain lengths are public. ' + DEPTH % PIECES),
    # XMSS
    ct('slhdsa_xmss_node', 'ctw_slhdsa_xmss_node(out, sk_seed, height);', [OUT, SEED, 'uint32_t height = 3'], ['sk_seed'],
       tools=('timecop',),
       note='Root of a whole XMSS tree of SLH-DSA-SHAKE-128f (8 WOTS+ keys). ' + DEPTH % PIECES),
    ct('slhdsa_xmss_sign', 'ctw_slhdsa_xmss_sign(sig, sk_seed);', ['uint8_t sig[XMSS] = {0}', SEED], ['sk_seed'],
       tools=('timecop',),
       note='Public message and public leaf index. ' + DEPTH % PIECES),
    # FORS
    ct('slhdsa_fors_sk_gen', 'ctw_slhdsa_fors_sk_gen(out, sk_seed);', [OUT, SEED], ['sk_seed']),
    ct('slhdsa_fors_node', 'ctw_slhdsa_fors_node(out, sk_seed, height);', [OUT, SEED, 'uint32_t height = 2'], ['sk_seed'],
       note='Node of height 2 (4 secret values, 11 hash calls), so that Binsec can conclude; '
            'the whole trees (height 6) are computed in the target slhdsa_fors_sign.'),
    ct('slhdsa_fors_sign', 'ctw_slhdsa_fors_sign(sig, sk_seed);', ['uint8_t sig[FORS] = {0}', SEED], ['sk_seed'],
       tools=('timecop',),
       note='Public message digest: the indices which select the revealed secret values are public. '
            + DEPTH % 'Its building blocks slhdsa_fors_sk_gen and slhdsa_fors_node are verified by Binsec.'),
    # hypertree and SLH-DSA
    ct('slhdsa_keygen_internal', 'ctw_slhdsa_keygen_internal(pk, sk, sk_seed, sk_prf);',
       ['uint8_t pk[32] = {0}', 'uint8_t sk[64] = {0}', SEED, PRF], ['sk_seed', 'sk_prf'], tools=('timecop',), note=DEPTH % PIECES),
    ct('slhdsa_ht_sign', 'ctw_slhdsa_ht_sign(sig, sk_seed);', ['uint8_t sig[HT] = {0}', SEED], ['sk_seed'], tools=('timecop',),
       note='Public message and indices. Timecop reports the chain lengths of the layers 1 to 21, which are digits of the roots '
            'of the XMSS trees: accepted declassification (see the suppressions). ' + DEPTH % ''),
    ct('slhdsa_sign_internal', 'ctw_slhdsa_sign_internal(sig, sk_seed, sk_prf);', ['uint8_t sig[SIG] = {0}', SEED, PRF],
       ['sk_seed', 'sk_prf'], tools=('timecop',),
       note='Deterministic variant; the secret key is built from SK.seed and SK.prf by the key generation. ' + SIGN_NOTE),
    ct('slhdsa_sign', 'ctw_slhdsa_sign(sig, sk_seed, sk_prf);', ['uint8_t sig[SIG] = {0}', SEED, PRF],
       ['sk_seed', 'sk_prf'], tools=('timecop',),
       note='Hedged variant with a context. ' + SIGN_NOTE),
]

# The three targets below are the only ones where a value computed from the secret seeds drives the control flow.
# In each case the value is public: it is published in the signature, or recomputed by the verifier from it.
ROOTS = ('The number of steps of a WOTS+ chain is a base-16 digit of the message signed by this WOTS+ key. In the layers '
         '1 to d-1 of the hypertree this message is the root of the XMSS tree of the layer below. The root is computed from '
         'SK.seed, hence poisoned, but it is a public value: the verifier recomputes it from the signature '
         '(slhdsa_xmss_pk_from_sig, algorithms 11 and 13 of FIPS 205), and the last one is PK.root. The secret value which '
         'is hashed along the chain never drives a branch: the targets slhdsa_chain (secret input, public number of steps) '
         'and slhdsa_wots_sign (secret seed, public message) are reported secure without any suppression.')
DIGEST = ('In the layer 0 the message is the FORS public key, which the verifier recomputes from the signature '
          '(slhdsa_fors_pk_from_sig, algorithms 17 and 20 of FIPS 205). ')
PATHS = ('This function recomputes a root from a node and its authentication path, exactly as the verifier does, on values '
         'which are all in the signature. Its branch (left or right child) is on a bit of a FORS index or of the leaf index, '
         'which are bits of the message digest H_msg(R, PK.seed, PK.root, M). The digest is poisoned because '
         'R = PRF_msg(SK.prf, opt_rand, M) and PK.root depend on the secret seeds, but R is the first n bytes of the '
         'signature and PK.root is in the public key: the verifier computes the same digest (algorithm 20 of FIPS 205).')


def suppression(ident, target_name, function, reason):
    return {'id': ident, 'tool': 'timecop', 'target': target_name, 'function': function, 'leak_class': 'control-flow',
            'reason': reason, 'reviewed_by': 'library authors'}


SUPPRESSIONS = [
    suppression('slhdsa-ht-sign-chain-length', 'slhdsa_ht_sign', 'slhdsa_chain', ROOTS),
    suppression('slhdsa-sign-internal-chain-length', 'slhdsa_sign_internal', 'slhdsa_chain', DIGEST + ROOTS),
    suppression('slhdsa-sign-internal-path-side', 'slhdsa_sign_internal', 'slhdsa_root_from_authentication_path', PATHS),
    suppression('slhdsa-sign-chain-length', 'slhdsa_sign', 'slhdsa_chain', DIGEST + ROOTS),
    suppression('slhdsa-sign-path-side', 'slhdsa_sign', 'slhdsa_root_from_authentication_path', PATHS),
]

PUBLIC = 'public data only'
NOT_TESTED = {
    'slhdsa_address_set_layer': PUBLIC, 'slhdsa_address_set_tree': PUBLIC, 'slhdsa_address_set_type_and_clear': PUBLIC,
    'slhdsa_address_set_key_pair': PUBLIC, 'slhdsa_address_get_key_pair': PUBLIC, 'slhdsa_address_set_chain': PUBLIC,
    'slhdsa_address_set_tree_height': PUBLIC, 'slhdsa_address_set_hash': PUBLIC, 'slhdsa_address_set_tree_index': PUBLIC,
    'slhdsa_address_get_tree_index': PUBLIC,
    'slhdsa_wots_pk_from_sig': PUBLIC, 'slhdsa_xmss_pk_from_sig': PUBLIC, 'slhdsa_ht_verify': PUBLIC,
    'slhdsa_fors_pk_from_sig': PUBLIC, 'slhdsa_verify_internal': PUBLIC, 'slhdsa_verify': PUBLIC,
}
