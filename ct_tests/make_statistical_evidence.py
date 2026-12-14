#!/usr/bin/env python3
"""Generate the tables of the book about the statistical tools (dudect and RTLF) from ct_tests/results_statistical/.

It writes book/statistical_summary.tex (numbers as macros, and a table by module), book/statistical_cases.tex
(the constant-time targets on which a tool reports a difference), book/statistical_missed.tex (the leaking
targets on which neither tool reports anything) and book/statistical_few.tex (the targets with
too few measurements for dudect to conclude). The verdicts are the ones of the tools, read from the results:
this script only counts them. Run from anywhere:  python3 ct_tests/make_statistical_evidence.py
"""
import json
import os

from make_evidence import MODULES, esc, tt
from make_evidence import number as value
from describe_measurements import load as load_measurements, quantile

HERE = os.path.dirname(os.path.abspath(__file__))
RESULTS = os.path.join(HERE, 'results_statistical')
BOOK = os.path.join(HERE, '..', 'book')
ENOUGH = 10000   # dudect draws no conclusion below this number of measurements
SMALL = 4         # ticks: a difference between quantiles which is of the order of the resolution of the counter
GROUPS = (('ct', 'ct'), ('leak', 'leak'), ('no-leak-in-this-build', 'nlb'))


def load():
    data = {}
    for module in MODULES:
        path = os.path.join(RESULTS, module + '.json')
        if os.path.isfile(path):
            data[module] = json.load(open(path))
    return data


def flags(entry):
    """(dudect reports a leak, RTLF reports a difference, RTLF failed) for a measured target"""
    return (entry['dudect']['verdict'] == 'leak', entry['rtlf']['verdict'] == 'difference', entry['rtlf']['verdict'] == 'error')


def largest_quantile_difference(module, name):
    """Largest difference, in ticks, between the percentiles 5 to 95 of the two classes (the grid of quantiles of RTLF).

    A description of the saved measurements, given next to the verdict of the tools: it is not a test.
    """
    classes = load_measurements(module, name)
    s, r = sorted(classes['static']), sorted(classes['random'])
    return max(abs(quantile(s, q / 100) - quantile(r, q / 100)) for q in range(5, 96))


def number(value):
    return '{:,}'.format(value).replace(',', r'\,')


def main():
    data = load()
    keys = ['targets', 'measured', 'few', 'rtlf_error', 'rtlf_ran'] + [g + s for _, g in GROUPS for s in ('', '_d', '_r', '_any', '_none')]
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
            dudect, rtlf, error = flags(e)
            alpha = e['rtlf'].get('alpha', alpha)
            c[g] += 1
            c[g + '_d'] += dudect
            c[g + '_r'] += rtlf
            c[g + '_any'] += dudect or rtlf
            c[g + '_none'] += not (dudect or rtlf)
            c['rtlf_error'] += error
            c['rtlf_ran'] += not error
            if e['claim'] == 'ct' and (dudect or rtlf):
                cases.append((module, name, e))
        for k in keys:
            total[k] += c[k]
        rows.append((module, c))

    def line(label, c):
        cells = [label, c['targets'], c['measured'], c['few']]
        for _, g in GROUPS:
            cells += [c[g], c[g + '_d'], c[g + '_r']]
        return ' & '.join(str(x) for x in cells + [c['rtlf_error']]) + r' \\'

    table = [r'\begin{table}[h]', r'\centering', r'\footnotesize', r'\setlength{\tabcolsep}{3.5pt}',
             r'\begin{tabular}{lrrr@{\hskip 10pt}rrr@{\hskip 10pt}rrr@{\hskip 10pt}rrr@{\hskip 10pt}r}', r'\toprule',
             r' & & & & \multicolumn{3}{c}{Constant time} & \multicolumn{3}{c}{Leak} & \multicolumn{3}{c}{No leak in this build} & RTLF \\',
             r'Module & Targets & Meas. & Few & n & dudect & RTLF & n & dudect & RTLF & n & dudect & RTLF & error \\', r'\midrule']
    table += [line(tt(module), c) for module, c in rows]
    table += [r'\midrule', line('Total', total), r'\bottomrule', r'\end{tabular}',
              r'\caption{Verdicts of dudect and of RTLF on the saved measurements. Meas.: targets which were measured. '
              r'Few: measured targets with fewer than %s measurements, on which dudect draws no conclusion. '
              r'For each kind of claim (\autoref{tab:evidence_summary}): n, the number of measured targets, then the number on which '
              r'dudect reports a leak ($|t| > 10$) and the number on which RTLF reports a difference. '
              r'RTLF error: targets on which the tool stops without a decision.}' % number(ENOUGH),
              r'\label{tab:statistical_summary}', r'\end{table}', '']
    macros = [r'\newcommand{\stTargets}{%d}' % total['targets'], r'\newcommand{\stMeasured}{%d}' % total['measured'],
              r'\newcommand{\stNotMeasured}{%d}' % (total['targets'] - total['measured']), r'\newcommand{\stFew}{%d}' % total['few'],
              r'\newcommand{\stRtlfError}{%d}' % total['rtlf_error'], r'\newcommand{\stRtlfRan}{%d}' % total['rtlf_ran'],
              r'\newcommand{\stAlpha}{%s}' % alpha]
    names = {'ct': 'Ct', 'leak': 'Leak', 'nlb': 'Nlb'}
    for _, g in GROUPS:
        for s, label in (('', ''), ('_d', 'Dudect'), ('_r', 'Rtlf'), ('_any', 'Any'), ('_none', 'None')):
            macros.append(r'\newcommand{\st%s%s}{%d}' % (names[g], label, total[g + s]))
    open(os.path.join(BOOK, 'statistical_summary.tex'), 'w').write('\n'.join(macros + [''] + table) + '\n')

    def t_value(e):
        v = e['dudect'].get('max_t')
        return '-' if v is None else esc(v if isinstance(v, str) else '%.2f' % v)

    def rtlf_cell(e):
        r = e['rtlf']
        if r['verdict'] == 'error':
            return 'error'
        return '%s (%s / %s)' % ('difference' if r['verdict'] == 'difference' else 'none', value(r['statistic']), value(r['threshold']))

    # the constant-time targets with a report accepted by the reviewed policy of the constant-time tests
    # (a value which is public by design, such as the accept bit of a rejection sampling)
    suppressed = set()
    for module in data:
        path = os.path.join(HERE, 'results', module + '.json')
        if os.path.isfile(path):
            for name, e in json.load(open(path))['targets'].items():
                if any(f.get('status') == 'suppressed' for t in e['tools'].values() for f in t.get('findings', [])):
                    suppressed.add(name)
    out = [r'{\footnotesize', r'\begin{longtable}{>{\raggedright\arraybackslash}p{0.33\textwidth}rrrlll}', r'\toprule',
           r'Constant-time target & Meas. & Median & Diff. & dudect ($|t|$) & RTLF (stat. / threshold) & \\', r'\midrule', r'\endhead']
    kinds = {'P': 0, 'S': 0, 'I': 0}
    for module, name, e in cases:
        e['quantile_difference'] = largest_quantile_difference(module, name)
        # P: public by design (reviewed suppression); S: at most SMALL ticks between the quantiles; I: to investigate
        e['kind'] = 'P' if name in suppressed else 'S' if e['quantile_difference'] <= SMALL else 'I'
        kinds[e['kind']] += 1
        out.append('%s & %s & %s & %s & %s & %s & %s \\\\' % (tt(name), number(e['measurements']), number(e['median_ticks']), number(e['quantile_difference']),
                                                             ('leak' if e['dudect']['verdict'] == 'leak' else 'none') + ' (' + t_value(e) + ')', rtlf_cell(e), e['kind']))
    out += [r'\bottomrule', r'\end{longtable}', '}', '']
    open(os.path.join(BOOK, 'statistical_cases.tex'), 'w').write('\n'.join(out) + '\n')
    missed = [(m, n, e) for m, d in data.items() for n, e in d['targets'].items()
              if e['measurements'] and e['claim'] == 'leak' and not (flags(e)[0] or flags(e)[1])]
    out = [r'{\footnotesize', r'\begin{longtable}{>{\raggedright\arraybackslash}p{0.52\textwidth}rll}', r'\toprule',
           r'Variable-time target, leak found by Timecop or Binsec & Meas. & dudect ($|t|$) & RTLF \\', r'\midrule', r'\endhead']
    for module, name, e in missed:
        out.append('%s & %s & %s & %s \\\\' % (tt(name), number(e['measurements']),
                                              {'no-evidence': 'none', 'not-enough': 'not enough'}[e['dudect']['verdict']] + ' (' + t_value(e) + ')', rtlf_cell(e)))
    out += [r'\bottomrule', r'\end{longtable}', '}', '']
    open(os.path.join(BOOK, 'statistical_missed.tex'), 'w').write('\n'.join(out) + '\n')
    decided = [e for d in data.values() for e in d['targets'].values() if e['measurements'] and e['claim'] == 'ct' and e['rtlf']['verdict'] != 'error']
    macros = [r'\newcommand{\stCtCases}{%d}' % len(cases), r'\newcommand{\stCtCasesPublic}{%d}' % kinds['P'],
              r'\newcommand{\stCtCasesSmall}{%d}' % kinds['S'], r'\newcommand{\stCtCasesOther}{%d}' % kinds['I'],
              r'\newcommand{\stSmallTicks}{%d}' % SMALL, r'\newcommand{\stLeakMissed}{%d}' % len(missed),
              r'\newcommand{\stCtRtlfDecided}{%d}' % len(decided),
              r'\newcommand{\stCtRtlfExpected}{%d}' % round(float(alpha) * len(decided)),
              r'\newcommand{\stCtFewNoReport}{%d}' % sum(1 for d in data.values() for e in d['targets'].values() if e['measurements'] and e['claim'] == 'ct'
                                                         and e['measurements'] < ENOUGH and not (flags(e)[0] or flags(e)[1]))]
    with open(os.path.join(BOOK, 'statistical_summary.tex'), 'a') as f:
        f.write('\n'.join(macros) + '\n')

    out = [r'{\footnotesize', r'\begin{longtable}{>{\raggedright\arraybackslash}p{0.50\textwidth}lrr}', r'\toprule',
           r'Target & Claim & Measurements & Median (cycles) \\', r'\midrule', r'\endhead']
    for module, name, e in few:
        out.append('%s & %s & %s & %s \\\\' % (tt(name), esc(e['claim']), number(e['measurements']), number(e['median_ticks'])))
    out += [r'\bottomrule', r'\end{longtable}', '}', '']
    open(os.path.join(BOOK, 'statistical_few.tex'), 'w').write('\n'.join(out) + '\n')

    print('%d targets, %d measured, %d with fewer than %d measurements, RTLF error on %d' % (
        total['targets'], total['measured'], total['few'], ENOUGH, total['rtlf_error']))
    for claim, g in GROUPS:
        print('  %-22s n=%3d  dudect=%3d  RTLF=%3d  either=%3d  neither=%3d' % (
            claim, total[g], total[g + '_d'], total[g + '_r'], total[g + '_any'], total[g + '_none']))
    for module, name, e in cases:
        print('  CT FLAGGED (%s):' % e['kind'], module, name, e['measurements'], 'median', e['median_ticks'], 'largest quantile difference', e['quantile_difference'],
              e['dudect']['verdict'], e['dudect'].get('max_t'), e['rtlf']['verdict'], e['rtlf'].get('statistic'), e['rtlf'].get('threshold'))


if __name__ == '__main__':
    main()
