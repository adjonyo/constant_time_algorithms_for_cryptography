from spec import target

H = ['src/sha3/sha3.h']
IN = 'uint8_t message[64] = {0}'
LEN = 'size_t msg_size = 64'
DEPTH = 'Binsec: the exploration is cut at the maximal depth of the toolchain (1000000 instructions) before the end (unknown).'


def h(name, out_decl, args, **kw):
    # the declarations are in the order of the arguments of the call
    return target(name, 'ct', '%s(%s);' % (name, args), [out_decl] + kw.pop('extra', []) + [IN, LEN], ['message'], includes=H, **kw)


# All the functions of this module are naturally constant time: they have no variable-time counterpart.
# The input is secret; its length is public.
TARGETS = [
    target('sha3_keccak_f1600', 'ct', 'sha3_keccak_f1600(state);', ['uint64_t state[25] = {0}'], ['state'], ret='void', includes=H),
    h('sha3_256', 'uint8_t digest[32] = {0}', 'digest, message, msg_size'),
    h('sha3_384', 'uint8_t digest[48] = {0}', 'digest, message, msg_size'),
    h('sha3_512', 'uint8_t digest[64] = {0}', 'digest, message, msg_size'),
    h('sha3_shake128', 'uint8_t digest[64] = {0}', 'digest, dgst_size, message, msg_size', extra=['size_t dgst_size = 64']),
    h('sha3_shake256', 'uint8_t digest[64] = {0}', 'digest, dgst_size, message, msg_size', extra=['size_t dgst_size = 64']),
]

NOT_TESTED = {
    'sha3_init': 'no secret input',
    'sha3_absorb': 'covered by the one-shot functions, which call it',
    'sha3_finalize': 'covered by the one-shot functions, which call it',
    'sha3_squeeze': 'covered by the one-shot functions, which call it',
}
