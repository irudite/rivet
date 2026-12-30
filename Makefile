CC = cc
CFLAGS = -std=c11 -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror -g
CPPFLAGS = -Iinclude -Isrc
SANFLAGS = -fsanitize=address,undefined -fno-omit-frame-pointer
SRCS = src/kv.c src/index.c

kv_test: $(SRCS) tests/kv_test.c include/kv.h src/index.h
	$(CC) $(CPPFLAGS) $(CFLAGS) $(SRCS) tests/kv_test.c -o $@

.PHONY: check sanitize clean

check: kv_test
	./kv_test

sanitize: $(SRCS) tests/kv_test.c include/kv.h src/index.h
	$(CC) $(CPPFLAGS) $(CFLAGS) $(SANFLAGS) $(SRCS) tests/kv_test.c -o kv_test_san
	./kv_test_san

clean:
	rm -rf kv_test kv_test_san *.dSYM
