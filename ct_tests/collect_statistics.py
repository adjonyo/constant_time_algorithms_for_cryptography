#!/usr/bin/env python3
"""Collect, for each target of a module, the verdicts of dudect (statistics only) and of RTLF on the saved measurements.

usage (inside the container): collect_statistics.py <work directory> <module>
It reads <work>/claims.json, the index of the measurements, <work>/dudect_n<N>/dudect/<target>/<target>.log,
<work>/rtlf/<target>_measurements_summary_results.json (Delta = default of the toolchain) and
<work>/rtlf_noise_floor/... (Delta = noise floor of the controls), and writes <work>/statistics.json.
The verdicts are the ones printed by the tools: nothing is recomputed here.
"""
import csv
import json
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
MEAS = re.compile(r'meas:\s*([0-9.]+) M, max t:\s*([-+0-9.a-z]+), max tau: ([-+0-9.e]+|nan|inf)')


def dudect_result(work, name, batch_size):
    path = os.path.join(work, 'dudect_n%s' % batch_size, 'dudect', name, name + '.log')
    if not os.path.isfile(path):
        return {'verdict': 'error', 'output': '(no dudect output)'}
    lines = [l.strip() for l in open(path, errors='replace').read().split('\n') if l.strip()]
    reports = [l for l in lines if l.startswith('meas:')]
    read = [l for l in lines if l.startswith('statistics only:')]
    out = {'batches_reported': len(reports), 'last_line': reports[-1] if reports else ''}
    if read:
        out['measurements_read'] = int(re.search(r'(\d+) measurements read', read[0]).group(1))
    values = [(float(m.group(1)), m.group(2)) for m in (MEAS.search(l) for l in reports) if m]
    numeric = [float(t) for _, t in values if t not in ('nan', '-nan', 'inf')]
    leaks = [l for l in reports if 'not constant time' in l]
    if leaks:
        # the tool stops at the first batch after which its threshold is exceeded
        out['verdict'] = 'leak'
        out['strength'] = 'definitely' if 'Definitely' in leaks[0] else 'probably'
    elif reports and 'maybe constant time' in reports[-1]:
        out['verdict'] = 'no-evidence'
    elif reports and all('not enough measurements' in l for l in reports) or (read and not reports):
        out['verdict'] = 'not-enough'
    else:
        out['verdict'] = 'unclear'
    if values:
        out['max_t'] = values[-1][1] if values[-1][1] in ('nan', '-nan', 'inf') else float(values[-1][1])
        out['measurements_of_max_t'] = round(values[-1][0] * 1e6)
        if numeric:
            out['largest_t_over_the_batches'] = max(numeric)
    return out


def rtlf_result(work, name, directory='rtlf'):
    base = os.path.join(work, directory, name + '_measurements')
    if not os.path.isfile(base + '_summary_results.json'):
        tail = ''
        if os.path.isfile(base + '.log'):
            tail = ' | '.join(l.strip() for l in open(base + '.log', errors='replace').read().strip().split('\n')[-3:])
        out = {'verdict': 'error', 'output': tail or '(no RTLF output)'}
        # the tool prints its statistic before it stops: -Inf when no quantile of any bootstrap sample differs by Delta
        # (the difference is below Delta without any doubt, and the script then fails on a comparison with NaN)
        m = re.search(r'Test statistic: (\S+), Threshold: (\S+), Difference: (\S+)', tail)
        if m:
            out.update(printed_statistic=m.group(1), printed_threshold=m.group(2), printed_difference=m.group(3))
        return out
    r = json.load(open(base + '_summary_results.json'))
    t = r['test_result']
    # the decision is the one of the tool. When its statistic is not a finite number (a quantile whose bootstrap
    # variance is zero), the decision is kept and the result is marked, so that it can be counted apart
    return {'verdict': 'difference' if t['decision'] == 'Rejected' else 'no-difference', 'decision': t['decision'],
            'degenerate': not isinstance(t['test_statistic'], (int, float)),
            'statistic': t['test_statistic'], 'threshold': t['threshold'], 'adjusted_statistic': t['adjusted_statistic'],
            'alpha': r['input']['alpha'], 'bootstrap_samples': r['input']['bootstrap_samples'], 'delta': r['input']['delta'],
            'block_size': r['input']['block_size']}


def main():
    work, module = sys.argv[1], sys.argv[2]
    claims = json.load(open(os.path.join(work, 'claims.json')))
    index = {r['target']: r for r in csv.DictReader(open(os.path.join(HERE, 'measurements', 'index.csv'))) if r['module'] == module}
    manifest = json.load(open(os.path.join(HERE, 'entry_points', 'rtlf', module + '.json')))
    out = {'module': module, 'tools': open(os.path.join(work, 'versions_statistical.txt')).read().strip().split('\n'), 'targets': {}}
    for name, claim in claims.items():
        row = index.get(name, {})
        count = int(row.get('measurements') or 0)
        entry = {'claim': claim['expect'], 'measurements': count}
        if count:
            entry.update(batch_size=int(row['batch_size']), static=int(row['static']), random=int(row['random']),
                         median_ticks=int(row['median_ticks']))
            entry['dudect'] = dudect_result(work, name, row['batch_size'])
            # RTLF with the default Delta of the toolchain, and with the noise floor of the control measurements
            entry['rtlf'] = rtlf_result(work, name)
            if 'noise_floor' in manifest['targets'][name]['delta']:
                entry['rtlf_noise_floor'] = rtlf_result(work, name, 'rtlf_noise_floor')
                assert entry['rtlf_noise_floor'].get('delta', manifest['targets'][name]['delta']['noise_floor']) == manifest['targets'][name]['delta']['noise_floor']
        else:
            entry['not_measured'] = row.get('harness') or 'no measurement'
        out['targets'][name] = entry
    json.dump(out, open(os.path.join(work, 'statistics.json'), 'w'), indent=1)
    count = lambda tool, verdict: sum(1 for e in out['targets'].values() if e.get(tool, {}).get('verdict') == verdict)
    print(module, '-', len(out['targets']), 'targets; dudect: %d leak, %d no evidence, %d not enough, %d other; '
          'RTLF (Delta 0.01): %d difference, %d no difference, %d error; RTLF (noise floor): %d difference, %d no difference, %d error' % (
        count('dudect', 'leak'), count('dudect', 'no-evidence'), count('dudect', 'not-enough'), count('dudect', 'error') + count('dudect', 'unclear'),
        count('rtlf', 'difference'), count('rtlf', 'no-difference'), count('rtlf', 'error'),
        count('rtlf_noise_floor', 'difference'), count('rtlf_noise_floor', 'no-difference'), count('rtlf_noise_floor', 'error')))


if __name__ == '__main__':
    main()
