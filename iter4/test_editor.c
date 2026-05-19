#include "editor.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int tests_run = 0, tests_passed = 0, tests_failed = 0;
#define TEST(name) static void test_##name(void)
#define RUN(name) do { tests_run++; test_##name(); tests_passed++; } while(0)
#define ASSERT(cond) do { \
    if (!(cond)) { fprintf(stderr, "  FAIL [%s:%d]: %s\n", __func__, __LINE__, #cond); \
        tests_failed++; tests_passed--; return; } } while(0)
#define ASSERT_STREQ(a, b) do { \
    if (strcmp((a), (b)) != 0) { fprintf(stderr, "  FAIL [%s:%d]: \"%s\" != \"%s\"\n", __func__, __LINE__, (a), (b)); \
        tests_failed++; tests_passed--; return; } } while(0)

static void feed(Editor *e, const char *keys) {
    for (int i = 0; keys[i]; i++) editor_process(e, keys[i]);
}
static void set_line(Editor *e, int row, const char *text) {
    if (row >= 0 && row < e->buf.num_lines)
        strncpy(e->buf.lines[row], text, MAX_LINE_LEN - 1);
}
static void setup_lines(Editor *e, const char *lines[], int count) {
    for (int i = 0; i < e->buf.num_lines; i++) free(e->buf.lines[i]);
    e->buf.capacity = count + 1;
    e->buf.lines = realloc(e->buf.lines, sizeof(char *) * e->buf.capacity);
    for (int i = 0; i < count; i++) {
        e->buf.lines[i] = calloc(1, MAX_LINE_LEN);
        strncpy(e->buf.lines[i], lines[i], MAX_LINE_LEN - 1);
    }
    e->buf.num_lines = count; e->row = 0; e->col = 0;
}

/* ====== iter4: Delete / Yank / Paste ====== */

TEST(delete_x_char) {
    Editor e; editor_init(&e, NULL);
    set_line(&e, 0, "hello"); e.col = 0;
    feed(&e, "x");
    ASSERT_STREQ(e.buf.lines[0], "ello");
    editor_free(&e);
}

TEST(delete_3x_chars) {
    Editor e; editor_init(&e, NULL);
    set_line(&e, 0, "hello"); e.col = 0;
    feed(&e, "3x");
    ASSERT_STREQ(e.buf.lines[0], "lo");
    editor_free(&e);
}

TEST(delete_dd_line) {
    Editor e; editor_init(&e, NULL);
    const char *l[] = {"aaa", "bbb", "ccc"};
    setup_lines(&e, l, 3); e.row = 1;
    feed(&e, "dd");
    ASSERT(e.buf.num_lines == 2);
    ASSERT_STREQ(e.buf.lines[0], "aaa");
    ASSERT_STREQ(e.buf.lines[1], "ccc");
    editor_free(&e);
}

TEST(delete_2dd_lines) {
    Editor e; editor_init(&e, NULL);
    const char *l[] = {"a", "b", "c", "d", "e"};
    setup_lines(&e, l, 5); e.row = 1;
    feed(&e, "2dd");
    ASSERT(e.buf.num_lines == 3);
    ASSERT_STREQ(e.buf.lines[0], "a");
    ASSERT_STREQ(e.buf.lines[1], "d");
    editor_free(&e);
}

TEST(delete_dw_word) {
    Editor e; editor_init(&e, NULL);
    set_line(&e, 0, "hello world"); e.col = 0;
    feed(&e, "dw");
    ASSERT_STREQ(e.buf.lines[0], "world");
    editor_free(&e);
}

TEST(delete_X_before_cursor) {
    Editor e; editor_init(&e, NULL);
    set_line(&e, 0, "hello"); e.col = 3;
    feed(&e, "X");
    ASSERT_STREQ(e.buf.lines[0], "helo");
    editor_free(&e);
}

TEST(yank_yy_paste_p) {
    Editor e; editor_init(&e, NULL);
    const char *l[] = {"aaa", "bbb", "ccc"};
    setup_lines(&e, l, 3); e.row = 0;
    feed(&e, "yyp");
    ASSERT(e.buf.num_lines == 4);
    ASSERT_STREQ(e.buf.lines[0], "aaa");
    ASSERT_STREQ(e.buf.lines[1], "aaa");
    ASSERT_STREQ(e.buf.lines[2], "bbb");
    editor_free(&e);
}

TEST(yank_yy_paste_P) {
    Editor e; editor_init(&e, NULL);
    const char *l[] = {"aaa", "bbb"};
    setup_lines(&e, l, 2); e.row = 1;
    feed(&e, "yyP");
    ASSERT(e.buf.num_lines == 3);
    ASSERT_STREQ(e.buf.lines[1], "bbb");
    ASSERT_STREQ(e.buf.lines[2], "bbb");
    editor_free(&e);
}

TEST(yank_2yy) {
    Editor e; editor_init(&e, NULL);
    const char *l[] = {"aaa", "bbb", "ccc"};
    setup_lines(&e, l, 3); e.row = 0;
    feed(&e, "2yy");
    ASSERT(e.clipboard_is_lines == 1);
    ASSERT(strncmp(e.clipboard, "aaa\nbbb", 7) == 0);
    editor_free(&e);
}

TEST(replace_r_char) {
    Editor e; editor_init(&e, NULL);
    set_line(&e, 0, "hello"); e.col = 1;
    feed(&e, "rX");
    ASSERT_STREQ(e.buf.lines[0], "hXllo");
    editor_free(&e);
}

TEST(join_J_lines) {
    Editor e; editor_init(&e, NULL);
    const char *l[] = {"hello", "world"};
    setup_lines(&e, l, 2); e.row = 0;
    feed(&e, "J");
    ASSERT(e.buf.num_lines == 1);
    ASSERT_STREQ(e.buf.lines[0], "helloworld");
    editor_free(&e);
}

TEST(tilde_toggle_upper) {
    Editor e; editor_init(&e, NULL);
    set_line(&e, 0, "Hello"); e.col = 0;
    feed(&e, "~");
    ASSERT_STREQ(e.buf.lines[0], "hello");
    editor_free(&e);
}

TEST(tilde_toggle_lower) {
    Editor e; editor_init(&e, NULL);
    set_line(&e, 0, "hello"); e.col = 0;
    feed(&e, "~");
    ASSERT_STREQ(e.buf.lines[0], "Hello");
    editor_free(&e);
}

int main(void) {
    printf("=== iter4: Delete / Yank / Paste ===\n");
    RUN(delete_x_char);
    RUN(delete_3x_chars);
    RUN(delete_dd_line);
    RUN(delete_2dd_lines);
    RUN(delete_dw_word);
    RUN(delete_X_before_cursor);
    RUN(yank_yy_paste_p);
    RUN(yank_yy_paste_P);
    RUN(yank_2yy);
    RUN(replace_r_char);
    RUN(join_J_lines);
    RUN(tilde_toggle_upper);
    RUN(tilde_toggle_lower);
    printf("\nResults: %d/%d passed, %d failed\n", tests_passed, tests_run, tests_failed);
    return tests_failed > 0 ? 1 : 0;
}
