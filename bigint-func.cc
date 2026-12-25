// Functions on BigInt.
// SPDX-License-Identifier: 0BSD

#include "bigint.hh"


BigInt
pow (BigInt const &x, unsigned y)
{
  BigInt result (1);
  BigInt square (x);
  while (y)
    {
      if (y & 1)
	result *= square;
      if (y >>= 1)
	square *= square;
    }
  return result;
}


BigInt
pow (BigInt const &x, BigInt const &y, BigInt const &m)
{
  BigInt result (1);
  BigInt square (x);
  BigInt e (y);
  result %= m;
  square %= m;
  if (square.is_negative())
    square += m;
  while (!e.is_zero())
    {
      if (e.is_odd())
	{
	  result *= square;
	  result %= m;
	}
      e /= 2;
      square *= square;
      square %= m;
    }
  return result;
}


// Newton's method, coming down from a power of two above the root.

BigInt
sqrt (BigInt const &n)
{
  if (n.is_zero() || n.is_negative())
    return 0;
  BigInt x = pow (BigInt (2), (n.digits (2) + 1) / 2);
  for (;;)
    {
      BigInt y = n / x;
      y += x;
      y /= 2;
      if (y >= x)
	return x;
      x = y;
    }
}


BigInt
gcd (BigInt const &X, BigInt const &Y)
{
  BigInt x (X);
  BigInt y (Y);
  while (!y.is_zero())
    {
      x %= y;
      if (x.is_zero())
	{
	  x = y;
	  break;
	}
      y %= x;
    }
  if (x.is_negative())
    x.negate();
  return x;
}


// Extended Euclid. Throughout r0 = s0 * a and r1 = s1 * a, both mod m.

BigInt
modinv (BigInt const &a, BigInt const &m)
{
  BigInt r0 (m), r1 (a % m);
  BigInt s0 (0), s1 (1);
  if (r1.is_negative())
    r1 += m;
  while (!r1.is_zero())
    {
      BigInt q, r;
      BigInt::div (r0, r1, q, r);
      r0 = r1;
      r1 = r;
      q *= s1;
      s0 -= q;
      r = s0;
      s0 = s1;
      s1 = r;
    }
  if (r0 != 1)
    return 0;
  if (s0.is_negative())
    s0 += m;
  return s0;
}
