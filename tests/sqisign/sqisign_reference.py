#!/usr/bin/env python3
"""Independent big-integer reference for the module sqisign (level 1 parameters of SQIsign 3.0).

Two kinds of functions live here:
  - affine arithmetic, written from the textbook formulas (group law with (x, y) coordinates, isogenies of degree 2
    by the formulas of Velu). They do not share anything with the C code and give the expected values;
  - the x-only projective formulas of the specification (SQIsign, Algorithm specifications and supporting
    documentation, version 3.0, https://sqisign.org), transcribed from the pseudo-code. They are checked against
    the affine ones by self_check(), and are used for the values that are only defined by the specification
    (the square root that Fp2SQRT returns, the coefficient chosen by NormalizeMontgomery).

It is imported by generate_sqisign_vectors.py. Nothing here is constant time.
"""
import random

F = 324
P = 3 * 2 ** F - 1          # p = 3 * 2^324 - 1
FP_BYTES = 41
SCALAR_WORDS = 11


# ---------------------------------------------------------------- GF(p)

def fp_inv(a):
    return pow(a, P - 2, P)


def fp_is_square(a):
    return a % P == 0 or pow(a, (P - 1) // 2, P) == 1


def fp_sqrt(a):
    """the root a^((p+1)/4) (ModularSQRT of the specification for p = 3 mod 4)"""
    return pow(a, (P + 1) // 4, P)


def jacobi(a, n):
    """binary algorithm for the Jacobi symbol, the one of sqisign_fp_is_square_not_constant_time"""
    a %= n
    t = 1
    while a != 0:
        while a % 2 == 0:
            a //= 2
            if n % 8 in (3, 5):
                t = -t
        if a < n:
            a, n = n, a
            if a % 4 == 3 and n % 4 == 3:
                t = -t
        a -= n
    return t if n == 1 else 0


# ---------------------------------------------------------------- GF(p^2) = GF(p)[i] / (i^2 + 1), elements are pairs

def f2(a, b=0):
    return (a % P, b % P)


ZERO, ONE, I = (0, 0), (1, 0), (0, 1)


def add(x, y):
    return ((x[0] + y[0]) % P, (x[1] + y[1]) % P)


def sub(x, y):
    return ((x[0] - y[0]) % P, (x[1] - y[1]) % P)


def neg(x):
    return (-x[0] % P, -x[1] % P)


def mul(x, y):
    return ((x[0] * y[0] - x[1] * y[1]) % P, (x[0] * y[1] + x[1] * y[0]) % P)


def sqr(x):
    return mul(x, x)


def smul(k, x):
    return (k * x[0] % P, k * x[1] % P)


def inv(x):
    n = fp_inv((x[0] * x[0] + x[1] * x[1]) % P)
    return (x[0] * n % P, -x[1] * n % P)


def div(x, y):
    return mul(x, inv(y))


def power(x, e):
    r = ONE
    while e:
        if e & 1:
            r = mul(r, x)
        x = sqr(x)
        e >>= 1
    return r


def is_square(x):
    return fp_is_square((x[0] * x[0] + x[1] * x[1]) % P)


def less_than(x, y):
    """the order of Definition 4.2.1: imaginary parts first"""
    return x[1] < y[1] or (x[1] == y[1] and x[0] < y[0])


def sqrt(x):
    """Algorithm 4.35 (Fp2SQRT), transcribed. The result is a square root if and only if x is a square"""
    delta = fp_sqrt((x[0] * x[0] + x[1] * x[1]) % P)
    if x[1] == 0:
        delta = x[0]
    r0 = (x[0] + delta) % P
    t = 2 * r0 % P
    r1 = pow(t, (P - 3) // 4, P)
    r0 = r0 * r1 % P
    r1 = x[1] * r1 % P
    if (2 * r0) ** 2 % P == t:
        return (r0, r1)
    return (r1, -r0 % P)


# ---------------------------------------------------------------- affine arithmetic on y^2 = x^3 + A x^2 + x

def rhs(A, x):
    return mul(x, add(mul(x, add(x, A)), ONE))


def lift(A, x):
    """a point with abscissa x, or None"""
    y = sqrt(rhs(A, x))
    return (x, y) if sqr(y) == rhs(A, x) else None


def ec_add(A, p1, p2):
    if p1 is None:
        return p2
    if p2 is None:
        return p1
    (x1, y1), (x2, y2) = p1, p2
    if x1 == x2:
        if add(y1, y2) == ZERO:
            return None
        lam = div(add(add(smul(3, sqr(x1)), smul(2, mul(A, x1))), ONE), smul(2, y1))
    else:
        lam = div(sub(y2, y1), sub(x2, x1))
    x3 = sub(sub(sub(sqr(lam), A), x1), x2)
    return (x3, sub(mul(lam, sub(x1, x3)), y1))


def ec_neg(p1):
    return None if p1 is None else (p1[0], neg(p1[1]))


def ec_mul(A, k, p1):
    r = None
    while k:
        if k & 1:
            r = ec_add(A, r, p1)
        p1 = ec_add(A, p1, p1)
        k >>= 1
    return r


def j_invariant(A):
    a2 = sqr(A)
    return div(smul(256, power(sub(a2, f2(3)), 3)), sub(a2, f2(4)))


def velu_two(A, alpha):
    """isogeny of degree 2 of kernel (alpha, 0), alpha != 0: the coefficient of the codomain and the map on x"""
    return smul(2, sub(ONE, smul(2, sqr(alpha)))), lambda x: div(mul(x, sub(mul(alpha, x), ONE)), sub(x, alpha))


def point_of_order_2f(A, rng):
    """a point of order exactly 2^324 (the group of the curve is (Z / (p + 1))^2, and p + 1 = 3 * 2^324)"""
    while True:
        pt = lift(A, f2(rng.randrange(P), rng.randrange(P)))
        if pt is None:
            continue
        pt = ec_mul(A, 3, pt)
        if ec_mul(A, 2 ** (F - 1), pt) is not None:
            return pt


def basis_2f(A, rng):
    """(P, Q) generating the 2^324-torsion, such that neither P nor Q is above the point (0, 0)"""
    while True:
        p1, q1 = point_of_order_2f(A, rng), point_of_order_2f(A, rng)
        tp, tq = ec_mul(A, 2 ** (F - 1), p1), ec_mul(A, 2 ** (F - 1), q1)
        if tp[0] != tq[0] and tp[0] != ZERO and tq[0] != ZERO:
            return p1, q1


# ---------------------------------------------------------------- x-only formulas of the specification
# a point is (X, Z), a curve is (A24, C24) = (A + 2C, 4C)

def curve_from_a(A):
    return (add(A, f2(2)), f2(4))


def xaffine(pt):
    return div(pt[0], pt[1])


def xdbl(pt, curve):
    """Algorithm 4.84"""
    t0 = sqr(add(pt[0], pt[1]))
    t1 = sqr(sub(pt[0], pt[1]))
    t2 = sub(t0, t1)
    t1 = mul(t1, curve[1])
    x2 = mul(t0, t1)
    t0 = add(mul(t2, curve[0]), t1)
    return (x2, mul(t0, t2))


def xadd(p1, q1, d):
    """Algorithm 4.85"""
    t0 = mul(add(p1[0], p1[1]), sub(q1[0], q1[1]))
    t1 = mul(sub(p1[0], p1[1]), add(q1[0], q1[1]))
    return (mul(d[1], sqr(add(t0, t1))), mul(d[0], sqr(sub(t0, t1))))


def four_isogeny_codomain(k):
    """Algorithm 4.97"""
    c0 = sqr(k[1])
    t0 = sqr(k[0])
    a24 = mul(add(c0, t0), sub(c0, t0))
    c24 = sqr(c0)
    return (a24, c24), (smul(4, c0), sub(k[0], k[1]), add(k[0], k[1]))


def four_isogeny_eval(q1, consts):
    """Algorithm 4.98"""
    c0, c1, c2 = consts
    t0 = add(q1[0], q1[1])
    t1 = sub(q1[0], q1[1])
    x = mul(t0, c1)
    z = mul(t1, c2)
    t0 = mul(mul(t0, t1), c0)
    t1 = sqr(add(x, z))
    z = sqr(sub(x, z))
    x = add(t0, t1)
    t0 = sub(t0, z)
    return (mul(x, t1), mul(z, t0))


def mont_coeff(a, b):
    """Algorithm 4.125 (ComputeMontCoeff): (A : C) = (2 (a^4 + b^4) : a^4 - b^4)"""
    a4, b4 = sqr(sqr(a)), sqr(sqr(b))
    return smul(2, add(a4, b4)), sub(a4, b4)


def normalize_montgomery(pt):
    """Algorithm 4.96: the six Montgomery coefficients attached to a point of order 4, and the largest of them"""
    a, b = add(pt[0], pt[1]), sub(pt[0], pt[1])
    pairs = [(a, b), (add(a, b), sub(a, b)), (add(a, mul(I, b)), sub(a, mul(I, b)))]
    coefficients = [div(*mont_coeff(u, v)) for u, v in pairs]
    coefficients += [neg(c) for c in coefficients]
    largest = coefficients[0]
    for c in coefficients[1:]:
        if less_than(largest, c):
            largest = c
    return largest, coefficients


def chain(kernel, curve, length, points):
    """Algorithm 4.99 without the strategy: kernel has order 2^length, the isogeny has kernel <[4] kernel>.
    Returns the codomain (A24, C24) of the formulas, the images of the points, and the image of the kernel
    (a point of order 4)"""
    points = list(points)
    for step in range(length // 2 - 1):
        k4 = kernel
        for _ in range(length - 2 * step - 2):
            k4 = xdbl(k4, curve)
        t = xdbl(k4, curve)
        assert t[1] != ZERO and xdbl(t, curve)[1] == ZERO, 'wrong order'
        assert t[0] != ZERO, 'kernel above (0, 0)'
        curve, consts = four_isogeny_codomain(k4)
        kernel = four_isogeny_eval(kernel, consts)
        points = [four_isogeny_eval(q1, consts) for q1 in points]
    return curve, points, kernel


def curve_to_a(curve):
    return sub(div(smul(4, curve[0]), curve[1]), f2(2))


def to_words(value, words=SCALAR_WORDS):
    return [(value >> (32 * i)) & 0xFFFFFFFF for i in range(words)]


def self_check(rng=None):
    """the transcribed formulas against the affine arithmetic"""
    rng = rng or random.Random(1)
    # a curve away from j = 1728: a walk from y^2 = x^3 + x
    a0 = ZERO
    while True:
        k = point_of_order_2f(a0, rng)
        if ec_mul(a0, 2 ** (F - 1), k)[0] != ZERO:
            break
    k = ec_mul(a0, 2 ** (F - 12), k)
    curve, _, last = chain((k[0], ONE), curve_from_a(a0), 12, [])
    A = curve_to_a(curve)
    assert jacobi(5, P) == (1 if fp_is_square(5) else -1) and jacobi(7, P) == (1 if fp_is_square(7) else -1)
    p1, q1 = basis_2f(A, rng)
    c = curve_from_a(A)
    assert xaffine(xdbl((p1[0], ONE), c)) == ec_add(A, p1, p1)[0]
    assert xaffine(xadd((p1[0], ONE), (q1[0], ONE), (ec_add(A, p1, ec_neg(q1))[0], ONE))) == ec_add(A, p1, q1)[0]
    # isogeny of degree 4 against two isogenies of degree 2, and invariance under the translations by the kernel
    k4 = ec_mul(A, 2 ** (F - 2), p1)
    codomain, consts = four_isogeny_codomain((k4[0], ONE))
    a1, phi1 = velu_two(A, ec_add(A, k4, k4)[0])
    a2, _ = velu_two(a1, phi1(k4[0]))
    assert j_invariant(curve_to_a(codomain)) == j_invariant(a2)
    image = xaffine(four_isogeny_eval((q1[0], ONE), consts))
    assert xaffine(four_isogeny_eval((ec_add(A, q1, k4)[0], ONE), consts)) == image
    assert is_square(rhs(curve_to_a(codomain), image))
    doubled = xaffine(four_isogeny_eval((ec_add(A, q1, q1)[0], ONE), consts))
    assert xaffine(xdbl((image, ONE), codomain)) == doubled
    # the six coefficients of NormalizeMontgomery are models of the same curve
    four = ec_mul(A, 2 ** (F - 2), q1)
    largest, coefficients = normalize_montgomery((four[0], ONE))
    assert all(j_invariant(x) == j_invariant(A) for x in coefficients), 'NormalizeMontgomery'
    return A, p1, q1


if __name__ == '__main__':
    self_check()
    print('self check passed')
