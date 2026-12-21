#!/usr/bin/env python3
"""Print, for each target, the verdict of Timecop or Binsec and the lines of its output which matter.

usage (inside the container): verdict.py <directory of the run> <timecop|binsec> <target> [target ...]

It reads <run>/timecop/<target>/<target>.xml (the Valgrind report) or <run>/binsec/<target>/<target>.log, with
the functions which the constant-time tests of the library use for the appendix "Evidence" of the book
(ct_tests/collect.py), and writes <run>/verdict_<tool>.json.
"""
import json
import os
import re
import sys
import xml.etree.ElementTree as ET

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'ct_tests'))
from collect import binsec_capture, timecop_capture  # noqa: E402


def timecop_classes(run, name):
    """The leak classes of the Valgrind report, as the gate of the toolchain names them."""
    classes = set()
    try:
        root = ET.parse(os.path.join(run, 'timecop', name, name + '.xml')).getroot()
    except (OSError, ET.ParseError):
        return []
    for error in root.findall('error'):
        kind = error.findtext('kind') or ''
        what = error.findtext('what') or error.findtext('xwhat/text') or ''
        if kind == 'UninitCondition':
            classes.add('control-flow')
        elif kind == 'UninitValue' and 'ariable-latency' in what:
            classes.add('variable-latency')
        elif kind == 'UninitValue':
            classes.add('memory-access')
        else:
            classes.add('other')
    return sorted(classes)


def binsec_classes(lines):
    classes = set()
    for line in lines:
        if 'control flow leak' in line:
            classes.add('control-flow')
        if 'memory access leak' in line:
            classes.add('memory-access')
        if re.search(r'(divisor|dividend|multiplication) leak', line):
            classes.add('variable-latency')
    return sorted(classes)


def main():
    run, tool, names = sys.argv[1], sys.argv[2], sys.argv[3:]
    path = os.path.join(run, 'verdict_%s.json' % tool)
    out = json.load(open(path)) if os.path.isfile(path) else {}
    for name in names:
        if tool == 'timecop':
            status, lines = timecop_capture(run, name)
            classes = timecop_classes(run, name)
        else:
            status, lines = binsec_capture(run, name)
            classes = binsec_classes(lines)
        verdict = {'secure': 'secure', 'insecure': 'leak'}.get(status, status or 'error')
        out[name] = {'verdict': verdict, 'classes': classes, 'capture': lines}
        print('=== %s (%s): %s%s' % (name, tool, verdict, ' [' + ', '.join(classes) + ']' if classes else ''))
        for line in lines:
            print('    ' + line)
    json.dump(out, open(path, 'w'), indent=1)


if __name__ == '__main__':
    main()
