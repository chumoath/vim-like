#include "editor.h"
#include <string.h>
#include <ctype.h>

static const char *c_keywords[] = {
    "auto","break","case","char","const","continue","default","do",
    "double","else","enum","extern","float","for","goto","if",
    "inline","int","long","register","restrict","return","short",
    "signed","sizeof","static","struct","switch","typedef","union",
    "unsigned","void","volatile","while","_Bool","_Complex","_Imaginary",
    NULL
};

static const char *c_types[] = {
    "struct","union","enum","typedef","void","char","short","int","long",
    "float","double","unsigned","signed","const","volatile","static",
    "extern","inline","register","restrict","_Bool","_Complex","_Imaginary",
    NULL
};

static int is_word_char(char c) {
    return isalnum((unsigned char)c) || c == '_';
}

static int match_word(const char *line, int pos, const char *word) {
    int wlen = (int)strlen(word);
    if (pos + wlen > (int)strlen(line)) return 0;
    if (strncmp(line + pos, word, wlen) != 0) return 0;
    if (pos > 0 && is_word_char(line[pos - 1])) return 0;
    if (is_word_char(line[pos + wlen])) return 0;
    return 1;
}

static void add_seg(HlLine *hl, int start, int len, HlKind kind) {
    if (hl->count >= MAX_HL_SEGMENTS) return;
    if (len <= 0) return;
    hl->segs[hl->count].start = start;
    hl->segs[hl->count].len = len;
    hl->segs[hl->count].kind = kind;
    hl->count++;
}

static int is_in_seg(HlLine *hl, int pos) {
    for (int i = 0; i < hl->count; i++) {
        if (pos >= hl->segs[i].start && pos < hl->segs[i].start + hl->segs[i].len)
            return 1;
    }
    return 0;
}

int c_plugin_match(const char *filename, const char *first_line) {
    (void)first_line;
    int len = (int)strlen(filename);
    if (len > 2 && strcmp(filename + len - 2, ".c") == 0) return 1;
    if (len > 2 && strcmp(filename + len - 2, ".h") == 0) return 1;
    return 0;
}

void c_plugin_syntax_line(const char *line, int line_num, HlLine *hl) {
    (void)line_num;
    hl->count = 0;
    int len = (int)strlen(line);
    if (len == 0) return;

    if (len >= 2 && line[0] == '/' && line[1] == '/') {
        add_seg(hl, 0, len, HL_COMMENT);
        return;
    }

    if (len >= 2 && line[0] == '/' && line[1] == '*') {
        int end = len;
        for (int i = 2; i < len - 1; i++) {
            if (line[i] == '*' && line[i + 1] == '/') { end = i + 2; break; }
        }
        add_seg(hl, 0, end, HL_COMMENT);
        return;
    }

    if (line[0] == '#') {
        add_seg(hl, 0, len, HL_PREPROC);
        return;
    }

    for (int i = 0; i < len; i++) {
        if (is_in_seg(hl, i)) continue;

        if (line[i] == '"') {
            int start = i;
            int j = i + 1;
            while (j < len && line[j] != '"') {
                if (line[j] == '\\' && j + 1 < len) j++;
                j++;
            }
            if (j < len) j++;
            add_seg(hl, start, j - start, HL_STRING);
            i = j - 1;
            continue;
        }

        if (line[i] == '\'') {
            int start = i;
            int j = i + 1;
            while (j < len && line[j] != '\'') {
                if (line[j] == '\\' && j + 1 < len) j++;
                j++;
            }
            if (j < len) j++;
            add_seg(hl, start, j - start, HL_STRING);
            i = j - 1;
            continue;
        }

        if (line[i] == '/' && i + 1 < len && line[i + 1] == '/') {
            add_seg(hl, i, len - i, HL_COMMENT);
            break;
        }

        if (line[i] == '/' && i + 1 < len && line[i + 1] == '*') {
            int end = len;
            for (int k = i + 2; k < len - 1; k++) {
                if (line[k] == '*' && line[k + 1] == '/') { end = k + 2; break; }
            }
            add_seg(hl, i, end - i, HL_COMMENT);
            i = end - 1;
            continue;
        }

        if (isdigit((unsigned char)line[i]) && (i == 0 || !is_word_char(line[i - 1]))) {
            int start = i;
            while (i < len && (isdigit((unsigned char)line[i]) || line[i] == 'x' || line[i] == 'X' ||
                               (line[i] >= 'a' && line[i] <= 'f') || (line[i] >= 'A' && line[i] <= 'F')))
                i++;
            add_seg(hl, start, i - start, HL_NUMBER);
            i--;
            continue;
        }

        if (isalpha((unsigned char)line[i]) || line[i] == '_') {
            int is_type = 0;
            for (int k = 0; c_types[k]; k++) {
                if (match_word(line, i, c_types[k])) {
                    int wlen = (int)strlen(c_types[k]);
                    add_seg(hl, i, wlen, HL_TYPE);
                    i += wlen - 1;
                    is_type = 1;
                    break;
                }
            }
            if (is_type) continue;

            int is_kw = 0;
            for (int k = 0; c_keywords[k]; k++) {
                if (match_word(line, i, c_keywords[k])) {
                    int wlen = (int)strlen(c_keywords[k]);
                    add_seg(hl, i, wlen, HL_KEYWORD);
                    i += wlen - 1;
                    is_kw = 1;
                    break;
                }
            }
            if (is_kw) continue;

            int start = i;
            while (i < len && is_word_char(line[i])) i++;
            int wlen = i - start;
            if (i < len && line[i] == '(') {
                add_seg(hl, start, wlen, HL_FUNC);
            }
            i--;
            continue;
        }
    }
}

int c_plugin_register(PluginManager *pm) {
    return plugin_register(pm, "c_syntax", "c", c_plugin_match, c_plugin_syntax_line);
}
