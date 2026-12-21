#!/usr/bin/env python3
"""Run again the statistical tools of the solutions of the series M, and compare the verdicts with the recorded ones.

usage: python3 exercises_solutions/tools/check_statistics.py [--id M15] [--jobs 4] [--keep-going]

It reads exercises_solutions/measurement/statistical_runs.json. Every run is dudect in its mode "statistics only"
or RTLF, on a file of measurements committed in ct_tests/ (nothing is measured here). The tools run in the image
of the toolchain, with the commands of ct_tests/entry_points/README.md ("Running one target by hand"); the outputs
go to exercises/build/statistics (ignored by git). RTLF takes about one minute per run.

environment: CT_TOOLCHAIN (default: ../adjonyok-project), CT_IMAGE (default: olivierkoffi/ct-fuzzing-toolchain:2026-12-21)
exit status: 0 if every verdict (and every recorded value) is the expected one, 1 otherwise, 2 if Docker is missing.
"""
import json
import os
import re
import shlex
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.abspath(os.path.join(HERE, '..', '..'))
MANIFEST = os.path.join(REPO, 'exercises_solutions', 'measurement', 'statistical_runs.json')
WORK = os.path.join(REPO, 'exercises', 'build', 'statistics')
MEAS = re.compile(r'meas:\s*([0-9.]+) M, max t:\s*([-+0-9.a-z]+), max tau:')


def script(manifest, runs, jobs):
    """The shell script run in the container: /repo, /toolchain (read only) and /work."""
    lines = ['set -e', 'cd /work', 'mkdir -p lib',
             'CT_TOOLS=/toolchain/ct-tools; [ -d "$CT_TOOLS" ] || CT_TOOLS=/tii_dast/ct-tools; export CT_TOOLS',
             # the statistics program of dudect does not call the library, but the toolchain links it
             'gcc -g -O2 -fPIC -shared -I/repo -I/repo/ct_tests/wrappers -o lib/libctalgo.so /repo/src/*/*.c '
             '/repo/ct_tests/wrappers/ctw_*.c',
             'EP=/repo/ct_tests/entry_points']
    rtlf = []
    for i, run in runs:
        d = 'run%02d' % i
        csv = '%s/csv/%s_measurements.csv' % (d, run['target'])
        lines.append('mkdir -p %s/csv %s/rtlf && gzip -dc /repo/%s > %s' % (d, d, run['measurements_file'], csv))
        if run['tool'] == 'dudect':
            lines.append(
                '(cd %s && python3 $CT_TOOLS/tiicttools.py ct-tests --entry_point $EP/dudect/%s.json --tools dudect '
                '--target_basename %s --path_to_library /work/lib --path_to_includes /repo /repo/ct_tests/wrappers '
                '--libraries ctalgo --base-dirs /repo/src --dudect_mode statistics --dudect_measurements_file /work/%s/csv/ '
                '--additional_tool_options measurements=%d timeout=600 > toolchain.log 2>&1) || true'
                % (d, run['module'], run['target'], d, run['batch_size']))
        else:
            rtlf.append('/work/%s %s %s' % (d, run['target'], run['delta']))
    if rtlf:
        lines.append("cat > rtlf_todo.txt <<'TODO'\n" + '\n'.join(rtlf) + '\nTODO')
        # RTLF is started from the directory of the image which holds its R scripts, with a fixed seed
        lines.append('cd /tii_dast && export R_PROFILE_USER=/repo/%s' % manifest['seed_file'])
        lines.append("cat /work/rtlf_todo.txt | xargs -P %d -L 1 sh -c 'python3 $CT_TOOLS/tiicttools.py ct-tests "
                     "--tools rtlf --input_file $0/csv/$1_measurements.csv --output_folder $0/rtlf "
                     "--alpha %s --b %s --delta $2 > $0/toolchain.log 2>&1 || true'"
                     % (jobs, manifest['alpha'], manifest['bootstrap_samples']))
    return '\n'.join(lines) + '\n'


def dudect_result(directory, target):
    path = os.path.join(directory, 'dudect', target, target + '.log')
    if not os.path.isfile(path):
        return {'verdict': 'error'}
    reports = [l.strip() for l in open(path, errors='replace') if l.strip().startswith('meas:')]
    out = {'last_line': reports[-1] if reports else ''}
    if any('not constant time' in l for l in reports):
        out['verdict'] = 'leak'
    elif reports and 'maybe constant time' in reports[-1]:
        out['verdict'] = 'no-evidence'
    else:
        out['verdict'] = 'not-enough'
    values = [m.group(2) for m in (MEAS.search(l) for l in reports) if m]
    if values:
        try:
            out['max_t'] = float(values[-1])
        except ValueError:
            out['max_t'] = values[-1]
    return out


def rtlf_result(directory, target):
    base = os.path.join(directory, 'rtlf', target + '_measurements')
    if not os.path.isfile(base + '_summary_results.json'):
        tail = ''
        if os.path.isfile(base + '.log'):
            tail = ' | '.join(l.strip() for l in open(base + '.log', errors='replace').read().strip().split('\n')[-3:])
        return {'verdict': 'error', 'output': tail}
    t = json.load(open(base + '_summary_results.json'))['test_result']
    return {'verdict': 'difference' if t['decision'] == 'Rejected' else 'no-difference', 'decision': t['decision'],
            'statistic': t['test_statistic'], 'threshold': t['threshold']}


def main():
    args = sys.argv[1:]
    only = args[args.index('--id') + 1] if '--id' in args else None
    jobs = int(args[args.index('--jobs') + 1]) if '--jobs' in args else 4
    manifest = json.load(open(MANIFEST))
    runs = [(i, r) for i, r in enumerate(manifest['runs']) if only in (None, r['id'])]
    toolchain = os.path.abspath(os.environ.get('CT_TOOLCHAIN', os.path.join(REPO, '..', 'adjonyok-project')))
    image = os.environ.get('CT_IMAGE', 'olivierkoffi/ct-fuzzing-toolchain:2026-12-21')
    if subprocess.run(['docker', 'image', 'inspect', image], capture_output=True).returncode != 0:
        print('Docker or the image %s is missing: nothing was run' % image)
        return 2
    os.makedirs(WORK, exist_ok=True)
    if not os.path.isdir(os.path.join(toolchain, 'ct-tools')):
        # without a checkout of the toolchain, an empty directory is mounted and the toolchain of the image is used
        toolchain = os.path.join(WORK, 'no_toolchain_checkout')
        os.makedirs(toolchain, exist_ok=True)
    with open(os.path.join(WORK, 'runs.sh'), 'w') as f:
        f.write(script(manifest, runs, jobs))
    command = ['docker', 'run', '--rm', '-v', REPO + ':/repo:ro', '-v', toolchain + ':/toolchain:ro', '-v', WORK + ':/work',
               '-w', '/work', image, 'sh', '/work/runs.sh']
    print('running %d run(s) in the image (%s)' % (len(runs), ' '.join(shlex.quote(c) for c in command[-3:])), flush=True)
    done = subprocess.run(command, capture_output=True, text=True)
    if done.returncode != 0:
        print(done.stdout[-2000:] + done.stderr[-2000:])
        return 1
    failures, results = 0, []
    for i, run in runs:
        directory = os.path.join(WORK, 'run%02d' % i)
        got = dudect_result(directory, run['target']) if run['tool'] == 'dudect' else rtlf_result(directory, run['target'])
        ok = all(got.get(k) == v for k, v in run['expected'].items())
        failures += not ok
        label = run['tool'] + (' Delta=%s' % run['delta'] if run['tool'] == 'rtlf' else '')
        print('%-4s %-4s %-16s %-56s %s' % ('ok' if ok else 'FAIL', run['id'], label, os.path.basename(run['measurements_file']),
                                          {k: got.get(k) for k in ('verdict', 'max_t', 'statistic', 'threshold') if k in got}))
        if not ok:
            print('     expected: %s' % run['expected'])
        results.append({'id': run['id'], 'tool': run['tool'], 'delta': run.get('delta'), 'target': run['target'],
                        'measurements_file': run['measurements_file'], 'result': got})
    json.dump(results, open(os.path.join(WORK, 'results.json'), 'w'), indent=1)
    print('%d run(s), %d failure(s)' % (len(runs), failures))
    return 1 if failures else 0


if __name__ == '__main__':
    sys.exit(main())
