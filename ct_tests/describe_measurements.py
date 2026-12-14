#!/usr/bin/env python3
"""Describe the saved measurements of some targets: quantiles of the two classes, and their differences.

usage: describe_measurements.py <target> [<target> ...]

This is a reading aid, to look at a case reported by dudect or by RTLF. It is not a test and it gives no verdict:
the verdicts are the ones of the tools (ct_tests/results_statistical/).
"""
import csv
import gzip
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
QUANTILES = (0.05, 0.10, 0.25, 0.50, 0.75, 0.90, 0.95, 0.99)


def load(module, target):
    classes = {'static': [], 'random': []}
    with gzip.open(os.path.join(HERE, 'measurements', module, target + '_measurements.csv.gz'), 'rt') as f:
        for line in f:
            name, _, value = line.strip().partition(',')
            classes[name].append(int(value))
    return classes


def quantile(sorted_values, q):
    return sorted_values[min(len(sorted_values) - 1, int(q * len(sorted_values)))]


def describe(module, target):
    classes = load(module, target)
    s, r = sorted(classes['static']), sorted(classes['random'])
    print('%s (%s): %d static, %d random' % (target, module, len(s), len(r)))
    print('  quantile ' + ''.join('%12s' % ('%g%%' % (100 * q)) for q in QUANTILES) + '%14s' % 'mean')
    for name, v in (('static', s), ('random', r)):
        print('  %-8s ' % name + ''.join('%12d' % quantile(v, q) for q in QUANTILES) + '%14.2f' % (sum(v) / len(v)))
    print('  %-8s ' % 'diff' + ''.join('%12d' % (quantile(s, q) - quantile(r, q)) for q in QUANTILES)
          + '%14.2f' % (sum(s) / len(s) - sum(r) / len(r)))
    print('  distinct values: %d static, %d random' % (len(set(s)), len(set(r))))


def main():
    index = {r['target']: r for r in csv.DictReader(open(os.path.join(HERE, 'measurements', 'index.csv')))}
    for target in sys.argv[1:]:
        row = index.get(target)
        if row is None or int(row['measurements']) == 0:
            print('%s: no saved measurements (%s)' % (target, row['harness'] if row else 'unknown target'))
            continue
        describe(row['module'], target)


if __name__ == '__main__':
    main()
