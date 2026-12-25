// Test cases for BigInt that random numbers would hardly find.
// SPDX-License-Identifier: 0BSD

#include "../bigint.hh"

#include <limits.h>
#include <stdio.h>
#include <string.h>

static unsigned errors;

static void
check (bool ok, char const *what, int line)
{
  if (!ok)
    {
      fprintf (stderr, "test-bigint.cc:%d: %s\n", line, what);
      ++errors;
    }
}
#define CHECK(X) check (X, #X, __LINE__)

static bool
prints (BigInt const &x, char const *expected, unsigned base = 10)
{
  char buf[1000];
  char const *s = x.as_string (buf, sizeof buf, base);
  return s && !strcmp (s, expected);
}

static void
test_text()
{
  CHECK (prints (0, "0"));
  CHECK (prints (-1, "-1"));
  CHECK (prints (UINT_MAX, "4294967295"));
  CHECK (prints (UINT_MAX, "11111111111111111111111111111111", 2));
  CHECK (prints (LLONG_MIN, "-9223372036854775808"));
  CHECK (prints ("123456789012345678901234567890",
		 "123456789012345678901234567890"));
  CHECK (prints (BigInt ("-zz", 36), "-1295"));

  // Field too small.
  char buf[4];
  CHECK (BigInt ("1000000000000").as_string (buf, sizeof buf) == 0);

  // Scanning stops at the first character that is no digit.
  BigInt x;
  char const *s = "12ab";
  CHECK (x.scan (s) == s + 2 && x == 12);
  CHECK (x.scan (s, 16) == s + 4 && x == 0x12ab);

  // Zero has no sign, whatever follows it.
  x.scan ("-0 ");
  CHECK (x.is_zero() && x.is_positive() && x == 0);
}

static void
test_assign()
{
  // Assignment replaces number and sign.
  BigInt x (-5);
  x = "12";
  CHECK (x == 12);
  x = -5;
  unsigned char nine = 9;
  x.load (&nine, 1);
  CHECK (x == 9);

  // Binary representation, most significant byte first.
  unsigned char b[6];
  CHECK (BigInt (0x01020304).dump (b, 6) && !memcmp (b, "\0\0\1\2\3\4", 6));
  CHECK (!BigInt (0x01020304).dump (b, 3));
}

static void
test_compare()
{
  CHECK (BigInt (-5) == -5);
  CHECK (BigInt (5) != -5);
  CHECK (BigInt (-5) < -3);
  CHECK (BigInt (-3) > -5);
  CHECK (BigInt (0) > -1);
  CHECK (BigInt (LLONG_MIN) == LLONG_MIN);
  CHECK (BigInt (LLONG_MIN) < 0);

  CHECK (BigInt (LLONG_MIN).is_long() && !(BigInt (LLONG_MIN) - 1).is_long());
  CHECK (BigInt (LLONG_MAX).is_long() && !(BigInt (LLONG_MAX) + 1).is_long());
  CHECK (BigInt::llong_t (BigInt (LLONG_MIN)) == LLONG_MIN);
}

static void
test_arithmetic()
{
  // Operand is this.
  BigInt const y = pow (BigInt (2), 192) - 1;
  BigInt x = y;
  x += x;
  CHECK (x == y * 2);
  x -= x;
  CHECK (x.is_zero());
  x = y;
  x *= x;
  CHECK (x == pow (y, 2));
  x /= x;
  CHECK (x == 1);
  x %= x;
  CHECK (x.is_zero());

  CHECK (-y + y == 0);
}

static void
test_divide()
{
  BigInt q, r;

  // Rounding and signs like int.
  for (int a = -7; a <= 7; ++a)
    for (int b = -7; b <= 7; ++b)
      if (b)
	{
	  BigInt::div (a, b, q, r);
	  CHECK (q == a / b && r == a % b);
	  CHECK (BigInt (a) / b == a / b && BigInt (a) % b == a % b);
	}

  // By a single digit.
  BigInt::div ("100000000000000000000000000000", 7, q, r);
  CHECK (q == BigInt ("14285714285714285714285714285") && r == 5);

  // All bits set in the leading digit of the divisor.
  BigInt y ("ffffffff00000001", 16);
  BigInt x = pow (y, 5) + 3;
  BigInt::div (x, y, q, r);
  CHECK (q == pow (y, 4) && r == 3);
  CHECK (x / y == q && x % y == r);
}

static void
test_functions()
{
  CHECK (pow (BigInt (0), 0) == 1);
  CHECK (pow (BigInt (-3), 3) == -27);
  CHECK (pow (BigInt (-3), BigInt (3), BigInt (5)) == 3);
  CHECK (pow (BigInt (7), BigInt (0), BigInt (1)) == 0);

  CHECK (sqrt (BigInt (0)) == 0);
  CHECK (sqrt (BigInt (-4)) == 0);
  for (unsigned i = 1; i < 300; ++i)
    {
      CHECK (sqrt (BigInt (i * i)) == i);
      CHECK (sqrt (BigInt (i * i - 1)) == i - 1);
    }

  CHECK (gcd (BigInt (-12), BigInt (18)) == 6);
  CHECK (gcd (BigInt (0), BigInt (-5)) == 5);

  CHECK (modinv (BigInt (3), BigInt (7)) == 5);
  CHECK (modinv (BigInt (-4), BigInt (7)) == 5);
  CHECK (modinv (BigInt (2), BigInt (4)) == 0);
  BigInt p = pow (BigInt (2), 127) - 1;
  CHECK (modinv (BigInt (3), p) * 3 % p == 1);
}

int
main()
{
  test_text();
  test_assign();
  test_compare();
  test_arithmetic();
  test_divide();
  test_functions();
  return errors != 0;
}
