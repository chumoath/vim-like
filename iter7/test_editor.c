#include "editor.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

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

/* ====== iter7: File I/O ====== */

TEST(file_save_and_load) {
    const char *tmp = "/tmp/opencode_test_io.txt";
    Editor e; editor_init(&e, tmp);
    set_line(&e, 0, "test content");
    int ok = editor_save(&e);
    ASSERT(ok == 1);
    ASSERT(e.modified == 0);

    Editor e2; editor_init(&e2, tmp);
    editor_load(&e2);
    ASSERT(e2.buf.num_lines == 1);
    ASSERT_STREQ(e2.buf.lines[0], "test content");
    editor_free(&e);
    editor_free(&e2);
    remove(tmp);
}

TEST(file_save_multiline) {
    const char *tmp = "/tmp/opencode_test_ml.txt";
    Editor e; editor_init(&e, tmp);
    const char *l[] = {"line1", "line2", "line3"};
    setup_lines(&e, l, 3);
    editor_save(&e);

    Editor e2; editor_init(&e2, tmp);
    editor_load(&e2);
    ASSERT(e2.buf.num_lines == 3);
    ASSERT_STREQ(e2.buf.lines[0], "line1");
    ASSERT_STREQ(e2.buf.lines[1], "line2");
    ASSERT_STREQ(e2.buf.lines[2], "line3");
    editor_free(&e);
    editor_free(&e2);
    remove(tmp);
}

TEST(file_save_no_name) {
    Editor e; editor_init(&e, NULL);
    int ok = editor_save(&e);
    ASSERT(ok == 0);
    ASSERT(strstr(e.msg, "E32") != NULL);
    editor_free(&e);
}

TEST(file_save_as) {
    const char *tmp = "/tmp/opencode_test_sa.txt";
    Editor e; editor_init(&e, NULL);
    set_line(&e, 0, "saveas content");
    int ok = editor_save_as(&e, tmp);
    ASSERT(ok == 1);
    ASSERT_STREQ(e.filename, tmp);
    editor_free(&e);
    remove(tmp);
}

TEST(file_load_nonexistent) {
    Editor e; editor_init(&e, "/tmp/opencode_nonexistent_99999.txt");
    editor_load(&e);
    ASSERT(e.buf.num_lines == 1);
    ASSERT_STREQ(e.buf.lines[0], "");
    editor_free(&e);
}

TEST(file_save_clears_modified) {
    const char *tmp = "/tmp/opencode_test_mod.txt";
    Editor e; editor_init(&e, tmp);
    feed(&e, "ihello\x1b");
    ASSERT(e.modified == 1);
    editor_save(&e);
    ASSERT(e.modified == 0);
    editor_free(&e);
    remove(tmp);
}

TEST(file_load_empty_file) {
    const char *tmp = "/tmp/opencode_test_empty.txt";
    FILE *f = fopen(tmp, "w"); fclose(f);
    Editor e; editor_init(&e, tmp);
    editor_load(&e);
    ASSERT(e.buf.num_lines == 1);
    ASSERT_STREQ(e.buf.lines[0], "");
    editor_free(&e);
    remove(tmp);
}

int main(void) {
    printf("=== iter7: File I/O ===\n");
    RUN(file_save_and_load);
    RUN(file_save_multiline);
    RUN(file_save_no_name);
    RUN(file_save_as);
    RUN(file_load_nonexistent);
    RUN(file_save_clears_modified);
    RUN(file_load_empty_file);
    printf("\nResults: %d/%d passed, %d failed\n", tests_passed, tests_run, tests_failed);
    return tests_failed > 0 ? 1 : 0;
}
