#!/usr/bin/env python3
"""Make a COPY of the ct-fuzzing-toolchain pin the dudect harness with `taskset`.

usage: patch_dudect_taskset.py <copy of the toolchain>/ct-tools/dudect.py

With --dudect_cpu_core CORE, the toolchain pins the harness by calling sched_setaffinity between fork() and exec(),
after checking that CORE belongs to the cores on which the toolchain itself may run. On a machine whose
measurement cores are isolated (isolcpus), the toolchain runs on the system cores, so that the check refuses an
isolated core. This patch replaces the two statements: the core is not checked against the affinity of the
toolchain, and the harness is started as `taskset -c CORE ./harness ...`. Nothing else is changed: the harness,
its header and the format of the measurements are the ones of the toolchain. The patch is idempotent, and it
stops if the statements are not found (another version of the toolchain).
"""
import sys

REPLACEMENTS = [
    ('cpu_core = generic.validate_cpu_core(cpu_core)',
     'cpu_core = int(cpu_core)  # patched: the core is isolated, it is not in the affinity of the toolchain'),
    ('pin_harness = generic.pin_to_cpu_core(cpu_core)',
     "cmd_args_lst = ['taskset', '-c', str(cpu_core)] + cmd_args_lst  # patched: pinned with taskset"),
]


def main():
    path = sys.argv[1]
    text = open(path).read()
    for old, new in REPLACEMENTS:
        if new in text:
            continue
        if text.count(old) != 1:
            sys.exit('patch_dudect_taskset: statement not found in %s: %s' % (path, old))
        text = text.replace(old, new)
    open(path, 'w').write(text)
    print('patched:', path)


if __name__ == '__main__':
    main()
