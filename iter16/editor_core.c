#include "editor.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

static void die(const char *msg) {
    fprintf(stderr, "%s\n", msg);
    exit(1);
}

static void buf_init(FileBuffer *b) {
    b->capacity = MAX_LINES;
    b->lines = malloc(sizeof(char *) * b->capacity);
    if (!b->lines) die("malloc failed");
    b->lines[0] = calloc(1, MAX_LINE_LEN);
    if (!b->lines[0]) die("malloc failed");
    b->num_lines = 1;
}

static void buf_free(FileBuffer *b) {
    for (int i = 0; i < b->num_lines; i++)
        free(b->lines[i]);
    free(b->lines);
    b->lines = NULL;
    b->num_lines = 0;
    b->capacity = 0;
}

static void buf_ensure_cap(FileBuffer *b, int need) {
    if (need <= b->capacity) return;
    int newcap = b->capacity * 2;
    if (newcap < need) newcap = need;
    b->lines = realloc(b->lines, sizeof(char *) * newcap);
    if (!b->lines) die("realloc failed");
    for (int i = b->capacity; i < newcap; i++)
        b->lines[i] = NULL;
    b->capacity = newcap;
}

void buf_insert_line(FileBuffer *b, int at, const char *text) {
    buf_ensure_cap(b, b->num_lines + 1);
    memmove(&b->lines[at + 1], &b->lines[at], sizeof(char *) * (b->num_lines - at));
    b->lines[at] = calloc(1, MAX_LINE_LEN);
    if (!b->lines[at]) die("malloc failed");
    if (text) strncpy(b->lines[at], text, MAX_LINE_LEN - 1);
    b->num_lines++;
}

void buf_delete_line(FileBuffer *b, int at) {
    if (b->num_lines <= 1) {
        b->lines[0][0] = '\0';
        return;
    }
    free(b->lines[at]);
    memmove(&b->lines[at], &b->lines[at + 1], sizeof(char *) * (b->num_lines - at - 1));
    b->num_lines--;
    b->lines[b->num_lines] = NULL;
}

int buf_line_len(FileBuffer *b, int row) {
    if (row < 0 || row >= b->num_lines) return 0;
    return (int)strlen(b->lines[row]);
}

static void snapshot_free(UndoSnapshot *s) {
    for (int i = 0; i < s->buf.num_lines; i++)
        free(s->buf.lines[i]);
    free(s->buf.lines);
    s->buf.lines = NULL;
    s->buf.num_lines = 0;
    s->buf.capacity = 0;
}

static UndoSnapshot snapshot_create(Editor *e) {
    UndoSnapshot s;
    s.row = e->row;
    s.col = e->col;
    s.buf.capacity = e->buf.num_lines + 1;
    s.buf.lines = malloc(sizeof(char *) * s.buf.capacity);
    if (!s.buf.lines) die("malloc failed");
    s.buf.num_lines = e->buf.num_lines;
    for (int i = 0; i < e->buf.num_lines; i++) {
        s.buf.lines[i] = calloc(1, MAX_LINE_LEN);
        if (!s.buf.lines[i]) die("malloc failed");
        strncpy(s.buf.lines[i], e->buf.lines[i], MAX_LINE_LEN - 1);
    }
    return s;
}

static void undo_push(Editor *e) {
    UndoStack *us = &e->undo;
    if (us->top >= us->capacity) {
        snapshot_free(&us->stack[0]);
        memmove(&us->stack[0], &us->stack[1], sizeof(UndoSnapshot) * (us->top - 1));
        us->top--;
    }
    us->stack[us->top++] = snapshot_create(e);
}

static int undo_pop(Editor *e) {
    UndoStack *us = &e->undo;
    if (us->top <= 0) return 0;
    UndoSnapshot s = us->stack[--us->top];
    for (int i = 0; i < e->buf.num_lines; i++)
        free(e->buf.lines[i]);
    e->buf.lines = s.buf.lines;
    e->buf.num_lines = s.buf.num_lines;
    e->buf.capacity = s.buf.capacity;
    e->row = s.row;
    e->col = s.col;
    e->modified = 1;
    return 1;
}

void editor_init(Editor *e, const char *filename) {
    buf_init(&e->buf);
    e->row = 0;
    e->col = 0;
    e->scroll_row = 0;
    e->scroll_col = 0;
    e->screen_rows = 24;
    e->screen_cols = 80;
    e->mode = MODE_NORMAL;
    e->cmd_len = 0;
    e->modified = 0;
    e->quit = 0;
    e->clipboard_len = 0;
    e->clipboard_is_lines = 0;
    e->last_search_dir = 1;
    e->last_search[0] = '\0';
    e->repeat_count = 0;
    e->pending_g = 0;
    e->pending_d = 0;
    e->pending_y = 0;
    e->pending_r = 0;
    e->pending_f = 0;
    e->pending_F = 0;
    e->pending_c = 0;
    e->undo.stack = malloc(sizeof(UndoSnapshot) * UNDO_STACK_MAX);
    if (!e->undo.stack) die("malloc failed");
    e->undo.top = 0;
    e->undo.capacity = UNDO_STACK_MAX;
    e->insert_undo_done = 0;
    e->msg[0] = '\0';
    plugin_mgr_init(&e->plugins);
    c_plugin_register(&e->plugins);
    vim_plugin_auto_load(&e->plugins);
    if (filename) {
        strncpy(e->filename, filename, sizeof(e->filename) - 1);
        e->filename[sizeof(e->filename) - 1] = '\0';
    } else {
        e->filename[0] = '\0';
    }
}

void editor_free(Editor *e) {
    for (int i = 0; i < e->undo.top; i++)
        snapshot_free(&e->undo.stack[i]);
    free(e->undo.stack);
    e->undo.stack = NULL;
    e->undo.top = 0;
    buf_free(&e->buf);
}

void editor_load(Editor *e) {
    if (!e->filename[0]) return;
    FILE *f = fopen(e->filename, "r");
    if (!f) return;
    char tmp[MAX_LINE_LEN];
    e->buf.num_lines = 0;
    while (fgets(tmp, MAX_LINE_LEN, f)) {
        int len = (int)strlen(tmp);
        if (len > 0 && tmp[len - 1] == '\n') tmp[len - 1] = '\0';
        if (len > 1 && tmp[len - 2] == '\r') tmp[len - 2] = '\0';
        buf_ensure_cap(&e->buf, e->buf.num_lines + 1);
        e->buf.lines[e->buf.num_lines] = calloc(1, MAX_LINE_LEN);
        if (!e->buf.lines[e->buf.num_lines]) die("malloc failed");
        strncpy(e->buf.lines[e->buf.num_lines], tmp, MAX_LINE_LEN - 1);
        e->buf.num_lines++;
    }
    if (e->buf.num_lines == 0) {
        e->buf.lines[0] = calloc(1, MAX_LINE_LEN);
        e->buf.num_lines = 1;
    }
    fclose(f);
    const char *first = (e->buf.num_lines > 0) ? e->buf.lines[0] : "";
    plugin_detect_filetype(&e->plugins, e->filename, first);
}

int editor_save(Editor *e) {
    if (!e->filename[0]) {
        snprintf(e->msg, MSG_SIZE, "E32: No file name");
        return 0;
    }
    FILE *f = fopen(e->filename, "w");
    if (!f) {
        snprintf(e->msg, MSG_SIZE, "E212: Can't open file for writing");
        return 0;
    }
    for (int i = 0; i < e->buf.num_lines; i++) {
        fputs(e->buf.lines[i], f);
        fputc('\n', f);
    }
    fclose(f);
    e->modified = 0;
    snprintf(e->msg, MSG_SIZE, "\"%s\" %dL written", e->filename, e->buf.num_lines);
    return 1;
}

int editor_save_as(Editor *e, const char *name) {
    strncpy(e->filename, name, sizeof(e->filename) - 1);
    e->filename[sizeof(e->filename) - 1] = '\0';
    return editor_save(e);
}

void clamp_cursor(Editor *e) {
    if (e->row < 0) e->row = 0;
    if (e->row >= e->buf.num_lines) e->row = e->buf.num_lines - 1;
    int llen = buf_line_len(&e->buf, e->row);
    if (e->mode == MODE_NORMAL) {
        if (llen > 0 && e->col >= llen) e->col = llen - 1;
        if (e->col < 0) e->col = 0;
    } else {
        if (e->col < 0) e->col = 0;
        if (e->col > llen) e->col = llen;
    }
}

void adjust_scroll(Editor *e) {
    if (e->row < e->scroll_row)
        e->scroll_row = e->row;
    if (e->row >= e->scroll_row + e->screen_rows - 1)
        e->scroll_row = e->row - e->screen_rows + 2;
    if (e->scroll_row < 0) e->scroll_row = 0;
    if (e->col < e->scroll_col)
        e->scroll_col = e->col;
    if (e->col >= e->scroll_col + e->screen_cols - 1)
        e->scroll_col = e->col - e->screen_cols + 2;
    if (e->scroll_col < 0) e->scroll_col = 0;
}

static void insert_char(Editor *e, int ch) {
    char *line = e->buf.lines[e->row];
    int len = (int)strlen(line);
    if (len >= MAX_LINE_LEN - 1) return;
    memmove(&line[e->col + 1], &line[e->col], len - e->col + 1);
    line[e->col] = (char)ch;
    e->col++;
    e->modified = 1;
}

static void delete_char(Editor *e) {
    char *line = e->buf.lines[e->row];
    int len = (int)strlen(line);
    if (e->col < len) {
        memmove(&line[e->col], &line[e->col + 1], len - e->col);
        e->modified = 1;
    }
}

static void join_line(Editor *e) {
    if (e->row >= e->buf.num_lines - 1) return;
    char *cur = e->buf.lines[e->row];
    char *nxt = e->buf.lines[e->row + 1];
    int clen = (int)strlen(cur);
    int nlen = (int)strlen(nxt);
    if (clen + nlen < MAX_LINE_LEN) {
        strcat(cur, nxt);
    }
    buf_delete_line(&e->buf, e->row + 1);
    e->col = clen;
    e->modified = 1;
}

static void yank_line(Editor *e, int count) {
    e->clipboard_is_lines = 1;
    e->clipboard_len = 0;
    e->clipboard[0] = '\0';
    for (int i = 0; i < count && e->row + i < e->buf.num_lines; i++) {
        if (i > 0) {
            e->clipboard[e->clipboard_len++] = '\n';
        }
        int llen = (int)strlen(e->buf.lines[e->row + i]);
        if (e->clipboard_len + llen < CLIPBOARD_MAX - 1) {
            memcpy(e->clipboard + e->clipboard_len, e->buf.lines[e->row + i], llen);
            e->clipboard_len += llen;
        }
    }
    e->clipboard[e->clipboard_len] = '\0';
}

static void delete_line(Editor *e, int count) {
    yank_line(e, count);
    for (int i = 0; i < count; i++) {
        buf_delete_line(&e->buf, e->row);
        if (e->row >= e->buf.num_lines) e->row = e->buf.num_lines - 1;
    }
    e->modified = 1;
}

static void paste_after(Editor *e) {
    if (e->clipboard_len == 0) return;
    if (e->clipboard_is_lines) {
        char *p = e->clipboard;
        int at = e->row + 1;
        while (*p) {
            char *nl = strchr(p, '\n');
            if (nl) *nl = '\0';
            buf_insert_line(&e->buf, at, p);
            at++;
            if (nl) p = nl + 1; else break;
        }
        e->row = at - 1;
        e->col = 0;
    } else {
        char *line = e->buf.lines[e->row];
        int len = (int)strlen(line);
        int clen = e->clipboard_len;
        if (len + clen < MAX_LINE_LEN) {
            memmove(&line[e->col + 1 + clen], &line[e->col + 1], len - e->col);
            memcpy(&line[e->col + 1], e->clipboard, clen);
            e->col += clen;
        }
    }
    e->modified = 1;
}

static void paste_before(Editor *e) {
    if (e->clipboard_len == 0) return;
    if (e->clipboard_is_lines) {
        char *p = e->clipboard;
        int at = e->row;
        while (*p) {
            char *nl = strchr(p, '\n');
            if (nl) *nl = '\0';
            buf_insert_line(&e->buf, at, p);
            at++;
            if (nl) p = nl + 1; else break;
        }
        e->col = 0;
    } else {
        char *line = e->buf.lines[e->row];
        int len = (int)strlen(line);
        int clen = e->clipboard_len;
        if (len + clen < MAX_LINE_LEN) {
            memmove(&line[e->col + clen], &line[e->col], len - e->col + 1);
            memcpy(&line[e->col], e->clipboard, clen);
            e->col += clen - 1;
        }
    }
    e->modified = 1;
}

static void search(Editor *e, const char *pattern, int dir) {
    if (!pattern[0]) return;
    strncpy(e->last_search, pattern, sizeof(e->last_search) - 1);
    e->last_search[sizeof(e->last_search) - 1] = '\0';
    e->last_search_dir = dir;
    int start = e->row;
    int r = e->row + dir;
    if (r < 0) r = e->buf.num_lines - 1;
    if (r >= e->buf.num_lines) r = 0;
    while (r != start) {
        if (strstr(e->buf.lines[r], pattern)) {
            e->row = r;
            char *found = strstr(e->buf.lines[r], pattern);
            e->col = (int)(found - e->buf.lines[r]);
            return;
        }
        r += dir;
        if (r < 0) r = e->buf.num_lines - 1;
        if (r >= e->buf.num_lines) r = 0;
    }
    if (strstr(e->buf.lines[start], pattern)) {
        char *found = strstr(e->buf.lines[start], pattern);
        int new_col = (int)(found - e->buf.lines[start]);
        if (new_col != e->col || dir > 0) {
            e->col = new_col;
            return;
        }
    }
    snprintf(e->msg, MSG_SIZE, "Pattern not found: %s", pattern);
}

static void search_next(Editor *e, int dir) {
    if (e->last_search[0]) search(e, e->last_search, dir);
}

void handle_command(Editor *e) {
    char *cmd = e->cmd_buf;
    while (isspace((unsigned char)*cmd)) cmd++;
    if (!cmd[0]) { e->mode = MODE_NORMAL; return; }
    if (strcmp(cmd, "q") == 0) {
        if (e->modified) {
            snprintf(e->msg, MSG_SIZE, "E37: No write since last change");
            e->mode = MODE_NORMAL; e->cmd_len = 0; return;
        }
        e->quit = 1; return;
    }
    if (strcmp(cmd, "q!") == 0) { e->quit = 1; return; }
    if (strcmp(cmd, "w") == 0) { editor_save(e); e->mode = MODE_NORMAL; e->cmd_len = 0; return; }
    if (strcmp(cmd, "wq") == 0 || strcmp(cmd, "x") == 0) { editor_save(e); e->quit = 1; return; }
    if (strncmp(cmd, "w ", 2) == 0) { editor_save_as(e, cmd + 2); e->mode = MODE_NORMAL; e->cmd_len = 0; return; }
    if (cmd[0] == '/' || cmd[0] == '?') {
        search(e, cmd + 1, cmd[0] == '/' ? 1 : -1);
        e->mode = MODE_NORMAL; e->cmd_len = 0; return;
    }
    if (strncmp(cmd, "set filetype=", 13) == 0) {
        plugin_set_filetype(&e->plugins, cmd + 13);
        snprintf(e->msg, MSG_SIZE, "filetype=%s", e->plugins.filetype);
        e->mode = MODE_NORMAL; e->cmd_len = 0; return;
    }
    if (strncmp(cmd, "set syntax=", 11) == 0) {
        plugin_set_syntax(&e->plugins, cmd + 11);
        snprintf(e->msg, MSG_SIZE, "syntax=%s", e->plugins.syntax);
        e->mode = MODE_NORMAL; e->cmd_len = 0; return;
    }
    if (strncmp(cmd, "%s/", 3) == 0) {
        undo_push(e);
        char *slash1 = cmd + 3;
        char *slash2 = strchr(slash1, '/');
        if (slash2) {
            *slash2 = '\0';
            char *replacement = slash2 + 1;
            char *slash3 = strchr(replacement, '/');
            int global = 0;
            if (slash3) { *slash3 = '\0'; if (slash3[1] == 'g') global = 1; }
            for (int i = 0; i < e->buf.num_lines; i++) {
                int replaced = 1;
                while (replaced) {
                    char *found = strstr(e->buf.lines[i], slash1);
                    if (found) {
                        char tmp[MAX_LINE_LEN];
                        int pos = (int)(found - e->buf.lines[i]);
                        strncpy(tmp, e->buf.lines[i], pos);
                        tmp[pos] = '\0';
                        strcat(tmp, replacement);
                        strcat(tmp, found + strlen(slash1));
                        strncpy(e->buf.lines[i], tmp, MAX_LINE_LEN - 1);
                        e->buf.lines[i][MAX_LINE_LEN - 1] = '\0';
                        e->modified = 1;
                    }
                    replaced = (found && global) ? 1 : 0;
                    if (!global) break;
                }
            }
        }
        e->mode = MODE_NORMAL; e->cmd_len = 0; return;
    }
    snprintf(e->msg, MSG_SIZE, "E492: Not an editor command: %s", cmd);
    e->mode = MODE_NORMAL; e->cmd_len = 0;
}

void handle_insert(Editor *e, int ch) {
    switch (ch) {
    case 27:
        e->mode = MODE_NORMAL;
        e->insert_undo_done = 0;
        if (e->col > 0) e->col--;
        break;
    case 127:
        if (!e->insert_undo_done) { undo_push(e); e->insert_undo_done = 1; }
        if (e->col > 0) {
            e->col--;
            delete_char(e);
        } else if (e->row > 0) {
            int prev_len = buf_line_len(&e->buf, e->row - 1);
            if (prev_len + buf_line_len(&e->buf, e->row) < MAX_LINE_LEN) {
                strcat(e->buf.lines[e->row - 1], e->buf.lines[e->row]);
            }
            buf_delete_line(&e->buf, e->row);
            e->row--;
            e->col = prev_len;
            e->modified = 1;
        }
        break;
    case 10: case 13: {
        if (!e->insert_undo_done) { undo_push(e); e->insert_undo_done = 1; }
        char *line = e->buf.lines[e->row];
        buf_insert_line(&e->buf, e->row + 1, line + e->col);
        line[e->col] = '\0';
        e->row++;
        e->col = 0;
        e->modified = 1;
        break;
    }
    case 9: {
        if (!e->insert_undo_done) { undo_push(e); e->insert_undo_done = 1; }
        char *line = e->buf.lines[e->row];
        int len = (int)strlen(line);
        if (len + 4 < MAX_LINE_LEN) {
            memmove(&line[e->col + 4], &line[e->col], len - e->col + 1);
            memset(&line[e->col], ' ', 4);
            e->col += 4;
            e->modified = 1;
        }
        break;
    }
    default:
        if (ch >= 32 && ch < 127) {
            if (!e->insert_undo_done) { undo_push(e); e->insert_undo_done = 1; }
            insert_char(e, ch);
        }
        break;
    }
}

void handle_normal(Editor *e, int ch) {
    e->msg[0] = '\0';

    if (e->pending_r) {
        e->pending_r = 0;
        if (ch >= 32 && ch < 127) {
            char *line = e->buf.lines[e->row];
            if (e->col < (int)strlen(line)) {
                undo_push(e);
                line[e->col] = (char)ch;
                e->modified = 1;
            }
        }
        clamp_cursor(e); adjust_scroll(e);
        return;
    }
    if (e->pending_f) {
        e->pending_f = 0;
        if (ch >= 32 && ch < 127) {
            char *line = e->buf.lines[e->row];
            char *found = strchr(line + e->col + 1, ch);
            if (found) e->col = (int)(found - line);
        }
        clamp_cursor(e); adjust_scroll(e);
        return;
    }
    if (e->pending_F) {
        e->pending_F = 0;
        if (ch >= 32 && ch < 127) {
            char *line = e->buf.lines[e->row];
            for (int i = e->col - 1; i >= 0; i--) {
                if (line[i] == ch) { e->col = i; break; }
            }
        }
        clamp_cursor(e); adjust_scroll(e);
        return;
    }
    if (e->pending_c) {
        e->pending_c = 0;
        if (ch == 'c') {
            undo_push(e);
            e->clipboard_is_lines = 1;
            e->clipboard_len = 0;
            strncpy(e->clipboard, e->buf.lines[e->row], CLIPBOARD_MAX - 1);
            e->clipboard_len = (int)strlen(e->buf.lines[e->row]);
            e->buf.lines[e->row][0] = '\0';
            e->col = 0;
            e->mode = MODE_INSERT;
            e->modified = 1;
            e->insert_undo_done = 1;
        }
        clamp_cursor(e); adjust_scroll(e);
        return;
    }

    int count = e->repeat_count > 0 ? e->repeat_count : 1;
    if (ch >= '1' && ch <= '9' && !e->pending_d && !e->pending_y && !e->pending_g) {
        e->repeat_count = e->repeat_count * 10 + (ch - '0');
        return;
    }
    if (ch == '0' && e->repeat_count > 0) {
        e->repeat_count = e->repeat_count * 10;
        return;
    }

    if (e->pending_g) {
        e->pending_g = 0;
        switch (ch) {
        case 'g': e->row = 0; e->col = 0; break;
        case 'G': {
            int target = e->repeat_count > 0 ? e->repeat_count - 1 : e->buf.num_lines - 1;
            if (target >= e->buf.num_lines) target = e->buf.num_lines - 1;
            e->row = target; e->col = 0;
            break;
        }
        case 'd': e->row = 0; e->col = 0; e->scroll_row = 0; break;
        case 'u': e->row = e->buf.num_lines - 1; e->col = 0; break;
        }
        e->repeat_count = 0;
        clamp_cursor(e); adjust_scroll(e);
        return;
    }
    if (e->pending_d) {
        e->pending_d = 0;
        undo_push(e);
        switch (ch) {
        case 'd': delete_line(e, count); break;
        case 'w': {
            char *line = e->buf.lines[e->row];
            int len = (int)strlen(line);
            int start = e->col;
            while (start < len && isspace((unsigned char)line[start])) start++;
            int end = start;
            while (end < len && !isspace((unsigned char)line[end])) end++;
            while (end < len && isspace((unsigned char)line[end])) end++;
            e->clipboard_is_lines = 0;
            int wlen = end - e->col;
            memcpy(e->clipboard, line + e->col, wlen);
            e->clipboard[wlen] = '\0';
            e->clipboard_len = wlen;
            memmove(&line[e->col], &line[end], len - end + 1);
            e->modified = 1;
            break;
        }
        }
        e->repeat_count = 0;
        clamp_cursor(e); adjust_scroll(e);
        return;
    }
    if (e->pending_y) {
        e->pending_y = 0;
        switch (ch) {
        case 'y': yank_line(e, count); break;
        case 'w': {
            char *line = e->buf.lines[e->row];
            int len = (int)strlen(line);
            int start = e->col;
            while (start < len && isspace((unsigned char)line[start])) start++;
            int end = start;
            while (end < len && !isspace((unsigned char)line[end])) end++;
            e->clipboard_is_lines = 0;
            int wlen = end - e->col;
            memcpy(e->clipboard, line + e->col, wlen);
            e->clipboard[wlen] = '\0';
            e->clipboard_len = wlen;
            break;
        }
        }
        e->repeat_count = 0;
        clamp_cursor(e); adjust_scroll(e);
        return;
    }

    switch (ch) {
    case 'h': e->col -= count; break;
    case 'j': e->row += count; break;
    case 'k': e->row -= count; break;
    case 'l': e->col += count; break;
    case 'i':
        undo_push(e); e->mode = MODE_INSERT; e->insert_undo_done = 1; break;
    case 'I':
        undo_push(e); e->col = 0; e->mode = MODE_INSERT; e->insert_undo_done = 1; break;
    case 'a':
        undo_push(e);
        if (buf_line_len(&e->buf, e->row) > 0) e->col++;
        e->mode = MODE_INSERT; e->insert_undo_done = 1; break;
    case 'A':
        undo_push(e); e->col = buf_line_len(&e->buf, e->row);
        e->mode = MODE_INSERT; e->insert_undo_done = 1; break;
    case 'o':
        undo_push(e); buf_insert_line(&e->buf, e->row + 1, "");
        e->row++; e->col = 0; e->mode = MODE_INSERT;
        e->modified = 1; e->insert_undo_done = 1; break;
    case 'O':
        undo_push(e); buf_insert_line(&e->buf, e->row, "");
        e->col = 0; e->mode = MODE_INSERT;
        e->modified = 1; e->insert_undo_done = 1; break;
    case 'x':
        undo_push(e);
        for (int i = 0; i < count; i++) delete_char(e);
        break;
    case 'X':
        undo_push(e);
        if (e->col > 0) {
            e->col--;
            for (int i = 0; i < count && e->col >= 0; i++) {
                delete_char(e);
                if (i < count - 1 && e->col > 0) e->col--;
            }
        }
        break;
    case 'd': e->pending_d = 1; return;
    case 'y': e->pending_y = 1; return;
    case 'p':
        undo_push(e);
        for (int i = 0; i < count; i++) paste_after(e);
        break;
    case 'P':
        undo_push(e);
        for (int i = 0; i < count; i++) paste_before(e);
        break;
    case 'u':
        if (!undo_pop(e)) snprintf(e->msg, MSG_SIZE, "Already at oldest change");
        break;
    case 'r': e->pending_r = 1; return;
    case 'J':
        undo_push(e);
        for (int i = 0; i < count; i++) join_line(e);
        break;
    case 'w': {
        for (int c = 0; c < count; c++) {
            char *line = e->buf.lines[e->row];
            int len = (int)strlen(line);
            if (e->col < len) {
                while (e->col < len && !isspace((unsigned char)line[e->col])) e->col++;
                while (e->col < len && isspace((unsigned char)line[e->col])) e->col++;
            } else if (e->row < e->buf.num_lines - 1) {
                e->row++; e->col = 0;
            }
        }
        break;
    }
    case 'b': {
        for (int c = 0; c < count; c++) {
            char *line = e->buf.lines[e->row];
            if (e->col > 0) {
                e->col--;
                while (e->col > 0 && isspace((unsigned char)line[e->col])) e->col--;
                while (e->col > 0 && !isspace((unsigned char)line[e->col - 1])) e->col--;
            } else if (e->row > 0) {
                e->row--;
                e->col = buf_line_len(&e->buf, e->row);
                if (e->col > 0) e->col--;
            }
        }
        break;
    }
    case 'e': {
        for (int c = 0; c < count; c++) {
            char *line = e->buf.lines[e->row];
            int len = (int)strlen(line);
            if (e->col < len - 1) {
                e->col++;
                while (e->col < len - 1 && !isspace((unsigned char)line[e->col])) e->col++;
            } else if (e->row < e->buf.num_lines - 1) {
                e->row++; e->col = 0;
            }
        }
        break;
    }
    case '0': e->col = 0; break;
    case '$':
        e->col = buf_line_len(&e->buf, e->row) - 1;
        if (e->col < 0) e->col = 0;
        break;
    case '^': {
        char *line = e->buf.lines[e->row];
        int len = (int)strlen(line);
        e->col = 0;
        while (e->col < len && isspace((unsigned char)line[e->col])) e->col++;
        if (e->col >= len) e->col = 0;
        break;
    }
    case 'G': e->row = e->buf.num_lines - 1; e->col = 0; break;
    case 'g': e->pending_g = 1; return;
    case 'H': e->row = e->scroll_row; e->col = 0; break;
    case 'M': e->row = e->scroll_row + (e->screen_rows - 2) / 2; e->col = 0; break;
    case 'L':
        e->row = e->scroll_row + e->screen_rows - 3;
        if (e->row >= e->buf.num_lines) e->row = e->buf.num_lines - 1;
        e->col = 0; break;
    case 'f': e->pending_f = 1; return;
    case 'F': e->pending_F = 1; return;
    case '{':
        if (e->row > 0) {
            e->row--;
            while (e->row > 0 && e->buf.lines[e->row][0] != '\0') e->row--;
        }
        e->col = 0; break;
    case '}':
        if (e->row < e->buf.num_lines - 1) {
            e->row++;
            while (e->row < e->buf.num_lines - 1 && e->buf.lines[e->row][0] != '\0') e->row++;
        }
        e->col = 0; break;
    case '%': {
        char *line = e->buf.lines[e->row];
        char ch_at = line[e->col];
        char *pairs = "(){}[]";
        char *p = strchr(pairs, ch_at);
        if (p) {
            int open_idx = (int)(p - pairs);
            char match = pairs[open_idx ^ 1];
            int dir = (open_idx % 2 == 0) ? 1 : -1;
            int depth = 1;
            int r = e->row, c = e->col + dir;
            while (r >= 0 && r < e->buf.num_lines) {
                char *l = e->buf.lines[r];
                int ll = (int)strlen(l);
                while (c >= 0 && c < ll) {
                    if (l[c] == ch_at) depth++;
                    if (l[c] == match) depth--;
                    if (depth == 0) { e->row = r; e->col = c; goto done_pct; }
                    c += dir;
                }
                r += dir;
                if (r >= 0 && r < e->buf.num_lines) {
                    if (dir > 0) c = 0; else c = (int)strlen(e->buf.lines[r]) - 1;
                }
            }
        }
        done_pct: break;
    }
    case 'n': search_next(e, e->last_search_dir); break;
    case 'N': search_next(e, -e->last_search_dir); break;
    case '/': e->mode = MODE_COMMAND; e->cmd_len = 0; e->cmd_buf[0] = '/'; e->cmd_len = 1; return;
    case '?': e->mode = MODE_COMMAND; e->cmd_len = 0; e->cmd_buf[0] = '?'; e->cmd_len = 1; return;
    case ':': e->mode = MODE_COMMAND; e->cmd_len = 0; e->cmd_buf[0] = '\0'; return;
    case CTRL('f'):
        e->scroll_row += e->screen_rows - 2; e->row = e->scroll_row; break;
    case CTRL('b'):
        e->scroll_row -= e->screen_rows - 2;
        if (e->scroll_row < 0) e->scroll_row = 0;
        e->row = e->scroll_row + e->screen_rows - 3; break;
    case CTRL('d'):
        e->scroll_row += (e->screen_rows - 2) / 2;
        e->row = e->scroll_row + (e->screen_rows - 2) / 2; break;
    case CTRL('u'):
        e->scroll_row -= (e->screen_rows - 2) / 2;
        if (e->scroll_row < 0) e->scroll_row = 0;
        e->row = e->scroll_row + (e->screen_rows - 2) / 2; break;
    case CTRL('e'):
        if (e->scroll_row < e->buf.num_lines - 1) e->scroll_row++; break;
    case CTRL('y'):
        if (e->scroll_row > 0) e->scroll_row--; break;
    case CTRL('g'):
        snprintf(e->msg, MSG_SIZE, "\"%s\" line %d of %d --%d%%--",
                 e->filename, e->row + 1, e->buf.num_lines,
                 e->buf.num_lines > 0 ? (e->row + 1) * 100 / e->buf.num_lines : 0);
        break;
    case '~': {
        undo_push(e);
        char *line = e->buf.lines[e->row];
        for (int i = 0; i < count && e->col < (int)strlen(line); i++) {
            if (islower((unsigned char)line[e->col]))
                line[e->col] = (char)toupper((unsigned char)line[e->col]);
            else if (isupper((unsigned char)line[e->col]))
                line[e->col] = (char)tolower((unsigned char)line[e->col]);
            e->col++;
        }
        if (e->col > 0) e->col--;
        e->modified = 1;
        break;
    }
    case '.': break;
    case 'c': e->pending_c = 1; return;
    case 's':
        undo_push(e); delete_char(e);
        e->mode = MODE_INSERT; e->insert_undo_done = 1; break;
    case 'S':
        undo_push(e); e->buf.lines[e->row][0] = '\0'; e->col = 0;
        e->mode = MODE_INSERT; e->modified = 1; e->insert_undo_done = 1; break;
    case CTRL('l'): break;
    }
    e->repeat_count = 0;
    clamp_cursor(e);
    adjust_scroll(e);
}

void handle_command_mode(Editor *e, int ch) {
    if (ch == 27) { e->mode = MODE_NORMAL; e->cmd_len = 0; return; }
    if (ch == 10 || ch == 13) {
        e->cmd_buf[e->cmd_len] = '\0';
        char *cmd = e->cmd_buf;
        if (cmd[0] == '/' || cmd[0] == '?') {
            char dir = cmd[0];
            char pattern[CMD_BUF_SIZE];
            strncpy(pattern, cmd + 1, CMD_BUF_SIZE - 1);
            pattern[CMD_BUF_SIZE - 1] = '\0';
            e->mode = MODE_NORMAL; e->cmd_len = 0;
            search(e, pattern, dir == '/' ? 1 : -1);
            return;
        }
        handle_command(e);
        e->cmd_len = 0;
        return;
    }
    if (ch == 127) {
        if (e->cmd_len > 0) { e->cmd_len--; e->cmd_buf[e->cmd_len] = '\0'; }
        else { e->mode = MODE_NORMAL; }
        return;
    }
    if (ch >= 32 && ch < 127 && e->cmd_len < CMD_BUF_SIZE - 1) {
        e->cmd_buf[e->cmd_len++] = (char)ch;
        e->cmd_buf[e->cmd_len] = '\0';
    }
}

void editor_process(Editor *e, int ch) {
    e->msg[0] = '\0';
    switch (e->mode) {
    case MODE_NORMAL:  handle_normal(e, ch);  break;
    case MODE_INSERT:  handle_insert(e, ch);  break;
    case MODE_COMMAND: handle_command_mode(e, ch); break;
    }
    clamp_cursor(e);
    adjust_scroll(e);
}
