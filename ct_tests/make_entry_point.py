#!/usr/bin/env python3
"""Generate the entry points of the ct-fuzzing-toolchain, for the four tools, from the targets of the library.

usage: make_entry_point.py tree                     write ct_tests/entry_points/ (all the modules)
       make_entry_point.py check                    exit with 1 when ct_tests/entry_points/ is not what `tree` would write
       make_entry_point.py claims <directory> <module> [<module> ...]
                                                    write <directory>/claims.json, read by collect.py and collect_statistics.py

The tree is committed, and it is what the tools are run on: run.sh, run_statistics.sh and measure_on_machine.py
first run `check`, then give the files of ct_tests/entry_points/ to the toolchain. See ct_tests/entry_points/README.md.

  timecop/<module>.json          entry point of the gated run of Timecop
  timecop/<module>_O0.json       entry point of the run without optimisation (targets 'no-leak-in-this-build')
  binsec/<module>.json           entry point of the gated run of Binsec
  binsec/<module>_attempt.json   entry point of the run of Binsec which is recorded and not gated (targets too long for it)
  binsec/<module>_O0.json        as for Timecop
  policy/<module>.json           policy of the gate, for both tools
  dudect/<module>.json           entry point of the measurements (mode "measurements only" of the dudect harness): it is
                                 the entry point of the two statistical tools, dudect and RTLF, which analyse the same files
  dudect/<module>_runs.json      the collection of each target: batch size, batches, options, file (from measurements/index.csv)
  rtlf/<module>.json             the runs of RTLF on each file of measurements: parameters, the two values of Delta
The harnesses which the toolchain generated from these entry points are saved next to them by save_harnesses.py
(<tool>/harness/<module>/<target>.c).
"""
import csv
import importlib
import json
import math
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(HERE, 'targets'))
TREE = os.path.join(HERE, 'entry_points')

# flags used to compile the library under test and the harnesses: the results are valid for this build only
COMPILER = 'gcc'
COMPILATION_FLAGS = '-g -O2'
UNOPTIMISED_FLAGS = '-g -O0'
# parameters of RTLF (the toolchain runs SILENT.R under this name). Delta is the smallest difference of interest,
# in ticks: each file is analysed with the default of the toolchain, and with the noise floor of the measurement
# process, which make_delta.py derives from the control measurements (rtlf_delta.json)
RTLF_ALPHA = 0.05
RTLF_BOOTSTRAP = 10000
RTLF_DELTA_DEFAULT = 0.01
RTLF_SEED_FILE = 'ct_tests/rtlf_seed.R'
BINSEC_FEATURES = ['control-flow', 'memory-access', 'divisor', 'dividend']


def modules():
    return sorted(f[:-3] for f in os.listdir(os.path.join(HERE, 'targets')) if f.endswith('.py'))


def load(module):
    mod = importlib.import_module(module)
    return mod.TARGETS, getattr(mod, 'SUPPRESSIONS', [])


def entry_of(t, random):
    return {'initialization': t['decl'], 'function_call': t['call'], 'return_type': t['ret'],
            'secret_arguments': t['secret'], 'includes': t['includes'], 'random_data': random,
            'additional_block': None, 'allocate_memory': None, 'macro': t['macros'] or None}


def entry_point(targets, flags=COMPILATION_FLAGS, statistical=False):
    return {'targets': {t['name']: entry_of(t, t['stat_random'] if statistical else t['random']) for t in targets},
            'compilation_flags': flags, 'compiler': COMPILER}


def policy_of(module, targets, suppressions):
    policy = {'version': 1,
              'library': 'constant_time_algorithms_for_cryptography',
              'description': 'Each constant-time function must be reported as secure; each variable-time '
                             'counterpart is a negative control and must be reported as leaking.',
              'declassification_policy': [
                  'Lengths, sizes, loop counters and parameter sets are public.',
                  'The single accept/reject bit of a rejection sampling on fresh randomness is public.',
                  'Values which are part of the output of a scheme (public keys, ciphertexts, signatures) are public.'],
              'targets': {}, 'suppressions': list(suppressions), 'baseline': [],
              'gate': {'fail_on': 'open', 'unknown_is_failure': True, 'error_is_failure': True}}
    for t in targets:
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
    return policy


def claims_of(module, targets):
    return {t['name']: {'module': module, 'expect': t['expect'], 'note': t['note'], 'reason': t['reason'],
                        'tools': t['tools'], 'secret': t['secret'], 'call': t['call'],
                        'binsec_expect': t['binsec_expect']} for t in targets}


# ---------------------------------------------------------------- statistical tools: what was measured, and how

def read_index():
    path = os.path.join(HERE, 'measurements', 'index.csv')
    return list(csv.DictReader(open(path))) if os.path.isfile(path) else []


def read_json(*path):
    path = os.path.join(HERE, *path)
    return json.load(open(path)) if os.path.isfile(path) else None


def noise_floor_delta(rule, median_ticks):
    """Delta of RTLF for a target whose median is median_ticks: the noise floor of the measurement process,
    A + B * median rounded up to a whole tick (rule of ct_tests/make_delta.py, from the control measurements)."""
    return int(math.ceil(rule['A_ticks'] + rule['B_per_tick_of_median'] * median_ticks - 1e-9))


def dudect_runs(module, rows, collection):
    out = {'module': module,
           'what': 'Collection of the timing measurements of each target with the dudect harness of the toolchain, mode '
                   '"measurements only". One target at a time, harness pinned to one isolated core.',
           'entry_point': 'ct_tests/entry_points/dudect/%s.json' % module,
           'collection': collection or {},
           'toolchain_options': ['ct-tests', '--tools', 'dudect', '--dudect_mode', 'measurements', '--libraries', 'ctalgo',
                                 '--template', 'no', '--compilation', 'no', '--run', 'yes'],
           'targets': {}}
    for r in rows:
        if int(r['measurements'] or 0) == 0:
            out['targets'][r['target']] = {'measured': False, 'reason': r['harness'] or 'no measurement'}
            continue
        out['targets'][r['target']] = {
            'measured': True,
            'batch_size': int(r['batch_size']),                # --additional_tool_options measurements=<batch_size>
            'batches_requested': int(r['batches_requested']),  # --dudect_batches
            'batches_collected': int(r['batches_collected']),
            'measurements': int(r['measurements']), 'static': int(r['static']), 'random': int(r['random']),
            'median_ticks': int(r['median_ticks']), 'seconds': float(r['seconds']),
            'stopped_by_timeout': bool(int(r['stopped_by_timeout'])),
            'measurements_file': 'ct_tests/measurements/%s/%s_measurements.csv.gz' % (module, r['target'])}
    return out


def rtlf_runs(module, rows, rule):
    out = {'module': module,
           'what': 'Runs of RTLF (SILENT.R, through the toolchain: ct-tests --tools rtlf) on the saved measurements. The entry point '
                   'of RTLF is the one of the measurements, shared with dudect: the harness generated from it produced the files. '
                   'The analysis itself takes no entry point, only a file. Each file is analysed twice, with the two values of Delta.',
           'entry_point': 'ct_tests/entry_points/dudect/%s.json' % module,
           'harnesses': 'ct_tests/entry_points/dudect/harness/%s/' % module,
           'alpha': RTLF_ALPHA, 'bootstrap_samples': RTLF_BOOTSTRAP, 'seed_file': RTLF_SEED_FILE,
           'delta_default': RTLF_DELTA_DEFAULT,
           'delta_noise_floor_rule': rule and {k: rule[k] for k in ('rule', 'A_ticks', 'B_per_tick_of_median')},
           'targets': {}}
    for r in rows:
        if int(r['measurements'] or 0) == 0:
            continue
        deltas = {'default': RTLF_DELTA_DEFAULT}
        if rule:
            deltas['noise_floor'] = noise_floor_delta(rule, int(r['median_ticks']))
        out['targets'][r['target']] = {
            'measurements_file': 'ct_tests/measurements/%s/%s_measurements.csv.gz' % (module, r['target']),
            'measurements': int(r['measurements']), 'median_ticks': int(r['median_ticks']), 'delta': deltas}
    return out


# ---------------------------------------------------------------- the tree

def dump(value):
    return json.dumps(value, indent=1) + '\n'


def tree_files():
    """{path relative to ct_tests/entry_points: content} for all the modules"""
    files = {}
    index = read_index()
    collection = read_json('measurements', 'collection.json')
    rule = read_json('rtlf_delta.json')
    names = set()
    for module in modules():
        targets, suppressions = load(module)
        for t in targets:
            assert t['name'] not in names, 'duplicate target ' + t['name']
            names.add(t['name'])
            assert set(t['stat_random']) <= set(d.split('=')[0].split('[')[0].split()[-1].lstrip('*') for d in t['decl']), t['name']
        gated = {tool: [t for t in targets if tool in t['tools']] for tool in ('timecop', 'binsec')}
        # the targets written with a construct which the optimising compiler translates without a leak
        # are also run on a build without optimisation, to see whether the leak appears there
        unoptimised = [t for t in targets if t['expect'] == 'no-leak-in-this-build']
        # Binsec is also run, without gating, on the targets which do not declare it, so that its output
        # (usually 'unknown': exploration not completed) is recorded as well
        attempt = [t for t in targets if 'binsec' not in t['tools']]
        for tool in ('timecop', 'binsec'):
            files['%s/%s.json' % (tool, module)] = dump(entry_point(gated[tool]))
            if unoptimised:
                files['%s/%s_O0.json' % (tool, module)] = dump(entry_point(unoptimised, UNOPTIMISED_FLAGS))
        if attempt:
            files['binsec/%s_attempt.json' % module] = dump(entry_point(attempt))
        files['policy/%s.json' % module] = dump(policy_of(module, targets, suppressions))
        # the harness of dudect builds its two classes from the arguments of 'random_data': a target without any is left out
        files['dudect/%s.json' % module] = dump(entry_point([t for t in targets if t['stat_random']], statistical=True))
        by_name = {r['target']: r for r in index if r['module'] == module}
        if by_name:
            # one line per target, in the order of the targets; a target added since the collection has no measurement
            rows = [by_name.get(t['name'], {'target': t['name'], 'measurements': 0, 'harness': 'not measured yet'}) for t in targets]
            # a module measured in another collection than the others has its own metadata
            files['dudect/%s_runs.json' % module] = dump(dudect_runs(
                module, rows, read_json('measurements', 'collection_%s.json' % module) or collection))
            files['rtlf/%s.json' % module] = dump(rtlf_runs(module, rows, rule))
    return files


def write_tree():
    files = tree_files()
    for path, content in files.items():
        full = os.path.join(TREE, path)
        os.makedirs(os.path.dirname(full), exist_ok=True)
        if not os.path.isfile(full) or open(full).read() != content:
            open(full, 'w').write(content)
    for stale in stale_files(files):
        os.remove(os.path.join(TREE, stale))
    print('%d files in %s (%d targets)' % (len(files), os.path.relpath(TREE), sum(len(load(m)[0]) for m in modules())))


def stale_files(files):
    found = []
    for root, _, names in os.walk(TREE):
        for name in names:
            path = os.path.relpath(os.path.join(root, name), TREE)
            # (the saved harnesses and their manifest belong to save_harnesses.py)
            if path.endswith('.json') and path not in files and path != 'harness_manifest.json':
                found.append(path)
    return sorted(found)


def check_tree():
    files = tree_files()
    wrong = [p for p, content in files.items()
             if not os.path.isfile(os.path.join(TREE, p)) or open(os.path.join(TREE, p)).read() != content]
    wrong += stale_files(files)
    if wrong:
        print('ct_tests/entry_points is not up to date with ct_tests/targets (run: python3 ct_tests/make_entry_point.py tree):')
        for p in sorted(wrong):
            print('  ' + p)
        return 1
    print('ct_tests/entry_points is up to date (%d files)' % len(files))
    return 0


def main():
    command = sys.argv[1] if len(sys.argv) > 1 else ''
    if command == 'tree':
        write_tree()
    elif command == 'check':
        sys.exit(check_tree())
    elif command == 'claims' and len(sys.argv) > 3:
        claims = {}
        for module in sys.argv[3:]:
            claims.update(claims_of(module, load(module)[0]))
        os.makedirs(sys.argv[2], exist_ok=True)
        json.dump(claims, open(os.path.join(sys.argv[2], 'claims.json'), 'w'), indent=1)
        print(len(claims), 'targets')
    else:
        sys.exit(__doc__)


if __name__ == '__main__':
    main()
