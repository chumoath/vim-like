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
static int has_seg(HlLine *hl, int s, int l, HlKind k) {
    for (int i = 0; i < hl->count; i++) if (hl->segs[i].start==s && hl->segs[i].len==l && hl->segs[i].kind==k) return 1;
    return 0;
}
static void feed(Editor *e, const char *keys) { for (int i = 0; keys[i]; i++) editor_process(e, keys[i]); }
static void set_line(Editor *e, int row, const char *text) {
    if (row >= 0 && row < e->buf.num_lines) strncpy(e->buf.lines[row], text, MAX_LINE_LEN - 1);
}

/* ====== Core smoke ====== */
TEST(core_smoke) { Editor e; editor_init(&e, NULL); feed(&e, "ihello\x1b"); ASSERT(strcmp(e.buf.lines[0],"hello")==0); feed(&e, "u"); ASSERT(strcmp(e.buf.lines[0],"")==0); editor_free(&e); }

/* ====== Plugin Manager ====== */
TEST(pm_init) { PluginManager pm; plugin_mgr_init(&pm); ASSERT(pm.count == 0); }
TEST(pm_register) { PluginManager pm; plugin_mgr_init(&pm); ASSERT(plugin_register(&pm,"t","t",NULL,NULL)==0); ASSERT(pm.count==1); }

/* ====== C Plugin ====== */
TEST(c_match) { ASSERT(c_plugin_match("x.c","")==1); ASSERT(c_plugin_match("x.py","")==0); }
TEST(c_hl_type) { HlLine hl; c_plugin_syntax_line("int x;",0,&hl); ASSERT(has_seg(&hl,0,3,HL_TYPE)); }
TEST(c_hl_kw) { HlLine hl; c_plugin_syntax_line("return 0;",0,&hl); ASSERT(has_seg(&hl,0,6,HL_KEYWORD)); }
TEST(c_hl_str) { HlLine hl; c_plugin_syntax_line("printf(\"hi\");",0,&hl); ASSERT(has_seg(&hl,7,4,HL_STRING)); }
TEST(c_hl_cmt) { HlLine hl; c_plugin_syntax_line("// cmt",0,&hl); ASSERT(has_seg(&hl,0,6,HL_COMMENT)); }
TEST(c_hl_num) { HlLine hl; c_plugin_syntax_line("x = 42;",0,&hl); ASSERT(has_seg(&hl,4,2,HL_NUMBER)); }
TEST(c_hl_pp) { HlLine hl; c_plugin_syntax_line("#include <x>",0,&hl); ASSERT(has_seg(&hl,0,12,HL_PREPROC)); }
TEST(c_hl_fn) { HlLine hl; c_plugin_syntax_line("foo(a);",0,&hl); ASSERT(has_seg(&hl,0,3,HL_FUNC)); }

/* ====== Vim Plugin Loader ====== */
TEST(vimdef_init) { VimPluginDef d; vim_plugin_def_init(&d); ASSERT(d.rule_count==0); }
TEST(vim_parse_kw) { VimPluginDef d; vim_plugin_def_init(&d); ASSERT(vim_parse_syntax_keyword(&d,"syntax keyword cStmt if else while")==1); ASSERT(d.rules[0].keyword_count==3); }
TEST(vim_parse_match) { VimPluginDef d; vim_plugin_def_init(&d); ASSERT(vim_parse_syntax_match(&d,"syntax match cNum /\\d\\+/")==1); ASSERT_STREQ(d.rules[0].group,"cNum"); }
TEST(vim_parse_region) { VimPluginDef d; vim_plugin_def_init(&d); ASSERT(vim_parse_syntax_region(&d,"syntax region cCmt start=/\\/\\*/ end=/\\*\\//")==1); }
TEST(vim_parse_hi) { VimPluginDef d; vim_plugin_def_init(&d); ASSERT(vim_parse_highlight(&d,"hi cStmt ctermfg=red")==1); ASSERT(d.groups[0].ctermfg==1); }

/* ====== .vim Generation + vim compat ====== */
TEST(gen_vim_file) {
    VimPluginDef d; vim_plugin_def_init(&d); strncpy(d.filetype,"c",1);
    vim_parse_syntax_keyword(&d,"syntax keyword cStatement if else while for return");
    vim_parse_syntax_keyword(&d,"syntax keyword cType int void char");
    vim_parse_highlight(&d,"hi cStatement ctermfg=red");
    vim_parse_highlight(&d,"hi cType ctermfg=green");
    ASSERT(vim_generate_vim_file(&d,"/tmp/c.vim")==1);
    FILE *f=fopen("/tmp/c.vim","r"); ASSERT(f!=NULL);
    char buf[8192]; size_t n=fread(buf,1,sizeof(buf)-1,f); buf[n]='\0'; fclose(f);
    ASSERT(strstr(buf,"\" Vim syntax file")!=NULL);
    ASSERT(strstr(buf,"if exists(\"b:current_syntax\")")!=NULL);
    ASSERT(strstr(buf,"syntax keyword cStatement")!=NULL);
    ASSERT(strstr(buf,"hi cStatement ctermfg=red")!=NULL);
}

TEST(vim_source_ok) {
    if (access("/usr/bin/vim",X_OK)!=0) return;
    struct stat st; if (stat("/tmp/c.vim",&st)!=0) return;
    char cmd[512];
    snprintf(cmd,sizeof(cmd),"/usr/bin/vim -u NONE -N -c \"source /tmp/c.vim\" -c \"qa!\" 2>/dev/null");
    ASSERT(system(cmd)!=-1);
}

/* ====== Load back .vim into our editor ====== */
TEST(load_vim_and_hl) {
    struct stat st; if (stat("/tmp/c.vim",&st)!=0) return;
    PluginManager pm; plugin_mgr_init(&pm);
    ASSERT(vim_load_plugin_file(&pm,"/tmp/c.vim")>0);
    plugin_set_filetype(&pm,"c");
    HlLine hl; plugin_highlight_line(&pm,"int main() {",0,&hl);
    ASSERT(hl.count>0);
}

/* ====== Auto-load from ~/.vim/plugin ====== */
TEST(auto_load) {
    const char *home=getenv("HOME"); if(!home) home="/tmp";
    char dir[512]; snprintf(dir,sizeof(dir),"%s/.vim/plugin",home);
    struct stat st;
    int created=0;
    if (stat(dir,&st)!=0) { mkdir(dir,0755); created=1; }
    PluginManager pm; plugin_mgr_init(&pm);
    int r=vim_plugin_auto_load(&pm);
    ASSERT(r>=0);
    if (created) rmdir(dir);
}

/* ====== Integration: Editor + .vim plugin ====== */
TEST(integ_editor_plugins) {
    Editor e; editor_init(&e,NULL);
    ASSERT(e.plugins.count>=1);
    editor_free(&e);
}

TEST(integ_c_file_detect) {
    const char *tmp="/tmp/opencode_itest.c";
    FILE *f=fopen(tmp,"w"); fprintf(f,"int main(){}\n"); fclose(f);
    Editor e; editor_init(&e,tmp); editor_load(&e);
    ASSERT_STREQ(e.plugins.filetype,"c");
    HlLine hl; plugin_highlight_line(&e.plugins,"int main(){}",0,&hl);
    ASSERT(hl.count>0);
    editor_free(&e); remove(tmp);
}

TEST(integ_set_filetype_cmd) {
    Editor e; editor_init(&e,NULL);
    feed(&e,":set filetype=c\n");
    ASSERT_STREQ(e.plugins.filetype,"c");
    editor_free(&e);
}

TEST(integ_plugin_separate) {
    VimPluginDef d; vim_plugin_def_init(&d); strncpy(d.filetype,"test",4);
    vim_parse_syntax_keyword(&d,"syntax keyword testKw alpha beta");
    vim_generate_vim_file(&d,"/tmp/test_sep.vim");
    PluginManager pm1; plugin_mgr_init(&pm1);
    PluginManager pm2; plugin_mgr_init(&pm2);
    vim_load_plugin_file(&pm1,"/tmp/test_sep.vim");
    ASSERT(pm1.count>=1);
    ASSERT(pm2.count==0);
    remove("/tmp/test_sep.vim");
}

int main(void) {
    printf("=== iter16: Full Integration ===\n\n");
    printf("--- Core ---\n"); RUN(core_smoke);
    printf("--- Plugin Manager ---\n"); RUN(pm_init); RUN(pm_register);
    printf("--- C Plugin ---\n"); RUN(c_match); RUN(c_hl_type); RUN(c_hl_kw); RUN(c_hl_str); RUN(c_hl_cmt); RUN(c_hl_num); RUN(c_hl_pp); RUN(c_hl_fn);
    printf("--- Vim Loader ---\n"); RUN(vimdef_init); RUN(vim_parse_kw); RUN(vim_parse_match); RUN(vim_parse_region); RUN(vim_parse_hi);
    printf("--- .vim Gen + vim compat ---\n"); RUN(gen_vim_file); RUN(vim_source_ok);
    printf("--- Load back ---\n"); RUN(load_vim_and_hl);
    printf("--- Auto-load ---\n"); RUN(auto_load);
    printf("--- Integration ---\n"); RUN(integ_editor_plugins); RUN(integ_c_file_detect); RUN(integ_set_filetype_cmd); RUN(integ_plugin_separate);
    printf("\n=== Results: %d/%d passed, %d failed ===\n", tests_passed, tests_run, tests_failed);
    return tests_failed > 0 ? 1 : 0;
}
