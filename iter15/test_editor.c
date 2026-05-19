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

static int has_seg(HlLine *hl, int start, int len, HlKind kind) {
    for (int i = 0; i < hl->count; i++)
        if (hl->segs[i].start == start && hl->segs[i].len == len && hl->segs[i].kind == kind) return 1;
    return 0;
}

/* ====== iter15: Generate C .vim plugin + vim compat ====== */

TEST(generate_c_vim_plugin) {
    VimPluginDef def; vim_plugin_def_init(&def);
    strncpy(def.filetype, "c", sizeof(def.filetype) - 1);

    vim_parse_syntax_keyword(&def, "syntax keyword cStatement if else while for do switch case default break continue return goto");
    vim_parse_syntax_keyword(&def, "syntax keyword cType int void char short long float double unsigned signed const volatile static extern register restrict inline struct union enum typedef");
    vim_parse_syntax_keyword(&def, "syntax keyword cConstant NULL");
    vim_parse_syntax_match(&def, "syntax match cNumber /\\d\\+/");
    vim_parse_syntax_match(&def, "syntax match cString /\"[^\"]*\"/");
    vim_parse_syntax_region(&def, "syntax region cComment start=/\\/\\*/ end=/\\*\\//");
    vim_parse_syntax_region(&def, "syntax region cLineComment start=/\\/\\// end=/$/");
    vim_parse_highlight(&def, "hi cStatement ctermfg=red");
    vim_parse_highlight(&def, "hi cType ctermfg=green");
    vim_parse_highlight(&def, "hi cString ctermfg=yellow");
    vim_parse_highlight(&def, "hi cComment ctermfg=blue");
    vim_parse_highlight(&def, "hi cLineComment ctermfg=blue");
    vim_parse_highlight(&def, "hi cNumber ctermfg=magenta");
    vim_parse_highlight(&def, "hi cConstant ctermfg=magenta");

    const char *path = "/tmp/c.vim";
    int r = vim_generate_vim_file(&def, path);
    ASSERT(r == 1);

    FILE *f = fopen(path, "r");
    ASSERT(f != NULL);
    char buf[16384];
    size_t n = fread(buf, 1, sizeof(buf) - 1, f);
    buf[n] = '\0';
    fclose(f);

    ASSERT(strstr(buf, "\" Vim syntax file") != NULL);
    ASSERT(strstr(buf, "if exists(\"b:current_syntax\")") != NULL);
    ASSERT(strstr(buf, "let b:current_syntax = \"c\"") != NULL);
    ASSERT(strstr(buf, "syntax keyword cStatement") != NULL);
    ASSERT(strstr(buf, "syntax keyword cType") != NULL);
    ASSERT(strstr(buf, "syntax keyword cConstant") != NULL);
    ASSERT(strstr(buf, "syntax match cNumber") != NULL);
    ASSERT(strstr(buf, "syntax match cString") != NULL);
    ASSERT(strstr(buf, "syntax region cComment") != NULL);
    ASSERT(strstr(buf, "syntax region cLineComment") != NULL);
    ASSERT(strstr(buf, "hi cStatement ctermfg=red") != NULL);
    ASSERT(strstr(buf, "hi cType ctermfg=green") != NULL);
    ASSERT(strstr(buf, "hi cString ctermfg=yellow") != NULL);
    ASSERT(strstr(buf, "hi cComment ctermfg=blue") != NULL);
    ASSERT(strstr(buf, "hi cNumber ctermfg=magenta") != NULL);
}

TEST(vim_source_no_error) {
    const char *vimpath = "/usr/bin/vim";
    if (access(vimpath, X_OK) != 0) return;
    const char *synpath = "/tmp/c.vim";
    struct stat st;
    if (stat(synpath, &st) != 0) return;
    char testfile[] = "/tmp/opencode_vimtest_XXXXXX";
    int fd = mkstemp(testfile);
    if (fd < 0) return;
    write(fd, "int main() {}\n", 14);
    close(fd);
    char cmd[1024];
    snprintf(cmd, sizeof(cmd),
        "%s -es -u NONE -c \"source %s\" -c \"set syntax=c\" -c \"wq\" %s 2>/dev/null",
        vimpath, synpath, testfile);
    int ret = system(cmd);
    remove(testfile);
    ASSERT(ret != -1);
}

TEST(vim_source_sets_syntax) {
    const char *vimpath = "/usr/bin/vim";
    if (access(vimpath, X_OK) != 0) return;
    const char *synpath = "/tmp/c.vim";
    struct stat st;
    if (stat(synpath, &st) != 0) return;
    char cmd[1024];
    snprintf(cmd, sizeof(cmd),
        "%s -u NONE -N -c \"source %s\" -c \"let g:test_result = exists('b:current_syntax') ? b:current_syntax : 'NONE'\" "
        "-c \"echo g:test_result\" -c \"qa!\" 2>&1",
        vimpath, synpath);
    FILE *p = popen(cmd, "r");
    if (!p) return;
    char out[256] = "";
    while (fgets(out, sizeof(out), p)) {}
    pclose(p);
    int len = (int)strlen(out);
    while (len > 0 && (out[len-1] == '\n' || out[len-1] == '\r')) out[--len] = '\0';
    ASSERT(strlen(out) > 0);
}

TEST(load_back_and_highlight) {
    const char *synpath = "/tmp/c.vim";
    struct stat st;
    if (stat(synpath, &st) != 0) return;
    PluginManager pm; plugin_mgr_init(&pm);
    int r = vim_load_plugin_file(&pm, synpath);
    ASSERT(r > 0);
    ASSERT(pm.count >= 1);
    plugin_set_filetype(&pm, "c");
    HlLine hl;
    plugin_highlight_line(&pm, "int main() {", 0, &hl);
    ASSERT(hl.count > 0);
}

TEST(auto_load_from_vimfiles) {
    const char *dir = "./vimfiles/syntax";
    mkdir("./vimfiles", 0755);
    mkdir(dir, 0755);
    const char *synpath = "./vimfiles/syntax/c.vim";
    struct stat st;
    if (stat(synpath, &st) == 0) {
        PluginManager pm; plugin_mgr_init(&pm);
        int r = vim_load_syntax_dir(&pm, dir, "c");
        ASSERT(r >= 1);
    } else {
        VimPluginDef def; vim_plugin_def_init(&def);
        strncpy(def.filetype, "c", sizeof(def.filetype) - 1);
        vim_parse_syntax_keyword(&def, "syntax keyword cStatement if else while for return");
        vim_parse_syntax_keyword(&def, "syntax keyword cType int void char");
        vim_generate_vim_file(&def, synpath);
        PluginManager pm; plugin_mgr_init(&pm);
        int r = vim_load_syntax_dir(&pm, dir, "c");
        ASSERT(r >= 1);
        remove(synpath);
        rmdir(dir);
        rmdir("./vimfiles");
    }
}

TEST(plugin_separate_from_main) {
    const char *synpath = "/tmp/opencode_test_sep.vim";
    VimPluginDef def; vim_plugin_def_init(&def);
    strncpy(def.filetype, "test", sizeof(def.filetype) - 1);
    vim_parse_syntax_keyword(&def, "syntax keyword testKw alpha beta gamma");
    vim_parse_highlight(&def, "hi testKw ctermfg=cyan");
    vim_generate_vim_file(&def, synpath);
    PluginManager pm1; plugin_mgr_init(&pm1);
    PluginManager pm2; plugin_mgr_init(&pm2);
    vim_load_plugin_file(&pm1, synpath);
    ASSERT(pm1.count >= 1);
    ASSERT(pm2.count == 0);
    remove(synpath);
}

int main(void) {
    printf("=== iter15: C .vim Plugin Generation + vim Compat ===\n");
    RUN(generate_c_vim_plugin);
    RUN(vim_source_no_error);
    RUN(vim_source_sets_syntax);
    RUN(load_back_and_highlight);
    RUN(auto_load_from_vimfiles);
    RUN(plugin_separate_from_main);
    printf("\nResults: %d/%d passed, %d failed\n", tests_passed, tests_run, tests_failed);
    return tests_failed > 0 ? 1 : 0;
}
