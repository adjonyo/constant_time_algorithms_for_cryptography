#!/usr/bin/env python3
"""Generate the entry point and the policy of the ct-fuzzing-toolchain for one module (or for all of them).

usage: make_entry_point.py <output directory> <module> [<module> ...]
"""
import importlib
import json
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(HERE, 'targets'))

# flags used to compile the library under test and the harnesses: the results are valid for this build only
COMPILER = 'gcc'
COMPILATION_FLAGS = '-g -O2'
BINSEC_VISIBLE = ('control-flow', 'memory-access', 'variable-latency')


def load(module):
    mod = importlib.import_module(module)
    return mod.TARGETS, getattr(mod, 'SUPPRESSIONS', [])


def main():
    out = sys.argv[1]
    modules = sys.argv[2:]
    os.makedirs(out, exist_ok=True)
    entry = {'targets': {}, 'compilation_flags': COMPILATION_FLAGS, 'compiler': COMPILER}
    policy = {'version': 1,
              'library': 'constant_time_algorithms_for_cryptography',
              'description': 'Each constant-time function must be reported as secure; each variable-time '
                             'counterpart is a negative control and must be reported as leaking.',
              'declassification_policy': [
                  'Lengths, sizes, loop counters and parameter sets are public.',
                  'The single accept/reject bit of a rejection sampling on fresh randomness is public.',
                  'Values which are part of the output of a scheme (public keys, ciphertexts, signatures) are public.'],
              'targets': {}, 'suppressions': [], 'baseline': [],
              'gate': {'fail_on': 'open', 'unknown_is_failure': True, 'error_is_failure': True}}
    claims = {}
    names = set()
    for module in modules:
        targets, suppressions = load(module)
        for t in targets:
            assert t['name'] not in names, 'duplicate target ' + t['name']
            names.add(t['name'])
            entry['targets'][t['name']] = {
                'initialization': t['decl'],
                'function_call': t['call'],
                'return_type': t['ret'],
                'secret_arguments': t['secret'],
                'includes': t['includes'],
                'random_data': t['random'],
                'additional_block': None,
                'allocate_memory': None,
                'macro': t['macros'] or None,
            }
            if t['expect'] == 'leak':
                p = {'expect': 'leak', 'reason': t['reason'] or 'variable-time counterpart'}
                expected = {}
                if t['classes'] and 'timecop' in t['tools']:
                    expected['timecop'] = t['classes']
                bexp = t['binsec_expect'] or 'leak'
                if 'binsec' in t['tools'] and bexp == 'leak':
                    bc = t['binsec_classes'] if t['binsec_classes'] is not None else t['classes']
                    if bc:
                        expected['binsec'] = bc
                if expected:
                    p['expected_classes'] = expected
            else:
                p = {'expect': 'ct'}
            policy['targets'][t['name']] = p
            claims[t['name']] = {'module': module, 'expect': t['expect'], 'note': t['note'], 'reason': t['reason'],
                                 'tools': t['tools'], 'secret': t['secret'], 'call': t['call'],
                                 'binsec_expect': t['binsec_expect']}
        policy['suppressions'] += suppressions
    # the targets written with a construct which the optimising compiler translates without a leak
    # are also run on a build without optimisation, to see whether the leak appears there
    unoptimised = {'targets': {n: entry['targets'][n] for n, c in claims.items() if c['expect'] == 'no-leak-in-this-build'},
                   'compilation_flags': '-g -O0', 'compiler': COMPILER}
    json.dump(unoptimised, open(os.path.join(out, 'entry_point_O0.json'), 'w'), indent=1)
    # each tool is gated on the targets which declare it; Binsec is also run, without gating, on the other
    # targets, so that its output (usually 'unknown': exploration not completed) is recorded as well
    for tool in ('timecop', 'binsec'):
        with open(os.path.join(out, 'targets_%s.txt' % tool), 'w') as f:
            f.write(' '.join(n for n, c in claims.items() if tool in c['tools']))
    attempt = {'targets': {n: entry['targets'][n] for n, c in claims.items() if 'binsec' not in c['tools']},
               'compilation_flags': COMPILATION_FLAGS, 'compiler': COMPILER}
    json.dump(attempt, open(os.path.join(out, 'entry_point_binsec_attempt.json'), 'w'), indent=1)
    json.dump(entry, open(os.path.join(out, 'entry_point.json'), 'w'), indent=1)
    json.dump(policy, open(os.path.join(out, 'policy.json'), 'w'), indent=1)
    json.dump(claims, open(os.path.join(out, 'claims.json'), 'w'), indent=1)
    print(len(names), 'targets')


if __name__ == '__main__':
    main()
