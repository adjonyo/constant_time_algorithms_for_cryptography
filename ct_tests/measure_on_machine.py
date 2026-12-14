#!/usr/bin/env python3
"""Collect the timing measurements of every target with the dudect harness of the ct-fuzzing-toolchain,
in its mode "measurements only". This script runs ON THE MEASUREMENT MACHINE (it is started by measure_remote.sh).

usage: measure_on_machine.py <base directory> [--core CORE] [--cap SECONDS] [--modules m1 m2 ...] [--targets t1 ...]

<base>/repo        a copy of this repository
<base>/toolchain   a copy of the toolchain project, with ct-tools/dudect.py patched by patch_dudect_taskset.py
<base>/pydeps      Python modules needed by the toolchain and not installed on the machine
<base>/work        build directories (created)
<base>/out         results (created): measurements/<module>/<target>_measurements.csv.gz, index.csv, environment.txt

Two phases, never mixed:
  1. build: for each module, the shared library (same flags as the constant-time tests) and the harnesses of all
     its targets, for the three batch sizes below. No measurement runs during this phase.
  2. measure: the targets one after the other, each harness pinned with taskset to the isolated core CORE.
     No compiler runs during this phase; the only other processes of this script are the toolchain (which waits)
     and gzip (between two measurements), on the system cores.

The batch size (measurements=N of the toolchain) is fixed when a harness is compiled, and a harness only writes
whole batches, so a slow function needs a smaller batch. For each target, a short probe (2 batches of 100, at
most 6 seconds) gives the cost of one call, and the batch size and the number of batches are chosen so that the
collection takes at most about CAP seconds:
    N = 1000, 101 batches   when 101,000 calls fit in the budget
    N = 100,  2 to 1010 batches   otherwise, when at least 2 batches fit
    N = 20,   2 or more batches   for the slowest functions (the probe of this size is kept when only 2 fit)
The timeout of the toolchain (the cap) stops a collection which is longer than planned: the file then holds
the batches completed so far.

Two kinds of targets are not measured, and are listed in the index with the reason (column harness):
  - the targets without any argument filled with random data: the toolchain cannot build two classes of inputs;
  - the targets whose generated harness reads an argument outside the block of the measurement
    (see out_of_block_arguments below): their inputs would not be the two classes.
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


POINTER = re.compile(r'^\s*(u?int(8|16|32|64)_t) \*(\w+) = \(\1 \*\)data \+ (.*);')


def out_of_block_arguments(harness):
    """Arguments which a generated harness reads outside the block of random data of a measurement.

    The harness gives each random array argument an address inside the block of the measurement:
        T *x = (T *)data + <offset in bytes>;
    The offset is added to a pointer to T, so that it is multiplied by sizeof(T): for an argument which is not
    the first one and whose elements are wider than a byte, the address is beyond the argument's own bytes, in the
    blocks of the following measurements (and, for the last measurements of a batch, beyond the buffer).
    The inputs of such a target are not the two classes: the target is not measured.
    """
    found = []
    for line in open(harness):
        m = POINTER.match(line)
        if m and m.group(4).strip() != '0' and m.group(2) != '8':
            found.append(m.group(3))
    return found


def sh(cmd, cwd=None, env=None, log=None):
    p = subprocess.run(cmd, cwd=cwd, env=env, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
    if log is not None:
        log.write('$ ' + ' '.join(cmd) + '\n' + p.stdout + '\n')
        log.flush()
    return p.returncode, p.stdout


class Collector:
    def __init__(self, base, core, cap):
        self.base = os.path.abspath(base)
        self.repo = os.path.join(self.base, 'repo')
        self.tool = os.path.join(self.base, 'toolchain', 'ct-tools', 'tiicttools.py')
        self.work = os.path.join(self.base, 'work')
        self.out = os.path.join(self.base, 'out')
        self.core = core
        self.cap = cap
        self.env = dict(os.environ, PYTHONPATH=os.path.join(self.base, 'pydeps'))
        os.makedirs(self.work, exist_ok=True)
        os.makedirs(self.out, exist_ok=True)
        self.log = open(os.path.join(self.out, 'collection.log'), 'a')

    def say(self, *a):
        line = time.strftime('%H:%M:%S ') + ' '.join(str(x) for x in a)
        print(line, flush=True)
        self.log.write(line + '\n')
        self.log.flush()

    def common(self, module):
        w = os.path.join(self.work, module)
        return ['python3', self.tool, 'ct-tests', '--entry_point', os.path.join(w, 'entry_point.json'),
                '--tools', 'dudect', '--path_to_library', os.path.join(w, 'lib'),
                '--path_to_includes', self.repo, os.path.join(self.repo, 'ct_tests', 'wrappers'),
                '--libraries', 'ctalgo', '--dudect_mode', 'measurements']

    # ---------------- phase 1: build ----------------
    def build(self, module):
        w = os.path.join(self.work, module)
        os.makedirs(os.path.join(w, 'lib'), exist_ok=True)
        rc, out = sh(['python3', os.path.join(self.repo, 'ct_tests', 'make_entry_point.py'), w, module], log=self.log)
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
        entry = json.load(open(os.path.join(w, 'entry_point.json')))['targets']
        # the harness of the toolchain builds its two classes from the arguments listed in 'random_data':
        # a target without any has no harness (the two classes would be the same input) and is not measured
        for t in claims:
            claims[t]['measurable'] = bool(entry[t]['random_data'])
        measurable = [t for t in claims if claims[t]['measurable']]
        for n in BATCH_SIZES:
            d = os.path.join(w, 'n%d' % n)
            os.makedirs(d, exist_ok=True)
            rc, out = sh(self.common(module) + ['--target_basename'] + measurable +
                         ['--jobs', '3', '--run', 'no', '--additional_tool_options', 'measurements=%d' % n],
                         cwd=d, env=self.env, log=self.log)
            missing = [t for t in measurable if not os.path.isfile(os.path.join(d, 'dudect', t, t))]
            assert rc == 0 and not missing, 'build of %s (N=%d) failed: %s\n%s' % (module, n, missing, out[-3000:])
        for t in claims:
            claims[t]['harness'] = 'none: no argument is filled with random data'
            if claims[t]['measurable']:
                bad = out_of_block_arguments(os.path.join(w, 'n%d' % BATCH_SIZES[0], 'dudect', t, t + '.c'))
                claims[t]['harness'] = ('invalid: read outside the block of the measurement: ' + ' '.join(bad)) if bad else 'ok'
                claims[t]['measurable'] = not bad
        self.say('built', module, len(measurable), 'harnesses for', len(claims), 'targets,',
                 sum(1 for t in claims if claims[t]['harness'].startswith('invalid')), 'of them invalid')
        return claims

    # ---------------- phase 2: measure ----------------
    def run(self, module, target, n, batches, timeout, path):
        """One call of the toolchain: one target, measurements only, pinned with taskset to the isolated core."""
        if os.path.exists(path):
            os.remove(path)
        d = os.path.join(self.work, module, 'n%d' % n)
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

    def measure(self, module, target):
        tmp = os.path.join(self.work, module, 'csv')
        os.makedirs(tmp, exist_ok=True)
        final = os.path.join(tmp, target + '_measurements.csv')
        probe_path = os.path.join(tmp, target + '_probe.csv')
        n, batches, r = None, None, None
        probe = self.run(module, target, 100, 2, 6, probe_path)
        if len(probe['ticks']) == 198:
            cost = sum(probe['ticks']) / len(probe['ticks']) / NOMINAL_TICKS_PER_SECOND
            budget = 0.75 * self.cap
            if 1000 * TARGET_MEASUREMENTS * cost <= budget:
                n, batches = 1000, TARGET_MEASUREMENTS
            elif 200 * cost <= budget:
                n, batches = 100, min(1010, int(budget / (100 * cost)))
        if n is None:
            # slow function: probe with batches of 20, with a larger time limit
            probe = self.run(module, target, 20, 2, int(2.5 * self.cap), probe_path)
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
            r = self.run(module, target, n, batches, self.cap, final)
        if os.path.exists(probe_path):
            os.remove(probe_path)
        count = len(r['ticks'])
        row = {'module': module, 'target': target, 'batch_size': n, 'batches_requested': batches,
               'batches_collected': count // (n - 1), 'measurements': count, 'static': r['static'], 'random': r['random'],
               'median_ticks': sorted(r['ticks'])[count // 2] if count else '', 'seconds': '%.1f' % r['seconds'],
               'stopped_by_timeout': int(r['timed_out'])}
        if count:
            dest = os.path.join(self.out, 'measurements', module)
            os.makedirs(dest, exist_ok=True)
            with open(os.path.join(dest, target + '_measurements.csv.gz'), 'wb') as f:
                subprocess.run(['gzip', '-9', '-n', '-c', final], stdout=f, check=True)
            os.remove(final)
        self.say('measured', module, target, 'N=%d' % n, 'batches=%d/%d' % (row['batches_collected'], batches),
                 'measurements=%d' % count, 'median=%s' % row['median_ticks'], '%.1fs' % r['seconds'])
        return row


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('base')
    ap.add_argument('--core', type=int, default=3)
    ap.add_argument('--cap', type=int, default=60)
    ap.add_argument('--modules', nargs='*')
    ap.add_argument('--targets', nargs='*')
    args = ap.parse_args()
    c = Collector(args.base, args.core, args.cap)
    modules = args.modules or sorted(f[:-3] for f in os.listdir(os.path.join(c.repo, 'ct_tests', 'targets')) if f.endswith('.py'))
    with open(os.path.join(c.out, 'environment.txt'), 'w') as f:
        f.write('date (UTC): %s\n' % time.strftime('%Y-%m-%d %H:%M', time.gmtime()))
        for cmd in (['gcc', '--version'], ['uname', '-srm'], ['taskset', '--version']):
            f.write(sh(cmd)[1].split('\n')[0] + '\n')
        f.write('isolated cores: %s\n' % open('/sys/devices/system/cpu/isolated').read().strip())
        f.write('measurement core: %d\nlibrary and harness flags: gcc %s\ntime cap per target: %d s\n' % (args.core, BUILD_FLAGS, args.cap))
    c.say('=== phase 1: build ===')
    claims = {m: c.build(m) for m in modules}
    c.say('=== phase 2: measure (sequential, taskset -c %d) ===' % args.core)
    fields = ['module', 'target', 'claim', 'batch_size', 'batches_requested', 'batches_collected', 'measurements',
              'static', 'random', 'median_ticks', 'seconds', 'stopped_by_timeout', 'harness']
    with open(os.path.join(c.out, 'index.csv'), 'w', newline='') as f:
        w = csv.DictWriter(f, fieldnames=fields, lineterminator='\n')
        w.writeheader()
        for m in modules:
            for t, claim in claims[m].items():
                if args.targets and t not in args.targets:
                    continue
                if claim['measurable']:
                    row = c.measure(m, t)
                else:
                    row = {'module': m, 'target': t, 'measurements': 0}
                    c.say('not measured', m, t, '(harness: %s)' % claim['harness'])
                row['claim'] = claim['expect']
                row['harness'] = claim['harness']
                w.writerow(row)
                f.flush()
    c.say('=== done ===')
    open(os.path.join(c.out, 'DONE'), 'w').write(time.strftime('%Y-%m-%d %H:%M:%S\n', time.gmtime()))


if __name__ == '__main__':
    main()
