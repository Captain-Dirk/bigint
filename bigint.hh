// My own BigInt class, declaration.
// SPDX-License-Identifier: 0BSD

#ifndef BIGINT_HH
#define BIGINT_HH

// This one is pretty simple but has a fair divide implementation.
// Though I'm not ambitious enough to do that FFT-like stuff mentioned
// in "Numerical Recipes".
//
// Desirable properties / design goals:
//
//  - Digit size is configurable, for chips from 8 to 64 bits word size.
//  - Is relatively small.
//  - Has no global state, so threads don't get into each other's way.
//  - Does not significantly pollute the global namespace.
//
// Deliberate omissions:
//
//  - Support of the C++ iostream classes which I find obsolete.
//    (Of course there are conversions from/to strings.)
//  - Bitwise operations. A bitset is a different thing than a BigInt.
//
// Not for cryptography: Run time depends on the values, and memory is
// not wiped everywhere.
//
// Porting and configuration:
//
//  - Choose the digit size, see BIGINT_DIGIT_BITS.
//  - Decide what to do on division by zero (in implementation file.)

#include <stdint.h>

// Bigger is better as long as there are machine instructions for
// multiplying and dividing on twice the size of a digit. Must be the same
// in everything linked together.
#ifndef BIGINT_DIGIT_BITS
#define BIGINT_DIGIT_BITS 32
#endif


class BigInt
{
public:
#if BIGINT_DIGIT_BITS == 32
  typedef uint32_t		onedig_t;
  typedef uint64_t		twodig_t;
#elif BIGINT_DIGIT_BITS == 16
  typedef uint16_t		onedig_t;
  typedef uint32_t		twodig_t;
#elif BIGINT_DIGIT_BITS == 8
  typedef uint8_t		onedig_t;
  typedef uint16_t		twodig_t;
#else
#error "BIGINT_DIGIT_BITS must be 8, 16 or 32."
#endif

  // Largest integral types to convert from and to.
  typedef          long long	 llong_t;
  typedef unsigned long long	ullong_t;

  // Maximum number of onedig_t digits which could also be represented
  // by an elementary type.
  enum { llong_digits = sizeof (ullong_t) / sizeof (onedig_t) };

private:
  unsigned size;			// Length of digit vector.
  unsigned length;			// Used places in digit vector.
  onedig_t *digit;			// Least significant first.
  bool positive;			// Signed magnitude representation.

  // Create or resize this.
  inline void reallocate (unsigned digits);
  inline void resize (unsigned digits);

  // Adjust length (e.g. after subtraction).
  inline void adjust();

  // Assign to this.
  void assign (llong_t);
  void assign (ullong_t);

  // Aux methods, only for internal use.
  inline int ucompare (BigInt const &) const;
  void add (onedig_t const *, unsigned, bool);
  void mul (onedig_t const *, unsigned, bool);

  // Auxiliary constructor used for temporary or static BigInt.
  // Sets size=0 which indicates that ~BigInt must not delete[].
  inline BigInt (onedig_t *, unsigned, bool);

public:
  ~BigInt();

  BigInt();
  BigInt (int);
  BigInt (unsigned);
  BigInt (llong_t);
  BigInt (ullong_t);
  BigInt (BigInt const &);
  BigInt (char const *, onedig_t = 10);

  BigInt &operator= (llong_t);
  BigInt &operator= (ullong_t);
  BigInt &operator= (BigInt const &);
  BigInt &operator= (char const *);

  // Input conversion from text.

  char const *scan_on (char const *, onedig_t = 10);
  char const *scan    (char const *, onedig_t = 10);

  // Output conversion into text.

  // Return an upper bound for the number of digits the textual
  // representation of this might have.
  unsigned digits (onedig_t = 10) const;

  // Convert into string, right adjusted in field of specified width.
  // Bases go from 2 to 36, here and when scanning.
  // Returns pointer to start of number or NULL if field too small.
  char *as_string (char *, unsigned, onedig_t = 10) const;

  // Convert to/from a binary representation.

  // Write and read in a compact byte-wise binary form. Effectively
  // print in base 256 with the most significant digit first. Also
  // read back from such a representation. Return success.
  bool dump (unsigned char *, unsigned) const;
  void load (unsigned char const *, unsigned);

  // Conversions to elementary types.

  bool is_long() const;
  bool is_ulong() const			{ return length <= llong_digits; }
  operator llong_t() const;
  operator ullong_t() const;

  // Like int: non-zero is true. Equivalent to !is_zero().
  operator bool() const			{ return length != 0; }

  // All comparisions are done with these primitives.

  int compare (llong_t) const;
  int compare (ullong_t) const;
  int compare (BigInt const &) const;

  // Eliminate need for explicit casts when comparing.

  int compare (int n) const		{ return compare (llong_t (n)); }
  int compare (unsigned n) const	{ return compare (ullong_t (n)); }

  // Tests. These are faster than comparing with 0 or of course %2.

  bool is_zero() const			{ return length == 0; }
  bool is_positive() const		{ return positive; }
  bool is_negative() const		{ return !positive; }
  bool is_odd() const			{ return length != 0 && digit[0] & 1; }
  bool is_even() const			{ return !is_odd(); }

  // Arithmetic.

  BigInt &negate()   { positive = is_zero() || !positive; return *this; }
  BigInt operator-() const { return BigInt (*this).negate(); }

  BigInt &operator+= (llong_t);
  BigInt &operator-= (llong_t);
  BigInt &operator*= (llong_t);
  BigInt &operator/= (llong_t);
  BigInt &operator%= (llong_t);

  BigInt &operator+= (ullong_t);
  BigInt &operator-= (ullong_t);
  BigInt &operator*= (ullong_t);
  BigInt &operator/= (ullong_t);
  BigInt &operator%= (ullong_t);

  BigInt &operator+= (BigInt const &);
  BigInt &operator-= (BigInt const &);
  BigInt &operator*= (BigInt const &);
  BigInt &operator/= (BigInt const &);
  BigInt &operator%= (BigInt const &);

  // Quotient is rounded towards zero, remainder has the sign of the
  // dividend, like with int. Division by zero is reported to stderr and
  // changes nothing. Quotient and remainder must be different objects
  // than the operands.
  static void div (BigInt const &, BigInt const &,
		   BigInt &quot, BigInt &rem);

  // Avoid the need for explicit casts to [u]llong_t.

  operator int() const		{ return int (operator llong_t()); }
  operator unsigned() const	{ return unsigned (operator ullong_t()); }

  BigInt &operator = (int n)		{ return operator = (llong_t (n)); }
  BigInt &operator+= (int n)		{ return operator+= (llong_t (n)); }
  BigInt &operator-= (int n)		{ return operator-= (llong_t (n)); }
  BigInt &operator*= (int n)		{ return operator*= (llong_t (n)); }
  BigInt &operator/= (int n)		{ return operator/= (llong_t (n)); }
  BigInt &operator%= (int n)		{ return operator%= (llong_t (n)); }

  BigInt &operator = (unsigned n)	{ return operator = (ullong_t (n)); }
  BigInt &operator+= (unsigned n)	{ return operator+= (ullong_t (n)); }
  BigInt &operator-= (unsigned n)	{ return operator-= (ullong_t (n)); }
  BigInt &operator*= (unsigned n)	{ return operator*= (ullong_t (n)); }
  BigInt &operator/= (unsigned n)	{ return operator/= (ullong_t (n)); }
  BigInt &operator%= (unsigned n)	{ return operator%= (ullong_t (n)); }

  // Binary arithmetic operators. These are entirely syntactic sugar.
  // Though there's joy in repetition -- let the preprocessor enjoy.

#define decl_binary(T)							\
  BigInt operator+ (T b) const		{ return BigInt (*this) += b; }	\
  BigInt operator- (T b) const		{ return BigInt (*this) -= b; }	\
  BigInt operator* (T b) const		{ return BigInt (*this) *= b; }	\
  BigInt operator/ (T b) const		{ return BigInt (*this) /= b; }	\
  BigInt operator% (T b) const		{ return BigInt (*this) %= b; }
  decl_binary (int);
  decl_binary (unsigned);
  decl_binary (llong_t);
  decl_binary (ullong_t);
  decl_binary (BigInt const &);
#undef decl_binary

  // Binary comparision operators.

#define decl_binary(T)							\
  bool operator<  (T b) const		{ return compare (b) < 0; }	\
  bool operator>  (T b) const		{ return compare (b) > 0; }	\
  bool operator<= (T b) const		{ return compare (b) <= 0; }	\
  bool operator>= (T b) const		{ return compare (b) >= 0; }	\
  bool operator== (T b) const		{ return compare (b) == 0; }	\
  bool operator!= (T b) const		{ return compare (b) != 0; }
  decl_binary (int);
  decl_binary (unsigned);
  decl_binary (llong_t);
  decl_binary (ullong_t);
  decl_binary (BigInt const &);
#undef decl_binary
};


// Functions on BigInt. Implementations in bigint-func.cc.

BigInt pow (BigInt const &, unsigned);

// Modular power, in range 0..modulus-1. Exponent must not be negative,
// modulus must be positive.
BigInt pow (BigInt const &, BigInt const &, BigInt const &modulus);

// Integer square root, rounded down. Zero for negative numbers.
BigInt sqrt (BigInt const &);

// Greatest common divisor, never negative.
BigInt gcd (BigInt const &, BigInt const &);

// Modular inverse: i in range 1..m-1 such that i*a = 1 mod m, or zero if
// there is none. Modulus must be greater than one.
BigInt modinv (BigInt const &a, BigInt const &m);


#endif//ndef BIGINT_HH
