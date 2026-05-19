#include "editor.h"
#include <ncurses.h>
#include <string.h>
#include <unistd.h>

static int hl_kind_color(HlKind kind) {
    switch (kind) {
    case HL_KEYWORD:  return COLOR_RED;
    case HL_TYPE:     return COLOR_GREEN;
    case HL_STRING:   return COLOR_YELLOW;
    case HL_COMMENT:  return COLOR_BLUE;
    case HL_NUMBER:   return COLOR_MAGENTA;
    case HL_PREPROC:  return COLOR_CYAN;
    case HL_FUNC:     return COLOR_RED;
    case HL_OPERATOR: return COLOR_WHITE;
    case HL_IDENTIFIER: return COLOR_WHITE;
    case HL_CONSTANT: return COLOR_MAGENTA;
    default:          return COLOR_WHITE;
    }
}

static void draw_screen(Editor *e) {
    erase();
    int editor_rows = e->screen_rows - 2;
    int has_colors = (e->plugins.active_plugin >= 0);

    for (int i = 0; i < editor_rows; i++) {
        int frow = e->scroll_row + i;
        if (frow >= 0 && frow < e->buf.num_lines) {
            int line_len = (int)strlen(e->buf.lines[frow]);
            int start = e->scroll_col;
            int vis_len = line_len - start;
            if (vis_len > e->screen_cols - 1) vis_len = e->screen_cols - 1;

            if (has_colors && vis_len > 0) {
                HlLine hl;
                plugin_highlight_line(&e->plugins, e->buf.lines[frow], frow, &hl);
                int col = 0;
                int seg_i = 0;
                for (int c = start; c < line_len && col < e->screen_cols - 1; c++) {
                    int attr = A_NORMAL;
                    if (seg_i < hl.count) {
                        while (seg_i < hl.count - 1 && c >= hl.segs[seg_i].start + hl.segs[seg_i].len)
                            seg_i++;
                        if (c >= hl.segs[seg_i].start && c < hl.segs[seg_i].start + hl.segs[seg_i].len) {
                            int color = hl_kind_color(hl.segs[seg_i].kind);
                            attr = COLOR_PAIR(color + 1);
                        }
                    }
                    mvaddch(i, col, (unsigned char)e->buf.lines[frow][c] | attr);
                    col++;
                }
            } else if (vis_len > 0) {
                mvprintw(i, 0, "%s", e->buf.lines[frow] + start);
            }
        }
        clrtoeol();
    }

    attron(A_REVERSE);
    move(e->screen_rows - 2, 0);
    for (int i = 0; i < e->screen_cols; i++) addch(' ');
    attroff(A_REVERSE);
    int crow = e->row - e->scroll_row;
    int ccol = e->col - e->scroll_col;
    if (crow >= 0 && crow < editor_rows && ccol >= 0 && ccol < e->screen_cols)
        mvchgat(crow, ccol, 1, A_REVERSE, 0, NULL);
    move(e->screen_rows - 2, 0);
    attron(A_REVERSE);
    if (e->mode == MODE_NORMAL)
        printw(" NORMAL ");
    else if (e->mode == MODE_INSERT)
        printw(" INSERT ");
    else
        printw(" COMMAND ");
    printw(" %s%s", e->filename, e->modified ? " [+]" : "");
    if (e->plugins.filetype[0])
        printw(" [%s]", e->plugins.filetype);
    printw("  %d,%d  %dL", e->row + 1, e->col + 1, e->buf.num_lines);
    clrtoeol();
    attroff(A_REVERSE);
    if (e->msg[0]) {
        mvprintw(e->screen_rows - 1, 0, "%s", e->msg);
        clrtoeol();
    }
    if (e->mode == MODE_COMMAND) {
        mvprintw(e->screen_rows - 1, 0, ":%s", e->cmd_buf);
        clrtoeol();
        move(e->screen_rows - 1, e->cmd_len + 1);
    } else {
        int vr = e->row - e->scroll_row;
        int vc = e->col - e->scroll_col;
        if (vr >= 0 && vr < editor_rows && vc >= 0)
            move(vr, vc);
    }
    refresh();
}

int main(int argc, char *argv[]) {
    Editor e;
    const char *filename = (argc > 1) ? argv[1] : NULL;
    editor_init(&e, filename);
    editor_load(&e);
    initscr();
    raw();
    noecho();
    keypad(stdscr, TRUE);
    set_escdelay(25);
    if (has_colors()) {
        start_color();
        for (int i = 0; i < 8; i++)
            init_pair(i + 1, i, COLOR_BLACK);
    }
    e.screen_rows = LINES;
    e.screen_cols = COLS;
    clamp_cursor(&e);
    adjust_scroll(&e);
    while (!e.quit) {
        e.screen_rows = LINES;
        e.screen_cols = COLS;
        draw_screen(&e);
        int ch = getch();
        editor_process(&e, ch);
    }
    editor_free(&e);
    endwin();
    return 0;
}
