#ifndef EDITOR_H
#define EDITOR_H

#define CTRL(key)      ((key) & 0x1f)
#define MAX_LINES      10000
#define MAX_LINE_LEN   4096
#define CMD_BUF_SIZE   256
#define CLIPBOARD_MAX  (MAX_LINE_LEN * 100)
#define UNDO_STACK_MAX 200
#define MSG_SIZE       256

/* ====== Plugin System (vim-compatible) ====== */

#define PLUGIN_NAME_MAX  64
#define PLUGIN_FT_MAX    32
#define MAX_PLUGINS      32
#define MAX_HL_SEGMENTS  64
#define HL_ATTR_MAX      32

typedef enum {
    HL_NONE = 0,
    HL_KEYWORD,
    HL_TYPE,
    HL_STRING,
    HL_COMMENT,
    HL_NUMBER,
    HL_PREPROC,
    HL_FUNC,
    HL_OPERATOR,
    HL_IDENTIFIER,
    HL_CONSTANT,
} HlKind;

typedef struct {
    int     start;
    int     len;
    HlKind  kind;
} HlSegment;

typedef struct {
    HlSegment segs[MAX_HL_SEGMENTS];
    int       count;
} HlLine;

typedef void (*PluginSyntaxFn)(const char *line, int line_num, HlLine *hl);
typedef int  (*PluginMatchFn)(const char *filename, const char *first_line);

typedef struct {
    char              name[PLUGIN_NAME_MAX];
    char              filetype[PLUGIN_FT_MAX];
    PluginMatchFn     match;
    PluginSyntaxFn    syntax_line;
    int               enabled;
    void             *data;
} Plugin;

typedef struct {
    Plugin  plugins[MAX_PLUGINS];
    int     count;
    char    filetype[PLUGIN_FT_MAX];
    char    syntax[PLUGIN_FT_MAX];
    int     active_plugin;
} PluginManager;

/* ====== Editor Core ====== */

typedef enum { MODE_NORMAL, MODE_INSERT, MODE_COMMAND } Mode;

typedef struct {
    char **lines;
    int    num_lines;
    int    capacity;
} FileBuffer;

typedef struct {
    FileBuffer buf;
    int    row;
    int    col;
} UndoSnapshot;

typedef struct {
    UndoSnapshot *stack;
    int    top;
    int    capacity;
} UndoStack;

typedef struct {
    FileBuffer buf;
    int    row;
    int    col;
    int    scroll_row;
    int    scroll_col;
    int    screen_rows;
    int    screen_cols;
    Mode   mode;
    char   cmd_buf[CMD_BUF_SIZE];
    int    cmd_len;
    char   filename[512];
    int    modified;
    int    quit;
    char   clipboard[CLIPBOARD_MAX];
    int    clipboard_len;
    int    clipboard_is_lines;
    int    last_search_dir;
    char   last_search[256];
    int    repeat_count;
    int    pending_g;
    int    pending_d;
    int    pending_y;
    int    pending_r;
    int    pending_f;
    int    pending_F;
    int    pending_c;
    UndoStack undo;
    int    insert_undo_done;
    char   msg[MSG_SIZE];
    PluginManager plugins;
} Editor;

void editor_init(Editor *e, const char *filename);
void editor_free(Editor *e);
void editor_load(Editor *e);
int  editor_save(Editor *e);
int  editor_save_as(Editor *e, const char *name);
void clamp_cursor(Editor *e);
void adjust_scroll(Editor *e);
void handle_normal(Editor *e, int ch);
void handle_insert(Editor *e, int ch);
void handle_command_mode(Editor *e, int ch);
void handle_command(Editor *e);
void editor_process(Editor *e, int ch);

void buf_insert_line(FileBuffer *b, int at, const char *text);
void buf_delete_line(FileBuffer *b, int at);
int  buf_line_len(FileBuffer *b, int row);

/* ====== Plugin Manager API ====== */

void plugin_mgr_init(PluginManager *pm);
int  plugin_register(PluginManager *pm, const char *name, const char *filetype,
                     PluginMatchFn match, PluginSyntaxFn syntax_fn);
int  plugin_detect_filetype(PluginManager *pm, const char *filename, const char *first_line);
void plugin_set_filetype(PluginManager *pm, const char *ft);
void plugin_set_syntax(PluginManager *pm, const char *syn);
void plugin_highlight_line(PluginManager *pm, const char *line, int line_num, HlLine *hl);
int  plugin_enable(PluginManager *pm, const char *name);
int  plugin_disable(PluginManager *pm, const char *name);
Plugin *plugin_find(PluginManager *pm, const char *name);
const char *hl_kind_name(HlKind kind);

/* ====== C Syntax Plugin ====== */

int  c_plugin_match(const char *filename, const char *first_line);
void c_plugin_syntax_line(const char *line, int line_num, HlLine *hl);
int  c_plugin_register(PluginManager *pm);

/* ====== Vim-Compatible Plugin Loader ====== */

#define VIM_PLUGIN_DIR_MAX  512
#define VIM_RULE_MAX        256
#define VIM_PATTERN_MAX     256
#define VIM_GROUP_MAX       64

typedef enum {
    VIM_RULE_KEYWORD,
    VIM_RULE_MATCH,
    VIM_RULE_REGION,
} VimRuleType;

typedef struct {
    VimRuleType type;
    char        group[VIM_GROUP_MAX];
    HlKind      hl_kind;
    char        pattern[VIM_PATTERN_MAX];
    char        keywords[8][64];
    int         keyword_count;
    char        start_pat[VIM_PATTERN_MAX];
    char        end_pat[VIM_PATTERN_MAX];
    char        skip_pat[VIM_PATTERN_MAX];
} VimSyntaxRule;

typedef struct {
    char             group[VIM_GROUP_MAX];
    int              ctermfg;
    int              ctermbg;
    int              cterm_bold;
    int              cterm_italic;
    int              cterm_underline;
} VimHiGroup;

typedef struct {
    VimSyntaxRule    rules[VIM_RULE_MAX];
    int              rule_count;
    VimHiGroup       groups[VIM_RULE_MAX];
    int              group_count;
    char             filetype[PLUGIN_FT_MAX];
} VimPluginDef;

void vim_plugin_def_init(VimPluginDef *def);
int  vim_parse_syntax_keyword(VimPluginDef *def, const char *line);
int  vim_parse_syntax_match(VimPluginDef *def, const char *line);
int  vim_parse_syntax_region(VimPluginDef *def, const char *line);
int  vim_parse_highlight(VimPluginDef *def, const char *line);
int  vim_parse_autocmd(PluginManager *pm, const char *line);
int  vim_load_plugin_file(PluginManager *pm, const char *path);
int  vim_load_plugin_dir(PluginManager *pm, const char *dirpath);
int  vim_load_syntax_dir(PluginManager *pm, const char *dirpath, const char *filetype);
int  vim_plugin_register_from_def(PluginManager *pm, VimPluginDef *def);
int  vim_generate_vim_file(VimPluginDef *def, const char *path);
int  vim_plugin_auto_load(PluginManager *pm);

#endif
