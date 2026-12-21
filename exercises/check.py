#!/usr/bin/env python3
"""Check the material of the exercises.

usage: python3 exercises/check.py [--solutions] [--gcc] [--quick]

1. the text: every exercise of exercises/text has a unique identifier, numbered in order in its series, and a level;
   every file named in the text (\\exfile, \\lstinputlisting, \\input) exists;
2. every JSON file is valid, and every entry point has the fields which the toolchain expects;
3. the C code compiles without warning (-Wall -Wextra -Werror) and the tests pass, with the default compiler;
4. the tests pass again under the address and undefined-behaviour sanitizers (skipped with --quick);
5. with --gcc: the same build and tests with gcc, in the Docker image of the toolchain.

--solutions does the steps 3 to 5 with the files of ../exercises_solutions in place of the files of the same name
(it is what exercises_solutions/check.py calls). The exit status is 0 when everything passes.
"""
import glob
import json
import os
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
IMAGE = os.environ.get('CT_IMAGE', 'olivierkoffi/ct-fuzzing-toolchain:2026-12-21')
failures = []


def report(name, ok, detail=''):
    print('%-7s %s%s' % ('ok' if ok else 'FAILED', name, (' - ' + detail) if detail else ''), flush=True)
    if not ok:
        failures.append(name)


def exercises_of_the_text():
    """[(identifier, level, title, file)] in the order of the text"""
    found = []
    for path in sorted(glob.glob(os.path.join(HERE, 'text', '**', '*.tex'), recursive=True)):
        for match in re.finditer(r'\\begin\{exercise\}\{([A-Z]\d+)\}\{(\d)\}\{([^}]*)\}', open(path).read()):
            found.append((match.group(1), int(match.group(2)), match.group(3), os.path.relpath(path, HERE)))
    return found


def check_text():
    exercises = exercises_of_the_text()
    identifiers = [e[0] for e in exercises]
    report('text: identifiers are unique (%d exercises)' % len(exercises), len(set(identifiers)) == len(identifiers))
    for letter in sorted({i[0] for i in identifiers}):
        numbers = sorted(int(i[1:]) for i in identifiers if i[0] == letter)
        report('text: series %s is numbered 1 to %d' % (letter, len(numbers)), numbers == list(range(1, len(numbers) + 1)),
               '' if numbers == list(range(1, len(numbers) + 1)) else str(numbers))
    report('text: levels are 1, 2 or 3', all(e[1] in (1, 2, 3) for e in exercises))
    missing = []
    for path in sorted(glob.glob(os.path.join(HERE, 'text', '**', '*.tex'), recursive=True)):
        text = open(path).read()
        for name in re.findall(r'\\exfile\{([^}]*)\}', text):
            name = '' if name == 'exercises' else (name[len('exercises/'):] if name.startswith('exercises/') else name)
            if name and not os.path.exists(os.path.join(HERE, name)):
                missing.append(name)
        for name in re.findall(r'\\lstinputlisting\[[^\]]*\]\{([^}]*)\}', text) + re.findall(r'\\input\{(\.\./[^}]*)\}', text):
            target = os.path.normpath(os.path.join(ROOT, 'book', name))
            if not (os.path.exists(target) or os.path.exists(target + '.tex')):
                missing.append(name)
        for reference in re.findall(r'\\exref\{([^}]*)\}', text):
            if reference not in identifiers:
                missing.append('exercise ' + reference)
    report('text: the files and the exercises named in the text exist', not missing, ', '.join(sorted(set(missing))))


def check_json(folder):
    bad = []
    fields = {'initialization', 'function_call', 'return_type', 'secret_arguments', 'includes', 'random_data'}
    count = 0
    for path in sorted(glob.glob(os.path.join(folder, '**', '*.json'), recursive=True)):
        if os.sep + 'build' + os.sep in path:
            continue
        count += 1
        try:
            content = json.load(open(path))
        except ValueError as error:
            bad.append('%s (%s)' % (os.path.relpath(path, ROOT), error))
            continue
        if isinstance(content, dict) and 'compilation_flags' in content:
            for name, target in content.get('targets', {}).items():
                if not fields <= set(target):
                    bad.append('%s: target %s lacks a field' % (os.path.relpath(path, ROOT), name))
    report('json: %d files of %s are valid' % (count, os.path.relpath(folder, ROOT)), not bad, '; '.join(bad))


def make(label, arguments, solutions):
    command = ['make', '-C', HERE, '-j4', 'check'] + arguments + (['SOLUTIONS=1'] if solutions else [])
    done = subprocess.run(command, capture_output=True, text=True)
    lines = [l for l in (done.stdout + done.stderr).split('\n') if 'FAILED' in l or 'error:' in l or 'warning:' in l or 'Error ' in l]
    tail = [l for l in done.stdout.split('\n') if l.startswith('all the tests passed')]
    report(label, done.returncode == 0, tail[0] if tail and done.returncode == 0 else '\n        '.join(lines[:8]))


def check_gcc(solutions):
    if subprocess.run(['docker', 'image', 'inspect', IMAGE], capture_output=True).returncode != 0:
        print('skipped gcc: the Docker image %s is not available' % IMAGE)
        return
    work = os.path.join(ROOT, 'exercises_solutions' if solutions else 'exercises', 'build', 'gcc')
    os.makedirs(work, exist_ok=True)
    command = ['docker', 'run', '--rm', '-v', ROOT + ':/repo:ro', '-v', work + ':/work', '-w', '/repo/exercises', IMAGE,
               'sh', '-c', 'gcc --version | head -1 && make -j4 CC=gcc CFLAGS="-O2 -g -Werror" BUILD=/work/native check'
               + (' SOLUTIONS=1' if solutions else '')
               + ' && make -j4 CC=gcc CFLAGS="-O1 -g -Werror -fsanitize=address,undefined" BUILD=/work/sanitizer check'
               + (' SOLUTIONS=1' if solutions else '')]
    done = subprocess.run(command, capture_output=True, text=True)
    version = done.stdout.split('\n')[0] if done.stdout else ''
    passed = done.stdout.count('all the tests passed')
    lines = [l for l in (done.stdout + done.stderr).split('\n') if 'FAILED' in l or 'error:' in l or 'Error ' in l or 'not found' in l]
    report('gcc in the image (%s): build without warning, tests, sanitizers' % version, done.returncode == 0 and passed == 2,
           '\n        '.join(lines[:8]))


def main():
    solutions = '--solutions' in sys.argv
    kind = 'corrections' if solutions else 'exercises'
    if not solutions:
        check_text()
        check_json(HERE)
    compiler = subprocess.run(['cc', '--version'], capture_output=True, text=True).stdout.split('\n')[0]
    make('%s: build without warning and tests (%s)' % (kind, compiler), ['CFLAGS=-O2 -g -Werror'], solutions)
    if '--quick' not in sys.argv:
        sanitizer = os.path.join('..', 'exercises_solutions', 'build', 'sanitizer') if solutions else os.path.join('build', 'sanitizer')
        make('%s: tests under -fsanitize=address,undefined' % kind,
             ['CFLAGS=-O1 -g -Werror -fsanitize=address,undefined', 'BUILD=' + sanitizer], solutions)
    if '--gcc' in sys.argv:
        check_gcc(solutions)
    if not solutions:
        print('exercises: %s' % ('all the checks passed' if not failures else '%d CHECK(S) FAILED' % len(failures)))
    return failures


if __name__ == '__main__':
    sys.exit(1 if main() else 0)
