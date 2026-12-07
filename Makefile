CC ?= cc
CFLAGS ?= -O2 -Wall -Wextra -Werror -std=c11 -D_POSIX_C_SOURCE=200809L
LDFLAGS ?= -lm -lpthread

.PHONY: test clean

test: scope_test scope_ipc_fork_test
	./scope_test
	./scope_ipc_fork_test

scope_test: examples/scope_test.c sk_scope_ipc.h
	$(CC) $(CFLAGS) -I. examples/scope_test.c -o scope_test $(LDFLAGS)

scope_ipc_fork_test: tests/scope_ipc_fork_test.c sk_scope_ipc.h
	$(CC) $(CFLAGS) -I. tests/scope_ipc_fork_test.c -o scope_ipc_fork_test $(LDFLAGS)

clean:
	rm -f scope_test scope_ipc_fork_test *.o *.out
