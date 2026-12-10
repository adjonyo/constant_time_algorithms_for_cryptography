#!/usr/bin/env python3
"""Collect, for each target, the verdict and a capture of the output of Timecop and Binsec.

usage (inside the container): collect.py <work directory> <module>
It reads <work>/timecop/<target>/<target>.xml, <work>/binsec/<target>/<target>.log and <work>/ct_results/summary.json,
and writes <work>/captures.json.
"""
import json
import os
import re
import sys
import xml.etree.ElementTree as ET

MAX_ITEMS = 4


def timecop_capture(work, name):
    path = os.path.join(work, 'timecop', name, name + '.xml')
    if not os.path.isfile(path):
        return None, ['(no Timecop output)']
    try:
        root = ET.parse(path).getroot()
    except ET.ParseError as error:
        return 'error', ['(unreadable Valgrind XML: %s)' % error]
    errors = [e for e in root.findall('error')]
    lines = ['valgrind (timecop): %d error(s) reported on secret (poisoned) data' % len(errors)]
    seen = set()
    for e in errors:
        kind = e.findtext('kind') or ''
        what = e.findtext('what') or e.findtext('xwhat/text') or ''
        frame = e.find('stack/frame')
        where = ''
        if frame is not None:
            where = '%s (%s:%s)' % (frame.findtext('fn') or '?', frame.findtext('file') or '?', frame.findtext('line') or '?')
        key = (kind, what, where)
        if key in seen:
            continue
        seen.add(key)
        if len(seen) <= MAX_ITEMS:
            lines.append('  %s: %s' % (kind, what))
            lines.append('    at %s' % where)
    if len(seen) > MAX_ITEMS:
        lines.append('  ... and %d more distinct report(s)' % (len(seen) - MAX_ITEMS))
    return ('insecure' if errors else 'secure'), lines


def binsec_capture(work, name):
    path = os.path.join(work, 'binsec', name, name + '.log')
    if not os.path.isfile(path):
        return None, ['(no Binsec output)']
    text = open(path, errors='replace').read()
    status = 'unknown'
    m = re.search(r'Program status is : (\w+)', text)
    if m:
        status = m.group(1)
    leaks, infos = [], []
    for line in text.split('\n'):
        line = line.rstrip()
        if line.startswith('[checkct:result]') and 'Program status' not in line:
            leaks.append(line)
        elif line.startswith('[checkct:result]') or line.startswith('[checkct:info]') or 'Exploration is incomplete' in line or 'maximal depth' in line \
                or line.startswith('[sse:warning]') and 'timeout' in line.lower():
            infos.append(line)
    lines = []
    distinct = []
    for l in leaks:
        kind = re.sub(r'0x[0-9a-f]+', '0x...', l)
        if kind not in [k for k, _ in distinct]:
            distinct.append((kind, l))
    for _, l in distinct[:MAX_ITEMS]:
        lines.append(l)
    if len(leaks) > MAX_ITEMS:
        lines.append('... %d leaking instruction(s) reported in total' % len(leaks))
    lines += infos
    if not lines:
        lines = ['(Binsec did not report a status: timeout or error)'] + text.strip().split('\n')[-3:]
    return status, lines


def main():
    work, module = sys.argv[1], sys.argv[2]
    claims = json.load(open(os.path.join(work, 'claims.json')))
    gate, findings, verdicts, reasons = {}, {}, {}, []
    for tool in ('timecop', 'binsec'):
        summary_path = os.path.join(work, 'ct_results_' + tool, 'summary.json')
        if not os.path.isfile(summary_path):
            continue
        summary = json.load(open(summary_path))
        verdicts[tool] = summary.get('verdict')
        reasons += summary.get('reasons', [])
        for t in summary.get('targets', []):
            gate[(t['tool'], t['target'])] = t
        for f in summary.get('findings', []):
            findings.setdefault((f['tool'], f['target']), []).append(
                {k: f.get(k) for k in ('leak_class', 'function', 'file', 'line', 'status', 'message')})
    order = ['ERROR', 'FAIL', 'PASS']
    verdict = min(verdicts.values(), key=lambda v: order.index(v) if v in order else 0) if verdicts else 'ERROR'
    out = {'module': module, 'gate_verdict': verdict, 'gate_verdicts': verdicts, 'gate_reasons': reasons,
           'targets': {}}
    for name, claim in claims.items():
        entry = {'claim': claim, 'tools': {}}
        for tool, capture in (('timecop', timecop_capture), ('binsec', binsec_capture)):
            if tool not in claim['tools']:
                continue
            status, lines = capture(work, name)
            g = gate.get((tool, name), {})
            entry['tools'][tool] = {'status': g.get('tool_status', status), 'raw_status': status,
                                    'gate': g.get('verdict'), 'notes': g.get('notes', []),
                                    'capture': lines, 'findings': findings.get((tool, name), [])}
        if 'binsec' not in claim['tools']:
            # Binsec was run without gating: its output is recorded as it is
            status, lines = binsec_capture(os.path.join(work, 'attempt'), name)
            entry['binsec_attempt'] = {'status': status, 'capture': lines}
        if claim['expect'] == 'no-leak-in-this-build':
            # results of the same target on the build without optimisation
            entry['unoptimised'] = {}
            for tool, capture in (('timecop', timecop_capture), ('binsec', binsec_capture)):
                status, lines = capture(os.path.join(work, 'O0'), name)
                entry['unoptimised'][tool] = {'status': status, 'capture': lines}
        out['targets'][name] = entry
    json.dump(out, open(os.path.join(work, 'captures.json'), 'w'), indent=1)
    print(module, 'gate:', out['gate_verdict'], '-', len(out['targets']), 'targets')


if __name__ == '__main__':
    main()
