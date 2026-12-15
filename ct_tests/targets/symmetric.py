from spec import target

# The expectations are the result of the runs of the tools (gcc -g -O2), and not only of the reading of the source:
# see the overrides at the end of the file for the targets on which a tool does not give the expected answer.

H = ['src/symmetric/symmetric.h', 'ctw_symmetric.h']
NCT = '_not_constant_time'
SBOX = 'S-box of AES read in a table at secret addresses'
BRANCHES = 'one branch per bit of the operands'
TAG = 'comparison of the tags with an early exit, and a branch on its result'

# declarations (the names are prefixed: they become global variables of the Binsec harness)
KEY = 'uint8_t sy_key[32] = {0}'
BLOCK_IN = 'uint8_t sy_plaintext[16] = {0}'
BLOCK_OUT = 'uint8_t sy_ciphertext[16] = {0}'
DATA_IN = 'uint8_t sy_input[40] = {0}'
DATA_OUT = 'uint8_t sy_output[40] = {0}'
IV = 'uint8_t sy_iv[12] = {0}'
AAD = 'uint8_t sy_associated_data[20] = {0}'
TAG_DECL = 'uint8_t sy_tag[16] = {0}'
MSG = 'uint8_t sy_message[64] = {0}'
MSG_LEN = 'size_t sy_message_len = 64'

TARGETS = []


def pair(name, call, decl, secret, classes, reason, ret='uint8_t', random=None, wrapper=False, **kw):
    """the constant-time function `name` and its sibling, tested with the same harness"""
    prefix = 'ctw_' if wrapper else ''
    TARGETS.append(target(name, 'ct', prefix + name + call, decl, secret, random=random, ret=ret, includes=H, **kw))
    TARGETS.append(target(name + NCT, 'leak', prefix + name + NCT + call, decl, secret, random=random, ret=ret, includes=H,
                          classes=classes, reason=reason, **kw))


def single(name, call, decl, secret, ret='uint8_t', random=None, **kw):
    """a function whose natural implementation is constant time: no sibling"""
    TARGETS.append(target(name, 'ct', name + call, decl, secret, random=random, ret=ret, includes=H, **kw))


# AES
pair('symmetric_aes_gf256_multiply', '(sy_a, sy_b);', ['uint8_t sy_a', 'uint8_t sy_b'], ['sy_a', 'sy_b'],
     ['control-flow'], BRANCHES)
pair('symmetric_aes_sbox', '(sy_x);', ['uint8_t sy_x'], ['sy_x'], ['memory-access'], SBOX)
pair('symmetric_aes_key_expansion', '(sy_round_keys, sy_key);', ['uint8_t sy_round_keys[240] = {0}', KEY], ['sy_key'],
     ['memory-access'], SBOX, wrapper=True)
pair('symmetric_aes_encrypt_block', '(sy_ciphertext, sy_plaintext, sy_key);', [BLOCK_OUT, BLOCK_IN, KEY],
     ['sy_plaintext', 'sy_key'], ['memory-access'], SBOX, wrapper=True)

# counter mode: the counter block is public
pair('symmetric_aes_ctr_increment', '(sy_counter, sy_counter_len);', ['uint8_t sy_counter[16] = {0}', 'uint8_t sy_counter_len = 16'],
     ['sy_counter'], ['control-flow'], 'the loop stops at the first byte without carry')
pair('symmetric_aes_ctr', '(sy_output, sy_input, sy_key, sy_counter_block);',
     [DATA_OUT, DATA_IN, KEY, 'uint8_t sy_counter_block[16] = {0}'], ['sy_input', 'sy_key'], ['memory-access'], SBOX,
     random=['sy_input', 'sy_key', 'sy_counter_block'], wrapper=True)

# CTR_DRBG: instantiation and one request; the entropy, hence the whole state, is secret
pair('symmetric_ctr_drbg', '(sy_output, sy_entropy);', ['uint8_t sy_output[48] = {0}', 'uint8_t sy_entropy[48] = {0}'],
     ['sy_entropy'], ['memory-access', 'control-flow'], SBOX + '; increment of the secret counter with an early exit',
     wrapper=True)

# GCM
pair('symmetric_gf128_multiply', '(sy_z, sy_x, sy_y);',
     ['uint8_t sy_z[16] = {0}', 'uint8_t sy_x[16] = {0}', 'uint8_t sy_y[16] = {0}'], ['sy_x', 'sy_y'],
     ['control-flow'], BRANCHES)
pair('symmetric_ghash_update', '(sy_y, sy_h, sy_input, sy_input_len);',
     ['uint8_t sy_y[16] = {0}', 'uint8_t sy_h[16] = {0}', DATA_IN, 'size_t sy_input_len = 40'], ['sy_y', 'sy_h'],
     ['control-flow'], BRANCHES + ' in the multiplication by the hash key', random=['sy_y', 'sy_h', 'sy_input'])
pair('symmetric_aes_gcm_encrypt', '(sy_output, sy_tag, sy_key, sy_iv, sy_associated_data, sy_input);',
     [DATA_OUT, TAG_DECL, KEY, IV, AAD, DATA_IN], ['sy_key', 'sy_input'], ['memory-access', 'control-flow'],
     SBOX + '; ' + BRANCHES + ' in GHASH', random=['sy_key', 'sy_iv', 'sy_associated_data', 'sy_input'], wrapper=True)
# a forgery: the ciphertext and the tag are public and arbitrary, the key is secret
pair('symmetric_aes_gcm_decrypt', '(sy_output, sy_key, sy_iv, sy_associated_data, sy_input, sy_tag);',
     [DATA_OUT, KEY, IV, AAD, DATA_IN, TAG_DECL], ['sy_key'], ['memory-access', 'control-flow'],
     TAG + '; ' + SBOX + '; ' + BRANCHES + ' in GHASH',
     random=['sy_key', 'sy_iv', 'sy_associated_data', 'sy_input', 'sy_tag'], wrapper=True)
# a valid ciphertext, produced by the wrapper: the key and the plaintext are secret
pair('symmetric_aes_gcm_round_trip', '(sy_output, sy_key, sy_iv, sy_associated_data, sy_input);',
     [DATA_OUT, KEY, IV, AAD, DATA_IN], ['sy_key', 'sy_input'], ['memory-access', 'control-flow'],
     TAG + '; ' + SBOX + '; ' + BRANCHES + ' in GHASH', random=['sy_key', 'sy_iv', 'sy_associated_data', 'sy_input'],
     wrapper=True, note='Encryption followed by the decryption of its output: the path of a valid tag.')

# ChaCha20 and Poly1305: naturally constant time
single('symmetric_chacha20_block', '(sy_block, sy_key, sy_block_counter, sy_nonce);',
       ['uint8_t sy_block[64] = {0}', KEY, 'uint32_t sy_block_counter = 1', 'uint8_t sy_nonce[12] = {0}'], ['sy_key'],
       random=['sy_key', 'sy_nonce'])
single('symmetric_chacha20', '(sy_output, sy_input, sy_input_len, sy_key, sy_block_counter, sy_nonce);',
       ['uint8_t sy_output[100] = {0}', 'uint8_t sy_input[100] = {0}', 'size_t sy_input_len = 100', KEY,
        'uint32_t sy_block_counter = 1', 'uint8_t sy_nonce[12] = {0}'], ['sy_input', 'sy_key'],
       random=['sy_input', 'sy_key', 'sy_nonce'])
single('symmetric_poly1305', '(sy_tag, sy_message, sy_message_len, sy_key);', [TAG_DECL, MSG, MSG_LEN, KEY],
       ['sy_message', 'sy_key'])
single('symmetric_chacha20_poly1305_encrypt',
       '(sy_output, sy_tag, sy_key, sy_nonce, sy_associated_data, sy_associated_data_len, sy_input, sy_input_len);',
       [DATA_OUT, TAG_DECL, KEY, 'uint8_t sy_nonce[12] = {0}', AAD, 'size_t sy_associated_data_len = 20', DATA_IN,
        'size_t sy_input_len = 40'], ['sy_key', 'sy_input'], random=['sy_key', 'sy_nonce', 'sy_associated_data', 'sy_input'])
# the cipher and the authenticator are the same in the two versions: only the verification of the tag differs
pair('symmetric_chacha20_poly1305_decrypt',
     '(sy_output, sy_key, sy_nonce, sy_associated_data, sy_associated_data_len, sy_input, sy_input_len, sy_tag);',
     [DATA_OUT, KEY, 'uint8_t sy_nonce[12] = {0}', AAD, 'size_t sy_associated_data_len = 20', DATA_IN,
      'size_t sy_input_len = 40', TAG_DECL], ['sy_key'], ['control-flow'], TAG,
     random=['sy_key', 'sy_nonce', 'sy_associated_data', 'sy_input', 'sy_tag'],
     note='A forgery: the ciphertext and the tag are public and arbitrary.')
pair('symmetric_chacha20_poly1305_round_trip', '(sy_output, sy_key, sy_nonce, sy_associated_data, sy_input);',
     [DATA_OUT, KEY, 'uint8_t sy_nonce[12] = {0}', AAD, DATA_IN], ['sy_key', 'sy_input'], ['control-flow'], TAG,
     random=['sy_key', 'sy_nonce', 'sy_associated_data', 'sy_input'], wrapper=True,
     note='Encryption followed by the decryption of its output: the path of a valid tag.')

# SHA-2, HMAC, HKDF: naturally constant time. The inputs are secret, their lengths are public
single('symmetric_sha256', '(sy_digest, sy_message, sy_message_len);', ['uint8_t sy_digest[32] = {0}', MSG, MSG_LEN], ['sy_message'])
single('symmetric_sha512', '(sy_digest, sy_message, sy_message_len);', ['uint8_t sy_digest[64] = {0}', MSG, MSG_LEN], ['sy_message'])
single('symmetric_hmac_sha256', '(sy_digest, sy_key, sy_key_len, sy_message, sy_message_len);',
       ['uint8_t sy_digest[32] = {0}', KEY, 'size_t sy_key_len = 32', MSG, MSG_LEN], ['sy_key', 'sy_message'])
single('symmetric_hkdf_sha256', '(sy_output, sy_output_len, sy_key, sy_key_len, sy_salt, sy_salt_len, sy_info, sy_info_len);',
       ['uint8_t sy_output[64] = {0}', 'size_t sy_output_len = 64', KEY, 'size_t sy_key_len = 32',
        'uint8_t sy_salt[16] = {0}', 'size_t sy_salt_len = 16', 'uint8_t sy_info[8] = {0}', 'size_t sy_info_len = 8'],
       ['sy_key'], random=['sy_key', 'sy_salt', 'sy_info'])

# What the tools showed (first run, 2026-12-15).

# 1. The multiplication in GF(2^8) with a branch on each bit: the compiler unrolls the eight iterations and turns
#    the two short branches into masks and conditional moves. Both tools report it secure in this build.
for _t in TARGETS:
    if _t['name'] == 'symmetric_aes_gf256_multiply' + NCT:
        _t['expect'] = 'no-leak-in-this-build'
        _t['reason'] = ('branch on each bit of b, and on the bit of a which the doubling pushes out: '
                        'the compiler turns these short branches into masks and conditional moves')

# 2. The constant-time AES computes its S-box: about 40 000 masked operations per block. The execution path is
#    longer than the limit of Binsec in the toolchain: these targets are gated with Timecop only.
BINSEC_LARGE = ('Binsec: exploration did not complete (unknown): the execution path is longer than the limit of '
                '1000000 instructions set by the toolchain (-sse-depth). The building blocks symmetric_aes_gf256_multiply, '
                'symmetric_aes_sbox and symmetric_aes_key_expansion are proved by Binsec separately')
BINSEC_UNKNOWN = ['symmetric_aes_encrypt_block', 'symmetric_aes_ctr', 'symmetric_ctr_drbg', 'symmetric_aes_gcm_encrypt',
                  'symmetric_aes_gcm_decrypt', 'symmetric_aes_gcm_round_trip']
# 3. Two variable-time targets on which Binsec does not report the early exit of the comparison of the tags.
BINSEC_OTHER = {
    'symmetric_chacha20_poly1305_decrypt' + NCT:
        'Binsec: unknown. Its solver does not decide, within its time limit, the two queries about the branch which '
        'compares the submitted tag with the output of Poly1305 (-fml-solver-timeout); the 907 other control-flow checks pass',
    'symmetric_chacha20_poly1305_round_trip' + NCT:
        'Binsec: secure, and this is exact for this path. The tag which is verified was computed by the wrapper from the '
        'same key: the two tags are equal for every value of the secrets, and the early exit is never taken. The leak of '
        'this function is on the path of a forgery (target symmetric_chacha20_poly1305_decrypt_not_constant_time). '
        'Timecop follows the data flow only, and reports the conditional jump on the bytes of the tag',
}
for _t in TARGETS:
    _extra = BINSEC_LARGE if _t['name'] in BINSEC_UNKNOWN else BINSEC_OTHER.get(_t['name'])
    if _extra:
        _t['tools'] = ['timecop']
        _t['note'] = (_t['note'] + ' ' if _t['note'] else '') + _extra
assert all(any(_t['name'] == n for _t in TARGETS) for n in BINSEC_UNKNOWN + list(BINSEC_OTHER))

NOT_TESTED = {
    'symmetric_ctr_drbg_instantiate': 'covered by the target symmetric_ctr_drbg, which calls it',
    'symmetric_ctr_drbg_generate': 'covered by the target symmetric_ctr_drbg, which calls it',
    'symmetric_sha256_init': 'no secret input',
    'symmetric_sha256_update': 'covered by symmetric_sha256, which calls it',
    'symmetric_sha256_final': 'covered by symmetric_sha256, which calls it',
}
