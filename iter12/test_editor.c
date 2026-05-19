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
static int has_seg(HlLine *hl, int start, int len, HlKind kind) {
    for (int i = 0; i < hl->count; i++)
        if (hl->segs[i].start == start && hl->segs[i].len == len && hl->segs[i].kind == kind) return 1;
    return 0;
}

/* ====== Editor Core (smoke tests) ====== */
TEST(core_init_free) { Editor e; editor_init(&e, "test.c"); ASSERT(e.buf.num_lines == 1); editor_free(&e); }
TEST(core_insert_delete) { Editor e; editor_init(&e, NULL); feed(&e, "ihello\x1b"); ASSERT(strcmp(e.buf.lines[0],"hello")==0); feed(&e, "u"); ASSERT(strcmp(e.buf.lines[0],"")==0); editor_free(&e); }
TEST(core_movement) { Editor e; editor_init(&e, NULL); set_line(&e,0,"hello world"); feed(&e, "w"); ASSERT(e.col == 6); editor_free(&e); }
TEST(core_dd_yy_p) { Editor e; editor_init(&e, NULL); const char *l[] = {"a","b","c"}; setup_lines(&e,l,3); feed(&e, "yyp"); ASSERT(e.buf.num_lines == 4); editor_free(&e); }
TEST(core_cmd_q) { Editor e; editor_init(&e, NULL); feed(&e, ":q\n"); ASSERT(e.quit == 1); editor_free(&e); }

/* ====== Plugin Manager ====== */
TEST(pm_init) { PluginManager pm; plugin_mgr_init(&pm); ASSERT(pm.count == 0); ASSERT(pm.active_plugin == -1); }
TEST(pm_register) {
    PluginManager pm; plugin_mgr_init(&pm);
    ASSERT(plugin_register(&pm, "test", "test_ft", NULL, NULL) == 0);
    ASSERT(pm.count == 1);
}
TEST(pm_detect) {
    PluginManager pm; plugin_mgr_init(&pm);
    c_plugin_register(&pm);
    ASSERT(plugin_detect_filetype(&pm, "main.c", "") == 0);
    ASSERT_STREQ(pm.filetype, "c");
}
TEST(pm_set_filetype) {
    PluginManager pm; plugin_mgr_init(&pm);
    c_plugin_register(&pm);
    plugin_set_filetype(&pm, "c");
    ASSERT_STREQ(pm.filetype, "c");
    ASSERT(pm.active_plugin == 0);
}
TEST(pm_enable_disable) {
    PluginManager pm; plugin_mgr_init(&pm);
    c_plugin_register(&pm);
    plugin_disable(&pm, "c_syntax");
    ASSERT(pm.plugins[0].enabled == 0);
    plugin_enable(&pm, "c_syntax");
    ASSERT(pm.plugins[0].enabled == 1);
}
TEST(pm_find) {
    PluginManager pm; plugin_mgr_init(&pm);
    c_plugin_register(&pm);
    ASSERT(plugin_find(&pm, "c_syntax") != NULL);
    ASSERT(plugin_find(&pm, "nonexist") == NULL);
}

/* ====== C Syntax Highlight ====== */
TEST(c_match) { ASSERT(c_plugin_match("foo.c","")==1); ASSERT(c_plugin_match("bar.h","")==1); ASSERT(c_plugin_match("x.py","")==0); }
TEST(c_register) { PluginManager pm; plugin_mgr_init(&pm); ASSERT(c_plugin_register(&pm) >= 0); ASSERT_STREQ(pm.plugins[0].filetype,"c"); }
TEST(c_hl_type) { HlLine hl; c_plugin_syntax_line("int x;",0,&hl); ASSERT(has_seg(&hl,0,3,HL_TYPE)); }
TEST(c_hl_keyword) { HlLine hl; c_plugin_syntax_line("return 0;",0,&hl); ASSERT(has_seg(&hl,0,6,HL_KEYWORD)); }
TEST(c_hl_string) { HlLine hl; c_plugin_syntax_line("printf(\"hi\");",0,&hl); ASSERT(has_seg(&hl,7,4,HL_STRING)); }
TEST(c_hl_comment) { HlLine hl; c_plugin_syntax_line("// comment",0,&hl); ASSERT(has_seg(&hl,0,10,HL_COMMENT)); }
TEST(c_hl_number) { HlLine hl; c_plugin_syntax_line("x = 42;",0,&hl); ASSERT(has_seg(&hl,4,2,HL_NUMBER)); }
TEST(c_hl_preproc) { HlLine hl; c_plugin_syntax_line("#include <stdio.h>",0,&hl); ASSERT(has_seg(&hl,0,18,HL_PREPROC)); }
TEST(c_hl_func) { HlLine hl; c_plugin_syntax_line("foo(arg);",0,&hl); ASSERT(has_seg(&hl,0,3,HL_FUNC)); }
TEST(c_hl_empty) { HlLine hl; c_plugin_syntax_line("",0,&hl); ASSERT(hl.count == 0); }
TEST(c_hl_multi_kw) { HlLine hl; c_plugin_syntax_line("if (x) return;",0,&hl); ASSERT(has_seg(&hl,0,2,HL_KEYWORD)); ASSERT(has_seg(&hl,7,6,HL_KEYWORD)); }
TEST(c_hl_block_comment) { HlLine hl; c_plugin_syntax_line("/* block */",0,&hl); ASSERT(has_seg(&hl,0,11,HL_COMMENT)); }
TEST(c_hl_char_literal) { HlLine hl; c_plugin_syntax_line("char c = 'x';",0,&hl); ASSERT(has_seg(&hl,9,3,HL_STRING)); }

/* ====== Integration: Editor + Plugin ====== */
TEST(integ_editor_has_plugins) {
    Editor e; editor_init(&e, NULL);
    ASSERT(e.plugins.count >= 1);
    editor_free(&e);
}
TEST(integ_load_c_file_detect) {
    const char *tmp = "/tmp/opencode_integ_c.c";
    FILE *f = fopen(tmp, "w"); fprintf(f, "int main() {}\n"); fclose(f);
    Editor e; editor_init(&e, tmp); editor_load(&e);
    ASSERT_STREQ(e.plugins.filetype, "c");
    ASSERT(e.plugins.active_plugin >= 0);
    editor_free(&e); remove(tmp);
}
TEST(integ_hl_after_load) {
    const char *tmp = "/tmp/opencode_integ_hl.c";
    FILE *f = fopen(tmp, "w"); fprintf(f, "int main() {}\n"); fclose(f);
    Editor e; editor_init(&e, tmp); editor_load(&e);
    HlLine hl;
    plugin_highlight_line(&e.plugins, "int main() {}", 0, &hl);
    ASSERT(hl.count > 0);
    editor_free(&e); remove(tmp);
}
TEST(integ_set_filetype_cmd) {
    Editor e; editor_init(&e, NULL);
    feed(&e, ":set filetype=c\n");
    ASSERT_STREQ(e.plugins.filetype, "c");
    editor_free(&e);
}
TEST(integ_set_syntax_cmd) {
    Editor e; editor_init(&e, NULL);
    feed(&e, ":set syntax=c\n");
    ASSERT_STREQ(e.plugins.syntax, "c");
    editor_free(&e);
}
TEST(integ_non_c_file_no_ft) {
    const char *tmp = "/tmp/opencode_integ_txt.txt";
    FILE *f = fopen(tmp, "w"); fprintf(f, "hello\n"); fclose(f);
    Editor e; editor_init(&e, tmp); editor_load(&e);
    ASSERT(e.plugins.filetype[0] == '\0');
    editor_free(&e); remove(tmp);
}
TEST(integ_hl_full_c_line) {
    Editor e; editor_init(&e, "test.c");
    plugin_detect_filetype(&e.plugins, "test.c", "");
    HlLine hl;
    plugin_highlight_line(&e.plugins, "int main() { return 0; }", 0, &hl);
    ASSERT(hl.count > 0);
    int has_type = 0, has_func = 0, has_kw = 0;
    for (int i = 0; i < hl.count; i++) {
        if (hl.segs[i].kind == HL_TYPE) has_type = 1;
        if (hl.segs[i].kind == HL_FUNC) has_func = 1;
        if (hl.segs[i].kind == HL_KEYWORD) has_kw = 1;
    }
    ASSERT(has_type);
    ASSERT(has_func);
    ASSERT(has_kw);
    editor_free(&e);
}

int main(void) {
    printf("=== iter12: Full Integration with Plugins ===\n\n");

    printf("--- Editor Core ---\n");
    RUN(core_init_free); RUN(core_insert_delete); RUN(core_movement);
    RUN(core_dd_yy_p); RUN(core_cmd_q);

    printf("--- Plugin Manager ---\n");
    RUN(pm_init); RUN(pm_register); RUN(pm_detect);
    RUN(pm_set_filetype); RUN(pm_enable_disable); RUN(pm_find);

    printf("--- C Syntax Highlight ---\n");
    RUN(c_match); RUN(c_register); RUN(c_hl_type); RUN(c_hl_keyword);
    RUN(c_hl_string); RUN(c_hl_comment); RUN(c_hl_number); RUN(c_hl_preproc);
    RUN(c_hl_func); RUN(c_hl_empty); RUN(c_hl_multi_kw);
    RUN(c_hl_block_comment); RUN(c_hl_char_literal);

    printf("--- Integration ---\n");
    RUN(integ_editor_has_plugins); RUN(integ_load_c_file_detect);
    RUN(integ_hl_after_load); RUN(integ_set_filetype_cmd);
    RUN(integ_set_syntax_cmd); RUN(integ_non_c_file_no_ft);
    RUN(integ_hl_full_c_line);

    printf("\n=== Results: %d/%d passed, %d failed ===\n", tests_passed, tests_run, tests_failed);
    return tests_failed > 0 ? 1 : 0;
}
