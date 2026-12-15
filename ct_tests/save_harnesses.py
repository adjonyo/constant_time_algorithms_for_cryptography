#!/usr/bin/env python3
"""Save in ct_tests/entry_points/ the harnesses which the toolchain generated from the entry points, for review.

usage: save_harnesses.py gate <directory> <toolchain commit> [<module> ...]
           <directory>/<module>/ is the work directory of ct_tests/run.sh for each module (CT_WORK): the harnesses
           of Timecop (timecop/<target>/<target>.c) and of Binsec (binsec/<target>/<target>.{c,ini,gdb}, and
           attempt/binsec/... for the targets which are not gated with Binsec) are copied, for the modules which are
           named (all the modules which have a directory, by default). With the default CT_WORK of run.sh: build/ct
       save_harnesses.py dudect <directory> <toolchain commit>
           <directory>/<module>/n<N>/dudect/<target>/<target>.c is a copy of the build directories of
           ct_tests/measure_on_machine.py on the measurement machine (and <module>/<variant>/n<N>/... for the
           variants): for each target the harness of the batch size which was measured is copied
       save_harnesses.py check
           exit with 1 when a saved harness is not the one recorded, or was generated from another entry point

The harness is not generated here: it is copied from the directories of the run, so that the saved file is the
source which was compiled and run. harness_manifest.json records, for each of them, the digest of the file, the
digest of the entry of the target in the entry point at that time, and the commit of the toolchain.

  timecop/harness/<module>/<target>.c
  binsec/harness/<module>/<target>.c, .ini (script of Binsec), .gdb (script which takes the snapshot)
  dudect/harness/<module>/<target>.c                        measurement harness (dudect and RTLF use its measurements)
  dudect/harness_variants/<variant>/<module>/<target>.c     harness of a variant of the classes (controls, investigation)
"""
import csv
import hashlib
import json
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
TREE = os.path.join(HERE, 'entry_points')
MANIFEST = os.path.join(TREE, 'harness_manifest.json')
PRIVATE = re.compile(r'/home/|/Users/|/root/|/work/|/repo/|/toolchain/|\b\d{1,3}\.\d{1,3}\.\d{1,3}\.\d{1,3}\b')


def digest(data):
    return hashlib.sha256(data if isinstance(data, bytes) else data.encode()).hexdigest()


def entry_digest(entry):
    return digest(json.dumps(entry, sort_keys=True))


def load_manifest():
    return json.load(open(MANIFEST)) if os.path.isfile(MANIFEST) else {}


def save(manifest, source, relative, entry, commit, extra=None):
    data = open(source, 'rb').read()
    assert not PRIVATE.search(data.decode(errors='replace')), 'absolute path or address in ' + source
    path = os.path.join(TREE, relative)
    os.makedirs(os.path.dirname(path), exist_ok=True)
    open(path, 'wb').write(data)
    manifest[relative] = dict({'sha256': digest(data), 'entry_sha256': entry_digest(entry), 'toolchain': commit}, **(extra or {}))


def targets_of(tool, name):
    path = os.path.join(TREE, tool, name + '.json')
    return json.load(open(path))['targets'] if os.path.isfile(path) else {}


def modules():
    return sorted(f[:-3] for f in os.listdir(os.path.join(HERE, 'targets')) if f.endswith('.py'))


def gate(root, commit, selected=()):
    manifest = load_manifest()
    count = 0
    for module in (selected or modules()):
        work = os.path.join(root, module)
        if not os.path.isdir(work):
            continue
        for target, entry in targets_of('timecop', module).items():
            save(manifest, os.path.join(work, 'timecop', target, target + '.c'), 'timecop/harness/%s/%s.c' % (module, target), entry, commit)
            count += 1
        for name, sub in ((module, ''), (module + '_attempt', 'attempt')):
            for target, entry in targets_of('binsec', name).items():
                for ext in ('c', 'ini', 'gdb'):
                    save(manifest, os.path.join(work, sub, 'binsec', target, target + '.' + ext),
                         'binsec/harness/%s/%s.%s' % (module, target, ext), entry, commit, {'gated': not sub})
                count += 1
        # the harnesses of the run without optimisation are generated from the same entries: they must be the same files
        for tool in ('timecop', 'binsec'):
            for target in targets_of(tool, module + '_O0'):
                unoptimised = os.path.join(work, 'O0', tool, target, target + '.c')
                saved = os.path.join(TREE, tool, 'harness', module, target + '.c')
                assert open(unoptimised, 'rb').read() == open(saved, 'rb').read(), 'the -O0 harness differs: ' + unoptimised
    json.dump(manifest, open(MANIFEST, 'w'), indent=1, sort_keys=True)
    print('%d harnesses of Timecop and Binsec saved' % count)


def dudect(root, commit):
    manifest = load_manifest()
    count = 0
    collections = (('measurements', 'dudect/harness/%(module)s/%(target)s.c'),
                   ('measurements_controls', 'dudect/harness_variants/%(variant)s/%(module)s/%(target)s.c'),
                   ('measurements_investigation', 'dudect/harness_variants/%(variant)s/%(module)s/%(target)s.c'))
    for directory, pattern in collections:
        index = os.path.join(HERE, directory, 'index.csv')
        if not os.path.isfile(index):
            continue
        for r in csv.DictReader(open(index)):
            if not int(r['measurements'] or 0):
                continue
            variant = r.get('variant') or 'standard'
            sub = '' if variant == 'standard' else variant
            source = os.path.join(root, r['module'], sub, 'n' + r['batch_size'], 'dudect', r['target'], r['target'] + '.c')
            if not os.path.isfile(source):
                continue   # another collection (another directory of the machine)
            relative = pattern % dict(r, variant=variant)
            if directory != 'measurements' and variant == 'standard':
                # the standard classes of a collection with repetitions: the harness is the one of the target
                assert open(source, 'rb').read() == open(os.path.join(TREE, 'dudect/harness/%(module)s/%(target)s.c' % r), 'rb').read()
                continue
            save(manifest, source, relative, targets_of('dudect', r['module'])[r['target']], commit, {'batch_size': int(r['batch_size'])})
            count += 1
    json.dump(manifest, open(MANIFEST, 'w'), indent=1, sort_keys=True)
    print('%d harnesses of dudect saved (several lines of an index may name the same one)' % count)


def check():
    manifest = load_manifest()
    wrong = []
    entries = {}
    for tool in ('timecop', 'binsec', 'dudect'):
        for module in modules():
            for name in (module, module + '_attempt'):
                for target, entry in targets_of(tool, name).items():
                    entries[(tool, module, target)] = entry_digest(entry)
    seen = set()
    for relative, record in sorted(manifest.items()):
        parts = relative.split('/')
        tool, module, target = parts[0], parts[-2], parts[-1].rsplit('.', 1)[0]
        path = os.path.join(TREE, relative)
        if not os.path.isfile(path) or digest(open(path, 'rb').read()) != record['sha256']:
            wrong.append(relative + ': the file is not the one which was saved')
        elif entries.get((tool, module, target)) != record['entry_sha256']:
            wrong.append(relative + ': generated from another version of the entry of the target')
        if parts[1] == 'harness':
            seen.add((tool, module, target))
    index = os.path.join(HERE, 'measurements', 'index.csv')
    measured = set(r['target'] for r in csv.DictReader(open(index)) if int(r['measurements'] or 0)) if os.path.isfile(index) else set()
    for tool, module, target in sorted(set(entries) - seen):
        if tool != 'dudect' or target in measured:
            wrong.append('%s/harness/%s/%s: no saved harness' % (tool, module, target))
    for root, _, names in os.walk(TREE):
        for name in names:
            relative = os.path.relpath(os.path.join(root, name), TREE)
            if '/harness' in relative and relative not in manifest:
                wrong.append(relative + ': not in harness_manifest.json')
    if wrong:
        print('the saved harnesses are not up to date (run the tools again, then ct_tests/save_harnesses.py):')
        for line in wrong[:40]:
            print('  ' + line)
        print('  (%d in all)' % len(wrong))
        return 1
    print('%d saved harness files are the ones recorded, generated from the current entry points' % len(manifest))
    return 0


def main():
    command = sys.argv[1] if len(sys.argv) > 1 else ''
    if command == 'gate' and len(sys.argv) >= 4:
        gate(sys.argv[2], sys.argv[3], sys.argv[4:])
    elif command == 'dudect' and len(sys.argv) == 4:
        dudect(sys.argv[2], sys.argv[3])
    elif command == 'check':
        sys.exit(check())
    else:
        sys.exit(__doc__)


if __name__ == '__main__':
    main()
