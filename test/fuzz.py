#!/usr/bin/env python3
"""Compares BigInt with Python integers: fuzz.py PROGRAM [COUNT [SEED]]"""
# SPDX-License-Identifier: 0BSD

import math
import random
import subprocess
import sys

NAMES = """x+y x-y x*y x/y x%y div.quot div.rem x+s x-s x*s x/s x%s
x<=>y x<=>s y<=>s x+=x x-=x x*=x base10 base7 scan7 dump/load
sqrt gcd powmod modinv""".split()

# Digits which are likely to hit carries and wrong quotient guesses.
NASTY = [0, 1, 2, 0x7fffffff, 0x80000000, 0x80000001, 0xfffffffe, 0xffffffff]


def big(max_words):
    v = 0
    for _ in range(random.randint(1, max_words)):
        nasty = random.random() < .6
        v = v << 32 | (random.choice(NASTY) if nasty else random.getrandbits(32))
    return v


def sign():
    return random.choice([1, -1])


def text(v, base=16):
    n, s = abs(v), ""
    while n:
        n, d = divmod(n, base)
        s = "0123456789ABCDEF"[d] + s
    return "-" * (v < 0) + (s or "0")


def divide(a, b):
    """Like C: round towards zero."""
    q, r = divmod(abs(a), abs(b))
    return q if (a < 0) == (b < 0) else -q, -r if a < 0 else r


def case():
    x = big(random.choice([1, 2, 3, 8, 40])) * sign()
    y = (big(random.choice([1, 1, 2, 3, 8, 20])) or 1) * sign()
    how = random.random()
    if how < .05:
        y = x or 1
    elif how < .1:
        y = -x or 1
    elif how < .2:
        x = y * big(3) + random.randint(-1, 1)
    m = big(random.choice([1, 1, 3])) + 2
    s = random.choice([random.getrandbits(63) * sign(), random.randint(-9, 9),
                       -2**63 + random.randint(0, 1), 2**63 - 1])
    if abs(x) < 2**63 and random.random() < .3:
        s = x * sign()
    return x, y, m, s


def expected(x, y, m, s):
    def cmp(a, b):
        return str((a > b) - (a < b))
    q, r = divide(x, y)
    qs, rs = divide(x, s) if s else (x, x)
    inverse = pow(x, -1, m) if math.gcd(x, m) == 1 else 0
    return ([text(v) for v in (x + y, x - y, x * y, q, r, q, r,
                               x + s, x - s, x * s, qs, rs)]
            + [cmp(x, y), cmp(x, s), cmp(y, s)]
            + [text(v) for v in (2 * x, 0, x * x)]
            + [text(x, 10), text(x, 7), text(x), text(abs(x))]
            + [text(v) for v in (math.isqrt(max(x, 0)), math.gcd(x, y),
                                 pow(x, m, abs(y)), inverse)])


def main():
    program = sys.argv[1]
    count = int(sys.argv[2]) if len(sys.argv) > 2 else 5000
    seed = int(sys.argv[3]) if len(sys.argv) > 3 else random.getrandbits(32)
    random.seed(seed)
    cases = [case() for _ in range(count)]
    lines = "".join(f"{text(x)} {text(y)} {text(m)} {s}\n" for x, y, m, s in cases)
    run = subprocess.run([program], input=lines, capture_output=True, text=True)
    got = [line.split() for line in run.stdout.splitlines()]
    errors = 0
    for c, g in zip(cases, got):
        for name, a, b in zip(NAMES, g, expected(*c), strict=True):
            if a != b:
                errors += 1
                if errors <= 10:
                    print(f"{name}: got {a}, expected {b}, operands "
                          + " ".join(map(text, c)))
    if run.returncode or run.stderr or len(got) != count:
        print(f"{program}: status {run.returncode}, {len(got)} of {count} cases")
        print(run.stderr[:2000])
        errors += 1
    print(f"{program}: {count} cases, seed {seed}, {errors} errors")
    return errors != 0


if __name__ == "__main__":
    sys.exit(main())
