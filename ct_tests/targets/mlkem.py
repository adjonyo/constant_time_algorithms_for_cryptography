from spec import target

H = ['ctw_mlkem.h']
DEPTH = 'Binsec: the exploration is cut at the maximal depth of the toolchain (1000000 instructions) before the end (unknown).'
POLY = 'int16_t a[256] = {0}'
SS = 'uint8_t shared_secret[32] = {0}'
# the secret decryption key has to be a valid one: the wrapper XORs the valid key of ctw_mlkem_data.h with the secret
# argument key_mask, which is not in `random` and therefore stays at zero (see ctw_mlkem.h)
# (for the statistical tools, mlkem_pke_decrypt has key_mask in stat_random: the class 'static' is the valid key, the
# class 'random' a random key; K-PKE.Decrypt is defined on any byte string of this length)
DK = 'uint8_t key_mask[1152] = {0}'
Z = 'uint8_t z[32] = {0}'
RHO = 'the seed rho of the public matrix is derived from the secret seed d, and it is then published in the encapsulation key'


def w(name, expect, args, decl, secret, call_name=None, **kw):
    return target(name, expect, 'ctw_%s(%s);' % (call_name or name, args), decl, secret, includes=H, **kw)


TIMECOP = ('timecop',)

TARGETS = [
    w('mlkem_byte_encode', 'ct', 'bytes, a', ['uint8_t bytes[384] = {0}', POLY], ['a']),
    w('mlkem_byte_decode', 'ct', 'a, bytes', [POLY, 'uint8_t bytes[384] = {0}'], ['bytes']),
    w('mlkem_sample_noise', 'ct', 'a, sigma', [POLY, 'uint8_t sigma[32] = {0}'], ['sigma'], tools=TIMECOP, note=DEPTH),
    # public-key encryption
    w('mlkem_pke_keygen', 'ct', 'd', ['uint8_t d[32] = {0}'], ['d'], tools=TIMECOP, note=DEPTH),
    w('mlkem_pke_encrypt', 'ct', 'message, randomness', ['uint8_t message[32] = {0}', 'uint8_t randomness[32] = {0}'],
      ['message', 'randomness'], tools=TIMECOP, note=DEPTH),
    w('mlkem_pke_decrypt', 'ct', 'message, key_mask', ['uint8_t message[32] = {0}', DK], ['key_mask'], random=[],
      stat_random=['key_mask'], tools=TIMECOP, note=DEPTH),
    # key generation: the two seeds are secret
    w('mlkem_keygen_internal', 'ct', 'd, z', ['uint8_t d[32] = {0}', Z], ['d', 'z'], tools=TIMECOP, note=DEPTH),
    w('mlkem_keygen_internal_not_constant_time', 'leak', 'd, z', ['uint8_t d[32] = {0}', Z], ['d', 'z'], tools=TIMECOP,
      classes=['memory-access'], reason='noise sampled with a table indexed by the secret bits; branch on the sign of the coefficients', note=DEPTH),
    # encapsulation: the message is secret, the encapsulation key is public
    w('mlkem_encaps_internal', 'ct', 'shared_secret, message', [SS, 'uint8_t message[32] = {0}'], ['message'], tools=TIMECOP, note=DEPTH),
    w('mlkem_encaps_internal_not_constant_time', 'leak', 'shared_secret, message', [SS, 'uint8_t message[32] = {0}'], ['message'],
      tools=TIMECOP, classes=['memory-access'], reason='message encoded with a branch on each bit; table-based sampler; compression with a division',
      note=DEPTH + ' In this build only the table-based sampler leaks: the branch of the encoding and the division of the compression are compiled without a leak.'),
    # decapsulation: the decryption key and z are secret, the ciphertext is public (valid, then with one bit flipped)
    w('mlkem_decaps_internal', 'ct', 'shared_secret, key_mask, z', [SS, DK, Z], ['key_mask', 'z'], random=['z'],
      tools=TIMECOP, note=DEPTH + ' Valid ciphertext.'),
    w('mlkem_decaps_internal_not_constant_time', 'leak', 'shared_secret, key_mask, z', [SS, DK, Z], ['key_mask', 'z'],
      random=['z'], tools=TIMECOP, classes=['control-flow'],
      reason='variable-time decoding, re-encryption and comparison; rejection key computed only on failure', note=DEPTH + ' Valid ciphertext.'),
    w('mlkem_decaps_internal__invalid_ciphertext', 'ct', 'shared_secret, key_mask, z', [SS, DK, Z], ['key_mask', 'z'],
      random=['z'], call_name='mlkem_decaps_internal_invalid_ciphertext', tools=TIMECOP, note=DEPTH + ' Ciphertext with one bit flipped.'),
    w('mlkem_decaps_internal_not_constant_time__invalid_ciphertext', 'leak', 'shared_secret, key_mask, z', [SS, DK, Z],
      ['key_mask', 'z'], random=['z'], call_name='mlkem_decaps_internal_not_constant_time_invalid_ciphertext', tools=TIMECOP,
      classes=['memory-access'], reason='variable-time decoding, re-encryption and comparison; rejection key computed only on failure',
      note=DEPTH + ' Ciphertext with one bit flipped. Timecop reports the table-based sampler only: Valgrind considers the values '
           'read from the table as defined, so that the taint is lost, and the early exit of the comparison, which happens in the '
           'first part of the ciphertext, is not reported.'),
]

SUPPRESSIONS = [
    {'id': 'MLKEM-1', 'tool': 'timecop', 'target': 'mlkem_*keygen*', 'function': 'mlkem_sample_ntt', 'leak_class': 'control-flow',
     'reason': 'Rejection sampling of the public matrix A: ' + RHO + '. In the key generation rho is computed from d, hence '
               'tainted, but it is a public value (FIPS 203, K-PKE.KeyGen).',
     'reviewed_by': 'library authors'},
]

NOT_TESTED = {
    'mlkem_sample_ntt': 'public data only (the seed of the public matrix)',
    'mlkem_check_encapsulation_key': 'public data only',
    'mlkem_check_decapsulation_key': 'public data only',
    'mlkem_encapsulation_key_byte_size': 'no secret input',
    'mlkem_decapsulation_key_byte_size': 'no secret input',
    'mlkem_ciphertext_byte_size': 'no secret input',
}
