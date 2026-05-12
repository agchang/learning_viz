PREFIX  ?= /opt/homebrew
CFLAGS  ?= -O2 -Wall -Wextra -std=c11 -I$(PREFIX)/include
LDFLAGS ?= -L$(PREFIX)/lib -lmimalloc -Wl,-rpath,$(PREFIX)/lib

all: sample

sample: sample.o dump.o
	$(CC) -o $@ $^ $(LDFLAGS)

sample.o: sample.c dump.h
	$(CC) $(CFLAGS) -c -o $@ sample.c

dump.o: dump.c dump.h
	$(CC) $(CFLAGS) -c -o $@ dump.c

run: sample
	./sample

clean:
	rm -f sample sample.o dump.o data.js

.PHONY: all run clean
