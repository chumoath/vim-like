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

/* ====== iter5: Search & Command Mode ====== */

TEST(search_forward) {
    Editor e; editor_init(&e, NULL);
    const char *l[] = {"aaa", "bbb", "ccc", "bbb"};
    setup_lines(&e, l, 4);
    feed(&e, "/bbb\n");
    ASSERT(e.row == 1);
    ASSERT(e.col == 0);
    editor_free(&e);
}

TEST(search_n_next) {
    Editor e; editor_init(&e, NULL);
    const char *l[] = {"aaa", "bbb", "ccc", "bbb"};
    setup_lines(&e, l, 4);
    feed(&e, "/bbb\n");
    ASSERT(e.row == 1);
    feed(&e, "n");
    ASSERT(e.row == 3);
    editor_free(&e);
}

TEST(search_not_found) {
    Editor e; editor_init(&e, NULL);
    const char *l[] = {"aaa", "bbb"};
    setup_lines(&e, l, 2);
    feed(&e, "/zzz\n");
    ASSERT(e.row == 0);
    ASSERT(strstr(e.msg, "Pattern not found") != NULL);
    editor_free(&e);
}

TEST(cmd_quit_unmodified) {
    Editor e; editor_init(&e, NULL);
    feed(&e, ":q\n");
    ASSERT(e.quit == 1);
    editor_free(&e);
}

TEST(cmd_quit_modified_refused) {
    Editor e; editor_init(&e, NULL);
    feed(&e, "ihello\x1b:q\n");
    ASSERT(e.quit == 0);
    ASSERT(strstr(e.msg, "E37") != NULL);
    editor_free(&e);
}

TEST(cmd_quit_force) {
    Editor e; editor_init(&e, NULL);
    feed(&e, "ihello\x1b:q!\n");
    ASSERT(e.quit == 1);
    editor_free(&e);
}

TEST(cmd_substitute_first) {
    Editor e; editor_init(&e, NULL);
    set_line(&e, 0, "hello world");
    feed(&e, ":%s/world/there/\n");
    ASSERT_STREQ(e.buf.lines[0], "hello there");
    editor_free(&e);
}

TEST(cmd_substitute_global) {
    Editor e; editor_init(&e, NULL);
    set_line(&e, 0, "aaa bbb aaa");
    feed(&e, ":%s/aaa/xxx/g\n");
    ASSERT_STREQ(e.buf.lines[0], "xxx bbb xxx");
    editor_free(&e);
}

TEST(cmd_unknown) {
    Editor e; editor_init(&e, NULL);
    feed(&e, ":xyz\n");
    ASSERT(strstr(e.msg, "E492") != NULL);
    editor_free(&e);
}

TEST(cmd_save_no_filename) {
    Editor e; editor_init(&e, NULL);
    feed(&e, ":w\n");
    ASSERT(strstr(e.msg, "E32") != NULL);
    editor_free(&e);
}

TEST(cmd_wq) {
    Editor e; editor_init(&e, "/tmp/opencode_wq_test.txt");
    set_line(&e, 0, "test");
    feed(&e, ":wq\n");
    ASSERT(e.quit == 1);
    ASSERT(e.modified == 0);
    editor_free(&e);
    remove("/tmp/opencode_wq_test.txt");
}

int main(void) {
    printf("=== iter5: Search & Command Mode ===\n");
    RUN(search_forward);
    RUN(search_n_next);
    RUN(search_not_found);
    RUN(cmd_quit_unmodified);
    RUN(cmd_quit_modified_refused);
    RUN(cmd_quit_force);
    RUN(cmd_substitute_first);
    RUN(cmd_substitute_global);
    RUN(cmd_unknown);
    RUN(cmd_save_no_filename);
    RUN(cmd_wq);
    printf("\nResults: %d/%d passed, %d failed\n", tests_passed, tests_run, tests_failed);
    return tests_failed > 0 ? 1 : 0;
}
