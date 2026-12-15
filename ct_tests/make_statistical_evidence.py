#!/usr/bin/env python3
"""Generate the tables of the book about the statistical tools (dudect and RTLF) from ct_tests/results_statistical/.

It writes, in book/:
  statistical_summary.tex        numbers as macros, and a table by module
  statistical_cases.tex          the constant-time targets on which a tool reports a difference
  statistical_missed.tex         the leaking targets on which neither tool reports anything
  statistical_few.tex            the targets with too few measurements for dudect to conclude
  statistical_controls.tex       the A/A control measurements from which the second Delta of RTLF is derived
  statistical_investigation.tex  the measurements made to look at the differences which remain (variants of the classes)
The verdicts are the ones of the tools, read from the results: this script only counts them. The differences
between quantiles are descriptions of the saved measurements. Run from anywhere:
    python3 ct_tests/make_statistical_evidence.py
"""
import csv
import json
import os

from make_evidence import MODULES, esc, tt
from make_evidence import number as value
from describe_measurements import load as load_measurements, quantile
from make_delta import load as load_file, largest_quantile_difference as file_difference
from make_entry_point import noise_floor_delta

HERE = os.path.dirname(os.path.abspath(__file__))
RESULTS = os.path.join(HERE, 'results_statistical')
BOOK = os.path.join(HERE, '..', 'book')
ENOUGH = 10000   # dudect draws no conclusion below this number of measurements
GROUPS = (('ct', 'ct'), ('leak', 'leak'), ('no-leak-in-this-build', 'nlb'))
NAMES = {'ct': 'Ct', 'leak': 'Leak', 'nlb': 'Nlb'}


def load():
    data = {}
    for module in MODULES:
        path = os.path.join(RESULTS, module + '.json')
        if os.path.isfile(path):
            data[module] = json.load(open(path))
    return data


def flags(entry):
    """(dudect reports a leak, RTLF reports a difference with the default Delta, RTLF reports one with the noise floor)"""
    return (entry['dudect']['verdict'] == 'leak', entry['rtlf']['verdict'] == 'difference',
            entry.get('rtlf_noise_floor', {}).get('verdict') == 'difference')


def largest_quantile_difference(module, name):
    """Largest difference, in ticks, between the percentiles 5 to 95 of the two classes (the grid of quantiles of RTLF).

    A description of the saved measurements, given next to the verdict of the tools: it is not a test.
    """
    classes = load_measurements(module, name)
    s, r = sorted(classes['static']), sorted(classes['random'])
    return max(abs(quantile(s, q / 100) - quantile(r, q / 100)) for q in range(5, 96))


def number(v):
    return '{:,}'.format(v).replace(',', r'\,')


def write(name, lines):
    open(os.path.join(BOOK, name), 'w').write('\n'.join(lines) + '\n')


def main():
    data = load()
    rule = json.load(open(os.path.join(HERE, 'rtlf_delta.json')))
    suffixes = ('', '_d', '_r', '_n', '_any', '_none', '_dn', '_nonedn')
    keys = ['targets', 'measured', 'few', 'rtlf_error', 'rtlf_error_n'] + [g + s for _, g in GROUPS for s in suffixes]
    total = dict.fromkeys(keys, 0)
    rows, cases, few, alpha = [], [], [], None
    for module, d in data.items():
        c = dict.fromkeys(keys, 0)
        for name, e in d['targets'].items():
            c['targets'] += 1
            if not e['measurements']:
                continue
            c['measured'] += 1
            if e['measurements'] < ENOUGH:
                c['few'] += 1
                few.append((module, name, e))
            g = dict(GROUPS)[e['claim']]
            dudect, rtlf, rtlf_n = flags(e)
            alpha = e['rtlf'].get('alpha', alpha)
            c[g] += 1
            c[g + '_d'] += dudect
            c[g + '_r'] += rtlf
            c[g + '_n'] += rtlf_n
            c[g + '_any'] += dudect or rtlf or rtlf_n
            c[g + '_none'] += not (dudect or rtlf or rtlf_n)
            c[g + '_dn'] += dudect or rtlf_n
            c[g + '_nonedn'] += not (dudect or rtlf_n)
            c['rtlf_error'] += e['rtlf']['verdict'] == 'error'
            c['rtlf_error_n'] += e['rtlf_noise_floor']['verdict'] == 'error'
            if e['claim'] == 'ct' and (dudect or rtlf or rtlf_n):
                cases.append((module, name, e))
        for k in keys:
            total[k] += c[k]
        rows.append((module, c))

    def line(label, c):
        cells = [label, c['targets'], c['measured'], c['few']]
        for _, g in GROUPS:
            cells += [c[g], c[g + '_d'], c[g + '_r'], c[g + '_n']]
        return ' & '.join(str(x) for x in cells + ['%d / %d' % (c['rtlf_error'], c['rtlf_error_n'])]) + r' \\'

    table = [r'\begin{table}[h]', r'\centering', r'\scriptsize', r'\setlength{\tabcolsep}{2pt}',
             r'\begin{tabular}{lrrr@{\hskip 6pt}rrrr@{\hskip 6pt}rrrr@{\hskip 6pt}rrrr@{\hskip 6pt}r}', r'\toprule',
             r' & & & & \multicolumn{4}{c}{Constant time} & \multicolumn{4}{c}{Leak} & \multicolumn{4}{c}{No leak in build} & RTLF \\',
             r'Module & Targets & Meas. & Few & n & dud. & R$_{0.01}$ & R$_{\Delta}$ & n & dud. & R$_{0.01}$ & R$_{\Delta}$ & n & dud. & R$_{0.01}$ & R$_{\Delta}$ & error \\', r'\midrule']
    table += [line(tt(module), c) for module, c in rows]
    table += [r'\midrule', line('Total', total), r'\bottomrule', r'\end{tabular}',
              r'\caption{Verdicts of dudect and of RTLF on the saved measurements. Meas.: targets which were measured. '
              r'Few: measured targets with fewer than %s measurements, on which dudect draws no conclusion. '
              r'For each kind of claim (\autoref{tab:evidence_summary}): n, the number of measured targets, then the number on which '
              r'dudect reports a leak ($|t| > 10$), the number on which RTLF reports a difference with the default smallest difference of '
              r'the toolchain (R$_{0.01}$: 0.01 tick) and with the noise floor of the control measurements (R$_{\Delta}$). '
              r'RTLF error: targets on which the tool stops without a decision, for each of the two values.}' % number(ENOUGH),
              r'\label{tab:statistical_summary}', r'\end{table}', '']
    macros = [r'\newcommand{\stTargets}{%d}' % total['targets'], r'\newcommand{\stMeasured}{%d}' % total['measured'],
              r'\newcommand{\stNotMeasured}{%d}' % (total['targets'] - total['measured']), r'\newcommand{\stFew}{%d}' % total['few'],
              r'\newcommand{\stRtlfError}{%d}' % total['rtlf_error'], r'\newcommand{\stRtlfErrorNf}{%d}' % total['rtlf_error_n'],
              r'\newcommand{\stAlpha}{%s}' % alpha]
    for _, g in GROUPS:
        for s, label in (('', ''), ('_d', 'Dudect'), ('_r', 'Rtlf'), ('_n', 'RtlfNf'), ('_any', 'Any'), ('_none', 'None'),
                         ('_dn', 'DudectOrNf'), ('_nonedn', 'NoneNf')):
            macros.append(r'\newcommand{\st%s%s}{%d}' % (NAMES[g], label, total[g + s]))

    def t_value(e):
        v = e['dudect'].get('max_t')
        return '-' if v is None else esc(v if isinstance(v, str) else '%.2f' % v)

    def rtlf_cell(r, detail=True):
        if r['verdict'] == 'error':
            return 'error'
        word = 'difference' if r['verdict'] == 'difference' else 'none'
        return '%s (%s / %s)' % (word, value(r['statistic']), value(r['threshold'])) if detail else word

    def dudect_cell(e):
        return {'leak': 'leak', 'no-evidence': 'none', 'not-enough': 'not enough'}.get(e['dudect']['verdict'], e['dudect']['verdict']) + ' (' + t_value(e) + ')'

    # the constant-time targets with a report accepted by the reviewed policy of the constant-time tests
    # (a value which is public by design, such as the accept bit of a rejection sampling)
    suppressed = set()
    for module in data:
        path = os.path.join(HERE, 'results', module + '.json')
        if os.path.isfile(path):
            for name, e in json.load(open(path))['targets'].items():
                if any(f.get('status') == 'suppressed' for t in e['tools'].values() for f in t.get('findings', [])):
                    suppressed.add(name)
    out = [r'{\scriptsize', r'\setlength{\tabcolsep}{3pt}',
           r'\begin{longtable}{>{\raggedright\arraybackslash}p{0.27\textwidth}rrrlrll}', r'\toprule',
           r'Constant-time target & Median & Diff. & $\Delta$ & dudect ($|t|$) & R$_{0.01}$ & R$_{\Delta}$ & \\', r'\midrule', r'\endhead']
    kinds = {'P': 0, 'N': 0, 'D': 0}
    for module, name, e in cases:
        dudect, rtlf, rtlf_n = flags(e)
        e['quantile_difference'] = largest_quantile_difference(module, name)
        # P: public by design (reviewed suppression); N: reported by RTLF only, and only with the default Delta:
        # below the noise floor of the measurements; D: reported by dudect, or by RTLF above the noise floor
        e['kind'] = 'P' if name in suppressed else 'D' if (dudect or rtlf_n) else 'N'
        kinds[e['kind']] += 1
        out.append('%s & %s & %s & %s & %s & %s & %s & %s \\\\' % (
            tt(name), number(e['median_ticks']), number(e['quantile_difference']), number(noise_floor_delta(rule, e['median_ticks'])),
            dudect_cell(e), rtlf_cell(e['rtlf'], False), rtlf_cell(e['rtlf_noise_floor'], False), e['kind']))
    out += [r'\bottomrule', r'\end{longtable}', '}', '']
    write('statistical_cases.tex', out)

    missed = [(m, n, e) for m, d in data.items() for n, e in d['targets'].items()
              if e['measurements'] and e['claim'] == 'leak' and not any(flags(e))]
    missed_nf = [1 for d in data.values() for e in d['targets'].values()
                 if e['measurements'] and e['claim'] == 'leak' and not (flags(e)[0] or flags(e)[2])]
    out = [r'{\scriptsize', r'\begin{longtable}{>{\raggedright\arraybackslash}p{0.50\textwidth}rlll}', r'\toprule',
           r'Variable-time target, leak found by Timecop or Binsec & Meas. & dudect ($|t|$) & R$_{0.01}$ & R$_{\Delta}$ \\', r'\midrule', r'\endhead']
    for module, name, e in missed:
        out.append('%s & %s & %s & %s & %s \\\\' % (tt(name), number(e['measurements']), dudect_cell(e),
                                                   rtlf_cell(e['rtlf'], False), rtlf_cell(e['rtlf_noise_floor'], False)))
    out += [r'\bottomrule', r'\end{longtable}', '}', '']
    write('statistical_missed.tex', out)

    measured_ct = [e for d in data.values() for e in d['targets'].values() if e['measurements'] and e['claim'] == 'ct']
    decided = [e for e in measured_ct if e['rtlf']['verdict'] != 'error']
    decided_n = [e for e in measured_ct if e['rtlf_noise_floor']['verdict'] != 'error']
    macros += [r'\newcommand{\stCtCases}{%d}' % len(cases), r'\newcommand{\stCtCasesPublic}{%d}' % kinds['P'],
               r'\newcommand{\stCtCasesNoise}{%d}' % kinds['N'], r'\newcommand{\stCtCasesAbove}{%d}' % kinds['D'],
               r'\newcommand{\stLeakMissed}{%d}' % len(missed), r'\newcommand{\stLeakMissedNf}{%d}' % len(missed_nf),
               r'\newcommand{\stCtRtlfDecided}{%d}' % len(decided),
               r'\newcommand{\stCtRtlfExpected}{%d}' % round(float(alpha) * len(decided)),
               r'\newcommand{\stCtRtlfNfDecided}{%d}' % len(decided_n),
               r'\newcommand{\stCtRtlfNfExpected}{%d}' % round(float(alpha) * len(decided_n)),
               r'\newcommand{\stCtFewNoReport}{%d}' % sum(1 for e in measured_ct if e['measurements'] < ENOUGH and not any(flags(e))),
               r'\newcommand{\stCtDudectPublic}{%d}' % sum(1 for _, n, e in cases if flags(e)[0] and n in suppressed)]

    out = [r'{\footnotesize', r'\begin{longtable}{>{\raggedright\arraybackslash}p{0.50\textwidth}lrr}', r'\toprule',
           r'Target & Claim & Measurements & Median (cycles) \\', r'\midrule', r'\endhead']
    for module, name, e in few:
        out.append('%s & %s & %s & %s \\\\' % (tt(name), esc(e['claim']), number(e['measurements']), number(e['median_ticks'])))
    out += [r'\bottomrule', r'\end{longtable}', '}', '']
    write('statistical_few.tex', out)

    # the control measurements and the rule of the noise floor
    controls = {}
    for c in rule['controls']:
        controls.setdefault(c['target'], {'median': [], 'aa-zero': [], 'aa-random': []})
        controls[c['target']][c['variant']].append((c['run'], c['largest_quantile_difference']))
        controls[c['target']]['median'].append(c['median_ticks'])
    out = [r'{\footnotesize', r'\begin{longtable}{>{\raggedright\arraybackslash}p{0.36\textwidth}rllr}', r'\toprule',
           r'Target (A/A control) & Median & both classes zero & both classes random & $\Delta$ \\', r'\midrule', r'\endhead']
    for name, c in sorted(controls.items(), key=lambda kv: min(kv[1]['median'])):
        median = sorted(c['median'])[len(c['median']) // 2]
        cells = [', '.join(str(d) for _, d in sorted(c[v])) for v in ('aa-zero', 'aa-random')]
        out.append('%s & %s & %s & %s & %s \\\\' % (tt(name), number(median), cells[0], cells[1], number(noise_floor_delta(rule, median))))
    out += [r'\bottomrule', r'\end{longtable}', '}', '']
    write('statistical_controls.tex', out)
    differences = [c['largest_quantile_difference'] for c in rule['controls']]
    b = rule['B_per_tick_of_median']
    macros += [r'\newcommand{\stControlFiles}{%d}' % len(rule['controls']), r'\newcommand{\stControlTargets}{%d}' % len(controls),
               r'\newcommand{\stControlMaxDiff}{%s}' % number(max(differences)),
               r'\newcommand{\stControlAboveDelta}{%d}' % rule['files_above_delta'],
               r'\newcommand{\stDeltaA}{%d}' % rule['A_ticks']]

    # the verdicts of the tools on the control files: what they report when the two classes are the same
    path = os.path.join(RESULTS, 'controls.json')
    if os.path.isfile(path):
        files = json.load(open(path))['files']
        macros += [r'\newcommand{\stControlDudect}{%d}' % sum(1 for e in files if e['dudect']['verdict'] == 'leak'),
                   r'\newcommand{\stControlRtlf}{%d}' % sum(1 for e in files if e['rtlf']['verdict'] == 'difference'),
                   r'\newcommand{\stControlRtlfDecided}{%d}' % sum(1 for e in files if e['rtlf']['verdict'] != 'error'),
                   r'\newcommand{\stControlRtlfExpected}{%d}' % round(float(alpha) * sum(1 for e in files if e['rtlf']['verdict'] != 'error')),
                   r'\newcommand{\stControlRtlfNf}{%d}' % sum(1 for e in files if e['rtlf_noise_floor']['verdict'] == 'difference'),
                   r'\newcommand{\stControlRtlfNfError}{%d}' % sum(1 for e in files if e['rtlf_noise_floor']['verdict'] == 'error'),
                   r'\newcommand{\stControlRtlfNfDecided}{%d}' % sum(1 for e in files if e['rtlf_noise_floor']['verdict'] != 'error')]

    # the measurements made to look at the differences: variants of the classes (see measure_on_machine.py)
    investigation = os.path.join(HERE, 'measurements_investigation')
    labels = (('standard', 'zero / random'), ('aa-zero', 'zero / zero'), ('aa-random', 'random / random'),
              ('fixed-random', 'fixed / random'), ('ones', '0xFF / random'), ('rewrite-random', 'zero / random, rewritten'),
              ('recopy-random', 'fixed / random, both copied'), ('fixed-fixed', 'fixed / another fixed'))
    out = [r'{\scriptsize', r'\setlength{\tabcolsep}{3pt}', r'\begin{longtable}{>{\raggedright\arraybackslash}p{0.25\textwidth}lr>{\raggedright\arraybackslash}p{0.20\textwidth}rrr}',
           r'\caption{Measurements of the same targets with other pairs of classes (class \emph{static} / class \emph{random}). Files: number of collections. Medians: '
           r'median of the class \emph{static} minus median of the class \emph{random}, in ticks, for each collection. '
           r'dud., R$_{0.01}$, R$_{\Delta}$: number of collections on which dudect and RTLF report a difference.}\label{tab:statistical_investigation}\\',
           r'\toprule',
           r'Target & Classes & Files & Medians & dud. & R$_{0.01}$ & R$_{\Delta}$ \\', r'\midrule', r'\endfirsthead',
           r'\toprule',
           r'Target & Classes & Files & Medians & dud. & R$_{0.01}$ & R$_{\Delta}$ \\', r'\midrule', r'\endhead']
    verdicts = {}
    path = os.path.join(RESULTS, 'investigation.json')
    if os.path.isfile(path):
        for e in json.load(open(path))['files']:
            verdicts[(e['target'], e['variant'], e['run'])] = e
    if os.path.isfile(os.path.join(investigation, 'index.csv')):
        groups, order = {}, []
        for r in csv.DictReader(open(os.path.join(investigation, 'index.csv'))):
            if not int(r['measurements'] or 0):
                continue
            classes = load_file(os.path.join(investigation, r['variant'], r['module'], '%s_run%s_measurements.csv.gz' % (r['target'], r['run'])))
            s_, r_ = sorted(classes['static']), sorted(classes['random'])
            if r['target'] not in order:
                order.append(r['target'])
            g = groups.setdefault((r['target'], r['variant']), {'medians': [], 'd': 0, 'r': 0, 'n': 0, 'files': 0})
            g['medians'].append(quantile(s_, 0.5) - quantile(r_, 0.5))
            g['files'] += 1
            v = verdicts.get((r['target'], r['variant'], int(r['run'])))
            if v:
                g['d'] += v['dudect']['verdict'] == 'leak'
                g['r'] += v['rtlf']['verdict'] == 'difference'
                g['n'] += v['rtlf_noise_floor']['verdict'] == 'difference'
        for i, name in enumerate(order):
            if i:
                out.append(r'\midrule')
            for variant, label in labels:
                g = groups.get((name, variant))
                if g:
                    out.append('%s & %s & %d & %s & %d & %d & %d \\\\' % (tt(name), label, g['files'], ', '.join('$%d$' % m for m in g['medians']), g['d'], g['r'], g['n']))
        macros.append(r'\newcommand{\stInvestigationFiles}{%d}' % sum(g['files'] for g in groups.values()))
    out += [r'\bottomrule', r'\end{longtable}', '}', '']
    write('statistical_investigation.tex', out)

    write('statistical_summary.tex', macros + [''] + table)

    # the same numbers for the README files (Markdown), so that they are not typed by hand
    md = ['# Verdicts of dudect and RTLF on the saved measurements', '',
          'Generated by `ct_tests/make_statistical_evidence.py` from `ct_tests/results_statistical/*.json`: do not edit.', '',
          'RTLF is run twice on each file: with the default smallest difference of the toolchain (Delta = 0.01 tick), and with the',
          'noise floor of the A/A control measurements, Delta = %d ticks (the 95th percentile of the differences which they show)' % rule['A_ticks'],
          '(`ct_tests/make_delta.py`, `ct_tests/rtlf_delta.json`).', '',
          '| Claim | Measured | dudect: leak | RTLF, Delta = 0.01: difference | RTLF, noise floor: difference | dudect or RTLF (noise floor) | none of the three |',
          '|---|---|---|---|---|---|---|']
    for claim, g in GROUPS:
        md.append('| %s | %d | %d | %d | %d | %d | %d |' % ({'ct': 'constant time', 'leak': 'leak', 'no-leak-in-this-build': 'no leak in this build'}[claim],
                                                        total[g], total[g + '_d'], total[g + '_r'], total[g + '_n'], total[g + '_dn'], total[g + '_none']))
    md += ['', '%d of the %d targets are measured; %d have fewer than %s measurements (no conclusion of dudect). RTLF stops without a decision on %d targets'
           ' (Delta = 0.01) and %d (noise floor).' % (total['measured'], total['targets'], total['few'], '{:,}'.format(ENOUGH), total['rtlf_error'], total['rtlf_error_n']), '',
           '## Constant-time targets on which a tool reports a difference', '',
           '%d targets. P (%d): the target has a report accepted by the policy of the constant-time tests (a value public by design, such as the accept bit'
           ' of a rejection sampling). N (%d): reported by RTLF only, and only with Delta = 0.01: below the noise floor. D (%d): reported by dudect, or by'
           ' RTLF above the noise floor (see the book, section "Statistical measurements", for each of them).' % (len(cases), kinds['P'], kinds['N'], kinds['D']), '',
           'Diff.: largest difference, in ticks, between the percentiles 5 to 95 of the two classes (a description, not a test).', '',
           '| Target | Median | Diff. | Delta | dudect (abs. t) | RTLF, Delta = 0.01 | RTLF, noise floor | |', '|---|---|---|---|---|---|---|---|']
    for module, name, e in cases:
        md.append('| `%s` | %d | %d | %d | %s | %s | %s | %s |' % (
            name, e['median_ticks'], e['quantile_difference'], noise_floor_delta(rule, e['median_ticks']),
            {'leak': 'leak', 'no-evidence': 'none', 'not-enough': 'not enough'}.get(e['dudect']['verdict'], e['dudect']['verdict']) + ' (%s)' % e['dudect'].get('max_t', '-'),
            'error' if e['rtlf']['verdict'] == 'error' else 'difference' if flags(e)[1] else 'none',
            'error' if e['rtlf_noise_floor']['verdict'] == 'error' else 'difference' if flags(e)[2] else 'none', e['kind']))
    md += ['', '## Variable-time targets on which no tool reports a difference', '',
           '%d targets in which Timecop or Binsec find a leak (%d are reported neither by dudect nor by RTLF with the noise floor).' % (len(missed), len(missed_nf)), '',
           '| Target | Measurements | dudect (abs. t) |', '|---|---|---|']
    for module, name, e in missed:
        md.append('| `%s` | %d | %s (%s) |' % (name, e['measurements'], e['dudect']['verdict'], e['dudect'].get('max_t', '-')))
    open(os.path.join(RESULTS, 'SUMMARY.md'), 'w').write('\n'.join(md) + '\n')

    # what was measured, by module
    index = list(csv.DictReader(open(os.path.join(HERE, 'measurements', 'index.csv'))))
    md = ['# What was measured', '', 'Generated by `ct_tests/make_statistical_evidence.py` from `index.csv`: do not edit.', '',
          '| Module | Targets | Measured | 100,899 | 10,000 to 99,999 | below 10,000 | No harness | Stopped by the limit | Size |', '|---|---|---|---|---|---|---|---|---|']
    sums = [0] * 8
    for module in MODULES:
        rows_m = [r for r in index if r['module'] == module]
        counts = [int(r['measurements'] or 0) for r in rows_m]
        directory = os.path.join(HERE, 'measurements', module)
        size = sum(os.path.getsize(os.path.join(directory, f)) for f in os.listdir(directory)) if os.path.isdir(directory) else 0
        cells = [len(rows_m), sum(1 for x in counts if x), sum(1 for x in counts if x == 100899), sum(1 for x in counts if ENOUGH <= x < 100899),
                 sum(1 for x in counts if 0 < x < ENOUGH), sum(1 for x in counts if not x), sum(1 for r in rows_m if r['stopped_by_timeout'] == '1'), size]
        sums = [a + c for a, c in zip(sums, cells)]
        md.append('| `%s` | %s | %.1f MB |' % (module, ' | '.join(str(x) for x in cells[:-1]), size / 1e6))
    md.append('| Total | %s | %.1f MB |' % (' | '.join(str(x) for x in sums[:-1]), sums[-1] / 1e6))
    md += ['', 'The %d files hold %s measurements.' % (sums[1], '{:,}'.format(sum(int(r['measurements'] or 0) for r in index)))]
    stopped = [r['target'] for r in index if r['stopped_by_timeout'] == '1']
    if stopped:
        md += ['', 'Collections stopped by the time limit (the file holds the batches completed before it): ' + ', '.join('`%s`' % t for t in stopped) + '.']
    unmeasured = [(r['target'], r['harness']) for r in index if not int(r['measurements'] or 0)]
    if unmeasured:
        md += ['', 'Not measured: ' + ', '.join('`%s` (%s)' % tr for tr in unmeasured) + '.']
    open(os.path.join(HERE, 'measurements', 'SUMMARY.md'), 'w').write('\n'.join(md) + '\n')
    print('%d targets, %d measured, %d with fewer than %d measurements, RTLF error on %d (default Delta) and %d (noise floor)' % (
        total['targets'], total['measured'], total['few'], ENOUGH, total['rtlf_error'], total['rtlf_error_n']))
    print('noise floor: Delta = %d ticks' % rule['A_ticks'])
    for claim, g in GROUPS:
        print('  %-22s n=%3d  dudect=%3d  RTLF(0.01)=%3d  RTLF(noise floor)=%3d  dudect or RTLF(noise floor)=%3d  none of the three=%3d' % (
            claim, total[g], total[g + '_d'], total[g + '_r'], total[g + '_n'], total[g + '_dn'], total[g + '_none']))
    for module, name, e in cases:
        print('  CT FLAGGED (%s):' % e['kind'], module, name, e['measurements'], 'median', e['median_ticks'], 'diff', e['quantile_difference'],
              'Delta', noise_floor_delta(rule, e['median_ticks']), e['dudect']['verdict'], e['dudect'].get('max_t'),
              e['rtlf']['verdict'], e['rtlf_noise_floor']['verdict'], e['rtlf_noise_floor'].get('statistic'), e['rtlf_noise_floor'].get('threshold'))


if __name__ == '__main__':
    main()
