CC = gcc
CFLAGS = -Wall -Wextra -g
all: test
test: test_editor.c editor_core.c editor.h
	$(CC) $(CFLAGS) -o test_editor test_editor.c editor_core.c
	./test_editor
clean:
	rm -f test_editor
.PHONY: all test clean
