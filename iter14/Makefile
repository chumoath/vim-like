CC = gcc
CFLAGS = -Wall -Wextra -g
all: test
test: test_editor.c editor_core.c plugin_manager.c c_syntax_plugin.c vim_plugin_loader.c editor.h
	$(CC) $(CFLAGS) -o test_editor test_editor.c editor_core.c plugin_manager.c c_syntax_plugin.c vim_plugin_loader.c
	./test_editor
clean:
	rm -f test_editor
.PHONY: all test clean
