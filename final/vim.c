#include "editor.h"
#include <ncurses.h>
#include <string.h>
#include <unistd.h>

static void draw_screen(Editor *e) {
    erase();
    int editor_rows = e->screen_rows - 2;
    for (int i = 0; i < editor_rows; i++) {
        int frow = e->scroll_row + i;
        if (frow >= 0 && frow < e->buf.num_lines) {
            int line_len = (int)strlen(e->buf.lines[frow]);
            int start = e->scroll_col;
            int vis_len = line_len - start;
            if (vis_len > e->screen_cols - 1) vis_len = e->screen_cols - 1;
            if (vis_len > 0)
                mvprintw(i, 0, "%s", e->buf.lines[frow] + start);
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
    printw(" %s%s  %d,%d  %dL", e->filename, e->modified ? " [+]" : "",
           e->row + 1, e->col + 1, e->buf.num_lines);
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
