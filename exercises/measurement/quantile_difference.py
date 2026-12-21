#!/usr/bin/env python3
"""Describe a file of timing measurements with two classes: the quantiles of each class and their differences.

usage: quantile_difference.py <file> [<file> ...]
       quantile_difference.py --controls <directory of ct_tests/measurements_controls>

A file has one measurement per line, "<class>,<ticks>" (the separator may also be ';'), with two class labels,
usually "static" and "random"; it may be compressed with gzip. For each file the script prints the median of
each class, the difference of the medians, and the largest difference, over the percentiles 5 to 95, between
the same percentile of the two classes. This last number is the quantity which RTLF tests, without its
statistics: the script describes the measurements, it does not decide anything.

The second form does it for every A/A control file listed in the index of the directory (the files whose two
classes are the same input), and prints the 95th percentile of the largest differences, rounded up.
"""
import csv
import gzip
import math
import os
import sys


def load(path):
    classes = {}
    opener = gzip.open if path.endswith('.gz') else open
    with opener(path, 'rt') as f:
        for line in f:
            line = line.strip()
            if not line:
                continue
            name, _, value = line.replace(';', ',').partition(',')
            classes.setdefault(name, []).append(int(value))
    if len(classes) != 2:
        sys.exit('%s: expected two classes, found %s' % (path, sorted(classes)))
    return classes


def quantile(sorted_values, q):
    return sorted_values[min(len(sorted_values) - 1, int(q * len(sorted_values)))]


def describe(path):
    """Returns (number of measurements, median of each class, largest difference over the percentiles 5 to 95)."""
    classes = load(path)
    (name_a, a), (name_b, b) = sorted(classes.items(), reverse=True)   # "static" before "random"
    a, b = sorted(a), sorted(b)
    largest = max(abs(quantile(a, q / 100) - quantile(b, q / 100)) for q in range(5, 96))
    return name_a, name_b, len(a), len(b), quantile(a, 0.5), quantile(b, 0.5), largest


def main():
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    if sys.argv[1] == '--controls':
        directory = sys.argv[2]
        differences = []
        print('%-36s %-10s %3s %10s %8s' % ('target', 'variant', 'run', 'median', 'largest'))
        for row in csv.DictReader(open(os.path.join(directory, 'index.csv'))):
            if row['variant'] not in ('aa-zero', 'aa-random') or not int(row['measurements'] or 0):
                continue
            path = os.path.join(directory, row['variant'], row['module'],
                                '%s_run%s_measurements.csv.gz' % (row['target'], row['run']))
            _, _, _, _, median_a, _, largest = describe(path)
            differences.append(largest)
            print('%-36s %-10s %3s %10d %8d' % (row['target'], row['variant'], row['run'], median_a, largest))
        differences.sort()
        print('%d control files; largest differences: minimum %d, median %d, maximum %d'
              % (len(differences), differences[0], quantile(differences, 0.5), differences[-1]))
        print('95th percentile of the largest differences, rounded up: %d ticks'
              % int(math.ceil(quantile(differences, 0.95))))
        return
    for path in sys.argv[1:]:
        name_a, name_b, n_a, n_b, median_a, median_b, largest = describe(path)
        print('%s: %d %s, %d %s' % (os.path.basename(path), n_a, name_a, n_b, name_b))
        print('  median %s %d, median %s %d, difference of the medians %d' % (name_a, median_a, name_b, median_b, median_a - median_b))
        print('  largest difference between the percentiles 5 to 95 of the two classes: %d' % largest)


if __name__ == '__main__':
    main()
