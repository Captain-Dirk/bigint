# bigint

A small C++ class for signed integers of arbitrary size, with a long division
that is meant to be read. Two source files and a header, C++11, no
dependencies.

**Not for cryptography.** Run time depends on the values, and memory is not
wiped everywhere.

```cpp
#include "bigint.hh"
#include <stdio.h>

int main()
{
  BigInt x = pow (BigInt (2), 127) - 1;
  BigInt q, r;
  BigInt::div (x, 1000000007, q, r);

  char buf[100];
  puts (x.as_string (buf, sizeof buf));		// 170141183460469231731687303715884105727
  puts (r.as_string (buf, sizeof buf, 16));	// remainder in hex
}
```

## What it does

- `+ - * / %` and comparison, with `BigInt`, `int`, `unsigned`, `long long`
  and `unsigned long long` on the right side. Division rounds towards zero,
  like `int`.
- Text in any base from 2 to 36, and bytes, most significant first.
- `pow`, modular `pow`, `sqrt`, `gcd`, `modinv`.

The interface with its comments is in [bigint.hh](bigint.hh).

## What it does not

- Multiplication is the schoolbook method. For numbers of many thousand digits,
  or for speed, take [GMP](https://gmplib.org/).
- `long` is ambiguous and does not compile, so on 64 bit Linux neither does
  `int64_t`: cast to `long long`. A plain number on the left side of an
  operator does not compile either.
- Division by zero prints a message to stderr and changes nothing.

## Build and test

Compile `bigint.cc` and `bigint-func.cc` into your program, or run `make` for
a `libbigint.a`.

`make check` compares some thousand random calculations with Python (3.10 or
later), for each digit size. With sanitizers:

    make clean check CXXFLAGS="-O1 -g -fsanitize=address,undefined"

`BIGINT_DIGIT_BITS` sets the digit size: 32 by default, or 16 or 8 for smaller
CPUs. It must be the same in everything linked together.

## History

Written in the 1990s, and once running on Linux, the BSDs, AIX, Solaris,
HP-UX, OSF/1, OpenVMS and Windows NT. Today it is tested on Linux with GCC and
Clang only.

A review in 2026 found seven bugs, all of them at least 24 years old. Among
them: 5 was equal to -5, and a divisor starting with 32 set bits crashed. That
is where the comparison with Python comes from.

## License

[0BSD](LICENSE): do what you like with it, no attribution needed.
