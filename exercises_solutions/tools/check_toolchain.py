#!/usr/bin/env python3
"""Run again the Timecop, Binsec and gate runs of the exercises and of their corrections, and compare the verdicts
with the ones recorded in exercises_solutions/toolchain_runs.json and exercises_solutions/<series>/toolchain_runs.json
(a run with a field "runner" is made by that script of exercises/ instead of ct.sh: the builds with clang).

usage: python3 exercises_solutions/tools/check_toolchain.py [--record] [--only ID ...] [--list]

Each run of the file is: an exercise (id), an entry point (path relative to exercises/ or exercises_solutions/),
whether the corrections replace the files of the exercises (solutions), a tool (timecop, binsec, gate:timecop or
gate:binsec, the gate also taking a policy), a target, and what was observed: the verdict (secure, leak, unknown
for Timecop and Binsec; PASS, FAIL, ERROR for the gate) and the leak classes (optional_classes: classes which
Binsec reports in some runs only, when its exploration is cut by a limit).
The runs are made by exercises/ct.sh, in the Docker image of the toolchain. --record prints the file with the
observed values instead of comparing (to be reviewed by hand before it replaces the recorded file).
"""
import glob
import json
import os
import re
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
RUNS = os.path.join(ROOT, 'exercises_solutions', 'toolchain_runs.json')
LINE = re.compile(r'^=== (\S+) \((timecop|binsec)\): (\S+?)(?: \[(.*)\])?$')


def run_group(entry_point, solutions, tool, policy, targets, runner=None):
    """One call of ct.sh for the targets of an entry point; returns {target: (verdict, classes)}."""
    env = dict(os.environ, EX_SOLUTIONS='1' if solutions else '0')
    if tool.startswith('gate:'):
        command = ['./ct.sh', 'gate', tool.split(':')[1], entry_point, policy] + targets
    else:
        command = ['./' + runner if runner else './ct.sh', tool, entry_point] + targets
    done = subprocess.run(command, cwd=os.path.join(ROOT, 'exercises'), env=env, capture_output=True, text=True)
    output = done.stdout + done.stderr
    results = {}
    if tool.startswith('gate:'):
        match = re.search(r'## Verdict: \*\*(\w+)\*\*', output)
        for target in targets:
            results[target] = (match.group(1) if match else 'ERROR', [])
    else:
        for line in output.split('\n'):
            match = LINE.match(line.strip())
            if match:
                classes = [c.strip() for c in match.group(4).split(',')] if match.group(4) else []
                results[match.group(1)] = (match.group(3), classes)
    return results, output


def main():
    arguments = sys.argv[1:]
    record = '--record' in arguments
    only = arguments[arguments.index('--only') + 1:] if '--only' in arguments else None
    runs = json.load(open(RUNS))
    if not record:
        # the runs which the chapters on Compiler Explorer and on platforms rely on have their own files
        for path in sorted(glob.glob(os.path.join(ROOT, 'exercises_solutions', '*', 'toolchain_runs.json'))):
            runs += json.load(open(path))
    if '--list' in arguments:
        for run in runs:
            print(run['id'], run['tool'], run['entry_point'], run['target'], run.get('expected'), run.get('classes'))
        return 0
    selected = [r for r in runs if only is None or r['id'] in only]
    groups = {}
    for run in selected:
        if run['tool'].startswith('gate:'):
            key = (run['entry_point'], run['solutions'], run['tool'], run.get('policy'), run['id'])
        else:
            key = (run['entry_point'], run['solutions'], run['tool'], None, run.get('runner'))
        groups.setdefault(key, []).append(run)
    mismatches = 0
    for (entry_point, solutions, tool, policy, extra), members in groups.items():
        targets = [t for r in members for t in r['target'].split()]
        runner = extra if not tool.startswith('gate:') else None
        results, output = run_group(entry_point, solutions, tool, policy, targets, runner)
        for run in members:
            verdict, classes = results.get(run['target'].split()[0], ('error', []))
            if record:
                run['expected'], run['classes'] = verdict, classes
                state = 'recorded'
            elif verdict == run.get('expected') and (tool.startswith('gate:')
                                                     or set(run.get('classes', [])) <= set(classes)
                                                     <= set(run.get('classes', [])) | set(run.get('optional_classes', []))):
                state = 'ok'
            else:
                state = 'MISMATCH (expected %s %s)' % (run.get('expected'), run.get('classes', []))
                mismatches += 1
            print('%-4s %-13s %-52s %-36s %-8s %s  %s' % (run['id'], tool, entry_point + (' [solutions]' if solutions else ''),
                                                        run['target'], verdict, ','.join(classes), state), flush=True)
    if record:
        json.dump(runs, open(RUNS + '.observed', 'w'), indent=1)
        print('observed values written to', os.path.relpath(RUNS + '.observed', ROOT))
        return 0
    print('%d run(s), %d mismatch(es)' % (len(selected), mismatches))
    return 1 if mismatches else 0


if __name__ == '__main__':
    sys.exit(main())
