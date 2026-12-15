#!/usr/bin/env python3
"""Derive the smallest difference of interest of RTLF (Delta) from the control measurements.

usage: make_delta.py            reads ct_tests/measurements_controls/, writes ct_tests/rtlf_delta.json

RTLF tests whether the quantiles of the two classes differ by more than Delta. The default of the toolchain,
0.01 tick, is below what the counter resolves. The value used next to it is the noise floor of the measurement
process itself, measured with A/A controls: collections made exactly like the others, on the same machine and in
the same session, in which the two classes are the same input (variant aa-zero: both all zero) or have the same
distribution (variant aa-random: both random). Whatever difference these files show is not a property of the
function.

  d(file)  = the largest difference, in ticks, between the percentiles 5 to 95 of the two classes
             (the grid of quantiles which RTLF compares; same computation as the column Diff. of the book)
  Delta    = the 95th percentile of d over all the control files, rounded up to a whole tick.
             The same value is used for every target.

How the rule was chosen. A first rule was written before the controls were collected: Delta(target) = A + B x
median(target), with A the largest d of the controls shorter than 1000 ticks and B the largest (d - A) / median
of the others. Applied to the controls it gives A = 1 and B = 0.2, a fifth of the duration of a function, which
is useless: in four of the 102 files (three of mlkem_byte_decode, one of bike_polynomial_set_bits) two identical
classes differ by 203 to 1221 ticks at some percentile. The measurements of these functions have several modes,
and a percentile which falls between two modes belongs to one or to the other according to the sample. In all the
other files d is at most 14 ticks, for durations from 65 to 550,000 ticks: the noise floor hardly depends on the
duration. The rule was therefore replaced by the percentile above, which the four files do not move. Both the
first rule and the replacement were fixed before any verdict of dudect or of RTLF on the new measurements was
computed. No fixed Delta covers a jump between two modes: that is left to the bootstrap of RTLF, and the verdicts
of the two tools on the control files themselves are in results_statistical/controls.json.
"""
import csv
import gzip
import json
import math
import os

from describe_measurements import quantile

HERE = os.path.dirname(os.path.abspath(__file__))
CONTROLS = os.path.join(HERE, 'measurements_controls')
SHORT = 1000   # ticks (first rule)
PERCENTILE = 95


def load(path):
    classes = {'static': [], 'random': []}
    with gzip.open(path, 'rt') as f:
        for line in f:
            name, _, value = line.strip().partition(',')
            classes[name].append(int(value))
    return classes


def largest_quantile_difference(classes):
    s, r = sorted(classes['static']), sorted(classes['random'])
    return max(abs(quantile(s, q / 100) - quantile(r, q / 100)) for q in range(5, 96))


def round_up_one_digit(x):
    if x <= 0:
        return 0.0
    e = math.floor(math.log10(x))
    return float('%.12g' % (math.ceil(x / 10 ** e - 1e-12) * 10 ** e))


def main():
    controls = []
    for r in csv.DictReader(open(os.path.join(CONTROLS, 'index.csv'))):
        if r['variant'] not in ('aa-zero', 'aa-random') or not int(r['measurements'] or 0):
            continue
        path = os.path.join(CONTROLS, r['variant'], r['module'], '%s_run%s_measurements.csv.gz' % (r['target'], r['run']))
        classes = load(path)
        controls.append({'target': r['target'], 'module': r['module'], 'variant': r['variant'], 'run': int(r['run']),
                         'measurements': int(r['measurements']), 'median_ticks': int(r['median_ticks']),
                         'largest_quantile_difference': largest_quantile_difference(classes)})
    assert controls, 'no control measurement'
    differences = sorted(c['largest_quantile_difference'] for c in controls)
    delta = int(math.ceil(quantile(differences, PERCENTILE / 100)))
    short = [c for c in controls if c['median_ticks'] < SHORT]
    long_ = [c for c in controls if c['median_ticks'] >= SHORT]
    first_a = int(math.ceil(max(c['largest_quantile_difference'] for c in short)))
    first_b = round_up_one_digit(max([max(0, c['largest_quantile_difference'] - first_a) / c['median_ticks'] for c in long_] or [0]))
    rule = {'rule': 'Delta = the percentile %d of the largest quantile difference (percentiles 5 to 95 of the two classes) of the '
                    'A/A control files, rounded up to a whole tick; the same value for every target' % PERCENTILE,
            # Delta(target) = A + B * median(target): the rule which is used has no term in the median
            'A_ticks': delta, 'B_per_tick_of_median': 0.0, 'percentile': PERCENTILE,
            'largest_difference': differences[-1],
            'files_above_delta': sum(1 for d in differences if d > delta),
            'first_rule_abandoned': {'rule': 'Delta(target) = A + B * median(target), A = largest difference of the controls with a median '
                                             'below %d ticks, B = largest (difference - A) / median over the others, one significant digit' % SHORT,
                                     'A_ticks': first_a, 'B_per_tick_of_median': first_b},
            'controls': controls}
    json.dump(rule, open(os.path.join(HERE, 'rtlf_delta.json'), 'w'), indent=1)
    print('%d control files: Delta = %d ticks (percentile %d of the differences); %d files above it, the largest difference is %d' % (
        len(controls), delta, PERCENTILE, rule['files_above_delta'], differences[-1]))
    print('first rule (abandoned): A = %d, B = %g per tick of median' % (first_a, first_b))
    for c in sorted(controls, key=lambda c: (c['median_ticks'], c['variant'], c['run'])):
        print('  %-36s %-9s run %d  median %7d  difference %5d' % (c['target'], c['variant'], c['run'], c['median_ticks'], c['largest_quantile_difference']))


if __name__ == '__main__':
    main()
