CC = gcc
CFLAGS = -Wall -Wextra -g
LDFLAGS = -lncurses
all: vim test
vim: vim.c editor_core.c plugin_manager.c c_syntax_plugin.c vim_plugin_loader.c editor.h
	$(CC) $(CFLAGS) -o vim vim.c editor_core.c plugin_manager.c c_syntax_plugin.c vim_plugin_loader.c $(LDFLAGS)
test: test_editor.c editor_core.c plugin_manager.c c_syntax_plugin.c vim_plugin_loader.c editor.h
	$(CC) $(CFLAGS) -o test_editor test_editor.c editor_core.c plugin_manager.c c_syntax_plugin.c vim_plugin_loader.c
	./test_editor
clean:
	rm -f vim test_editor
.PHONY: all test clean
