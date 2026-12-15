#!/usr/bin/env python3
"""Generate catalogue.tex: the list of all the constant-time functions of the library which have a
variable-time counterpart, with what the counterpart leaks. The text comes from the comment
"NOT CONSTANT TIME: ..." which precedes each variable-time function in the source code.
Run from the book directory:  python3 make_catalogue.py
"""
import glob
import os
import re

SRC = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'src')
MODULES = ['utils', 'binary_field', 'prime_field', 'binary_vector_space', 'polynomial_ring',
           'symmetric', 'lattice', 'mlkem', 'mldsa', 'slhdsa', 'fndsa', 'sqisign', 'hqc', 'bike', 'classic_mceliece']
TITLES = {'utils': 'Basic utilities', 'binary_field': 'Binary finite fields', 'prime_field': 'Prime finite fields',
          'binary_vector_space': 'Binary vector spaces', 'polynomial_ring': 'Polynomial rings', 'lattice': 'Lattices',
          'mlkem': 'ML-KEM', 'mldsa': 'ML-DSA', 'slhdsa': 'SLH-DSA', 'fndsa': 'FN-DSA', 'sqisign': 'SQIsign', 'hqc': 'HQC', 'bike': 'BIKE',
          'classic_mceliece': 'Classic McEliece', 'symmetric': 'Symmetric primitives'}
# counterparts whose name is not the name of the constant-time function plus the suffix
SPECIAL = {'utils_memcmp_not_constant_time': 'constant_time_memcmp',
           'utils_zero_not_secure': 'utils_secure_zero',
           'utils_conditional_assignment': 'utils_constant_time_conditional_assignment',
           'binary_vector_space_fixed_weight_support_by_rejection_not_constant_time': 'binary_vector_space_fixed_weight_support',
           'polynomial_ring_cyclic_mul_sparse_not_constant_time': 'polynomial_ring_cyclic_mul'}
SUFFIX = '_not_constant_time'
REPLACEMENTS = {'→': '->', '×': 'x', '≥': '>=', '≤': '<=', '−': '-', '≠': '!=',
                '‘': "'", '’': "'", '“': '"', '”': '"', '‖': '||', '·': '*'}


def escape(text):
    for k, v in REPLACEMENTS.items():
        text = text.replace(k, v)
    text = text.encode('ascii', 'replace').decode()
    out = []
    for ch in text:
        out.append({'\\': r'\textbackslash{}', '{': r'\{', '}': r'\}', '_': r'\_', '%': r'\%', '&': r'\&', '#': r'\#',
                    '$': r'\$', '^': r'\^{}', '~': r'\~{}', '<': r'\textless{}', '>': r'\textgreater{}',
                    '|': r'\textbar{}'}.get(ch, ch))
    return ''.join(out)


def name_tex(name):
    return r'\texttt{' + name.replace('_', r'\_\allowbreak ') + '}'


def functions(text):
    """names of the functions defined or declared in a C file, with the position of their definition"""
    return [(m.group(1), m.start()) for m in
            re.finditer(r'^(?:static )?[A-Za-z_0-9]+ \*?\n?([a-z_0-9]+)\(', text, re.M)]


def comment_before(text, position):
    lines = text[:position].split('\n')[:-1]
    block = []
    while lines and lines[-1].startswith('//'):
        block.insert(0, lines.pop()[2:].strip())
    return ' '.join(block)


def leak(comment):
    for marker in ('NOT CONSTANT TIME', 'NOT SECURE'):
        if marker in comment:
            text = comment[comment.index(marker) + len(marker):]
            text = re.sub(r'^\s*\([^)]*\)', '', text)       # "(not guaranteed)"
            return text.lstrip(' :.,').strip()
    return ''


def main():
    out = [r'\chapter{Catalogue of the pairs}', r'\label{sec:catalogue}', '',
           r'{\itshape',
           r'This appendix lists all the functions of the library which exist in two versions.',
           r'The name of the variable-time version is the name of the constant-time one followed by',
           r'\texttt{\_not\_constant\_time}, unless otherwise stated.',
           r'The second column says what the variable-time version leaks: it is the comment which precedes it in the source code.',
           r'The list is generated from the source code by the script \texttt{make\_catalogue.py}.',
           r'}', '']
    total = 0
    for module in MODULES:
        headers = ''.join(open(f).read() for f in sorted(glob.glob(os.path.join(SRC, module, '*.h'))))
        declared = set(re.findall(r'\b([a-z_0-9]+)\(', headers))
        rows, only_variable = [], []
        for path in sorted(glob.glob(os.path.join(SRC, module, '*.c'))):
            text = open(path).read()
            last_leak = ''
            for name, position in functions(text):
                if not (name.endswith(SUFFIX) or name in SPECIAL):
                    continue
                if name not in declared:
                    continue
                text_leak = leak(comment_before(text, position)) or last_leak
                last_leak = text_leak
                constant = SPECIAL.get(name, name[:-len(SUFFIX)] if name.endswith(SUFFIX) else name)
                if constant in declared:
                    note = '' if name == constant + SUFFIX else ' (counterpart: ' + name_tex(name) + ')'
                    rows.append((constant, note, text_leak))
                else:
                    only_variable.append((name, comment_before(text, position)))
        out += [r'\section{' + TITLES[module] + '}', '']
        if not rows and not only_variable:
            out += ['No function of this module has a variable-time counterpart: '
                    'its natural implementation is constant time.', '']
            continue
        if rows:
            total += len(rows)
            out += [r'{\footnotesize', r'\begin{longtable}{>{\raggedright\arraybackslash}p{0.36\textwidth}>{\raggedright\arraybackslash}p{0.58\textwidth}}',
                    r'\toprule', r'Constant-time function & What its variable-time counterpart leaks \\', r'\midrule', r'\endhead']
            for constant, note, text_leak in rows:
                out.append(name_tex(constant) + note + ' & ' + escape(text_leak or 'See the source code.') + r' \\')
            out += [r'\bottomrule', r'\end{longtable}', '}', '']
        if only_variable:
            out += [r'Functions of this module which exist only in a variable-time version '
                    r'(they act on public data, or no constant-time version is provided):', r'\begin{itemize}']
            out += [r'\item ' + name_tex(name) for name, _ in only_variable]
            out += [r'\end{itemize}', '']
    out.insert(11, r'In total, the library contains %d such pairs.' % total)
    out.insert(12, '')
    with open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'catalogue.tex'), 'w') as f:
        f.write('\n'.join(out) + '\n')
    print(total, 'pairs')


if __name__ == '__main__':
    main()
