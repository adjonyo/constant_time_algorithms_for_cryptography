#!/usr/bin/env python3
"""Check the corrections of the exercises.

usage: python3 exercises_solutions/check.py [--gcc] [--quick] [--toolchain] [--statistics] [--online]

Always:
1. the checks of exercises/check.py on the exercises as they are distributed (text, JSON files, build, tests, sanitizers);
2. every exercise of the text has its correction (a section "## <identifier> - ..." in a SOLUTIONS.md);
3. the same build and tests with the corrected files in place of the files of the exercises;
4. the saved assembly excerpts contain what the corrections say (tools/check_asm.py, without network).
On request:
--gcc         the builds and the tests again with gcc, in the Docker image of the toolchain;
--toolchain   every Timecop, Binsec and gate run of the exercises and of the corrections is made again in the image,
              and its verdict compared with the recorded one (tools/check_toolchain.py; about two hours);
--statistics  the dudect and RTLF runs of the chapter on measurements (tools/check_statistics.py; a few minutes);
--online      the assembly excerpts are compiled again through the API of Compiler Explorer (tools/check_asm.py --online).
The exit status is 0 when everything which was run passes.
"""
import glob
import os
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
sys.path.insert(0, os.path.join(ROOT, 'exercises'))
import check as exercises_check  # noqa: E402


def step(label, command):
    done = subprocess.run(command, cwd=ROOT, capture_output=True, text=True)
    lines = [l for l in (done.stdout + done.stderr).strip().split('\n') if l]
    last = lines[-1] if lines else ''
    bad = [l for l in lines if 'MISMATCH' in l or 'FAIL' in l or 'Traceback' in l][:10]
    exercises_check.report(label, done.returncode == 0, last if done.returncode == 0 else '\n        '.join(bad + [last]))


def main():
    arguments = sys.argv[1:]
    exercises_check.check_text()
    exercises_check.check_json(os.path.join(ROOT, 'exercises'))
    exercises_check.check_json(HERE)

    # 2. one correction for each exercise
    sections = set()
    for path in glob.glob(os.path.join(HERE, '*', 'SOLUTIONS*.md')):
        sections |= set(re.findall(r'^## ([A-Z]\d+)\b', open(path).read(), re.M))
    identifiers = [e[0] for e in exercises_check.exercises_of_the_text()]
    missing = [i for i in identifiers if i not in sections]
    extra = sorted(sections - set(identifiers))
    exercises_check.report('corrections: one section for each of the %d exercises' % len(identifiers), not missing and not extra,
                           ('missing: %s ' % ', '.join(missing) if missing else '') + ('unknown: %s' % ', '.join(extra) if extra else ''))

    # 1. and 3. the two builds
    saved = list(sys.argv)
    for solutions in (False, True):
        sys.argv = [saved[0]] + [a for a in arguments if a in ('--gcc', '--quick')] + (['--solutions'] if solutions else [])
        kind = 'corrections' if solutions else 'exercises'
        compiler = subprocess.run(['cc', '--version'], capture_output=True, text=True).stdout.split('\n')[0]
        exercises_check.make('%s: build without warning and tests (%s)' % (kind, compiler), ['CFLAGS=-O2 -g -Werror'], solutions)
        if '--quick' not in arguments:
            sanitizer = os.path.join('..', 'exercises_solutions', 'build', 'sanitizer') if solutions else os.path.join('build', 'sanitizer')
            exercises_check.make('%s: tests under -fsanitize=address,undefined' % kind,
                                 ['CFLAGS=-O1 -g -Werror -fsanitize=address,undefined', 'BUILD=' + sanitizer], solutions)
        if '--gcc' in arguments:
            exercises_check.check_gcc(solutions)
    sys.argv = saved

    # 4. the assembly excerpts
    step('assembly: the saved excerpts match the corrections', [sys.executable, 'exercises_solutions/tools/check_asm.py'])
    if '--online' in arguments:
        step('assembly: compiled again with Compiler Explorer', [sys.executable, 'exercises_solutions/tools/check_asm.py', '--online'])
    if '--toolchain' in arguments:
        step('toolchain: Timecop, Binsec and gate verdicts', [sys.executable, 'exercises_solutions/tools/check_toolchain.py'])
    if '--statistics' in arguments:
        step('statistics: dudect and RTLF verdicts', [sys.executable, 'exercises_solutions/tools/check_statistics.py'])
    skipped = [o for o in ('--gcc', '--toolchain', '--statistics', '--online') if o not in arguments]
    if skipped:
        print('not run (ask for them with the option): ' + ' '.join(skipped))
    failures = exercises_check.failures
    print('corrections: %s' % ('all the checks passed' if not failures else '%d CHECK(S) FAILED' % len(failures)))
    return 1 if failures else 0


if __name__ == '__main__':
    sys.exit(main())
