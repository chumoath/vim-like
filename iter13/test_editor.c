#include "editor.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>

static int tests_run = 0, tests_passed = 0, tests_failed = 0;
#define TEST(name) static void test_##name(void)
#define RUN(name) do { tests_run++; test_##name(); tests_passed++; } while(0)
#define ASSERT(cond) do { \
    if (!(cond)) { fprintf(stderr, "  FAIL [%s:%d]: %s\n", __func__, __LINE__, #cond); \
        tests_failed++; tests_passed--; return; } } while(0)
#define ASSERT_STREQ(a, b) do { \
    if (strcmp((a), (b)) != 0) { fprintf(stderr, "  FAIL [%s:%d]: \"%s\" != \"%s\"\n", __func__, __LINE__, (a), (b)); \
        tests_failed++; tests_passed--; return; } } while(0)

/* ====== iter13: Vim-Compatible Plugin Loader ====== */

TEST(def_init) {
    VimPluginDef def;
    vim_plugin_def_init(&def);
    ASSERT(def.rule_count == 0);
    ASSERT(def.group_count == 0);
    ASSERT(def.filetype[0] == '\0');
}

TEST(parse_syntax_keyword) {
    VimPluginDef def; vim_plugin_def_init(&def);
    int r = vim_parse_syntax_keyword(&def, "syntax keyword cStatement if else while for return");
    ASSERT(r == 1);
    ASSERT(def.rule_count == 1);
    ASSERT(def.rules[0].type == VIM_RULE_KEYWORD);
    ASSERT_STREQ(def.rules[0].group, "cStatement");
    ASSERT(def.rules[0].keyword_count == 5);
    ASSERT_STREQ(def.rules[0].keywords[0], "if");
    ASSERT_STREQ(def.rules[0].keywords[4], "return");
}

TEST(parse_syntax_keyword_type) {
    VimPluginDef def; vim_plugin_def_init(&def);
    int r = vim_parse_syntax_keyword(&def, "syntax keyword cType int void char float double");
    ASSERT(r == 1);
    ASSERT(def.rules[0].keyword_count == 6);
    ASSERT_STREQ(def.rules[0].keywords[0], "int");
}

TEST(parse_syntax_match) {
    VimPluginDef def; vim_plugin_def_init(&def);
    int r = vim_parse_syntax_match(&def, "syntax match cNumber /\\d\\+/");
    ASSERT(r == 1);
    ASSERT(def.rule_count == 1);
    ASSERT(def.rules[0].type == VIM_RULE_MATCH);
    ASSERT_STREQ(def.rules[0].group, "cNumber");
}

TEST(parse_syntax_match_string) {
    VimPluginDef def; vim_plugin_def_init(&def);
    int r = vim_parse_syntax_match(&def, "syntax match cString /\"[^\"]*\"/");
    ASSERT(r == 1);
    ASSERT_STREQ(def.rules[0].group, "cString");
}

TEST(parse_syntax_region) {
    VimPluginDef def; vim_plugin_def_init(&def);
    int r = vim_parse_syntax_region(&def, "syntax region cComment start=/\\/\\*/ end=/\\*\\//");
    ASSERT(r == 1);
    ASSERT(def.rules[0].type == VIM_RULE_REGION);
    ASSERT_STREQ(def.rules[0].group, "cComment");
}

TEST(parse_highlight) {
    VimPluginDef def; vim_plugin_def_init(&def);
    int r = vim_parse_highlight(&def, "hi cStatement ctermfg=red");
    ASSERT(r == 1);
    ASSERT(def.group_count == 1);
    ASSERT_STREQ(def.groups[0].group, "cStatement");
    ASSERT(def.groups[0].ctermfg == 1);
}

TEST(parse_highlight_bold) {
    VimPluginDef def; vim_plugin_def_init(&def);
    int r = vim_parse_highlight(&def, "hi cType ctermfg=green cterm=bold");
    ASSERT(r == 1);
    ASSERT(def.groups[0].ctermfg == 2);
    ASSERT(def.groups[0].cterm_bold == 1);
}

TEST(generate_vim_file) {
    VimPluginDef def; vim_plugin_def_init(&def);
    strncpy(def.filetype, "c", sizeof(def.filetype) - 1);
    vim_parse_syntax_keyword(&def, "syntax keyword cStatement if else while for return");
    vim_parse_syntax_keyword(&def, "syntax keyword cType int void char");
    vim_parse_highlight(&def, "hi cStatement ctermfg=red");
    vim_parse_highlight(&def, "hi cType ctermfg=green");
    const char *path = "/tmp/opencode_test_gen.vim";
    int r = vim_generate_vim_file(&def, path);
    ASSERT(r == 1);
    FILE *f = fopen(path, "r");
    ASSERT(f != NULL);
    char buf[4096];
    size_t nread = fread(buf, 1, sizeof(buf) - 1, f);
    buf[nread] = '\0';
    fclose(f);
    ASSERT(strstr(buf, "syntax keyword cStatement") != NULL);
    ASSERT(strstr(buf, "syntax keyword cType") != NULL);
    ASSERT(strstr(buf, "hi cStatement") != NULL);
    ASSERT(strstr(buf, "hi cType") != NULL);
    remove(path);
}

TEST(generate_vim_file_is_vim_compatible) {
    VimPluginDef def; vim_plugin_def_init(&def);
    strncpy(def.filetype, "c", sizeof(def.filetype) - 1);
    vim_parse_syntax_keyword(&def, "syntax keyword cStatement if else while for return");
    vim_parse_syntax_match(&def, "syntax match cNumber /\\d\\+/");
    vim_parse_syntax_region(&def, "syntax region cComment start=/\\/\\*/ end=/\\*\\//");
    vim_parse_highlight(&def, "hi cStatement ctermfg=red");
    vim_parse_highlight(&def, "hi cNumber ctermfg=magenta");
    vim_parse_highlight(&def, "hi cComment ctermfg=blue");
    const char *path = "/tmp/opencode_test_vim_compat.vim";
    vim_generate_vim_file(&def, path);
    FILE *f = fopen(path, "r");
    ASSERT(f != NULL);
    char buf[8192];
    size_t n = fread(buf, 1, sizeof(buf) - 1, f);
    buf[n] = '\0';
    fclose(f);
    ASSERT(strstr(buf, "\" Vim syntax file") != NULL);
    ASSERT(strstr(buf, "if exists(\"b:current_syntax\")") != NULL);
    ASSERT(strstr(buf, "let b:current_syntax = \"c\"") != NULL);
    ASSERT(strstr(buf, "syntax keyword") != NULL);
    ASSERT(strstr(buf, "syntax match") != NULL);
    ASSERT(strstr(buf, "syntax region") != NULL);
    ASSERT(strstr(buf, "hi ") != NULL);
    remove(path);
}

TEST(register_from_def) {
    VimPluginDef def; vim_plugin_def_init(&def);
    strncpy(def.filetype, "c", sizeof(def.filetype) - 1);
    vim_parse_syntax_keyword(&def, "syntax keyword cStatement if else while for return");
    vim_parse_syntax_keyword(&def, "syntax keyword cType int void char");
    PluginManager pm; plugin_mgr_init(&pm);
    int r = vim_plugin_register_from_def(&pm, &def);
    ASSERT(r >= 0);
    ASSERT(pm.count == 1);
    ASSERT_STREQ(pm.plugins[0].filetype, "c");
}

TEST(load_plugin_file) {
    const char *path = "/tmp/opencode_test_plugin.vim";
    FILE *f = fopen(path, "w");
    fprintf(f, "\" Test plugin\n");
    fprintf(f, "syntax keyword cStatement if else while for return\n");
    fprintf(f, "syntax keyword cType int void char float double\n");
    fprintf(f, "hi cStatement ctermfg=red\n");
    fprintf(f, "hi cType ctermfg=green\n");
    fclose(f);
    PluginManager pm; plugin_mgr_init(&pm);
    int r = vim_load_plugin_file(&pm, path);
    ASSERT(r >= 0);
    ASSERT(pm.count >= 1);
    remove(path);
}

TEST(load_plugin_dir) {
    const char *dir = "/tmp/opencode_test_plugindir";
    mkdir(dir, 0755);
    const char *p1 = "/tmp/opencode_test_plugindir/c_syntax.vim";
    FILE *f = fopen(p1, "w");
    fprintf(f, "syntax keyword cStatement if else while for\n");
    fprintf(f, "syntax keyword cType int void char\n");
    fclose(f);
    PluginManager pm; plugin_mgr_init(&pm);
    int r = vim_load_plugin_dir(&pm, dir);
    ASSERT(r >= 1);
    ASSERT(pm.count >= 1);
    remove(p1);
    rmdir(dir);
}

TEST(load_syntax_dir) {
    const char *dir = "/tmp/opencode_test_syntaxdir";
    mkdir(dir, 0755);
    const char *syn = "/tmp/opencode_test_syntaxdir/c.vim";
    FILE *f = fopen(syn, "w");
    fprintf(f, "syntax keyword cStatement if else while for return\n");
    fprintf(f, "syntax keyword cType int void char\n");
    fclose(f);
    PluginManager pm; plugin_mgr_init(&pm);
    int r = vim_load_syntax_dir(&pm, dir, "c");
    ASSERT(r >= 1);
    remove(syn);
    rmdir(dir);
}

TEST(auto_load) {
    const char *home = getenv("HOME");
    char plugdir[VIM_PLUGIN_DIR_MAX];
    snprintf(plugdir, sizeof(plugdir), "%s/.vim/plugin", home ? home : "/tmp");
    struct stat st;
    if (stat(plugdir, &st) != 0 || !S_ISDIR(st.st_mode)) {
        mkdir(plugdir, 0755);
        char vimp[VIM_PLUGIN_DIR_MAX];
        snprintf(vimp, sizeof(vimp), "%s/test_auto.vim", plugdir);
        FILE *f = fopen(vimp, "w");
        fprintf(f, "syntax keyword testKw foo bar\n");
        fclose(f);
        PluginManager pm; plugin_mgr_init(&pm);
        int r = vim_plugin_auto_load(&pm);
        ASSERT(r >= 0);
        remove(vimp);
        rmdir(plugdir);
    } else {
        PluginManager pm; plugin_mgr_init(&pm);
        int r = vim_plugin_auto_load(&pm);
        ASSERT(r >= 0);
    }
}

int main(void) {
    printf("=== iter13: Vim-Compatible Plugin Loader ===\n");
    RUN(def_init);
    RUN(parse_syntax_keyword);
    RUN(parse_syntax_keyword_type);
    RUN(parse_syntax_match);
    RUN(parse_syntax_match_string);
    RUN(parse_syntax_region);
    RUN(parse_highlight);
    RUN(parse_highlight_bold);
    RUN(generate_vim_file);
    RUN(generate_vim_file_is_vim_compatible);
    RUN(register_from_def);
    RUN(load_plugin_file);
    RUN(load_plugin_dir);
    RUN(load_syntax_dir);
    RUN(auto_load);
    printf("\nResults: %d/%d passed, %d failed\n", tests_passed, tests_run, tests_failed);
    return tests_failed > 0 ? 1 : 0;
}
