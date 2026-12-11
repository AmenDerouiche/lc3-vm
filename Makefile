CC = gcc
CFLAGS = -Wall -Wextra -g

.PHONY: clean run-2048 run-rogue test

lc3: main.c lc3.c lc3.h
	$(CC) $(CFLAGS) main.c lc3.c -o lc3

test_lc3: test_lc3.c lc3.c lc3.h
	$(CC) $(CFLAGS) test_lc3.c lc3.c -o test_lc3

test: test_lc3
	./test_lc3

run-2048: lc3
	./lc3 2048.obj

run-rogue: lc3
	./lc3 rogue.obj

clean:
	rm -f lc3 test_lc3