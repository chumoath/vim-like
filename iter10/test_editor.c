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

static int has_seg(HlLine *hl, int start, int len, HlKind kind) {
    for (int i = 0; i < hl->count; i++) {
        if (hl->segs[i].start == start && hl->segs[i].len == len && hl->segs[i].kind == kind)
            return 1;
    }
    return 0;
}

/* ====== iter10: C Syntax Highlight Plugin ====== */

TEST(c_match_dot_c) {
    ASSERT(c_plugin_match("hello.c", "") == 1);
    ASSERT(c_plugin_match("path/to/file.c", "") == 1);
}

TEST(c_match_dot_h) {
    ASSERT(c_plugin_match("header.h", "") == 1);
}

TEST(c_match_no_match) {
    ASSERT(c_plugin_match("script.py", "") == 0);
    ASSERT(c_plugin_match("readme.txt", "") == 0);
    ASSERT(c_plugin_match("Makefile", "") == 0);
}

TEST(c_register) {
    PluginManager pm; plugin_mgr_init(&pm);
    int idx = c_plugin_register(&pm);
    ASSERT(idx >= 0);
    ASSERT(pm.count == 1);
    ASSERT_STREQ(pm.plugins[0].name, "c_syntax");
    ASSERT_STREQ(pm.plugins[0].filetype, "c");
}

TEST(c_hl_keyword_int) {
    HlLine hl;
    c_plugin_syntax_line("int x;", 0, &hl);
    ASSERT(has_seg(&hl, 0, 3, HL_KEYWORD));
}

TEST(c_hl_keyword_return) {
    HlLine hl;
    c_plugin_syntax_line("return 0;", 0, &hl);
    ASSERT(has_seg(&hl, 0, 6, HL_KEYWORD));
}

TEST(c_hl_keyword_if) {
    HlLine hl;
    c_plugin_syntax_line("if (x) {", 0, &hl);
    ASSERT(has_seg(&hl, 0, 2, HL_KEYWORD));
}

TEST(c_hl_keyword_while) {
    HlLine hl;
    c_plugin_syntax_line("while (1) {", 0, &hl);
    ASSERT(has_seg(&hl, 0, 5, HL_KEYWORD));
}

TEST(c_hl_keyword_for) {
    HlLine hl;
    c_plugin_syntax_line("for (i=0; i<n; i++) {", 0, &hl);
    ASSERT(has_seg(&hl, 0, 3, HL_KEYWORD));
}

TEST(c_hl_type_void) {
    HlLine hl;
    c_plugin_syntax_line("void func() {", 0, &hl);
    ASSERT(has_seg(&hl, 0, 4, HL_TYPE));
}

TEST(c_hl_type_struct) {
    HlLine hl;
    c_plugin_syntax_line("struct Foo {", 0, &hl);
    ASSERT(has_seg(&hl, 0, 6, HL_TYPE));
}

TEST(c_hl_string_double) {
    HlLine hl;
    c_plugin_syntax_line("printf(\"hello\");", 0, &hl);
    ASSERT(has_seg(&hl, 7, 7, HL_STRING));
}

TEST(c_hl_string_single) {
    HlLine hl;
    c_plugin_syntax_line("char c = 'x';", 0, &hl);
    ASSERT(has_seg(&hl, 9, 3, HL_STRING));
}

TEST(c_hl_comment_line) {
    HlLine hl;
    c_plugin_syntax_line("// this is a comment", 0, &hl);
    ASSERT(has_seg(&hl, 0, 20, HL_COMMENT));
}

TEST(c_hl_comment_block_start) {
    HlLine hl;
    c_plugin_syntax_line("/* block comment */", 0, &hl);
    ASSERT(has_seg(&hl, 0, 19, HL_COMMENT));
}

TEST(c_hl_number) {
    HlLine hl;
    c_plugin_syntax_line("int x = 42;", 0, &hl);
    ASSERT(has_seg(&hl, 8, 2, HL_NUMBER));
}

TEST(c_hl_preproc_include) {
    HlLine hl;
    c_plugin_syntax_line("#include <stdio.h>", 0, &hl);
    ASSERT(has_seg(&hl, 0, 18, HL_PREPROC));
}

TEST(c_hl_preproc_define) {
    HlLine hl;
    c_plugin_syntax_line("#define MAX 100", 0, &hl);
    ASSERT(has_seg(&hl, 0, 15, HL_PREPROC));
}

TEST(c_hl_func_call) {
    HlLine hl;
    c_plugin_syntax_line("foo(arg);", 0, &hl);
    ASSERT(has_seg(&hl, 0, 3, HL_FUNC));
}

TEST(c_hl_func_def) {
    HlLine hl;
    c_plugin_syntax_line("int main() {", 0, &hl);
    ASSERT(has_seg(&hl, 4, 4, HL_FUNC));
}

TEST(c_hl_empty_line) {
    HlLine hl;
    c_plugin_syntax_line("", 0, &hl);
    ASSERT(hl.count == 0);
}

TEST(c_hl_plain_text) {
    HlLine hl;
    c_plugin_syntax_line("x = y;", 0, &hl);
    ASSERT(hl.count == 0 || hl.segs[0].kind != HL_KEYWORD);
}

TEST(c_hl_multiple_keywords) {
    HlLine hl;
    c_plugin_syntax_line("if (x) return;", 0, &hl);
    ASSERT(has_seg(&hl, 0, 2, HL_KEYWORD));
    ASSERT(has_seg(&hl, 7, 6, HL_KEYWORD));
}

TEST(c_hl_keyword_in_middle) {
    HlLine hl;
    c_plugin_syntax_line("  int x;", 0, &hl);
    ASSERT(has_seg(&hl, 2, 3, HL_KEYWORD));
}

TEST(c_integrate_detect_and_hl) {
    PluginManager pm; plugin_mgr_init(&pm);
    c_plugin_register(&pm);
    int det = plugin_detect_filetype(&pm, "test.c", "");
    ASSERT(det >= 0);
    HlLine hl;
    plugin_highlight_line(&pm, "int main() {", 0, &hl);
    ASSERT(hl.count > 0);
}

int main(void) {
    printf("=== iter10: C Syntax Highlight Plugin ===\n");
    RUN(c_match_dot_c);
    RUN(c_match_dot_h);
    RUN(c_match_no_match);
    RUN(c_register);
    RUN(c_hl_keyword_int);
    RUN(c_hl_keyword_return);
    RUN(c_hl_keyword_if);
    RUN(c_hl_keyword_while);
    RUN(c_hl_keyword_for);
    RUN(c_hl_type_void);
    RUN(c_hl_type_struct);
    RUN(c_hl_string_double);
    RUN(c_hl_string_single);
    RUN(c_hl_comment_line);
    RUN(c_hl_comment_block_start);
    RUN(c_hl_number);
    RUN(c_hl_preproc_include);
    RUN(c_hl_preproc_define);
    RUN(c_hl_func_call);
    RUN(c_hl_func_def);
    RUN(c_hl_empty_line);
    RUN(c_hl_plain_text);
    RUN(c_hl_multiple_keywords);
    RUN(c_hl_keyword_in_middle);
    RUN(c_integrate_detect_and_hl);
    printf("\nResults: %d/%d passed, %d failed\n", tests_passed, tests_run, tests_failed);
    return tests_failed > 0 ? 1 : 0;
}
