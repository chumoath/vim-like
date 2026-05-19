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

/* ====== Buffer Operations (iter1) ====== */
TEST(buf_init_empty) {
    Editor e; editor_init(&e, NULL);
    ASSERT(e.buf.num_lines == 1); ASSERT_STREQ(e.buf.lines[0], "");
    editor_free(&e);
}
TEST(buf_init_filename) {
    Editor e; editor_init(&e, "test.txt"); ASSERT_STREQ(e.filename, "test.txt"); editor_free(&e);
}
TEST(buf_insert_line_below) {
    Editor e; editor_init(&e, NULL); set_line(&e, 0, "hello"); feed(&e, "o");
    ASSERT(e.buf.num_lines == 2); ASSERT_STREQ(e.buf.lines[0], "hello"); editor_free(&e);
}
TEST(buf_insert_line_above) {
    Editor e; editor_init(&e, NULL); set_line(&e, 0, "hello"); feed(&e, "O");
    ASSERT(e.buf.num_lines == 2); ASSERT_STREQ(e.buf.lines[1], "hello"); editor_free(&e);
}
TEST(buf_delete_line_middle) {
    Editor e; editor_init(&e, NULL); const char *l[] = {"aaa","bbb","ccc"}; setup_lines(&e, l, 3); e.row = 1; feed(&e, "dd");
    ASSERT(e.buf.num_lines == 2); ASSERT_STREQ(e.buf.lines[0], "aaa"); editor_free(&e);
}
TEST(buf_delete_only_line) {
    Editor e; editor_init(&e, NULL); set_line(&e, 0, "only"); feed(&e, "dd");
    ASSERT(e.buf.num_lines == 1); ASSERT_STREQ(e.buf.lines[0], ""); editor_free(&e);
}
TEST(buf_delete_first_line) {
    Editor e; editor_init(&e, NULL); const char *l[] = {"aaa","bbb"}; setup_lines(&e, l, 2); feed(&e, "dd");
    ASSERT(e.buf.num_lines == 1); ASSERT_STREQ(e.buf.lines[0], "bbb"); editor_free(&e);
}
TEST(buf_delete_last_line) {
    Editor e; editor_init(&e, NULL); const char *l[] = {"aaa","bbb"}; setup_lines(&e, l, 2); e.row = 1; feed(&e, "dd");
    ASSERT(e.buf.num_lines == 1); ASSERT_STREQ(e.buf.lines[0], "aaa"); editor_free(&e);
}
TEST(buf_line_len_basic) {
    Editor e; editor_init(&e, NULL); set_line(&e, 0, "hello"); ASSERT(buf_line_len(&e.buf, 0) == 5); editor_free(&e);
}
TEST(buf_line_len_empty) {
    Editor e; editor_init(&e, NULL); ASSERT(buf_line_len(&e.buf, 0) == 0); editor_free(&e);
}
TEST(buf_line_len_invalid) {
    Editor e; editor_init(&e, NULL); ASSERT(buf_line_len(&e.buf, -1) == 0); ASSERT(buf_line_len(&e.buf, 99) == 0); editor_free(&e);
}

/* ====== Cursor Movement (iter2) ====== */
TEST(move_h_left) { Editor e; editor_init(&e, NULL); set_line(&e, 0, "hello"); e.col = 3; feed(&e, "h"); ASSERT(e.col == 2); editor_free(&e); }
TEST(move_l_right) { Editor e; editor_init(&e, NULL); set_line(&e, 0, "hello"); e.col = 1; feed(&e, "l"); ASSERT(e.col == 2); editor_free(&e); }
TEST(move_j_down) { Editor e; editor_init(&e, NULL); const char *l[] = {"a","b","c"}; setup_lines(&e, l, 3); feed(&e, "j"); ASSERT(e.row == 1); editor_free(&e); }
TEST(move_k_up) { Editor e; editor_init(&e, NULL); const char *l[] = {"a","b"}; setup_lines(&e, l, 2); e.row = 1; feed(&e, "k"); ASSERT(e.row == 0); editor_free(&e); }
TEST(move_h_clamp) { Editor e; editor_init(&e, NULL); set_line(&e, 0, "hi"); e.col = 0; feed(&e, "h"); ASSERT(e.col == 0); editor_free(&e); }
TEST(move_j_clamp) { Editor e; editor_init(&e, NULL); set_line(&e, 0, "hi"); feed(&e, "j"); ASSERT(e.row == 0); editor_free(&e); }
TEST(move_w) { Editor e; editor_init(&e, NULL); set_line(&e, 0, "hello world foo"); e.col = 0; feed(&e, "w"); ASSERT(e.col == 6); editor_free(&e); }
TEST(move_b) { Editor e; editor_init(&e, NULL); set_line(&e, 0, "hello world foo"); e.col = 12; feed(&e, "b"); ASSERT(e.col == 6); editor_free(&e); }
TEST(move_0) { Editor e; editor_init(&e, NULL); set_line(&e, 0, "hello"); e.col = 3; feed(&e, "0"); ASSERT(e.col == 0); editor_free(&e); }
TEST(move_dollar) { Editor e; editor_init(&e, NULL); set_line(&e, 0, "hello"); e.col = 0; feed(&e, "$"); ASSERT(e.col == 4); editor_free(&e); }
TEST(move_caret) { Editor e; editor_init(&e, NULL); set_line(&e, 0, "   hello"); e.col = 5; feed(&e, "^"); ASSERT(e.col == 3); editor_free(&e); }
TEST(move_G) { Editor e; editor_init(&e, NULL); const char *l[] = {"a","b","c"}; setup_lines(&e, l, 3); feed(&e, "G"); ASSERT(e.row == 2); editor_free(&e); }
TEST(move_gg) { Editor e; editor_init(&e, NULL); const char *l[] = {"a","b","c"}; setup_lines(&e, l, 3); e.row = 2; feed(&e, "gg"); ASSERT(e.row == 0); editor_free(&e); }
TEST(move_f) { Editor e; editor_init(&e, NULL); set_line(&e, 0, "hello world"); e.col = 0; feed(&e, "fo"); ASSERT(e.col == 4); editor_free(&e); }
TEST(move_F) { Editor e; editor_init(&e, NULL); set_line(&e, 0, "hello world"); e.col = 6; feed(&e, "Fo"); ASSERT(e.col == 4); editor_free(&e); }
TEST(repeat_3j) { Editor e; editor_init(&e, NULL); const char *l[] = {"a","b","c","d","e"}; setup_lines(&e, l, 5); feed(&e, "3j"); ASSERT(e.row == 3); editor_free(&e); }
TEST(clamp_col_normal) { Editor e; editor_init(&e, NULL); set_line(&e, 0, "hi"); e.mode = MODE_NORMAL; e.col = 10; clamp_cursor(&e); ASSERT(e.col == 1); editor_free(&e); }
TEST(clamp_col_insert) { Editor e; editor_init(&e, NULL); set_line(&e, 0, "hi"); e.mode = MODE_INSERT; e.col = 10; clamp_cursor(&e); ASSERT(e.col == 2); editor_free(&e); }
TEST(scroll_down) { Editor e; editor_init(&e, NULL); const char *l[] = {"a","b","c","d","e","f","g","h","i","j"}; setup_lines(&e, l, 10); e.screen_rows = 5; e.scroll_row = 0; e.row = 8; adjust_scroll(&e); ASSERT(e.scroll_row > 0); editor_free(&e); }
TEST(scroll_up) { Editor e; editor_init(&e, NULL); const char *l[] = {"a","b","c","d","e","f","g","h","i","j"}; setup_lines(&e, l, 10); e.screen_rows = 5; e.scroll_row = 5; e.row = 2; adjust_scroll(&e); ASSERT(e.scroll_row <= 2); editor_free(&e); }

/* ====== Insert Mode (iter3) ====== */
TEST(insert_i) { Editor e; editor_init(&e, NULL); feed(&e, "iH\x1b"); ASSERT_STREQ(e.buf.lines[0], "H"); ASSERT(e.mode == MODE_NORMAL); editor_free(&e); }
TEST(insert_multi) { Editor e; editor_init(&e, NULL); feed(&e, "ihello\x1b"); ASSERT_STREQ(e.buf.lines[0], "hello"); editor_free(&e); }
TEST(insert_esc) { Editor e; editor_init(&e, NULL); feed(&e, "i\x1b"); ASSERT(e.mode == MODE_NORMAL); editor_free(&e); }
TEST(insert_a) { Editor e; editor_init(&e, NULL); set_line(&e, 0, "ab"); e.col = 0; feed(&e, "aX\x1b"); ASSERT_STREQ(e.buf.lines[0], "aXb"); editor_free(&e); }
TEST(insert_A) { Editor e; editor_init(&e, NULL); set_line(&e, 0, "hello"); feed(&e, "A!\x1b"); ASSERT_STREQ(e.buf.lines[0], "hello!"); editor_free(&e); }
TEST(insert_I) { Editor e; editor_init(&e, NULL); set_line(&e, 0, "hello"); e.col = 3; feed(&e, "I>\x1b"); ASSERT_STREQ(e.buf.lines[0], ">hello"); editor_free(&e); }
TEST(insert_o) { Editor e; editor_init(&e, NULL); set_line(&e, 0, "hello"); feed(&e, "oworld\x1b"); ASSERT(e.buf.num_lines == 2); ASSERT_STREQ(e.buf.lines[1], "world"); editor_free(&e); }
TEST(insert_O) { Editor e; editor_init(&e, NULL); set_line(&e, 0, "hello"); feed(&e, "Oworld\x1b"); ASSERT(e.buf.num_lines == 2); ASSERT_STREQ(e.buf.lines[0], "world"); editor_free(&e); }
TEST(insert_bs) { Editor e; editor_init(&e, NULL); feed(&e, "iabc\x7f\x1b"); ASSERT_STREQ(e.buf.lines[0], "ab"); editor_free(&e); }
TEST(insert_nl) { Editor e; editor_init(&e, NULL); feed(&e, "ihello\nworld\x1b"); ASSERT(e.buf.num_lines == 2); ASSERT_STREQ(e.buf.lines[0], "hello"); editor_free(&e); }
TEST(insert_bs_join) { Editor e; editor_init(&e, NULL); feed(&e, "ihello\n\x1b"); feed(&e, "i\x7f\x1b"); ASSERT(e.buf.num_lines == 1); ASSERT_STREQ(e.buf.lines[0], "hello"); editor_free(&e); }
TEST(insert_s) { Editor e; editor_init(&e, NULL); set_line(&e, 0, "hello"); feed(&e, "sX\x1b"); ASSERT_STREQ(e.buf.lines[0], "Xello"); editor_free(&e); }
TEST(insert_S) { Editor e; editor_init(&e, NULL); set_line(&e, 0, "hello world"); feed(&e, "Snew\x1b"); ASSERT_STREQ(e.buf.lines[0], "new"); editor_free(&e); }
TEST(insert_cc) { Editor e; editor_init(&e, NULL); set_line(&e, 0, "hello world"); feed(&e, "ccnew\x1b"); ASSERT_STREQ(e.buf.lines[0], "new"); editor_free(&e); }
TEST(mode_normal) { Editor e; editor_init(&e, NULL); ASSERT(e.mode == MODE_NORMAL); editor_free(&e); }
TEST(mode_cmd) { Editor e; editor_init(&e, NULL); feed(&e, ":"); ASSERT(e.mode == MODE_COMMAND); editor_free(&e); }

/* ====== Delete/Yank/Paste (iter4) ====== */
TEST(del_x) { Editor e; editor_init(&e, NULL); set_line(&e, 0, "hello"); feed(&e, "x"); ASSERT_STREQ(e.buf.lines[0], "ello"); editor_free(&e); }
TEST(del_3x) { Editor e; editor_init(&e, NULL); set_line(&e, 0, "hello"); feed(&e, "3x"); ASSERT_STREQ(e.buf.lines[0], "lo"); editor_free(&e); }
TEST(del_dd) { Editor e; editor_init(&e, NULL); const char *l[] = {"aaa","bbb","ccc"}; setup_lines(&e, l, 3); e.row = 1; feed(&e, "dd"); ASSERT(e.buf.num_lines == 2); editor_free(&e); }
TEST(del_2dd) { Editor e; editor_init(&e, NULL); const char *l[] = {"a","b","c","d","e"}; setup_lines(&e, l, 5); e.row = 1; feed(&e, "2dd"); ASSERT(e.buf.num_lines == 3); ASSERT_STREQ(e.buf.lines[1], "d"); editor_free(&e); }
TEST(del_dw) { Editor e; editor_init(&e, NULL); set_line(&e, 0, "hello world"); feed(&e, "dw"); ASSERT_STREQ(e.buf.lines[0], "world"); editor_free(&e); }
TEST(del_X) { Editor e; editor_init(&e, NULL); set_line(&e, 0, "hello"); e.col = 3; feed(&e, "X"); ASSERT_STREQ(e.buf.lines[0], "helo"); editor_free(&e); }
TEST(yank_p) { Editor e; editor_init(&e, NULL); const char *l[] = {"aaa","bbb","ccc"}; setup_lines(&e, l, 3); feed(&e, "yyp"); ASSERT(e.buf.num_lines == 4); ASSERT_STREQ(e.buf.lines[1], "aaa"); editor_free(&e); }
TEST(yank_P) { Editor e; editor_init(&e, NULL); const char *l[] = {"aaa","bbb"}; setup_lines(&e, l, 2); e.row = 1; feed(&e, "yyP"); ASSERT(e.buf.num_lines == 3); editor_free(&e); }
TEST(yank_2yy) { Editor e; editor_init(&e, NULL); const char *l[] = {"aaa","bbb","ccc"}; setup_lines(&e, l, 3); feed(&e, "2yy"); ASSERT(strncmp(e.clipboard, "aaa\nbbb", 7) == 0); editor_free(&e); }
TEST(repl_r) { Editor e; editor_init(&e, NULL); set_line(&e, 0, "hello"); e.col = 1; feed(&e, "rX"); ASSERT_STREQ(e.buf.lines[0], "hXllo"); editor_free(&e); }
TEST(join_J) { Editor e; editor_init(&e, NULL); const char *l[] = {"hello","world"}; setup_lines(&e, l, 2); feed(&e, "J"); ASSERT(e.buf.num_lines == 1); ASSERT_STREQ(e.buf.lines[0], "helloworld"); editor_free(&e); }
TEST(tilde_up) { Editor e; editor_init(&e, NULL); set_line(&e, 0, "Hello"); feed(&e, "~"); ASSERT_STREQ(e.buf.lines[0], "hello"); editor_free(&e); }
TEST(tilde_lo) { Editor e; editor_init(&e, NULL); set_line(&e, 0, "hello"); feed(&e, "~"); ASSERT_STREQ(e.buf.lines[0], "Hello"); editor_free(&e); }

/* ====== Search & Command (iter5) ====== */
TEST(search_fwd) { Editor e; editor_init(&e, NULL); const char *l[] = {"aaa","bbb","ccc","bbb"}; setup_lines(&e, l, 4); feed(&e, "/bbb\n"); ASSERT(e.row == 1); editor_free(&e); }
TEST(search_n) { Editor e; editor_init(&e, NULL); const char *l[] = {"aaa","bbb","ccc","bbb"}; setup_lines(&e, l, 4); feed(&e, "/bbb\n"); feed(&e, "n"); ASSERT(e.row == 3); editor_free(&e); }
TEST(search_nf) { Editor e; editor_init(&e, NULL); const char *l[] = {"aaa","bbb"}; setup_lines(&e, l, 2); feed(&e, "/zzz\n"); ASSERT(strstr(e.msg, "Pattern not found") != NULL); editor_free(&e); }
TEST(cmd_q) { Editor e; editor_init(&e, NULL); feed(&e, ":q\n"); ASSERT(e.quit == 1); editor_free(&e); }
TEST(cmd_q_mod) { Editor e; editor_init(&e, NULL); feed(&e, "ihello\x1b:q\n"); ASSERT(e.quit == 0); ASSERT(strstr(e.msg, "E37") != NULL); editor_free(&e); }
TEST(cmd_qf) { Editor e; editor_init(&e, NULL); feed(&e, "ihello\x1b:q!\n"); ASSERT(e.quit == 1); editor_free(&e); }
TEST(cmd_sub) { Editor e; editor_init(&e, NULL); set_line(&e, 0, "hello world"); feed(&e, ":%s/world/there/\n"); ASSERT_STREQ(e.buf.lines[0], "hello there"); editor_free(&e); }
TEST(cmd_subg) { Editor e; editor_init(&e, NULL); set_line(&e, 0, "aaa bbb aaa"); feed(&e, ":%s/aaa/xxx/g\n"); ASSERT_STREQ(e.buf.lines[0], "xxx bbb xxx"); editor_free(&e); }
TEST(cmd_unk) { Editor e; editor_init(&e, NULL); feed(&e, ":xyz\n"); ASSERT(strstr(e.msg, "E492") != NULL); editor_free(&e); }
TEST(cmd_w_noname) { Editor e; editor_init(&e, NULL); feed(&e, ":w\n"); ASSERT(strstr(e.msg, "E32") != NULL); editor_free(&e); }

/* ====== Undo (iter6) ====== */
TEST(undo_ins) { Editor e; editor_init(&e, NULL); feed(&e, "ihello\x1b"); feed(&e, "u"); ASSERT_STREQ(e.buf.lines[0], ""); editor_free(&e); }
TEST(undo_dd) { Editor e; editor_init(&e, NULL); const char *l[] = {"aaa","bbb","ccc"}; setup_lines(&e, l, 3); e.row = 1; feed(&e, "dd"); feed(&e, "u"); ASSERT(e.buf.num_lines == 3); editor_free(&e); }
TEST(undo_x) { Editor e; editor_init(&e, NULL); set_line(&e, 0, "hello"); feed(&e, "x"); feed(&e, "u"); ASSERT_STREQ(e.buf.lines[0], "hello"); editor_free(&e); }
TEST(undo_p) { Editor e; editor_init(&e, NULL); const char *l[] = {"aaa","bbb"}; setup_lines(&e, l, 2); feed(&e, "yyp"); feed(&e, "u"); ASSERT(e.buf.num_lines == 2); editor_free(&e); }
TEST(undo_r) { Editor e; editor_init(&e, NULL); set_line(&e, 0, "hello"); feed(&e, "rX"); feed(&e, "u"); ASSERT_STREQ(e.buf.lines[0], "hello"); editor_free(&e); }
TEST(undo_J) { Editor e; editor_init(&e, NULL); const char *l[] = {"hello","world"}; setup_lines(&e, l, 2); feed(&e, "J"); feed(&e, "u"); ASSERT(e.buf.num_lines == 2); editor_free(&e); }
TEST(undo_tilde) { Editor e; editor_init(&e, NULL); set_line(&e, 0, "hello"); feed(&e, "~"); feed(&e, "u"); ASSERT_STREQ(e.buf.lines[0], "hello"); editor_free(&e); }
TEST(undo_empty) { Editor e; editor_init(&e, NULL); feed(&e, "u"); ASSERT(strstr(e.msg, "Already at oldest change") != NULL); editor_free(&e); }
TEST(undo_multi) { Editor e; editor_init(&e, NULL); feed(&e, "ia\x1b"); feed(&e, "aB\x1b"); feed(&e, "u"); ASSERT_STREQ(e.buf.lines[0], "a"); feed(&e, "u"); ASSERT_STREQ(e.buf.lines[0], ""); editor_free(&e); }
TEST(undo_atomic) { Editor e; editor_init(&e, NULL); feed(&e, "iabc\x1b"); feed(&e, "u"); ASSERT_STREQ(e.buf.lines[0], ""); editor_free(&e); }
TEST(undo_o) { Editor e; editor_init(&e, NULL); set_line(&e, 0, "hello"); feed(&e, "oworld\x1b"); feed(&e, "u"); ASSERT(e.buf.num_lines == 1); editor_free(&e); }
TEST(undo_sub) { Editor e; editor_init(&e, NULL); set_line(&e, 0, "hello world"); feed(&e, ":%s/world/there/\n"); feed(&e, "u"); ASSERT_STREQ(e.buf.lines[0], "hello world"); editor_free(&e); }
TEST(undo_dw) { Editor e; editor_init(&e, NULL); set_line(&e, 0, "hello world"); feed(&e, "dw"); feed(&e, "u"); ASSERT_STREQ(e.buf.lines[0], "hello world"); editor_free(&e); }
TEST(undo_S) { Editor e; editor_init(&e, NULL); set_line(&e, 0, "hello world"); feed(&e, "Snew\x1b"); feed(&e, "u"); ASSERT_STREQ(e.buf.lines[0], "hello world"); editor_free(&e); }
TEST(undo_cc) { Editor e; editor_init(&e, NULL); set_line(&e, 0, "hello world"); feed(&e, "ccnew\x1b"); feed(&e, "u"); ASSERT_STREQ(e.buf.lines[0], "hello world"); editor_free(&e); }

/* ====== File I/O (iter7) ====== */
TEST(file_save_load) {
    const char *tmp = "/tmp/opencode_final_io.txt";
    Editor e; editor_init(&e, tmp); set_line(&e, 0, "test content");
    ASSERT(editor_save(&e) == 1); ASSERT(e.modified == 0);
    Editor e2; editor_init(&e2, tmp); editor_load(&e2);
    ASSERT_STREQ(e2.buf.lines[0], "test content");
    editor_free(&e); editor_free(&e2); remove(tmp);
}
TEST(file_save_ml) {
    const char *tmp = "/tmp/opencode_final_ml.txt";
    Editor e; editor_init(&e, tmp); const char *l[] = {"a","b","c"}; setup_lines(&e, l, 3); editor_save(&e);
    Editor e2; editor_init(&e2, tmp); editor_load(&e2); ASSERT(e2.buf.num_lines == 3);
    editor_free(&e); editor_free(&e2); remove(tmp);
}
TEST(file_no_name) { Editor e; editor_init(&e, NULL); ASSERT(editor_save(&e) == 0); ASSERT(strstr(e.msg, "E32") != NULL); editor_free(&e); }
TEST(file_save_as) {
    const char *tmp = "/tmp/opencode_final_sa.txt";
    Editor e; editor_init(&e, NULL); set_line(&e, 0, "content");
    ASSERT(editor_save_as(&e, tmp) == 1); ASSERT_STREQ(e.filename, tmp);
    editor_free(&e); remove(tmp);
}
TEST(file_nonexist) { Editor e; editor_init(&e, "/tmp/opencode_final_nx_999.txt"); editor_load(&e); ASSERT(e.buf.num_lines == 1); editor_free(&e); }
TEST(file_mod_clear) {
    const char *tmp = "/tmp/opencode_final_mod.txt";
    Editor e; editor_init(&e, tmp); feed(&e, "ihello\x1b"); ASSERT(e.modified == 1); editor_save(&e); ASSERT(e.modified == 0);
    editor_free(&e); remove(tmp);
}
TEST(file_empty) {
    const char *tmp = "/tmp/opencode_final_emp.txt";
    FILE *f = fopen(tmp, "w"); fclose(f);
    Editor e; editor_init(&e, tmp); editor_load(&e); ASSERT(e.buf.num_lines == 1);
    editor_free(&e); remove(tmp);
}

int main(void) {
    printf("=== Full Integration Test Suite ===\n\n");

    printf("--- Buffer Operations (iter1) ---\n");
    RUN(buf_init_empty); RUN(buf_init_filename); RUN(buf_insert_line_below); RUN(buf_insert_line_above);
    RUN(buf_delete_line_middle); RUN(buf_delete_only_line); RUN(buf_delete_first_line); RUN(buf_delete_last_line);
    RUN(buf_line_len_basic); RUN(buf_line_len_empty); RUN(buf_line_len_invalid);

    printf("--- Cursor Movement (iter2) ---\n");
    RUN(move_h_left); RUN(move_l_right); RUN(move_j_down); RUN(move_k_up);
    RUN(move_h_clamp); RUN(move_j_clamp); RUN(move_w); RUN(move_b);
    RUN(move_0); RUN(move_dollar); RUN(move_caret); RUN(move_G); RUN(move_gg);
    RUN(move_f); RUN(move_F); RUN(repeat_3j); RUN(clamp_col_normal); RUN(clamp_col_insert);
    RUN(scroll_down); RUN(scroll_up);

    printf("--- Insert Mode (iter3) ---\n");
    RUN(insert_i); RUN(insert_multi); RUN(insert_esc); RUN(insert_a); RUN(insert_A); RUN(insert_I);
    RUN(insert_o); RUN(insert_O); RUN(insert_bs); RUN(insert_nl); RUN(insert_bs_join);
    RUN(insert_s); RUN(insert_S); RUN(insert_cc); RUN(mode_normal); RUN(mode_cmd);

    printf("--- Delete/Yank/Paste (iter4) ---\n");
    RUN(del_x); RUN(del_3x); RUN(del_dd); RUN(del_2dd); RUN(del_dw); RUN(del_X);
    RUN(yank_p); RUN(yank_P); RUN(yank_2yy); RUN(repl_r); RUN(join_J); RUN(tilde_up); RUN(tilde_lo);

    printf("--- Search & Command (iter5) ---\n");
    RUN(search_fwd); RUN(search_n); RUN(search_nf); RUN(cmd_q); RUN(cmd_q_mod); RUN(cmd_qf);
    RUN(cmd_sub); RUN(cmd_subg); RUN(cmd_unk); RUN(cmd_w_noname);

    printf("--- Undo (iter6) ---\n");
    RUN(undo_ins); RUN(undo_dd); RUN(undo_x); RUN(undo_p); RUN(undo_r); RUN(undo_J);
    RUN(undo_tilde); RUN(undo_empty); RUN(undo_multi); RUN(undo_atomic); RUN(undo_o);
    RUN(undo_sub); RUN(undo_dw); RUN(undo_S); RUN(undo_cc);

    printf("--- File I/O (iter7) ---\n");
    RUN(file_save_load); RUN(file_save_ml); RUN(file_no_name); RUN(file_save_as);
    RUN(file_nonexist); RUN(file_mod_clear); RUN(file_empty);

    printf("\n=== Results: %d/%d passed, %d failed ===\n", tests_passed, tests_run, tests_failed);
    return tests_failed > 0 ? 1 : 0;
}
