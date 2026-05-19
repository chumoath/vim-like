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

/* ====== iter2: Cursor Movement ====== */

TEST(move_h_left) {
    Editor e; editor_init(&e, NULL);
    set_line(&e, 0, "hello"); e.col = 3;
    feed(&e, "h");
    ASSERT(e.col == 2);
    editor_free(&e);
}

TEST(move_l_right) {
    Editor e; editor_init(&e, NULL);
    set_line(&e, 0, "hello"); e.col = 1;
    feed(&e, "l");
    ASSERT(e.col == 2);
    editor_free(&e);
}

TEST(move_j_down) {
    Editor e; editor_init(&e, NULL);
    const char *l[] = {"aaa", "bbb", "ccc"};
    setup_lines(&e, l, 3);
    feed(&e, "j");
    ASSERT(e.row == 1);
    editor_free(&e);
}

TEST(move_k_up) {
    Editor e; editor_init(&e, NULL);
    const char *l[] = {"aaa", "bbb"};
    setup_lines(&e, l, 2); e.row = 1;
    feed(&e, "k");
    ASSERT(e.row == 0);
    editor_free(&e);
}

TEST(move_h_clamp_zero) {
    Editor e; editor_init(&e, NULL);
    set_line(&e, 0, "hi"); e.col = 0;
    feed(&e, "h");
    ASSERT(e.col == 0);
    editor_free(&e);
}

TEST(move_j_clamp_last_line) {
    Editor e; editor_init(&e, NULL);
    set_line(&e, 0, "hi");
    feed(&e, "j");
    ASSERT(e.row == 0);
    editor_free(&e);
}

TEST(move_w_word_forward) {
    Editor e; editor_init(&e, NULL);
    set_line(&e, 0, "hello world foo"); e.col = 0;
    feed(&e, "w");
    ASSERT(e.col == 6);
    feed(&e, "w");
    ASSERT(e.col == 12);
    editor_free(&e);
}

TEST(move_b_word_backward) {
    Editor e; editor_init(&e, NULL);
    set_line(&e, 0, "hello world foo"); e.col = 12;
    feed(&e, "b");
    ASSERT(e.col == 6);
    feed(&e, "b");
    ASSERT(e.col == 0);
    editor_free(&e);
}

TEST(move_0_line_start) {
    Editor e; editor_init(&e, NULL);
    set_line(&e, 0, "hello"); e.col = 3;
    feed(&e, "0");
    ASSERT(e.col == 0);
    editor_free(&e);
}

TEST(move_dollar_line_end) {
    Editor e; editor_init(&e, NULL);
    set_line(&e, 0, "hello"); e.col = 0;
    feed(&e, "$");
    ASSERT(e.col == 4);
    editor_free(&e);
}

TEST(move_caret_first_nonblank) {
    Editor e; editor_init(&e, NULL);
    set_line(&e, 0, "   hello"); e.col = 5;
    feed(&e, "^");
    ASSERT(e.col == 3);
    editor_free(&e);
}

TEST(move_G_last_line) {
    Editor e; editor_init(&e, NULL);
    const char *l[] = {"a", "b", "c"};
    setup_lines(&e, l, 3);
    feed(&e, "G");
    ASSERT(e.row == 2);
    editor_free(&e);
}

TEST(move_gg_first_line) {
    Editor e; editor_init(&e, NULL);
    const char *l[] = {"a", "b", "c"};
    setup_lines(&e, l, 3); e.row = 2;
    feed(&e, "gg");
    ASSERT(e.row == 0);
    editor_free(&e);
}

TEST(move_f_find_char) {
    Editor e; editor_init(&e, NULL);
    set_line(&e, 0, "hello world"); e.col = 0;
    feed(&e, "fo");
    ASSERT(e.col == 4);
    editor_free(&e);
}

TEST(move_F_find_char_back) {
    Editor e; editor_init(&e, NULL);
    set_line(&e, 0, "hello world"); e.col = 6;
    feed(&e, "Fo");
    ASSERT(e.col == 4);
    editor_free(&e);
}

TEST(repeat_count_3j) {
    Editor e; editor_init(&e, NULL);
    const char *l[] = {"a","b","c","d","e"};
    setup_lines(&e, l, 5); e.col = 0;
    feed(&e, "3j");
    ASSERT(e.row == 3);
    editor_free(&e);
}

TEST(repeat_count_2k) {
    Editor e; editor_init(&e, NULL);
    const char *l[] = {"a","b","c","d","e"};
    setup_lines(&e, l, 5); e.row = 4; e.col = 0;
    feed(&e, "2k");
    ASSERT(e.row == 2);
    editor_free(&e);
}

TEST(clamp_col_normal) {
    Editor e; editor_init(&e, NULL);
    set_line(&e, 0, "hi"); e.mode = MODE_NORMAL; e.col = 10;
    clamp_cursor(&e);
    ASSERT(e.col == 1);
    editor_free(&e);
}

TEST(clamp_col_insert) {
    Editor e; editor_init(&e, NULL);
    set_line(&e, 0, "hi"); e.mode = MODE_INSERT; e.col = 10;
    clamp_cursor(&e);
    ASSERT(e.col == 2);
    editor_free(&e);
}

TEST(clamp_row_bounds) {
    Editor e; editor_init(&e, NULL);
    const char *l[] = {"a","b"};
    setup_lines(&e, l, 2); e.row = 99;
    clamp_cursor(&e);
    ASSERT(e.row == 1);
    editor_free(&e);
}

TEST(scroll_adjust_down) {
    Editor e; editor_init(&e, NULL);
    const char *l[] = {"a","b","c","d","e","f","g","h","i","j"};
    setup_lines(&e, l, 10); e.screen_rows = 5; e.scroll_row = 0; e.row = 8;
    adjust_scroll(&e);
    ASSERT(e.scroll_row > 0);
    editor_free(&e);
}

TEST(scroll_adjust_up) {
    Editor e; editor_init(&e, NULL);
    const char *l[] = {"a","b","c","d","e","f","g","h","i","j"};
    setup_lines(&e, l, 10); e.screen_rows = 5; e.scroll_row = 5; e.row = 2;
    adjust_scroll(&e);
    ASSERT(e.scroll_row <= 2);
    editor_free(&e);
}

int main(void) {
    printf("=== iter2: Cursor Movement ===\n");
    RUN(move_h_left);
    RUN(move_l_right);
    RUN(move_j_down);
    RUN(move_k_up);
    RUN(move_h_clamp_zero);
    RUN(move_j_clamp_last_line);
    RUN(move_w_word_forward);
    RUN(move_b_word_backward);
    RUN(move_0_line_start);
    RUN(move_dollar_line_end);
    RUN(move_caret_first_nonblank);
    RUN(move_G_last_line);
    RUN(move_gg_first_line);
    RUN(move_f_find_char);
    RUN(move_F_find_char_back);
    RUN(repeat_count_3j);
    RUN(repeat_count_2k);
    RUN(clamp_col_normal);
    RUN(clamp_col_insert);
    RUN(clamp_row_bounds);
    RUN(scroll_adjust_down);
    RUN(scroll_adjust_up);
    printf("\nResults: %d/%d passed, %d failed\n", tests_passed, tests_run, tests_failed);
    return tests_failed > 0 ? 1 : 0;
}
