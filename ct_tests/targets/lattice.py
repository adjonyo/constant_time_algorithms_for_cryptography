from spec import target

HW = ['ctw_lattice.h']
HL = ['src/lattice/lattice.h']
POLY = 'int16_t a[256] = {0}'
MSG = 'uint8_t message[32] = {0}'
FO = ['uint8_t shared_secret[32] = {0}', 'uint8_t rejection_secret[32] = {0}', 'uint8_t ciphertext[768] = {0}',
      'uint8_t reencrypted[768] = {0}', 'uint16_t ciphertext_byte_size = 768']


def w(name, expect, args, decl, secret, **kw):
    return target(name, expect, 'ctw_%s(%s);' % (name, args), decl, secret, includes=HW, **kw)


def d(name, expect, args, decl, secret, **kw):
    return target(name, expect, '%s(%s);' % (name, args), decl, secret, includes=HL, **kw)


TARGETS = [
    # compression: the number of bits d is public
    w('lattice_compress', 'ct', 'x, d', ['uint16_t x', 'uint8_t d = 4'], ['x'], ret='uint16_t'),
    w('lattice_compress_not_constant_time', 'no-leak-in-this-build', 'x, d', ['uint16_t x', 'uint8_t d = 4'], ['x'], ret='uint16_t',
      classes=['variable-latency'], reason='division of a secret numerator by the constant q (KyberSlash)'),
    d('lattice_decompress', 'ct', 'y, d', ['uint16_t y', 'uint8_t d = 4'], ['y'], ret='uint16_t'),
    # encoding of the message
    w('lattice_message_to_polynomial', 'ct', 'a, message', [POLY, MSG], ['message']),
    w('lattice_message_to_polynomial_not_constant_time', 'no-leak-in-this-build', 'a, message', [POLY, MSG], ['message'], classes=['control-flow'],
      reason='branch on each bit of the message'),
    w('lattice_polynomial_to_message', 'ct', 'message, a', [MSG, POLY], ['a']),
    w('lattice_polynomial_to_message_not_constant_time', 'no-leak-in-this-build', 'message, a', [MSG, POLY], ['a'], classes=['variable-latency'],
      reason='division of a secret numerator by the constant q (KyberSlash1)'),
    # sampling
    w('lattice_sample_centered_binomial', 'ct', 'a, random_bytes', [POLY, 'uint8_t random_bytes[128] = {0}'], ['random_bytes']),
    w('lattice_sample_centered_binomial_not_constant_time', 'leak', 'a, random_bytes', [POLY, 'uint8_t random_bytes[128] = {0}'],
      ['random_bytes'], classes=['memory-access'], reason='table indexed by the secret random bits'),
    w('lattice_sample_centered_binomial_eta3', 'ct', 'a, random_bytes', [POLY, 'uint8_t random_bytes[192] = {0}'], ['random_bytes']),
    w('lattice_sample_centered_binomial_eta3_not_constant_time', 'leak', 'a, random_bytes', [POLY, 'uint8_t random_bytes[192] = {0}'],
      ['random_bytes'], classes=['memory-access'], reason='table indexed by the secret random bits'),
    d('lattice_sample_gaussian', 'ct', 'random_bits', ['uint16_t random_bits'], ['random_bits'], ret='int16_t'),
    d('lattice_sample_gaussian_not_constant_time', 'leak', 'random_bits', ['uint16_t random_bits'], ['random_bits'], ret='int16_t',
      classes=['control-flow'], reason='the search of the table stops as soon as the entry is found'),
    # last step of the decapsulation: the re-encrypted ciphertext and the two keys are secret, the received ciphertext is public
    d('lattice_implicit_rejection', 'ct', 'shared_secret, rejection_secret, ciphertext, reencrypted, ciphertext_byte_size', FO,
      ['shared_secret', 'rejection_secret', 'reencrypted'], random=['shared_secret', 'rejection_secret', 'reencrypted', 'ciphertext']),
    d('lattice_implicit_rejection_not_constant_time', 'leak', 'shared_secret, rejection_secret, ciphertext, reencrypted, ciphertext_byte_size', FO,
      ['shared_secret', 'rejection_secret', 'reencrypted'], random=['shared_secret', 'rejection_secret', 'reencrypted', 'ciphertext'],
      classes=['control-flow'], reason='early-exit comparison, and branch on its result'),
]
