"""Compact description of the constant-time test targets.

Each module of the library has a file targets/<module>.py which defines a list TARGETS with the helper
`target` below, and optionally a list SUPPRESSIONS (entries of the policy of the ct-fuzzing-toolchain gate).

A target is one implementation under test. Its fields are the ones of the entry point of the toolchain,
plus the claim made by the library about it:

  expect = 'ct'        the function is claimed to be constant time: both tools must report it as secure
  expect = 'leak'      the function is a variable-time counterpart: the tools must report a leak
  expect = 'no-leak-in-this-build'
                       the function is written with a construct which is not guaranteed to be constant time
                       (a comparison operator, a conditional expression, ...), but the compiler happens to
                       translate it without a secret-dependent branch: the tools report it as secure.
                       The claim "not constant time" is about the source, not about this binary.
"""

EXPECTATIONS = ('ct', 'leak', 'no-leak-in-this-build')


def target(name, expect, call, decl, secret, random=None, ret='uint8_t', includes=None, macros=None,
           classes=None, binsec_classes=None, reason='', note='', tools=('timecop', 'binsec'), binsec_expect=None,
           stat_random=None):
    """
    name      name of the implementation under test (the key of the target)
    expect    one of EXPECTATIONS
    call      the C call, e.g. 'constant_time_memcmp(a, b, len);' (it may call a wrapper ctw_...).
              Every argument of the call must be a variable declared in decl: no literal, no expression, no '&x'
    decl      list of C declarations of the arguments; use only arrays and scalars of integer types,
              with sizes given by macros or numbers, e.g. 'uint8_t a[LEN] = {0}', 'uint16_t len = LEN'.
              Rules imposed by the harness generator of the toolchain:
              - a scalar which is secret or random is declared WITHOUT initialiser ('uint32_t x'):
                with an initialiser it is neither filled nor poisoned;
              - a scalar which is public and fixed is declared WITH its value ('uint16_t len = LEN');
              - declare the arguments in the order in which they appear in the call;
              - the names become global variables of the Binsec harness: do not use names of the C library
                (index, time, read, ...)
    secret    names of the secret arguments (poisoned for Timecop, symbolic secret for Binsec)
    random    names of the arguments filled with random bytes for Timecop and symbolic for Binsec
              (default: the secret ones). An argument which is initialised in decl and is not in random
              keeps its value: use this for the public lengths and parameters.
    stat_random  names of the arguments which the harness of the statistical tools (dudect) takes from the block
              of bytes of a measurement: all zero for the class 'static', random for the class 'random'
              (default: the ones of `random`). It is given for the targets whose secret is a mask applied to a
              valid key (`random` empty: Timecop and Binsec keep the mask at zero, so that the key is valid):
              with the mask in stat_random, the class 'static' is the valid key and the class 'random' a random
              key. Use it only when the function is safe on any value of the argument.
    ret       return type of the call
    classes   for expect='leak': the leak classes that Timecop must report
              ('control-flow', 'memory-access', 'variable-latency')
    binsec_classes  same for Binsec (default: the classes of `classes` that Binsec can see)
    binsec_expect   expectation for Binsec when it differs from the one for Timecop
    tools     tools to run on this target
    note      free text shown with the evidence
    """
    assert expect in EXPECTATIONS, expect
    return dict(name=name, expect=expect, call=call, decl=list(decl), secret=list(secret),
                random=list(random if random is not None else secret), ret=ret,
                includes=list(includes or []), macros=dict(macros or {}), classes=list(classes or []),
                binsec_classes=binsec_classes, reason=reason, note=note, tools=list(tools),
                binsec_expect=binsec_expect,
                stat_random=list(stat_random if stat_random is not None else (random if random is not None else secret)))
