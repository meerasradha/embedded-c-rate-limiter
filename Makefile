CC ?= cc
CPPFLAGS := -Iinclude
CFLAGS ?= -std=c11 -Wall -Wextra -Wpedantic -Werror -O2
.PHONY: all test demo clean
all: build/test_rate_limiter build/demo
build/test_rate_limiter: src/rate_limiter.c tests/test_rate_limiter.c include/rate_limiter.h
	mkdir -p build
	$(CC) $(CPPFLAGS) $(CFLAGS) src/rate_limiter.c tests/test_rate_limiter.c -o $@
build/demo: src/rate_limiter.c src/demo.c include/rate_limiter.h
	mkdir -p build
	$(CC) $(CPPFLAGS) $(CFLAGS) src/rate_limiter.c src/demo.c -o $@
test: build/test_rate_limiter
	./$<
demo: build/demo
	./$<
clean:
	rm -rf build
