CC ?= gcc
CFLAGS ?= -Wall -Wextra -Werror -std=c11 -O2
PICFLAGS = -fPIC
LDFLAGS = -Wl,-rpath,'$$ORIGIN'

all: liballocator.so testharness

liballocator.so: allocator.c allocator.h
	$(CC) $(CFLAGS) $(PICFLAGS) -shared allocator.c -o liballocator.so

testharness: testharness.c liballocator.so
	$(CC) $(CFLAGS) testharness.c -L. -lallocator $(LDFLAGS) -o testharness

test: all
	./testharness

clean:
	rm -f liballocator.so testharness *.o