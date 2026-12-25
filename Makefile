# SPDX-License-Identifier: 0BSD

CXX      ?= c++
CXXFLAGS ?= -O2 -g
WARN      = -Wall -Wextra -pedantic
COUNT     = 5000

SRC  = bigint.cc bigint-func.cc
SIZE = 8 16 32

all: libbigint.a

libbigint.a: $(SRC:.cc=.o)
	$(AR) rcs $@ $^

%.o: %.cc bigint.hh
	$(CXX) -std=c++11 $(WARN) $(CXXFLAGS) -c -o $@ $<

# The tests run with every digit size.
check: $(SIZE:%=check-%)

check-%: build/test-bigint-% build/fuzz-%
	build/test-bigint-$*
	python3 test/fuzz.py build/fuzz-$* $(COUNT)

build/test-bigint-%: test/test-bigint.cc $(SRC) bigint.hh
	@mkdir -p build
	$(CXX) -std=c++11 $(WARN) $(CXXFLAGS) -DBIGINT_DIGIT_BITS=$* -o $@ $< $(SRC)

build/fuzz-%: test/fuzz.cc $(SRC) bigint.hh
	@mkdir -p build
	$(CXX) -std=c++11 $(WARN) $(CXXFLAGS) -DBIGINT_DIGIT_BITS=$* -o $@ $< $(SRC)

clean:
	rm -rf build *.o libbigint.a

.PHONY: all check clean
.PRECIOUS: build/test-bigint-% build/fuzz-%
