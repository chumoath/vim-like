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

/* ====== iter6: Undo ====== */

TEST(undo_insert_char) {
    Editor e; editor_init(&e, NULL);
    feed(&e, "ihello\x1b");
    ASSERT_STREQ(e.buf.lines[0], "hello");
    feed(&e, "u");
    ASSERT_STREQ(e.buf.lines[0], "");
    editor_free(&e);
}

TEST(undo_dd) {
    Editor e; editor_init(&e, NULL);
    const char *l[] = {"aaa", "bbb", "ccc"};
    setup_lines(&e, l, 3); e.row = 1;
    feed(&e, "dd");
    ASSERT(e.buf.num_lines == 2);
    feed(&e, "u");
    ASSERT(e.buf.num_lines == 3);
    ASSERT_STREQ(e.buf.lines[1], "bbb");
    editor_free(&e);
}

TEST(undo_x) {
    Editor e; editor_init(&e, NULL);
    set_line(&e, 0, "hello"); e.col = 0;
    feed(&e, "x");
    ASSERT_STREQ(e.buf.lines[0], "ello");
    feed(&e, "u");
    ASSERT_STREQ(e.buf.lines[0], "hello");
    editor_free(&e);
}

TEST(undo_paste) {
    Editor e; editor_init(&e, NULL);
    const char *l[] = {"aaa", "bbb"};
    setup_lines(&e, l, 2); e.row = 0;
    feed(&e, "yyp");
    ASSERT(e.buf.num_lines == 3);
    feed(&e, "u");
    ASSERT(e.buf.num_lines == 2);
    editor_free(&e);
}

TEST(undo_replace) {
    Editor e; editor_init(&e, NULL);
    set_line(&e, 0, "hello"); e.col = 0;
    feed(&e, "rX");
    ASSERT_STREQ(e.buf.lines[0], "Xello");
    feed(&e, "u");
    ASSERT_STREQ(e.buf.lines[0], "hello");
    editor_free(&e);
}

TEST(undo_join) {
    Editor e; editor_init(&e, NULL);
    const char *l[] = {"hello", "world"};
    setup_lines(&e, l, 2);
    feed(&e, "J");
    ASSERT(e.buf.num_lines == 1);
    feed(&e, "u");
    ASSERT(e.buf.num_lines == 2);
    ASSERT_STREQ(e.buf.lines[0], "hello");
    ASSERT_STREQ(e.buf.lines[1], "world");
    editor_free(&e);
}

TEST(undo_tilde) {
    Editor e; editor_init(&e, NULL);
    set_line(&e, 0, "hello"); e.col = 0;
    feed(&e, "~");
    ASSERT_STREQ(e.buf.lines[0], "Hello");
    feed(&e, "u");
    ASSERT_STREQ(e.buf.lines[0], "hello");
    editor_free(&e);
}

TEST(undo_empty_stack) {
    Editor e; editor_init(&e, NULL);
    feed(&e, "u");
    ASSERT(strstr(e.msg, "Already at oldest change") != NULL);
    editor_free(&e);
}

TEST(undo_multiple) {
    Editor e; editor_init(&e, NULL);
    feed(&e, "ia\x1b");     /* insert 'a', cursor at col 0 */
    feed(&e, "aB\x1b");     /* append 'B' after 'a' */
    ASSERT_STREQ(e.buf.lines[0], "aB");
    feed(&e, "u");
    ASSERT_STREQ(e.buf.lines[0], "a");
    feed(&e, "u");
    ASSERT_STREQ(e.buf.lines[0], "");
    editor_free(&e);
}

TEST(undo_insert_session_atomic) {
    Editor e; editor_init(&e, NULL);
    feed(&e, "iabc\x1b");
    ASSERT_STREQ(e.buf.lines[0], "abc");
    feed(&e, "u");
    ASSERT_STREQ(e.buf.lines[0], "");
    editor_free(&e);
}

TEST(undo_o_insert) {
    Editor e; editor_init(&e, NULL);
    set_line(&e, 0, "hello");
    feed(&e, "oworld\x1b");
    ASSERT(e.buf.num_lines == 2);
    ASSERT_STREQ(e.buf.lines[1], "world");
    feed(&e, "u");
    ASSERT(e.buf.num_lines == 1);
    ASSERT_STREQ(e.buf.lines[0], "hello");
    editor_free(&e);
}

TEST(undo_substitute) {
    Editor e; editor_init(&e, NULL);
    set_line(&e, 0, "hello world");
    feed(&e, ":%s/world/there/\n");
    ASSERT_STREQ(e.buf.lines[0], "hello there");
    feed(&e, "u");
    ASSERT_STREQ(e.buf.lines[0], "hello world");
    editor_free(&e);
}

TEST(undo_dw) {
    Editor e; editor_init(&e, NULL);
    set_line(&e, 0, "hello world"); e.col = 0;
    feed(&e, "dw");
    ASSERT_STREQ(e.buf.lines[0], "world");
    feed(&e, "u");
    ASSERT_STREQ(e.buf.lines[0], "hello world");
    editor_free(&e);
}

TEST(undo_S) {
    Editor e; editor_init(&e, NULL);
    set_line(&e, 0, "hello world"); e.col = 3;
    feed(&e, "Snew\x1b");
    ASSERT_STREQ(e.buf.lines[0], "new");
    feed(&e, "u");
    ASSERT_STREQ(e.buf.lines[0], "hello world");
    editor_free(&e);
}

TEST(undo_cc) {
    Editor e; editor_init(&e, NULL);
    set_line(&e, 0, "hello world"); e.col = 3;
    feed(&e, "ccnew\x1b");
    ASSERT_STREQ(e.buf.lines[0], "new");
    feed(&e, "u");
    ASSERT_STREQ(e.buf.lines[0], "hello world");
    editor_free(&e);
}

int main(void) {
    printf("=== iter6: Undo ===\n");
    RUN(undo_insert_char);
    RUN(undo_dd);
    RUN(undo_x);
    RUN(undo_paste);
    RUN(undo_replace);
    RUN(undo_join);
    RUN(undo_tilde);
    RUN(undo_empty_stack);
    RUN(undo_multiple);
    RUN(undo_insert_session_atomic);
    RUN(undo_o_insert);
    RUN(undo_substitute);
    RUN(undo_dw);
    RUN(undo_S);
    RUN(undo_cc);
    printf("\nResults: %d/%d passed, %d failed\n", tests_passed, tests_run, tests_failed);
    return tests_failed > 0 ? 1 : 0;
}
