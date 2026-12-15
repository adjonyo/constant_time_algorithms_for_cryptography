#!/usr/bin/env python3
"""Generate book/evidence.tex from the results of the constant-time tests (ct_tests/results/<module>.json).

For every implementation under test, the appendix shows the claim made by the library and a capture of the
output of Timecop and of Binsec. Run from anywhere:  python3 ct_tests/make_evidence.py
"""
import importlib
import json
import os
import sys
import textwrap

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(HERE, 'targets'))
RESULTS = os.path.join(HERE, 'results')
OUT = os.path.join(HERE, '..', 'book', 'evidence.tex')

MODULES = ['utils', 'binary_field', 'prime_field', 'binary_vector_space', 'polynomial_ring', 'sha3', 'symmetric',
           'lattice',
           'mlkem', 'mldsa', 'slhdsa', 'fndsa', 'sqisign', 'hqc', 'bike', 'classic_mceliece']
TITLES = {'utils': 'Basic utilities', 'binary_field': 'Binary finite fields', 'prime_field': 'Prime finite fields',
          'binary_vector_space': 'Binary vector spaces', 'polynomial_ring': 'Polynomial rings', 'sha3': 'SHA-3', 'symmetric': 'Symmetric primitives',
          'lattice': 'Lattices', 'mlkem': 'ML-KEM', 'mldsa': 'ML-DSA', 'slhdsa': 'SLH-DSA', 'fndsa': 'FN-DSA', 'sqisign': 'SQIsign',
          'hqc': 'HQC', 'bike': 'BIKE', 'classic_mceliece': 'Classic McEliece'}
CLAIMS = {'ct': 'constant time',
          'leak': 'not constant time (the tools must find a leak)',
          'no-leak-in-this-build': 'not constant time in the source, but no leak expected in this build'}
WIDTH = 104


def esc(text):
    out = []
    for ch in str(text).encode('ascii', 'replace').decode():
        out.append({'\\': r'\textbackslash{}', '{': r'\{', '}': r'\}', '_': r'\_', '%': r'\%', '&': r'\&', '#': r'\#',
                    '$': r'\$', '^': r'\^{}', '~': r'\~{}', '<': r'\textless{}', '>': r'\textgreater{}',
                    '|': r'\textbar{}'}.get(ch, ch))
    return ''.join(out)


def tt(name):
    return r'\texttt{' + name.replace('_', r'\_\allowbreak ') + '}'


def verbatim(lines):
    wrapped = []
    for line in lines:
        line = line.encode('ascii', 'replace').decode().replace('\t', ' ')
        wrapped += textwrap.wrap(line, WIDTH, subsequent_indent='      ', break_long_words=True) or ['']
    return ['\\begin{Verbatim}[fontsize=\\scriptsize,frame=leftline,framesep=4pt]'] + wrapped + ['\\end{Verbatim}']


def confirmed(expect, status, gate):
    """does the status reported by a tool agree with the claim?"""
    if status is None:
        return None
    if expect == 'leak':
        return status == 'insecure'
    # constant time, or no leak in this build: secure, or reported findings all accepted by the reviewed policy
    return status == 'secure' or gate == 'PASS'


def mark(ok):
    if ok is None:
        return r'\textcolor{gray}{not run}'
    return r'\textcolor{ctrule}{\ding{51}}' if ok else r'\textcolor{notctrule}{\ding{55}~\textbf{claim not confirmed}}'


def number(value):
    """a statistic of a tool: a number, or the text printed by the tool when it is not finite (Inf, NaN)"""
    return '%.2f' % value if isinstance(value, (int, float)) else esc(value)


def statistical_line(e):
    """the verdicts of dudect and of RTLF on the saved measurements of a target (ct_tests/results_statistical/)"""
    if e is None:
        return []
    if not e['measurements']:
        return [r'\noindent\textbf{dudect, RTLF}: not measured (' + esc(e.get('not_measured', '')) + ').']
    d, r = e['dudect'], e['rtlf']
    t = d.get('max_t')
    t = '' if t is None else ', $|t| = ' + esc(t if isinstance(t, str) else '%.2f' % t) + '$'
    dudect = {'leak': 'leak reported' + t, 'no-evidence': 'no evidence of a leak' + t,
              'not-enough': 'not enough measurements for a verdict'}.get(d['verdict'], esc(d['verdict']))
    def rtlf_verdict(r):
        if r['verdict'] == 'error':
            return 'the tool stops without a decision'
        return '%s (statistic %s, threshold %s)' % ('difference reported' if r['verdict'] == 'difference' else 'no difference reported',
                                                    number(r['statistic']), number(r['threshold']))

    rtlf = '$\\Delta = 0.01$: ' + rtlf_verdict(r)
    n = e.get('rtlf_noise_floor')
    if n is not None:
        delta = n.get('delta')
        rtlf += '; noise floor' + ('' if delta is None else ' ($\\Delta = %g$)' % delta) + ': ' + rtlf_verdict(n)
    return [r'\noindent\textbf{Statistical tools} (%s measurements, median %s cycles, \autoref{sec:statistical_results}): dudect: %s; RTLF, %s.'
            % ('{:,}'.format(e['measurements']).replace(',', r'\,'), '{:,}'.format(e['median_ticks']).replace(',', r'\,'), dudect, rtlf)]


def main():
    statistical = {}
    for module in MODULES:
        path = os.path.join(HERE, 'results_statistical', module + '.json')
        if os.path.isfile(path):
            statistical.update(json.load(open(path))['targets'])
    out = [r'\chapter{Evidence: output of Timecop and Binsec}', r'\label{sec:evidence}', '',
           r'{\itshape',
           r'This appendix shows, for every implementation of the library, the claim made about it and a capture of the output',
           r'of the two tools with which the claim has been tested: Timecop and Binsec, run through the ct-fuzzing-toolchain',
           r'(\autoref{sec:toolchain}). The appendix is generated from the outputs of the tools by the script',
           r'\texttt{ct\_tests/make\_evidence.py}.',
           r'For the targets which were measured, a last line gives the verdicts of dudect and of RTLF on the saved measurements',
           r'(\autoref{sec:statistical_results}).',
           r'}', '']
    summary_rows = []
    body = []
    totals = dict(targets=0, ct=0, leak=0, noleak=0, unconfirmed=0, binsec_unknown=0)
    unconfirmed_list = []
    noleak_rows = []
    suppression_rows = []
    unknown_rows = []
    both_tools = 0
    suppressed_targets = 0
    leak_both = 0
    for module in MODULES:
        path = os.path.join(RESULTS, module + '.json')
        if not os.path.isfile(path):
            continue
        data = json.load(open(path))
        try:
            mod = importlib.import_module(module)
            suppressions = getattr(mod, 'SUPPRESSIONS', [])
            not_tested = getattr(mod, 'NOT_TESTED', {})
        except ImportError:
            suppressions, not_tested = [], {}
        counts = dict(targets=0, ct=0, leak=0, noleak=0, unconfirmed=0, binsec_unknown=0)
        body += [r'\section{' + TITLES[module] + '}', r'\label{sec:evidence_' + module + '}', '']
        for name, entry in data['targets'].items():
            claim = entry['claim']
            expect = claim['expect']
            counts['targets'] += 1
            counts[{'ct': 'ct', 'leak': 'leak', 'no-leak-in-this-build': 'noleak'}[expect]] += 1
            if expect == 'ct' and any(f.get('status') == 'suppressed' for t in entry['tools'].values() for f in t.get('findings', [])):
                suppressed_targets += 1
            if 'binsec' in entry['tools'] and 'timecop' in entry['tools']:
                both_tools += 1
                if expect == 'leak' and entry['tools']['binsec']['status'] == 'insecure' and entry['tools']['timecop']['status'] == 'insecure':
                    leak_both += 1
            body += [r'\subsection*{' + tt(name) + '}', '']
            body += [r'\noindent Claim: ' + CLAIMS[expect] + '.']
            if claim.get('reason') and expect != 'ct':
                body += [r'Leak in the source: ' + esc(claim['reason']) + '.']
            body += [r'Secret inputs: ' + ', '.join(tt(s) for s in claim['secret']) + '.', '']
            for tool, label in (('timecop', 'Timecop'), ('binsec', 'Binsec')):
                t = entry['tools'].get(tool)
                if t is None:
                    continue
                tool_expect = expect
                if tool == 'binsec' and claim.get('binsec_expect'):
                    tool_expect = claim['binsec_expect']
                ok = confirmed(tool_expect, t['status'], t.get('gate'))
                if ok is False:
                    counts['unconfirmed'] += 1
                    unconfirmed_list.append((module, name, label, t['status']))
                extra = ''
                suppressed = [f for f in t.get('findings', []) if f.get('status') == 'suppressed']
                if suppressed:
                    extra = ' (%d report(s) accepted by the reviewed policy, see the end of this section)' % len(suppressed)
                body += [r'\noindent\textbf{' + label + r'}: ' + esc(t['status']) + ' ' + mark(ok) + extra]
                body += verbatim(t['capture'])
            attempt = entry.get('binsec_attempt')
            if attempt:
                if attempt['status'] not in ('secure', 'insecure'):
                    counts['binsec_unknown'] += 1
                    unknown_rows.append((module, name))
                body += [r'\noindent\textbf{Binsec} (not gated): ' + esc(attempt['status'] or 'no result')
                         + (r' \textcolor{gray}{(the exploration does not complete: no conclusion)}' if attempt['status'] not in ('secure', 'insecure')
                            else r' \textcolor{gray}{(recorded only: the analysis does not complete within the limits on every run)}')]
                body += verbatim(attempt['capture'])
            unopt = entry.get('unoptimised')
            if unopt:
                noleak_rows.append((module, name, unopt.get('timecop', {}).get('status'), unopt.get('binsec', {}).get('status')))
                statuses = ', '.join('%s: %s' % (k.capitalize(), v['status']) for k, v in unopt.items())
                body += [r'\noindent Same function compiled without optimisation (\texttt{-O0}): ' + esc(statuses) + '.']
                for tool in ('timecop', 'binsec'):
                    if unopt.get(tool) and unopt[tool]['status'] == 'insecure':
                        body += verbatim(unopt[tool]['capture'])
            line = statistical_line(statistical.get(name))
            body += ([''] + line + ['']) if line else []
            if claim.get('note'):
                body += [r'\noindent\emph{Note.} ' + esc(claim['note'])]
            body += ['']
        if suppressions:
            body += [r'\subsection*{Reports accepted by the policy (' + TITLES[module] + ')}', r'\begin{itemize}']
            for s in suppressions:
                suppression_rows.append((module, s))
                where = ', '.join('%s: %s' % (k, s[k]) for k in ('tool', 'target', 'function', 'leak_class') if k in s)
                body += [r'\item ' + esc(s.get('id', '')) + ' (' + esc(where) + '). ' + esc(s.get('reason', ''))]
            body += [r'\end{itemize}', '']
        if not_tested:
            body += [r'\subsection*{Functions not tested (' + TITLES[module] + ')}', r'\begin{itemize}']
            for name, reason in not_tested.items():
                body += [r'\item ' + tt(name) + ': ' + esc(reason) + '.']
            body += [r'\end{itemize}', '']
        for k in totals:
            totals[k] += counts[k]
        summary_rows.append((module, counts, data.get('gate_verdict')))

    table = [r'\begin{table}[h]', r'\centering', r'\small',
             r'\begin{tabular}{lrrrrrrl}', r'\toprule',
             r'Module & Targets & CT & Leak & No leak in & Not & Binsec & Gate \\',
             r' & & & & this build & confirmed & unknown & \\', r'\midrule']
    for module, c, verdict in summary_rows:
        table.append('%s & %d & %d & %d & %d & %d & %d & %s \\\\' % (
            tt(module), c['targets'], c['ct'], c['leak'], c['noleak'], c['unconfirmed'], c['binsec_unknown'], esc(verdict or '')))
    table += [r'\midrule', 'Total & %d & %d & %d & %d & %d & %d & \\\\' % (
        totals['targets'], totals['ct'], totals['leak'], totals['noleak'], totals['unconfirmed'], totals['binsec_unknown']),
              r'\bottomrule', r'\end{tabular}',
              r'\caption{Results of the constant-time tests. CT: implementations claimed constant time. Leak: variable-time counterparts in which '
              r'the tools must find a leak. No leak in this build: variable-time counterparts which the compiler translates without a leak. '
              r'Not confirmed: number of tool verdicts which contradict the claim. Binsec unknown: targets on which the exploration of Binsec does not complete, '
              r'and which are gated with Timecop only.}',
              r'\label{tab:evidence_summary}', r'\end{table}', '']
    book = os.path.dirname(OUT)
    numbers = [r'\newcommand{\ctTargets}{%d}' % totals['targets'], r'\newcommand{\ctClaimedCT}{%d}' % totals['ct'],
               r'\newcommand{\ctLeak}{%d}' % totals['leak'], r'\newcommand{\ctNoLeak}{%d}' % totals['noleak'],
               r'\newcommand{\ctUnconfirmed}{%d}' % totals['unconfirmed'], r'\newcommand{\ctBinsecUnknown}{%d}' % totals['binsec_unknown'],
               r'\newcommand{\ctSuppressions}{%d}' % len(suppression_rows),
               r'\newcommand{\ctBothTools}{%d}' % both_tools, r'\newcommand{\ctTimecopOnly}{%d}' % (totals['targets'] - both_tools),
               r'\newcommand{\ctLeakBoth}{%d}' % leak_both,
               r'\newcommand{\ctSuppressedTargets}{%d}' % suppressed_targets,
               r'\newcommand{\ctNoLeakAtOzero}{%d}' % sum(1 for r in noleak_rows if 'insecure' in (r[2], r[3])),
               r'\newcommand{\ctNoLeakNever}{%d}' % sum(1 for r in noleak_rows if 'insecure' not in (r[2], r[3]))]
    open(os.path.join(book, 'evidence_summary.tex'), 'w').write('\n'.join(numbers + [''] + table) + '\n')
    rows = [r'{\footnotesize', r'\begin{longtable}{>{\raggedright\arraybackslash}p{0.56\textwidth}ll}', r'\toprule',
            r'Variable-time function, secure at \texttt{-O2} & Timecop at \texttt{-O0} & Binsec at \texttt{-O0} \\', r'\midrule', r'\endhead']
    for module, name, tc, bs in noleak_rows:
        rows.append('%s & %s & %s \\\\' % (tt(name), esc(tc or '-'), esc(bs or '-')))
    rows += [r'\bottomrule', r'\end{longtable}', '}', '']
    open(os.path.join(book, 'evidence_noleak.tex'), 'w').write('\n'.join(rows) + '\n')
    rows = [r'{\footnotesize', r'\begin{longtable}{>{\raggedright\arraybackslash}p{0.30\textwidth}>{\raggedright\arraybackslash}p{0.64\textwidth}}', r'\toprule',
            r'Function (module) & Why the report is accepted \\', r'\midrule', r'\endhead']
    seen = set()
    for module, sup in suppression_rows:
        key = (module, sup.get('function'), sup.get('reason'))
        if key in seen:
            continue
        seen.add(key)
        rows.append('%s (%s) & %s \\\\' % (tt(sup.get('function', sup.get('target', '?'))), tt(module), esc(sup.get('reason', ''))))
    rows += [r'\bottomrule', r'\end{longtable}', '}', '']
    open(os.path.join(book, 'evidence_suppressions.tex'), 'w').write('\n'.join(rows) + '\n')
    out += [r'The results are summarised in \autoref{tab:evidence_summary}, in \autoref{sec:toolchain_results}.', '']
    versions = os.path.join(RESULTS, 'versions.txt')
    if os.path.isfile(versions):
        out += [r'\noindent The tools and the compiler:']
        out += verbatim(open(versions).read().strip().split('\n'))
    commit = os.path.join(RESULTS, 'toolchain_commit.txt')
    if os.path.isfile(commit) and open(commit).read().strip():
        out += [r'\noindent Commit of the toolchain: \texttt{' + esc(open(commit).read().strip()) + '}.', '']
    out += body
    open(OUT, 'w').write('\n'.join(out) + '\n')
    print('%d targets, %d tool verdicts not confirming the claim' % (totals['targets'], totals['unconfirmed']))
    for item in unconfirmed_list:
        print('  NOT CONFIRMED:', *item)


if __name__ == '__main__':
    main()
