#include "editor.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int tests_run = 0, tests_passed = 0, tests_failed = 0;

#define TEST(name) static void test_##name(void)
#define RUN(name) do { tests_run++; test_##name(); tests_passed++; } while(0)
#define ASSERT(cond) do { \
    if (!(cond)) { \
        fprintf(stderr, "  FAIL [%s:%d]: %s\n", __func__, __LINE__, #cond); \
        tests_failed++; tests_passed--; return; \
    } \
} while(0)
#define ASSERT_STREQ(a, b) do { \
    if (strcmp((a), (b)) != 0) { \
        fprintf(stderr, "  FAIL [%s:%d]: \"%s\" != \"%s\"\n", __func__, __LINE__, (a), (b)); \
        tests_failed++; tests_passed--; return; \
    } \
} while(0)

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
    e->buf.num_lines = count;
    e->row = 0; e->col = 0;
}

/* ====== iter1: Buffer Operations ====== */

TEST(buf_init_empty) {
    Editor e; editor_init(&e, NULL);
    ASSERT(e.buf.num_lines == 1);
    ASSERT_STREQ(e.buf.lines[0], "");
    editor_free(&e);
}

TEST(buf_init_filename) {
    Editor e; editor_init(&e, "test.txt");
    ASSERT_STREQ(e.filename, "test.txt");
    editor_free(&e);
}

TEST(buf_insert_line_below) {
    Editor e; editor_init(&e, NULL);
    set_line(&e, 0, "hello");
    feed(&e, "o");
    ASSERT(e.buf.num_lines == 2);
    ASSERT_STREQ(e.buf.lines[0], "hello");
    ASSERT_STREQ(e.buf.lines[1], "");
    editor_free(&e);
}

TEST(buf_insert_line_above) {
    Editor e; editor_init(&e, NULL);
    set_line(&e, 0, "hello");
    feed(&e, "O");
    ASSERT(e.buf.num_lines == 2);
    ASSERT_STREQ(e.buf.lines[0], "");
    ASSERT_STREQ(e.buf.lines[1], "hello");
    editor_free(&e);
}

TEST(buf_delete_line_middle) {
    Editor e; editor_init(&e, NULL);
    const char *l[] = {"aaa", "bbb", "ccc"};
    setup_lines(&e, l, 3); e.row = 1;
    feed(&e, "dd");
    ASSERT(e.buf.num_lines == 2);
    ASSERT_STREQ(e.buf.lines[0], "aaa");
    ASSERT_STREQ(e.buf.lines[1], "ccc");
    editor_free(&e);
}

TEST(buf_delete_only_line) {
    Editor e; editor_init(&e, NULL);
    set_line(&e, 0, "only");
    feed(&e, "dd");
    ASSERT(e.buf.num_lines == 1);
    ASSERT_STREQ(e.buf.lines[0], "");
    editor_free(&e);
}

TEST(buf_delete_first_line) {
    Editor e; editor_init(&e, NULL);
    const char *l[] = {"aaa", "bbb"};
    setup_lines(&e, l, 2);
    feed(&e, "dd");
    ASSERT(e.buf.num_lines == 1);
    ASSERT_STREQ(e.buf.lines[0], "bbb");
    editor_free(&e);
}

TEST(buf_delete_last_line) {
    Editor e; editor_init(&e, NULL);
    const char *l[] = {"aaa", "bbb"};
    setup_lines(&e, l, 2); e.row = 1;
    feed(&e, "dd");
    ASSERT(e.buf.num_lines == 1);
    ASSERT_STREQ(e.buf.lines[0], "aaa");
    editor_free(&e);
}

TEST(buf_line_len_basic) {
    Editor e; editor_init(&e, NULL);
    set_line(&e, 0, "hello");
    ASSERT(buf_line_len(&e.buf, 0) == 5);
    editor_free(&e);
}

TEST(buf_line_len_empty) {
    Editor e; editor_init(&e, NULL);
    ASSERT(buf_line_len(&e.buf, 0) == 0);
    editor_free(&e);
}

TEST(buf_line_len_invalid_row) {
    Editor e; editor_init(&e, NULL);
    ASSERT(buf_line_len(&e.buf, -1) == 0);
    ASSERT(buf_line_len(&e.buf, 99) == 0);
    editor_free(&e);
}

int main(void) {
    printf("=== iter1: Buffer Operations ===\n");
    RUN(buf_init_empty);
    RUN(buf_init_filename);
    RUN(buf_insert_line_below);
    RUN(buf_insert_line_above);
    RUN(buf_delete_line_middle);
    RUN(buf_delete_only_line);
    RUN(buf_delete_first_line);
    RUN(buf_delete_last_line);
    RUN(buf_line_len_basic);
    RUN(buf_line_len_empty);
    RUN(buf_line_len_invalid_row);
    printf("\nResults: %d/%d passed, %d failed\n", tests_passed, tests_run, tests_failed);
    return tests_failed > 0 ? 1 : 0;
}
