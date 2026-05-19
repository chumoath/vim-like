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

/* ====== Dummy plugin callbacks for testing ====== */

static int match_c(const char *fn, const char *fl) {
    (void)fl;
    int len = (int)strlen(fn);
    return (len > 2 && strcmp(fn + len - 2, ".c") == 0) ||
           (len > 2 && strcmp(fn + len - 2, ".h") == 0);
}

static void syntax_c(const char *line, int ln, HlLine *hl) {
    (void)ln;
    hl->count = 0;
    const char *kw = "int";
    const char *p = strstr(line, kw);
    if (p) {
        hl->segs[hl->count].start = (int)(p - line);
        hl->segs[hl->count].len = 3;
        hl->segs[hl->count].kind = HL_KEYWORD;
        hl->count++;
    }
}

static int match_py(const char *fn, const char *fl) {
    (void)fl;
    int len = (int)strlen(fn);
    return len > 3 && strcmp(fn + len - 3, ".py") == 0;
}

static void syntax_py(const char *line, int ln, HlLine *hl) {
    (void)line; (void)ln;
    hl->count = 0;
}

/* ====== iter8: Plugin Manager Framework ====== */

TEST(pm_init) {
    PluginManager pm;
    plugin_mgr_init(&pm);
    ASSERT(pm.count == 0);
    ASSERT(pm.filetype[0] == '\0');
    ASSERT(pm.syntax[0] == '\0');
    ASSERT(pm.active_plugin == -1);
}

TEST(pm_register_one) {
    PluginManager pm; plugin_mgr_init(&pm);
    int idx = plugin_register(&pm, "c_syntax", "c", match_c, syntax_c);
    ASSERT(idx == 0);
    ASSERT(pm.count == 1);
    ASSERT_STREQ(pm.plugins[0].name, "c_syntax");
    ASSERT_STREQ(pm.plugins[0].filetype, "c");
    ASSERT(pm.plugins[0].enabled == 1);
}

TEST(pm_register_multiple) {
    PluginManager pm; plugin_mgr_init(&pm);
    int i1 = plugin_register(&pm, "c_syntax", "c", match_c, syntax_c);
    int i2 = plugin_register(&pm, "python_syntax", "python", match_py, syntax_py);
    ASSERT(i1 == 0);
    ASSERT(i2 == 1);
    ASSERT(pm.count == 2);
}

TEST(pm_register_overflow) {
    PluginManager pm; plugin_mgr_init(&pm);
    char name[64];
    int result = 0;
    for (int i = 0; i < MAX_PLUGINS; i++) {
        snprintf(name, sizeof(name), "p%d", i);
        result = plugin_register(&pm, name, "x", NULL, NULL);
    }
    ASSERT(result >= 0);
    int overflow = plugin_register(&pm, "overflow", "x", NULL, NULL);
    ASSERT(overflow == -1);
}

TEST(pm_detect_by_filename) {
    PluginManager pm; plugin_mgr_init(&pm);
    plugin_register(&pm, "c_syntax", "c", match_c, syntax_c);
    plugin_register(&pm, "python_syntax", "python", match_py, syntax_py);
    int detected = plugin_detect_filetype(&pm, "test.c", "");
    ASSERT(detected == 0);
    ASSERT_STREQ(pm.filetype, "c");
    ASSERT(pm.active_plugin == 0);
}

TEST(pm_detect_no_match) {
    PluginManager pm; plugin_mgr_init(&pm);
    plugin_register(&pm, "c_syntax", "c", match_c, syntax_c);
    int detected = plugin_detect_filetype(&pm, "readme.txt", "");
    ASSERT(detected == -1);
    ASSERT(pm.filetype[0] == '\0');
}

TEST(pm_set_filetype) {
    PluginManager pm; plugin_mgr_init(&pm);
    plugin_register(&pm, "c_syntax", "c", match_c, syntax_c);
    plugin_set_filetype(&pm, "c");
    ASSERT_STREQ(pm.filetype, "c");
    ASSERT(pm.active_plugin == 0);
}

TEST(pm_set_filetype_unknown) {
    PluginManager pm; plugin_mgr_init(&pm);
    plugin_set_filetype(&pm, "unknown_ft");
    ASSERT_STREQ(pm.filetype, "unknown_ft");
    ASSERT(pm.active_plugin == -1);
}

TEST(pm_set_syntax) {
    PluginManager pm; plugin_mgr_init(&pm);
    plugin_register(&pm, "c_syntax", "c", match_c, syntax_c);
    plugin_set_syntax(&pm, "c");
    ASSERT_STREQ(pm.syntax, "c");
}

TEST(pm_highlight_line) {
    PluginManager pm; plugin_mgr_init(&pm);
    plugin_register(&pm, "c_syntax", "c", match_c, syntax_c);
    plugin_detect_filetype(&pm, "test.c", "");
    HlLine hl;
    plugin_highlight_line(&pm, "int main() {", 0, &hl);
    ASSERT(hl.count >= 1);
    ASSERT(hl.segs[0].start == 0);
    ASSERT(hl.segs[0].len == 3);
    ASSERT(hl.segs[0].kind == HL_KEYWORD);
}

TEST(pm_highlight_no_plugin) {
    PluginManager pm; plugin_mgr_init(&pm);
    HlLine hl;
    plugin_highlight_line(&pm, "int main() {", 0, &hl);
    ASSERT(hl.count == 0);
}

TEST(pm_enable_disable) {
    PluginManager pm; plugin_mgr_init(&pm);
    plugin_register(&pm, "c_syntax", "c", match_c, syntax_c);
    ASSERT(pm.plugins[0].enabled == 1);
    plugin_disable(&pm, "c_syntax");
    ASSERT(pm.plugins[0].enabled == 0);
    plugin_enable(&pm, "c_syntax");
    ASSERT(pm.plugins[0].enabled == 1);
}

TEST(pm_disable_not_found) {
    PluginManager pm; plugin_mgr_init(&pm);
    int r = plugin_disable(&pm, "nonexistent");
    ASSERT(r == -1);
}

TEST(pm_find) {
    PluginManager pm; plugin_mgr_init(&pm);
    plugin_register(&pm, "c_syntax", "c", match_c, syntax_c);
    Plugin *p = plugin_find(&pm, "c_syntax");
    ASSERT(p != NULL);
    ASSERT_STREQ(p->name, "c_syntax");
    Plugin *np = plugin_find(&pm, "nonexistent");
    ASSERT(np == NULL);
}

TEST(pm_highlight_disabled_plugin) {
    PluginManager pm; plugin_mgr_init(&pm);
    plugin_register(&pm, "c_syntax", "c", match_c, syntax_c);
    plugin_detect_filetype(&pm, "test.c", "");
    plugin_disable(&pm, "c_syntax");
    HlLine hl;
    plugin_highlight_line(&pm, "int main() {", 0, &hl);
    ASSERT(hl.count == 0);
}

TEST(hl_kind_name_basic) {
    ASSERT_STREQ(hl_kind_name(HL_KEYWORD), "keyword");
    ASSERT_STREQ(hl_kind_name(HL_STRING), "string");
    ASSERT_STREQ(hl_kind_name(HL_COMMENT), "comment");
    ASSERT_STREQ(hl_kind_name(HL_NONE), "none");
}

int main(void) {
    printf("=== iter8: Plugin Manager Framework ===\n");
    RUN(pm_init);
    RUN(pm_register_one);
    RUN(pm_register_multiple);
    RUN(pm_register_overflow);
    RUN(pm_detect_by_filename);
    RUN(pm_detect_no_match);
    RUN(pm_set_filetype);
    RUN(pm_set_filetype_unknown);
    RUN(pm_set_syntax);
    RUN(pm_highlight_line);
    RUN(pm_highlight_no_plugin);
    RUN(pm_enable_disable);
    RUN(pm_disable_not_found);
    RUN(pm_find);
    RUN(pm_highlight_disabled_plugin);
    RUN(hl_kind_name_basic);
    printf("\nResults: %d/%d passed, %d failed\n", tests_passed, tests_run, tests_failed);
    return tests_failed > 0 ? 1 : 0;
}
