#!/usr/bin/env python3
"""Generate the tables of the chapter "The cost of constant time" of the book from a benchmark CSV.

    python3 benchmarks/make_book_tables.py [benchmarks/results/linux_i9-10900T_gcc13.csv]

Writes book/performance_tables.tex (one table per module: each constant-time implementation next to its
variable-time counterpart, in CPU cycles) and book/performance_summary.tex (numbers and the summary table).
"""
import csv
import math
import os
import sys
from collections import OrderedDict

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CSV = sys.argv[1] if len(sys.argv) > 1 else os.path.join(ROOT, 'benchmarks', 'results', 'linux_i9-10900T_gcc13.csv')
ALIASES = {'utils_memcmp': 'constant_time_memcmp',
           'utils_conditional_assignment': 'utils_constant_time_conditional_assignment'}
TITLES = OrderedDict([
    ('utils', 'Basic utilities'), ('binary_field', 'Binary finite fields'), ('prime_field', 'Prime finite fields'),
    ('binary_vector_space', 'Binary vector spaces'), ('polynomial_ring', 'Polynomial rings'), ('sha3', 'SHA-3'), ('symmetric', 'Symmetric primitives'),
    ('lattice', 'Lattices'), ('mlkem', 'ML-KEM'), ('mldsa', 'ML-DSA'), ('slhdsa', 'SLH-DSA'), ('fndsa', 'FN-DSA'),
    ('hqc', 'HQC'), ('bike', 'BIKE'), ('classic_mceliece', 'Classic McEliece'), ('sqisign', 'SQIsign')])


def tt(name):
    return r'\texttt{' + name.replace('_', r'\_\allowbreak ') + '}'


def num(x):
    if x is None:
        return '--'
    if x >= 1e9:
        return '%.2f G' % (x / 1e9)
    if x >= 1e6:
        return '%.2f M' % (x / 1e6)
    if x >= 1e4:
        return '%.1f k' % (x / 1e3)
    if x >= 100:
        return '%.0f' % x
    return '%.1f' % x


def ratio(a, b):
    if not a or not b:
        return '--'
    r = a / b
    return '%.2f' % r if r < 100 else '%.0f' % r


def main():
    rows = list(csv.DictReader(open(CSV)))
    modules = OrderedDict()
    for r in rows:
        modules.setdefault(r['module'], OrderedDict()).setdefault(r['function'], {})[r['input']] = r

    def value(entry, which):
        r = entry.get(which) if entry else None
        return float(r['p5_cycles']) if r and r['p5_cycles'] else None

    out, summary = [], []
    all_ratios, totals = [], dict(pairs=0, slower=0, same=0, faster=0, functions=0)
    for module in TITLES:
        if module not in modules:
            continue
        functions = modules[module]
        kinds = {n: next(iter(e.values()))['kind'] for n, e in functions.items()}
        partner_of = {}
        for name in functions:
            if kinds[name] != 'ct':
                base = name.replace('_not_constant_time', '')
                base = ALIASES.get(base, base)
                if base in functions and base != name and kinds[base] == 'ct':
                    partner_of[base] = name
        totals['functions'] += len(functions)
        ratios, lines, alone = [], [], []
        for name, entry in functions.items():
            if kinds[name] != 'ct':
                continue
            ct = value(entry, 'random') or value(entry, 'test')
            other = functions.get(partner_of.get(name))
            if other is None:
                alone.append((name, ct))
                continue
            vt_test, vt_random = value(other, 'test'), value(other, 'random')
            reference = vt_random or vt_test
            star = r'$^{*}$' if kinds[partner_of[name]] == 'no-leak-in-this-build' else ''
            lines.append('%s%s & %s & %s & %s & %s \\\\' % (tt(name), star, num(ct), num(vt_test), num(vt_random),
                                                           ratio(ct, reference)))
            if ct and reference:
                ratios.append(ct / reference)
        out += [r'\subsection*{' + TITLES[module] + '}', '',
                r'{\footnotesize', r'\begin{longtable}{>{\raggedright\arraybackslash}p{0.44\textwidth}rrrr}', r'\toprule',
                r'Constant-time function & CT & VT, test input & VT, random input & CT/VT \\', r'\midrule', r'\endhead']
        out += lines if lines else [r'\multicolumn{5}{l}{(no pair in this module)} \\']
        if alone:
            out += [r'\midrule', r'\multicolumn{5}{l}{\emph{Without variable-time counterpart (naturally constant time):}} \\']
            out += ['%s & %s & & & \\\\' % (tt(n), num(c)) for n, c in alone]
        out += [r'\bottomrule', r'\end{longtable}', '}', '']
        if ratios:
            geo = math.exp(sum(math.log(x) for x in ratios) / len(ratios))
            slower = sum(1 for x in ratios if x > 1.1)
            faster = sum(1 for x in ratios if x < 0.9)
            summary.append('%s & %d & %d & %d & %d & %.2f & %.2f & %s \\\\' % (
                tt(module), len(ratios), slower, len(ratios) - slower - faster, faster,
                sorted(ratios)[len(ratios) // 2], geo, ratio(max(ratios), 1)))
            all_ratios += ratios
            totals['pairs'] += len(ratios)
            totals['slower'] += slower
            totals['faster'] += faster
            totals['same'] += len(ratios) - slower - faster
    geo = math.exp(sum(math.log(x) for x in all_ratios) / len(all_ratios))
    median = sorted(all_ratios)[len(all_ratios) // 2]
    head = [r'\newcommand{\perfFunctions}{%d}' % totals['functions'], r'\newcommand{\perfMeasurements}{%d}' % len(rows),
            r'\newcommand{\perfPairs}{%d}' % totals['pairs'], r'\newcommand{\perfSlower}{%d}' % totals['slower'],
            r'\newcommand{\perfSame}{%d}' % totals['same'], r'\newcommand{\perfFaster}{%d}' % totals['faster'],
            r'\newcommand{\perfMedianRatio}{%.2f}' % median, r'\newcommand{\perfGeoRatio}{%.2f}' % geo,
            r'\newcommand{\perfBelowTwo}{%d}' % sum(1 for x in all_ratios if x <= 2),
            r'\newcommand{\perfAboveTen}{%d}' % sum(1 for x in all_ratios if x > 10), '',
            r'\begin{table}[h]', r'\centering', r'\small', r'\begin{tabular}{lrrrrrrr}', r'\toprule',
            r'Module & Pairs & CT slower & Same & CT faster & Median & Geometric & Largest \\',
            r' & & ($> 1.1$) & & ($< 0.9$) & ratio & mean & ratio \\', r'\midrule'] + summary + [
            r'\midrule', 'All & %d & %d & %d & %d & %.2f & %.2f & %s \\\\' % (
                totals['pairs'], totals['slower'], totals['same'], totals['faster'], median, geo, ratio(max(all_ratios), 1)),
            r'\bottomrule', r'\end{tabular}',
            r'\caption{Cost of constant time by module: ratio between the cycles of the constant-time implementation and of its '
            r'variable-time counterpart, both on the random input.}', r'\label{tab:performance_summary}', r'\end{table}', '']
    book = os.path.join(ROOT, 'book')
    open(os.path.join(book, 'performance_tables.tex'), 'w').write('\n'.join(out) + '\n')
    open(os.path.join(book, 'performance_summary.tex'), 'w').write('\n'.join(head) + '\n')
    print('%d pairs: %d slower, %d same, %d faster; median ratio %.2f, geometric mean %.2f' % (
        totals['pairs'], totals['slower'], totals['same'], totals['faster'], median, geo))
    top = sorted(((v, k) for k, v in zip(range(len(all_ratios)), all_ratios)), reverse=True)[:3]
    print('largest ratios:', ['%.0f' % v for v, _ in top])


if __name__ == '__main__':
    main()
