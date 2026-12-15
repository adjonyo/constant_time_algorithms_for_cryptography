#!/usr/bin/env python3
"""Describe the saved measurements of some targets: quantiles of the two classes, and their differences.

usage: describe_measurements.py <target> [<target> ...]
       describe_measurements.py --collection <directory> [<target> ...]

The second form describes the files of a collection made with variants or repetitions (measurements_controls,
measurements_investigation): one line per file, with the difference of the medians and the largest difference
between the percentiles 5 to 95 of the two classes.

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


def describe_collection(directory, targets):
    print('%-40s %-15s %3s %9s %10s %10s %8s %8s' % ('target', 'variant', 'run', 'n', 'median s.', 'median r.', 'medians', 'largest'))
    for r in csv.DictReader(open(os.path.join(directory, 'index.csv'))):
        if (targets and r['target'] not in targets) or not int(r['measurements'] or 0):
            continue
        classes = {'static': [], 'random': []}
        path = os.path.join(directory, r['variant'], r['module'], '%s_run%s_measurements.csv.gz' % (r['target'], r['run']))
        with gzip.open(path, 'rt') as f:
            for line in f:
                name, _, value = line.strip().partition(',')
                classes[name].append(int(value))
        s, t = sorted(classes['static']), sorted(classes['random'])
        largest = max(abs(quantile(s, q / 100) - quantile(t, q / 100)) for q in range(5, 96))
        print('%-40s %-15s %3s %9d %10d %10d %8d %8d' % (r['target'], r['variant'], r['run'], len(s) + len(t), quantile(s, 0.5), quantile(t, 0.5),
                                                       quantile(s, 0.5) - quantile(t, 0.5), largest))


def main():
    if len(sys.argv) > 2 and sys.argv[1] == '--collection':
        describe_collection(sys.argv[2], sys.argv[3:])
        return
    index = {r['target']: r for r in csv.DictReader(open(os.path.join(HERE, 'measurements', 'index.csv')))}
    for target in sys.argv[1:]:
        row = index.get(target)
        if row is None or int(row['measurements']) == 0:
            print('%s: no saved measurements (%s)' % (target, row['harness'] if row else 'unknown target'))
            continue
        describe(row['module'], target)


if __name__ == '__main__':
    main()
