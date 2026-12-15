#!/usr/bin/env python3
"""Collect the timing measurements of the targets with the dudect harness of the ct-fuzzing-toolchain,
in its mode "measurements only". This script runs ON THE MEASUREMENT MACHINE (it is started by measure_remote.sh).

usage: measure_on_machine.py <base directory> [--core CORE] [--cap SECONDS] [--modules m1 m2 ...] [--targets t1 ...]
                             [--variants v1 ...] [--repeat R] [--batches B] [--out NAME] [--source TEXT] [--toolchain TEXT]

<base>/repo        a copy of this repository
<base>/toolchain   a copy of the toolchain project (with the corrected harness generator, see measurements/README.md)
<base>/pydeps      Python modules needed by the toolchain and not installed on the machine
<base>/work        build directories (created)
<base>/<NAME>      results (created; NAME is 'out' by default): measurements/..., index.csv, environment.txt, collection.json

Two phases, never mixed:
  1. build: for each module, the shared library (same flags as the constant-time tests) and the harnesses of the
     selected targets, for the three batch sizes below, and for each variant. No measurement runs during this phase.
  2. measure: the targets one after the other, each harness pinned to the isolated core CORE.
     No compiler runs during this phase; the only other processes of this script are the toolchain (which waits)
     and gzip (between two measurements), on the system cores.

The entry point of a module is the committed file ct_tests/entry_points/dudect/<module>.json.

The batch size (measurements=N of the toolchain) is fixed when a harness is compiled, and a harness only writes
whole batches, so a slow function needs a smaller batch. For each target, a short probe (2 batches of 100, at
most 6 seconds) gives the cost of one call, and the batch size and the number of batches are chosen so that the
collection takes at most about CAP seconds:
    N = 1000, 101 batches   when 101,000 calls fit in the budget (--batches changes this number)
    N = 100,  2 to 1010 batches   otherwise, when at least 2 batches fit
    N = 20,   2 or more batches   for the slowest functions (the probe of this size is kept when only 2 fit)
The timeout of the toolchain (the cap) stops a collection which is longer than planned: the file then holds
the batches completed so far.

Variants. The harness of the toolchain gives the class 'static' an all-zero block of input and the class 'random'
a random block ('standard'). The other variants change one statement of the function prepare_inputs of the
generated harness, and nothing else; they are used as controls and to look at a difference:
    aa-zero       both classes are all zero       (A/A control: the two classes are the same input)
    aa-random     both classes are random         (A/A control: the two classes have the same distribution)
    fixed-random  class 'static' is one random block, drawn once and used for the whole collection
    ones          class 'static' is a block of bytes 0xFF
    recopy-random   class 'static' is one random block, as in fixed-random; a random block is copied out and copied
                  back: every block of the two classes is written last by a memcpy of the same size
    fixed-fixed     each class is one random block, drawn once for the whole collection: two different fixed inputs,
                  both written by a memcpy
    rewrite-random  the standard classes; a random block is written a second time (each byte with its own value),
                  as a zero block is by the harness: the two classes are then written last in the same way
The collection of the targets (the standard classes, once) writes measurements/<module>/<target>_measurements.csv.gz.
With variants or repetitions, the files are measurements/<variant>/<module>/<target>_run<k>_measurements.csv.gz.

A target whose entry point names no random argument has no harness and is not measured.
"""
import argparse
import csv
import glob
import json
import os
import re
import subprocess
import sys
import time

BATCH_SIZES = (1000, 100, 20)
TARGET_MEASUREMENTS = 101          # batches of 1000: 100,899 measurements (a batch of N gives N-1 measurements)
NOMINAL_TICKS_PER_SECOND = 1.9e9   # only used to plan the number of batches from the probe
BUILD_FLAGS = '-g -O2'

CLASS_TEST = 'if (classes[i] == 0) {'
ZERO_BLOCK = 'memset(input_data + (size_t)i * c->chunk_size, 0x00, c->chunk_size);'
LEAVE_RANDOM = '// leave random'
PREPARE = 'void prepare_inputs(dudect_config_t *c, uint8_t *input_data, uint8_t *classes) {'
VARIANTS = {
    'standard': [],
    'aa-zero': [(CLASS_TEST, 'if (1) { /* variant aa-zero: both classes are all zero */')],
    'aa-random': [(CLASS_TEST, 'if (0) { /* variant aa-random: both classes are random */')],
    'fixed-random': [(PREPARE, 'static uint8_t *ct_fixed_block = NULL; /* variant fixed-random */\n' + PREPARE + '\n'
                      '\tif (ct_fixed_block == NULL) {\n\t\tct_fixed_block = (uint8_t *) malloc(c->chunk_size);\n'
                      '\t\trandombytes_dudect(ct_fixed_block, c->chunk_size);\n\t}'),
                     (ZERO_BLOCK, 'memcpy(input_data + (size_t)i * c->chunk_size, ct_fixed_block, c->chunk_size);')],
    'ones': [(ZERO_BLOCK, 'memset(input_data + (size_t)i * c->chunk_size, 0xFF, c->chunk_size); /* variant ones */')],
    'recopy-random': [(PREPARE, 'static uint8_t *ct_fixed_block = NULL, *ct_copy_block = NULL; /* variant recopy-random */\n' + PREPARE + '\n'
                       '\tif (ct_fixed_block == NULL) {\n\t\tct_fixed_block = (uint8_t *) malloc(c->chunk_size);\n'
                       '\t\tct_copy_block = (uint8_t *) malloc(c->chunk_size);\n'
                       '\t\trandombytes_dudect(ct_fixed_block, c->chunk_size);\n\t}'),
                      (ZERO_BLOCK, 'memcpy(input_data + (size_t)i * c->chunk_size, ct_fixed_block, c->chunk_size);'),
                      (LEAVE_RANDOM, 'memcpy(ct_copy_block, input_data + (size_t)i * c->chunk_size, c->chunk_size);\n'
                       '\t\t\t\tmemcpy(input_data + (size_t)i * c->chunk_size, ct_copy_block, c->chunk_size);')],
    'fixed-fixed': [(PREPARE, 'static uint8_t *ct_fixed_block = NULL, *ct_other_block = NULL; /* variant fixed-fixed */\n' + PREPARE + '\n'
                     '\tif (ct_fixed_block == NULL) {\n\t\tct_fixed_block = (uint8_t *) malloc(c->chunk_size);\n'
                     '\t\tct_other_block = (uint8_t *) malloc(c->chunk_size);\n'
                     '\t\trandombytes_dudect(ct_fixed_block, c->chunk_size);\n'
                     '\t\trandombytes_dudect(ct_other_block, c->chunk_size);\n\t}'),
                    (ZERO_BLOCK, 'memcpy(input_data + (size_t)i * c->chunk_size, ct_fixed_block, c->chunk_size);'),
                    (LEAVE_RANDOM, 'memcpy(input_data + (size_t)i * c->chunk_size, ct_other_block, c->chunk_size);')],
    'rewrite-random': [(LEAVE_RANDOM, '{ /* variant rewrite-random: a random block is written again, as a zero block is */\n'
                        '\t\t\t\tvolatile uint8_t *ct_block = input_data + (size_t)i * c->chunk_size;\n'
                        '\t\t\t\tfor (size_t ct_k = 0; ct_k < c->chunk_size; ct_k++) ct_block[ct_k] = ct_block[ct_k];\n\t\t\t\t}')],
}

# the statement of a harness generated by a toolchain without the correction of the layout of the input block
UNCORRECTED = re.compile(r'^\s*\w+ \*?\w+ = \*?\(\w+ \*\)data \+ ', re.M)


def variant_source(source, variant):
    """The harness of a variant: the generated harness with one statement of prepare_inputs replaced."""
    for old, new in VARIANTS[variant]:
        assert source.count(old) == 1, 'statement not found in the generated harness: ' + old
        source = source.replace(old, new)
    return source


def sh(cmd, cwd=None, env=None, log=None):
    p = subprocess.run(cmd, cwd=cwd, env=env, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
    if log is not None:
        log.write('$ ' + ' '.join(cmd) + '\n' + p.stdout + '\n')
        log.flush()
    return p.returncode, p.stdout


class Collector:
    def __init__(self, base, core, cap, out, full_batches=TARGET_MEASUREMENTS):
        self.base = os.path.abspath(base)
        self.repo = os.path.join(self.base, 'repo')
        self.tool = os.path.join(self.base, 'toolchain', 'ct-tools', 'tiicttools.py')
        self.work = os.path.join(self.base, 'work')
        self.out = os.path.join(self.base, out)
        self.core = core
        self.cap = cap
        self.full_batches = full_batches
        self.plain = True   # the collection of the targets: one run of the standard classes, one file per target
        self.env = dict(os.environ, PYTHONPATH=os.path.join(self.base, 'pydeps'))
        os.makedirs(self.work, exist_ok=True)
        os.makedirs(self.out, exist_ok=True)
        self.log = open(os.path.join(self.out, 'collection.log'), 'a')

    def say(self, *a):
        line = time.strftime('%H:%M:%S ') + ' '.join(str(x) for x in a)
        print(line, flush=True)
        self.log.write(line + '\n')
        self.log.flush()

    def entry_point(self, module):
        return os.path.join(self.repo, 'ct_tests', 'entry_points', 'dudect', module + '.json')

    def common(self, module):
        w = os.path.join(self.work, module)
        return ['python3', self.tool, 'ct-tests', '--entry_point', self.entry_point(module),
                '--tools', 'dudect', '--path_to_library', os.path.join(w, 'lib'),
                '--path_to_includes', self.repo, os.path.join(self.repo, 'ct_tests', 'wrappers'),
                '--libraries', 'ctalgo', '--dudect_mode', 'measurements']

    def root(self, module, variant):
        w = os.path.join(self.work, module)
        return w if variant == 'standard' else os.path.join(w, variant)

    # ---------------- phase 1: build ----------------
    def build(self, module, selected, variants):
        w = os.path.join(self.work, module)
        os.makedirs(os.path.join(w, 'lib'), exist_ok=True)
        rc, out = sh(['python3', os.path.join(self.repo, 'ct_tests', 'make_entry_point.py'), 'claims', w, module], log=self.log)
        assert rc == 0, out
        sources = sorted(glob.glob(os.path.join(self.repo, 'src', '*', '*.c')))
        wrapper = os.path.join(self.repo, 'ct_tests', 'wrappers', 'ctw_%s.c' % module)
        if os.path.isfile(wrapper):
            sources.append(wrapper)
        # the library under test: same command as ct_tests/in_container.sh
        rc, out = sh(['gcc'] + BUILD_FLAGS.split() + ['-fPIC', '-shared', '-I' + self.repo,
                      '-I' + os.path.join(self.repo, 'ct_tests', 'wrappers'), '-o', os.path.join(w, 'lib', 'libctalgo.so')] + sources,
                     log=self.log)
        assert rc == 0, out
        claims = json.load(open(os.path.join(w, 'claims.json')))
        entry = json.load(open(self.entry_point(module)))
        assert entry['compilation_flags'] == BUILD_FLAGS, entry['compilation_flags']
        # the harness of the toolchain builds its two classes from the arguments listed in 'random_data':
        # a target without any is not in the entry point of dudect, has no harness and is not measured
        for t in claims:
            claims[t]['measurable'] = t in entry['targets']
            claims[t]['harness'] = 'ok' if claims[t]['measurable'] else 'none: no argument is filled with random data'
        measurable = [t for t in claims if claims[t]['measurable'] and (not selected or t in selected)]
        if not measurable:
            return claims
        for n in BATCH_SIZES:
            d = os.path.join(w, 'n%d' % n)
            os.makedirs(d, exist_ok=True)
            rc, out = sh(self.common(module) + ['--target_basename'] + measurable +
                         ['--jobs', '3', '--run', 'no', '--additional_tool_options', 'measurements=%d' % n],
                         cwd=d, env=self.env, log=self.log)
            missing = [t for t in measurable if not os.path.isfile(os.path.join(d, 'dudect', t, t))]
            assert rc == 0 and not missing, 'build of %s (N=%d) failed: %s\n%s' % (module, n, missing, out[-3000:])
            for t in measurable:
                source = open(os.path.join(d, 'dudect', t, t + '.c')).read()
                assert not UNCORRECTED.search(source), \
                    'the harness of %s computes an argument on a typed pointer: the toolchain is not the corrected one' % t
            for variant in variants:
                if variant == 'standard':
                    continue
                v = os.path.join(self.root(module, variant), 'n%d' % n)
                for t in measurable:
                    os.makedirs(os.path.join(v, 'dudect', t), exist_ok=True)
                    source = open(os.path.join(d, 'dudect', t, t + '.c')).read()
                    open(os.path.join(v, 'dudect', t, t + '.c'), 'w').write(variant_source(source, variant))
                rc, out = sh(self.common(module) + ['--target_basename'] + measurable +
                             ['--jobs', '3', '--template', 'no', '--compilation', 'yes', '--run', 'no',
                              '--additional_tool_options', 'measurements=%d' % n], cwd=v, env=self.env, log=self.log)
                missing = [t for t in measurable if not os.path.isfile(os.path.join(v, 'dudect', t, t))]
                assert rc == 0 and not missing, 'build of %s (%s, N=%d) failed: %s\n%s' % (module, variant, n, missing, out[-3000:])
        self.say('built', module, len(measurable), 'harnesses for', len(claims), 'targets, variants:', ' '.join(variants))
        return claims

    # ---------------- phase 2: measure ----------------
    def run(self, module, variant, target, n, batches, timeout, path):
        """One call of the toolchain: one target, measurements only, pinned to the isolated core."""
        if os.path.exists(path):
            os.remove(path)
        d = os.path.join(self.root(module, variant), 'n%d' % n)
        cmd = self.common(module) + ['--target_basename', target, '--template', 'no', '--compilation', 'no', '--run', 'yes',
                                     '--dudect_batches', str(batches), '--dudect_cpu_core', str(self.core),
                                     '--dudect_measurements_file', path,
                                     '--additional_tool_options', 'measurements=%d' % n, 'timeout=%d' % timeout]
        start = time.time()
        rc, out = sh(cmd, cwd=d, env=self.env, log=self.log)
        seconds = time.time() - start
        assert "pinned to CPU core %d" % self.core in out, out
        ticks, classes = [], [0, 0]
        if os.path.isfile(path):
            lines = open(path).read().split('\n')
            good = []
            for line in lines:
                name, _, value = line.partition(',')
                if name in ('static', 'random') and value.isdigit():
                    good.append(line)
                    ticks.append(int(value))
                    classes[name == 'random'] += 1
                elif line:
                    self.say('  incomplete line dropped in', target, repr(line))
            # a collection stopped by the timeout may end in the middle of the writing of a batch:
            # only whole batches are kept (a batch of N gives N-1 measurements)
            whole = len(good) - len(good) % (n - 1)
            if whole != len(good) or len(good) != len([l for l in lines if l]):
                self.say('  %s: %d measurements kept out of %d (whole batches only)' % (target, whole, len(good)))
                good, ticks = good[:whole], ticks[:whole]
                classes = [sum(1 for l in good if l.startswith('static')), sum(1 for l in good if l.startswith('random'))]
                open(path, 'w').write(''.join(l + '\n' for l in good))
        return {'ticks': ticks, 'static': classes[0], 'random': classes[1], 'seconds': seconds,
                'timed_out': 'stopped after the' in out}

    def measure(self, module, target, variant='standard', repetition=1):
        tmp = os.path.join(self.work, module, 'csv')
        os.makedirs(tmp, exist_ok=True)
        final = os.path.join(tmp, target + '_measurements.csv')
        probe_path = os.path.join(tmp, target + '_probe.csv')
        n, batches, r = None, None, None
        probe = self.run(module, variant, target, 100, 2, 6, probe_path)
        if len(probe['ticks']) == 198:
            cost = sum(probe['ticks']) / len(probe['ticks']) / NOMINAL_TICKS_PER_SECOND
            budget = 0.75 * self.cap
            if 1000 * self.full_batches * cost <= budget:
                n, batches = 1000, self.full_batches
            elif 200 * cost <= budget:
                n, batches = 100, min(1010, int(budget / (100 * cost)))
        if n is None:
            # slow function: probe with batches of 20, with a larger time limit
            probe = self.run(module, variant, target, 20, 2, int(2.5 * self.cap), probe_path)
            if len(probe['ticks']) == 38:
                cost = sum(probe['ticks']) / len(probe['ticks']) / NOMINAL_TICKS_PER_SECOND
                n, batches = 20, max(2, int(0.75 * self.cap / (20 * cost)))
                if batches == 2:
                    os.replace(probe_path, final)
                    r = probe
            else:
                n, batches, r = 20, 2, probe   # nothing, or less than two batches, within the limit
                if os.path.isfile(probe_path):
                    os.replace(probe_path, final)
        if r is None:
            r = self.run(module, variant, target, n, batches, self.cap, final)
        if os.path.exists(probe_path):
            os.remove(probe_path)
        count = len(r['ticks'])
        row = {'module': module, 'target': target, 'batch_size': n, 'batches_requested': batches,
               'batches_collected': count // (n - 1), 'measurements': count, 'static': r['static'], 'random': r['random'],
               'median_ticks': sorted(r['ticks'])[count // 2] if count else '', 'seconds': '%.1f' % r['seconds'],
               'stopped_by_timeout': int(r['timed_out']), 'variant': variant, 'run': repetition}
        if count:
            if self.plain:
                dest = os.path.join(self.out, 'measurements', module, target + '_measurements.csv.gz')
            else:
                dest = os.path.join(self.out, 'measurements', variant, module, '%s_run%d_measurements.csv.gz' % (target, repetition))
            os.makedirs(os.path.dirname(dest), exist_ok=True)
            with open(dest, 'wb') as f:
                subprocess.run(['gzip', '-9', '-n', '-c', final], stdout=f, check=True)
            os.remove(final)
        self.say('measured', module, target, variant, 'run=%d' % repetition, 'N=%d' % n, 'batches=%d/%d' % (row['batches_collected'], batches),
                 'measurements=%d' % count, 'median=%s' % row['median_ticks'], '%.1fs' % r['seconds'])
        return row


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('base')
    ap.add_argument('--core', type=int, default=3)
    ap.add_argument('--cap', type=int, default=60)
    ap.add_argument('--modules', nargs='*')
    ap.add_argument('--targets', nargs='*')
    ap.add_argument('--variants', nargs='*', default=['standard'], choices=sorted(VARIANTS))
    ap.add_argument('--repeat', type=int, default=1)
    ap.add_argument('--out', default='out')
    ap.add_argument('--batches', type=int, default=TARGET_MEASUREMENTS,
                    help='number of batches of 1000 of a fast function (default %d); a larger sample for the look at a difference' % TARGET_MEASUREMENTS)
    ap.add_argument('--source', default='')
    ap.add_argument('--toolchain', default='')
    args = ap.parse_args()
    c = Collector(args.base, args.core, args.cap, args.out, args.batches)
    rc, out = sh(['python3', os.path.join(c.repo, 'ct_tests', 'make_entry_point.py'), 'check'], log=c.log)
    assert rc == 0, out
    modules = args.modules or sorted(f[:-3] for f in os.listdir(os.path.join(c.repo, 'ct_tests', 'targets')) if f.endswith('.py'))
    environment = [('date (UTC)', time.strftime('%Y-%m-%d %H:%M', time.gmtime()))]
    for cmd in (['gcc', '--version'], ['uname', '-srm'], ['taskset', '--version']):
        environment.append((cmd[0], sh(cmd)[1].split('\n')[0]))
    environment += [('isolated cores', open('/sys/devices/system/cpu/isolated').read().strip()),
                    ('measurement core', str(args.core)), ('library and harness flags', 'gcc ' + BUILD_FLAGS),
                    ('time cap per target', '%d s' % args.cap), ('source', args.source), ('toolchain', args.toolchain),
                    ('variants', ' '.join(args.variants)), ('repetitions', str(args.repeat)),
                    ('batches of 1000 for a fast function', str(args.batches))]
    with open(os.path.join(c.out, 'environment.txt'), 'w') as f:
        f.write(''.join('%s: %s\n' % kv if kv[0] not in ('gcc', 'uname', 'taskset') else kv[1] + '\n' for kv in environment))
    json.dump({'date_utc': environment[0][1], 'compiler': environment[1][1], 'kernel': environment[2][1],
               'cpu_core': args.core, 'timeout_seconds': args.cap, 'flags': 'gcc ' + BUILD_FLAGS,
               'source': args.source, 'toolchain': args.toolchain}, open(os.path.join(c.out, 'collection.json'), 'w'), indent=1)
    c.say('=== phase 1: build ===')
    claims = {m: c.build(m, args.targets, args.variants) for m in modules}
    c.say('=== phase 2: measure (sequential, core %d) ===' % args.core)
    fields = ['module', 'target', 'claim', 'batch_size', 'batches_requested', 'batches_collected', 'measurements',
              'static', 'random', 'median_ticks', 'seconds', 'stopped_by_timeout', 'harness', 'variant', 'run']
    c.plain = args.variants == ['standard'] and args.repeat == 1
    if c.plain:
        fields = fields[:-2]   # the index of the collection of the targets has no column for the variants
    with open(os.path.join(c.out, 'index.csv'), 'w', newline='') as f:
        w = csv.DictWriter(f, fieldnames=fields, lineterminator='\n', extrasaction='ignore')
        w.writeheader()
        for repetition in range(1, args.repeat + 1):
            for m in modules:
                for t, claim in claims[m].items():
                    if args.targets and t not in args.targets:
                        continue
                    for variant in args.variants:
                        if claim['measurable']:
                            row = c.measure(m, t, variant, repetition)
                        else:
                            row = {'module': m, 'target': t, 'measurements': 0, 'variant': variant, 'run': repetition}
                            c.say('not measured', m, t, '(harness: %s)' % claim['harness'])
                        row['claim'] = claim['expect']
                        row['harness'] = claim['harness']
                        w.writerow(row)
                        f.flush()
    c.say('=== done ===')
    open(os.path.join(c.out, 'DONE'), 'w').write(time.strftime('%Y-%m-%d %H:%M:%S\n', time.gmtime()))


if __name__ == '__main__':
    main()
