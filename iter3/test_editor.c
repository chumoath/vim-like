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

/* ====== iter3: Insert Mode ====== */

TEST(insert_i_basic) {
    Editor e; editor_init(&e, NULL);
    feed(&e, "iH\x1b");
    ASSERT_STREQ(e.buf.lines[0], "H");
    ASSERT(e.mode == MODE_NORMAL);
    editor_free(&e);
}

TEST(insert_multiple_chars) {
    Editor e; editor_init(&e, NULL);
    feed(&e, "ihello\x1b");
    ASSERT_STREQ(e.buf.lines[0], "hello");
    ASSERT(e.col == 4);
    editor_free(&e);
}

TEST(insert_esc_to_normal) {
    Editor e; editor_init(&e, NULL);
    feed(&e, "i\x1b");
    ASSERT(e.mode == MODE_NORMAL);
    editor_free(&e);
}

TEST(insert_a_append) {
    Editor e; editor_init(&e, NULL);
    set_line(&e, 0, "ab"); e.col = 0;
    feed(&e, "aX\x1b");
    ASSERT_STREQ(e.buf.lines[0], "aXb");
    editor_free(&e);
}

TEST(insert_A_append_end) {
    Editor e; editor_init(&e, NULL);
    set_line(&e, 0, "hello"); e.col = 0;
    feed(&e, "A!\x1b");
    ASSERT_STREQ(e.buf.lines[0], "hello!");
    editor_free(&e);
}

TEST(insert_I_at_beginning) {
    Editor e; editor_init(&e, NULL);
    set_line(&e, 0, "hello"); e.col = 3;
    feed(&e, "I>\x1b");
    ASSERT_STREQ(e.buf.lines[0], ">hello");
    editor_free(&e);
}

TEST(insert_o_open_below) {
    Editor e; editor_init(&e, NULL);
    set_line(&e, 0, "hello");
    feed(&e, "oworld\x1b");
    ASSERT(e.buf.num_lines == 2);
    ASSERT_STREQ(e.buf.lines[0], "hello");
    ASSERT_STREQ(e.buf.lines[1], "world");
    editor_free(&e);
}

TEST(insert_O_open_above) {
    Editor e; editor_init(&e, NULL);
    set_line(&e, 0, "hello");
    feed(&e, "Oworld\x1b");
    ASSERT(e.buf.num_lines == 2);
    ASSERT_STREQ(e.buf.lines[0], "world");
    ASSERT_STREQ(e.buf.lines[1], "hello");
    editor_free(&e);
}

TEST(insert_backspace_delete_char) {
    Editor e; editor_init(&e, NULL);
    feed(&e, "iabc\x7f\x1b");
    ASSERT_STREQ(e.buf.lines[0], "ab");
    editor_free(&e);
}

TEST(insert_newline_split) {
    Editor e; editor_init(&e, NULL);
    feed(&e, "ihello\nworld\x1b");
    ASSERT(e.buf.num_lines == 2);
    ASSERT_STREQ(e.buf.lines[0], "hello");
    ASSERT_STREQ(e.buf.lines[1], "world");
    editor_free(&e);
}

TEST(insert_backspace_join_lines) {
    Editor e; editor_init(&e, NULL);
    feed(&e, "ihello\n\x1b");  /* hello on line0, cursor at col0 line1 */
    ASSERT(e.row == 1);
    ASSERT(e.col == 0);
    feed(&e, "i\x7f\x1b");  /* backspace at start of line joins */
    ASSERT(e.buf.num_lines == 1);
    ASSERT_STREQ(e.buf.lines[0], "hello");
    editor_free(&e);
}

TEST(insert_s_substitute) {
    Editor e; editor_init(&e, NULL);
    set_line(&e, 0, "hello"); e.col = 0;
    feed(&e, "sX\x1b");
    ASSERT_STREQ(e.buf.lines[0], "Xello");
    ASSERT(e.mode == MODE_NORMAL);
    editor_free(&e);
}

TEST(insert_S_substitute_line) {
    Editor e; editor_init(&e, NULL);
    set_line(&e, 0, "hello world"); e.col = 5;
    feed(&e, "Snew\x1b");
    ASSERT_STREQ(e.buf.lines[0], "new");
    editor_free(&e);
}

TEST(insert_cc_change_line) {
    Editor e; editor_init(&e, NULL);
    set_line(&e, 0, "hello world"); e.col = 3;
    feed(&e, "ccnew\x1b");
    ASSERT_STREQ(e.buf.lines[0], "new");
    editor_free(&e);
}

TEST(mode_starts_normal) {
    Editor e; editor_init(&e, NULL);
    ASSERT(e.mode == MODE_NORMAL);
    editor_free(&e);
}

TEST(mode_i_to_insert) {
    Editor e; editor_init(&e, NULL);
    feed(&e, "i");
    ASSERT(e.mode == MODE_INSERT);
    editor_free(&e);
}

TEST(mode_colon_to_command) {
    Editor e; editor_init(&e, NULL);
    feed(&e, ":");
    ASSERT(e.mode == MODE_COMMAND);
    editor_free(&e);
}

TEST(mode_cmd_enter_to_normal) {
    Editor e; editor_init(&e, NULL);
    feed(&e, ":\n");
    ASSERT(e.mode == MODE_NORMAL);
    editor_free(&e);
}

TEST(mode_cmd_esc_to_normal) {
    Editor e; editor_init(&e, NULL);
    feed(&e, ":\x1b");
    ASSERT(e.mode == MODE_NORMAL);
    editor_free(&e);
}

int main(void) {
    printf("=== iter3: Insert Mode ===\n");
    RUN(insert_i_basic);
    RUN(insert_multiple_chars);
    RUN(insert_esc_to_normal);
    RUN(insert_a_append);
    RUN(insert_A_append_end);
    RUN(insert_I_at_beginning);
    RUN(insert_o_open_below);
    RUN(insert_O_open_above);
    RUN(insert_backspace_delete_char);
    RUN(insert_newline_split);
    RUN(insert_backspace_join_lines);
    RUN(insert_s_substitute);
    RUN(insert_S_substitute_line);
    RUN(insert_cc_change_line);
    RUN(mode_starts_normal);
    RUN(mode_i_to_insert);
    RUN(mode_colon_to_command);
    RUN(mode_cmd_enter_to_normal);
    RUN(mode_cmd_esc_to_normal);
    printf("\nResults: %d/%d passed, %d failed\n", tests_passed, tests_run, tests_failed);
    return tests_failed > 0 ? 1 : 0;
}
