#!/usr/bin/env python3
"""Check the assembly excerpts quoted in the solutions of the series G (Compiler Explorer) and P (platforms).

usage: check_asm.py                    check the saved excerpts against the patterns of asm_checks.json (offline)
       check_asm.py --online           compile each snippet again with Compiler Explorer and check the fresh output
       check_asm.py --online --save    same, and write the fresh output over the saved excerpts
       check_asm.py --only G3 ...      restrict to some exercises
       check_asm.py show <source> <compiler id> "<flags>" [function]     print the assembly of one compilation

Each check of ../asm_checks.json names a source file of the exercises (path relative to the root of the repository),
a compiler of Compiler Explorer (its identifier, as listed by https://godbolt.org/api/compilers/c) and its flags,
a function, the regular expressions which the assembly of this function must contain and the ones which it must not
contain, and the file in which the excerpt is saved. A check whose compiler is "local-cc" is compiled with the local
compiler `cc`, and skipped when its version does not contain the text given in "requires".

With --online, only the source of the snippet, the identifier of the compiler and the flags are sent.
"""
import json
import os
import re
import subprocess
import sys
import tempfile
import time
import urllib.request

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '..', '..'))
MANIFEST = os.path.join(HERE, '..', 'asm_checks.json')
API = 'https://godbolt.org/api/compiler/%s/compile'


def compile_online(source_text, compiler, flags):
    """Assembly (list of lines) produced by a compiler of Compiler Explorer."""
    body = {'source': source_text,
            'options': {'userArguments': flags,
                        'filters': {'intel': True, 'labels': True, 'directives': True, 'commentOnly': True,
                                    'demangle': True, 'libraryCode': False, 'trim': False, 'binary': False,
                                    'execute': False}}}
    request = urllib.request.Request(API % compiler, data=json.dumps(body).encode(),
                                     headers={'Content-Type': 'application/json', 'Accept': 'application/json',
                                              'User-Agent': 'check-asm-script'})
    time.sleep(0.4)                 # be gentle with the public service
    for attempt in range(6):
        try:
            with urllib.request.urlopen(request, timeout=90) as response:
                result = json.load(response)
            break
        except Exception:           # network errors, or too many requests: wait and try again
            if attempt == 5:
                raise
            time.sleep(10 * (attempt + 1))
    if result.get('code', 0) != 0:
        raise RuntimeError('compilation failed: ' + ' '.join(l.get('text', '') for l in result.get('stderr', []))[:400])
    return [line.get('text', '') for line in result.get('asm', [])]


def compile_local(path, flags):
    """Assembly (list of lines) produced by the local compiler cc, in Intel syntax on x86."""
    with tempfile.TemporaryDirectory() as tmp:
        out = os.path.join(tmp, 'out.s')
        command = ['cc'] + flags.split() + ['-S', '-o', out, path]
        subprocess.run(command, check=True, capture_output=True)
        lines = open(out).read().split('\n')
    kept = []
    for line in lines:
        stripped = line.strip()
        if stripped.startswith('.') and not stripped.endswith(':'):
            continue                     # directives
        if stripped.startswith('#') or stripped.startswith(';') or not stripped:
            continue
        kept.append(re.sub(r'\s+##.*$', '', line).replace('\t', '        ', 1).replace('\t', ' '))
    return kept


def local_version():
    try:
        return subprocess.run(['cc', '--version'], capture_output=True, text=True).stdout.split('\n')[0]
    except OSError:
        return ''


def extract(lines, function):
    """The lines of one function: from its label to the next label which is not local to it."""
    if not function:
        return lines
    out, inside = [], False
    for line in lines:
        m = re.match(r'^([A-Za-z_.$][\w.$]*):', line)
        if m:
            label = m.group(1)
            if label in (function, '_' + function):
                inside = True
            elif inside and not re.match(r'^(\.L|L|LBB|\.LBB)', label):
                break
        if inside:
            out.append(line)
    return out


def verdict(text, check):
    problems = []
    for pattern in check.get('must_match', []):
        if not re.search(pattern, text, re.M):
            problems.append('missing /%s/' % pattern)
    for pattern in check.get('must_not_match', []):
        if re.search(pattern, text, re.M):
            problems.append('unexpected /%s/' % pattern)
    return problems


def produce(check):
    source = os.path.join(ROOT, check['source'])
    if check['compiler'] == 'local-cc':
        if check.get('requires', '') not in local_version():
            return None
        lines = compile_local(source, check['flags'])
    else:
        lines = compile_online(open(source).read(), check['compiler'], check['flags'])
    return '\n'.join(extract(lines, check.get('function'))) + '\n'


def header(check):
    return '# %s | %s | %s | %s\n' % (check['source'], check['compiler_name'], check['flags'] or '(no flag)',
                                    check.get('function') or 'whole file')


def main():
    args = sys.argv[1:]
    if args and args[0] == 'show':
        source, compiler, flags = args[1], args[2], args[3]
        function = args[4] if len(args) > 4 else None
        fake = {'source': os.path.relpath(os.path.abspath(source), ROOT), 'compiler': compiler, 'flags': flags,
                'function': function}
        print(produce(fake))
        return 0
    online, save = '--online' in args, '--save' in args
    only = args[args.index('--only') + 1:] if '--only' in args else None
    checks = json.load(open(MANIFEST))
    failed = skipped = passed = 0
    for check in checks:
        if only and check['id'] not in only:
            continue
        name = '%-3s %-34s %-28s %-30s' % (check['id'], check.get('function') or '-', check['compiler_name'][:28],
                                          check['flags'][:30])
        saved = os.path.join(HERE, '..', check['saved'])
        if online or check['compiler'] == 'local-cc':
            if check['compiler'] == 'local-cc' and not online and os.path.isfile(saved) and not save:
                text = ''.join(l for l in open(saved) if not l.startswith('# '))
            else:
                try:
                    text = produce(check)
                except Exception as error:
                    print('ERROR  ' + name + ' ' + str(error)[:200])
                    failed += 1
                    continue
                if text is None:
                    print('SKIP   ' + name + ' (local compiler is not %s)' % check.get('requires'))
                    skipped += 1
                    if not os.path.isfile(saved):
                        continue
                    text = ''.join(l for l in open(saved) if not l.startswith('# '))
                elif save:
                    os.makedirs(os.path.dirname(saved), exist_ok=True)
                    open(saved, 'w').write(header(check) + text)
        else:
            if not os.path.isfile(saved):
                print('ERROR  ' + name + ' no saved excerpt ' + check['saved'])
                failed += 1
                continue
            text = ''.join(l for l in open(saved) if not l.startswith('# '))
        problems = verdict(text, check)
        if problems:
            failed += 1
            print('FAIL   ' + name + ' ' + '; '.join(problems))
        else:
            passed += 1
            print('ok     ' + name)
    print('%d checks passed, %d failed, %d skipped (%s)' % (passed, failed, skipped,
                                                            'compiled again' if online else 'saved excerpts'))
    return 1 if failed else 0


if __name__ == '__main__':
    sys.exit(main())
