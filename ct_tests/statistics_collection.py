#!/usr/bin/env python3
"""Runs inside the toolchain container (started by run_statistics_collection.sh): dudect (statistics only) and RTLF
on every file of a collection made with variants or repetitions.

usage: statistics_collection.py <controls|investigation> <jobs>
/repo = this repository (read only), /toolchain = the toolchain (read only), /work = a fresh output directory.
It writes /work/statistics.json: one entry per file, with the verdicts printed by the tools.
"""
import csv
import gzip
import json
import os
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

sys.path.insert(0, '/repo/ct_tests')
from collect_statistics import dudect_result, rtlf_result   # noqa: E402

EP = '/repo/ct_tests/entry_points'
# the checkout of the toolchain mounted on /toolchain when there is one, otherwise the one which the image contains
CT_TOOLS = '/toolchain/ct-tools' if os.path.isdir('/toolchain/ct-tools') else '/tii_dast/ct-tools'
TOOL = ['python3', CT_TOOLS + '/tiicttools.py', 'ct-tests']


def main():
    name, jobs = sys.argv[1], int(sys.argv[2])
    source = '/repo/ct_tests/measurements_' + name
    rows = [r for r in csv.DictReader(open(os.path.join(source, 'index.csv'))) if int(r['measurements'] or 0)]
    rule = json.load(open('/repo/ct_tests/rtlf_delta.json'))
    os.makedirs('/work/lib', exist_ok=True)
    # the statistics harness does not call the library, but the toolchain links it
    subprocess.run('gcc -g -O2 -fPIC -shared -I/repo -o /work/lib/libctalgo.so /repo/src/*/*.c', shell=True, check=True)
    todo = []
    for r in rows:
        r['key'] = '%s__%s__run%s' % (r['target'], r['variant'], r['run'])
        group = '/work/%s_run%s' % (r['variant'], r['run'])
        os.makedirs(group + '/csv', exist_ok=True)
        os.makedirs('/work/csv', exist_ok=True)
        path = os.path.join(source, r['variant'], r['module'], '%s_run%s_measurements.csv.gz' % (r['target'], r['run']))
        data = gzip.open(path, 'rb').read()
        open('%s/csv/%s_measurements.csv' % (group, r['target']), 'wb').write(data)   # the name which dudect expects
        open('/work/csv/%s_measurements.csv' % r['key'], 'wb').write(data)
        manifest = json.load(open('%s/rtlf/%s.json' % (EP, r['module'])))
        r['alpha'], r['bootstrap'] = manifest['alpha'], manifest['bootstrap_samples']
        r['delta'] = manifest['targets'][r['target']]['delta']
        for kind, directory in (('default', 'rtlf'), ('noise_floor', 'rtlf_noise_floor')):
            os.makedirs('/work/' + directory, exist_ok=True)
            todo.append((r, directory, r['delta'][kind]))
    # dudect, statistics only, for each variant and repetition, module and batch size
    groups = {}
    for r in rows:
        groups.setdefault((r['variant'], r['run'], r['module'], r['batch_size']), []).append(r['target'])
    resume = bool(os.environ.get('CT_RESUME'))   # in the directory of an interrupted run: only what is missing is run
    for (variant, run, module, n), targets in sorted(groups.items()):
        d = '/work/%s_run%s/dudect_n%s' % (variant, run, n)
        if resume and all(os.path.isfile('%s/dudect/%s/%s.log' % (d, t, t)) for t in targets):
            continue
        os.makedirs(d, exist_ok=True)
        log = open('%s/../dudect_%s_n%s.log' % (d, module, n), 'w')
        subprocess.run(TOOL + ['--entry_point', '%s/dudect/%s.json' % (EP, module), '--tools', 'dudect', '--target_basename'] + targets +
                       ['--path_to_library', '/work/lib', '--path_to_includes', '/repo', '/repo/ct_tests/wrappers', '--libraries', 'ctalgo',
                        '--jobs', str(jobs), '--dudect_mode', 'statistics', '--dudect_measurements_file', '/work/%s_run%s/csv/' % (variant, run),
                        '--additional_tool_options', 'measurements=%s' % n, 'timeout=600'], cwd=d, stdout=log, stderr=log)

    def rtlf(job):
        r, directory, delta = job
        path = '/work/%s/%s_measurements.csv.toolchain.log' % (directory, r['key'])
        if resume and os.path.isfile(path) and 'exceeded 1800s' not in open(path).read() \
                and os.path.isfile('/work/%s/%s_measurements.log' % (directory, r['key'])):
            return
        log = open('/work/%s/%s_measurements.csv.toolchain.log' % (directory, r['key']), 'w')
        subprocess.run(TOOL + ['--tools', 'rtlf', '--input_file', '/work/csv/%s_measurements.csv' % r['key'], '--output_folder', '/work/' + directory,
                               '--alpha', str(r['alpha']), '--b', str(r['bootstrap']), '--delta', str(delta)],
                       cwd='/tii_dast', env=dict(os.environ, R_PROFILE_USER='/repo/ct_tests/rtlf_seed.R'), stdout=log, stderr=log)

    print('RTLF: %d runs' % len(todo), flush=True)
    with ThreadPoolExecutor(jobs) as pool:
        list(pool.map(rtlf, todo))
    out = {'collection': name, 'delta_rule': {k: rule[k] for k in ('rule', 'A_ticks', 'B_per_tick_of_median')}, 'files': []}
    for r in rows:
        entry = {'target': r['target'], 'module': r['module'], 'claim': r['claim'], 'variant': r['variant'], 'run': int(r['run']),
                 'measurements': int(r['measurements']), 'batch_size': int(r['batch_size']), 'median_ticks': int(r['median_ticks']),
                 'dudect': dudect_result('/work/%s_run%s' % (r['variant'], r['run']), r['target'], r['batch_size']),
                 'rtlf': rtlf_result('/work', r['key']), 'rtlf_noise_floor': rtlf_result('/work', r['key'], 'rtlf_noise_floor')}
        out['files'].append(entry)
    json.dump(out, open('/work/statistics.json', 'w'), indent=1)
    count = lambda tool, verdict: sum(1 for e in out['files'] if e[tool]['verdict'] == verdict)
    print('%s: %d files; dudect: %d leak; RTLF (Delta 0.01): %d difference, %d error; RTLF (noise floor): %d difference, %d error' % (
        name, len(rows), count('dudect', 'leak'), count('rtlf', 'difference'), count('rtlf', 'error'),
        count('rtlf_noise_floor', 'difference'), count('rtlf_noise_floor', 'error')))


if __name__ == '__main__':
    main()
