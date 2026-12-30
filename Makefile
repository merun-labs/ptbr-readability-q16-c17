CC ?= gcc
CFLAGS = -O2 -std=c17 -Wall -Wextra -Werror -ffp-contract=off

all: bench_readability

bench_readability: src/readability_q16_tu.c src/bench_readability.c
	$(CC) $(CFLAGS) -c src/readability_q16_tu.c -o tu.o
	$(CC) $(CFLAGS) src/bench_readability.c tu.o -lm -o bench_readability

test: bench_readability
	python3 verify_readability_z3.py
	./bench_readability

clean:
	rm -f tu.o bench_readability
