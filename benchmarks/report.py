#!/usr/bin/env python3
"""Turn the CSV written by the benchmarks (BENCH_CSV=...) into a Markdown report.

    python3 benchmarks/report.py results.csv environment.txt > RESULTS.md

Each constant-time implementation is shown next to its variable-time counterpart, with the ratio of the two.
The value used is the median of the samples: cycles when the machine gives access to the PMU, nanoseconds otherwise.
"""
import csv
import sys
from collections import OrderedDict

ALIASES = {'utils_memcmp': 'constant_time_memcmp',
           'utils_conditional_assignment': 'utils_constant_time_conditional_assignment'}


def fmt(x):
    if x is None:
        return '-'
    if x >= 1e6:
        return '%.2f M' % (x / 1e6)
    if x >= 1e4:
        return '%.1f k' % (x / 1e3)
    return '%.1f' % x


def main():
    rows = list(csv.DictReader(open(sys.argv[1])))
    has_cycles = any(r['median_cycles'] for r in rows)
    unit, key = ('cycles', 'p5_cycles') if has_cycles else ('ns', 'p5_ns')
    modules = OrderedDict()
    for r in rows:
        modules.setdefault(r['module'], OrderedDict()).setdefault(r['function'], {})[r['input']] = r
    print('# Benchmark results\n')
    if len(sys.argv) > 2:
        print('```\n' + open(sys.argv[2]).read().strip() + '\n```\n')
    print('5th percentile of the samples, in %s per call.\n' % unit)
    print('- **CT** is the constant-time implementation, **VT** its variable-time counterpart '
          '(`..._not_constant_time`).')
    print('- Each one is measured on two sets of inputs: **test** (the inputs of the constant-time tests: secret '
          'arrays set to zero, or the valid keys and ciphertexts of the wrappers) and **random** (secret arrays '
          'filled with pseudo-random bytes, which are not always meaningful inputs: a random byte string is not a '
          'valid key).')
    print('- **CT/VT** is the cost of constant time on that input: above 1 the constant-time version is slower.')
    print('- A constant-time function takes the same time on both inputs; a variable-time one does not, and its '
          'ratio is a property of the input as much as of the code.')
    print('- **spread** is the largest interquartile range of the four measurements, relative to the median: '
          'above a few percent, the measurement was disturbed.\n')
    pairs = 0

    def value(entry, which):
        r = entry.get(which) if entry else None
        return float(r[key]) if r and r[key] else None

    def spread(*entries):
        worst = 0.0
        for entry in entries:
            for r in (entry or {}).values():
                if float(r['median_ns']):
                    worst = max(worst, 100 * (float(r['q3_ns']) - float(r['q1_ns'])) / float(r['median_ns']))
        return worst

    def ratio(a, b):
        return '%.2f' % (a / b) if a and b else '-'

    for module, functions in modules.items():
        print('## %s\n' % module)
        print('| Implementation | CT test | VT test | CT/VT | CT random | VT random | CT/VT | spread |')
        print('|---|---:|---:|---:|---:|---:|---:|---:|')
        kinds = {name: next(iter(e.values()))['kind'] for name, e in functions.items()}
        partner_of = {}
        for name in functions:
            if kinds[name] != 'ct':
                base = name.replace('_not_constant_time', '')
                base = ALIASES.get(base, base)
                if base in functions and base != name and kinds[base] == 'ct':
                    partner_of[base] = name
        partners = set(partner_of.values())
        for name, entry in functions.items():
            if name in partners:
                continue
            if kinds[name] != 'ct':
                print('| `%s` | - | %s | - | - | %s | - | %.1f %% |' % (
                    name, fmt(value(entry, 'test')), fmt(value(entry, 'random')), spread(entry)))
                continue
            other = functions.get(partner_of.get(name))
            if other:
                pairs += 1
            star = ' \\*' if other and kinds[partner_of[name]] == 'no-leak-in-this-build' else ''
            print('| `%s`%s | %s | %s | %s | %s | %s | %s | %.1f %% |' % (
                name, star, fmt(value(entry, 'test')), fmt(value(other, 'test')),
                ratio(value(entry, 'test'), value(other, 'test')),
                fmt(value(entry, 'random')), fmt(value(other, 'random')),
                ratio(value(entry, 'random'), value(other, 'random')), spread(entry, other)))
        print()
    print('\\* the variable-time source of this pair is translated by the compiler without a leak in the tested '
          'build (see the chapter on verification of the book).\n')
    print('%d implementations, %d pairs.' % (sum(len(f) for f in modules.values()), pairs))


if __name__ == '__main__':
    main()
