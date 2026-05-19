#ifndef EDITOR_H
#define EDITOR_H

#define CTRL(key)      ((key) & 0x1f)
#define MAX_LINES      10000
#define MAX_LINE_LEN   4096
#define CMD_BUF_SIZE   256
#define CLIPBOARD_MAX  (MAX_LINE_LEN * 100)
#define UNDO_STACK_MAX 200
#define MSG_SIZE       256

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

#endif
