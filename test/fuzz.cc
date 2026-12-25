// Helper of fuzz.py: Reads operands, prints what BigInt makes of them.
// SPDX-License-Identifier: 0BSD

#include "../bigint.hh"

#include <stdio.h>

static void
print (BigInt const &x, unsigned base = 16)
{
  static char buf[20000];
  char const *s = x.as_string (buf, sizeof buf, base);
  printf ("%s ", s ? s : "?");
}

static void
print (int i)
{
  printf ("%d ", (i > 0) - (i < 0));
}

int
main()
{
  static char xs[4096], ys[4096], ms[4096];
  long long s;
  while (4 == scanf ("%4095s %4095s %4095s %lld", xs, ys, ms, &s))
    {
      BigInt const x (xs, 16), y (ys, 16), m (ms, 16);
      BigInt q (-77), r (-88);
      BigInt::div (x, y, q, r);
      print (x + y); print (x - y); print (x * y);
      print (x / y); print (x % y); print (q); print (r);
      print (x + s); print (x - s); print (x * s);
      if (s)
	print (x / s), print (x % s);
      else
	print (x), print (x);
      print (x.compare (y)); print (x.compare (s)); print (y.compare (s));

      BigInt t (x); t += t; print (t);
      t = x; t -= t; print (t);
      t = x; t *= t; print (t);

      // Text and binary representation, there and back.
      print (x, 10); print (x, 7);
      static char buf[20000];
      print (BigInt (x.as_string (buf, sizeof buf, 7), 7));
      static unsigned char bin[4096];
      if (x.dump (bin, sizeof bin))
	t.load (bin, sizeof bin);
      print (t);

      print (sqrt (x)); print (gcd (x, y));
      print (pow (x, m, y.is_negative() ? -y : y)); print (modinv (x, m));
      putchar ('\n');
    }
  return 0;
}
