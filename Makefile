CFLAGS = -std=c17 -D_POSIX_C_SOURCE=200809L -Wall -Wextra -Wpedantic -O2 -g -Isrc
.PHONY: all clean test sanitize
all: server client
server: src/server.c src/store.c src/commands.c src/common.h src/store.h
	$(CC) $(CFLAGS) $(filter %.c,$^) -o $@
client: src/client.c src/common.h
	$(CC) $(CFLAGS) $< -o $@
test_store: tests/store_test.c src/store.c src/store.h
	$(CC) $(CFLAGS) $(filter %.c,$^) -o $@
test: all test_store
	./test_store
	python3 tests/network.py
sanitize:
	$(MAKE) clean
	$(MAKE) test CFLAGS="$(CFLAGS) -O1 -fsanitize=address,undefined -fno-omit-frame-pointer -no-pie"
clean:
	rm -f server client test_store
