#include "editor.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>

static HlKind group_to_hlkind(const char *group) {
    if (strstr(group, "Statement") || strstr(group, "Keyword") ||
        strstr(group, "Conditional") || strstr(group, "Repeat"))
        return HL_KEYWORD;
    if (strstr(group, "Type"))
        return HL_TYPE;
    if (strstr(group, "String"))
        return HL_STRING;
    if (strstr(group, "Comment"))
        return HL_COMMENT;
    if (strstr(group, "Number") || strstr(group, "Float"))
        return HL_NUMBER;
    if (strstr(group, "PreProc") || strstr(group, "Include") ||
        strstr(group, "Define") || strstr(group, "Macro"))
        return HL_PREPROC;
    if (strstr(group, "Function"))
        return HL_FUNC;
    if (strstr(group, "Constant") || strstr(group, "Operator"))
        return HL_OPERATOR;
    return HL_IDENTIFIER;
}

static int color_from_name(const char *name) {
    if (strcmp(name, "black") == 0)   return 0;
    if (strcmp(name, "red") == 0)     return 1;
    if (strcmp(name, "green") == 0)   return 2;
    if (strcmp(name, "yellow") == 0)  return 3;
    if (strcmp(name, "blue") == 0)    return 4;
    if (strcmp(name, "magenta") == 0) return 5;
    if (strcmp(name, "cyan") == 0)    return 6;
    if (strcmp(name, "white") == 0)   return 7;
    return -1;
}

void vim_plugin_def_init(VimPluginDef *def) {
    memset(def, 0, sizeof(VimPluginDef));
}

int vim_parse_syntax_keyword(VimPluginDef *def, const char *line) {
    if (def->rule_count >= VIM_RULE_MAX) return 0;
    const char *p = line;
    while (*p && isspace((unsigned char)*p)) p++;
    if (strncmp(p, "syntax", 6) != 0) return 0;
    p += 6; while (*p && isspace((unsigned char)*p)) p++;
    if (strncmp(p, "keyword", 7) != 0) return 0;
    p += 7; while (*p && isspace((unsigned char)*p)) p++;
    VimSyntaxRule *r = &def->rules[def->rule_count];
    r->type = VIM_RULE_KEYWORD;
    int gi = 0;
    while (*p && !isspace((unsigned char)*p) && gi < VIM_GROUP_MAX - 1)
        r->group[gi++] = *p++;
    r->group[gi] = '\0';
    r->hl_kind = group_to_hlkind(r->group);
    r->keyword_count = 0;
    while (*p && r->keyword_count < 8) {
        while (*p && isspace((unsigned char)*p)) p++;
        if (!*p) break;
        int ki = 0;
        while (*p && !isspace((unsigned char)*p) && ki < 63)
            r->keywords[r->keyword_count][ki++] = *p++;
        r->keywords[r->keyword_count][ki] = '\0';
        r->keyword_count++;
    }
    def->rule_count++;
    return 1;
}

int vim_parse_syntax_match(VimPluginDef *def, const char *line) {
    if (def->rule_count >= VIM_RULE_MAX) return 0;
    const char *p = line;
    while (*p && isspace((unsigned char)*p)) p++;
    if (strncmp(p, "syntax", 6) != 0) return 0;
    p += 6; while (*p && isspace((unsigned char)*p)) p++;
    if (strncmp(p, "match", 5) != 0) return 0;
    p += 5; while (*p && isspace((unsigned char)*p)) p++;
    VimSyntaxRule *r = &def->rules[def->rule_count];
    r->type = VIM_RULE_MATCH;
    int gi = 0;
    while (*p && !isspace((unsigned char)*p) && gi < VIM_GROUP_MAX - 1)
        r->group[gi++] = *p++;
    r->group[gi] = '\0';
    r->hl_kind = group_to_hlkind(r->group);
    while (*p && isspace((unsigned char)*p)) p++;
    if (*p == '/') {
        p++;
        int pi = 0;
        while (*p && *p != '/' && pi < VIM_PATTERN_MAX - 1)
            r->pattern[pi++] = *p++;
        r->pattern[pi] = '\0';
    }
    def->rule_count++;
    return 1;
}

int vim_parse_syntax_region(VimPluginDef *def, const char *line) {
    if (def->rule_count >= VIM_RULE_MAX) return 0;
    const char *p = line;
    while (*p && isspace((unsigned char)*p)) p++;
    if (strncmp(p, "syntax", 6) != 0) return 0;
    p += 6; while (*p && isspace((unsigned char)*p)) p++;
    if (strncmp(p, "region", 6) != 0) return 0;
    p += 6; while (*p && isspace((unsigned char)*p)) p++;
    VimSyntaxRule *r = &def->rules[def->rule_count];
    r->type = VIM_RULE_REGION;
    int gi = 0;
    while (*p && !isspace((unsigned char)*p) && gi < VIM_GROUP_MAX - 1)
        r->group[gi++] = *p++;
    r->group[gi] = '\0';
    r->hl_kind = group_to_hlkind(r->group);
    while (*p) {
        while (*p && isspace((unsigned char)*p)) p++;
        if (strncmp(p, "start=", 6) == 0) {
            p += 6; if (*p == '/') p++;
            int si = 0;
            while (*p && *p != '/' && si < VIM_PATTERN_MAX - 1)
                r->start_pat[si++] = *p++;
            r->start_pat[si] = '\0';
            if (*p == '/') p++;
        } else if (strncmp(p, "end=", 4) == 0) {
            p += 4; if (*p == '/') p++;
            int ei = 0;
            while (*p && *p != '/' && ei < VIM_PATTERN_MAX - 1)
                r->end_pat[ei++] = *p++;
            r->end_pat[ei] = '\0';
            if (*p == '/') p++;
        } else if (strncmp(p, "skip=", 5) == 0) {
            p += 5; if (*p == '/') p++;
            int si = 0;
            while (*p && *p != '/' && si < VIM_PATTERN_MAX - 1)
                r->skip_pat[si++] = *p++;
            r->skip_pat[si] = '\0';
            if (*p == '/') p++;
        } else {
            while (*p && !isspace((unsigned char)*p)) p++;
        }
    }
    def->rule_count++;
    return 1;
}

int vim_parse_highlight(VimPluginDef *def, const char *line) {
    if (def->group_count >= VIM_RULE_MAX) return 0;
    const char *p = line;
    while (*p && isspace((unsigned char)*p)) p++;
    if (strncmp(p, "hi", 2) != 0 && strncmp(p, "highlight", 9) != 0) return 0;
    if (strncmp(p, "hi", 2) == 0) p += 2;
    else p += 9;
    while (*p && isspace((unsigned char)*p)) p++;
    if (strncmp(p, "link", 4) == 0) return 0;
    VimHiGroup *g = &def->groups[def->group_count];
    int gi = 0;
    while (*p && !isspace((unsigned char)*p) && gi < VIM_GROUP_MAX - 1)
        g->group[gi++] = *p++;
    g->group[gi] = '\0';
    g->ctermfg = -1;
    g->ctermbg = -1;
    while (*p) {
        while (*p && isspace((unsigned char)*p)) p++;
        if (strncmp(p, "ctermfg=", 8) == 0) {
            p += 8;
            char cname[32]; int ci = 0;
            while (*p && !isspace((unsigned char)*p) && ci < 31) cname[ci++] = *p++;
            cname[ci] = '\0';
            g->ctermfg = color_from_name(cname);
        } else if (strncmp(p, "ctermbg=", 8) == 0) {
            p += 8;
            char cname[32]; int ci = 0;
            while (*p && !isspace((unsigned char)*p) && ci < 31) cname[ci++] = *p++;
            cname[ci] = '\0';
            g->ctermbg = color_from_name(cname);
        } else if (strncmp(p, "cterm=", 6) == 0) {
            p += 6;
            while (*p && !isspace((unsigned char)*p)) {
                if (strncmp(p, "bold", 4) == 0) g->cterm_bold = 1;
                if (strncmp(p, "italic", 6) == 0) g->cterm_italic = 1;
                if (strncmp(p, "underline", 9) == 0) g->cterm_underline = 1;
                while (*p && *p != ',' && !isspace((unsigned char)*p)) p++;
                if (*p == ',') p++;
            }
        } else {
            while (*p && !isspace((unsigned char)*p)) p++;
        }
    }
    def->group_count++;
    return 1;
}

int vim_parse_autocmd(PluginManager *pm, const char *line) {
    (void)pm; (void)line;
    return 0;
}

static int parse_vim_line(PluginManager *pm, VimPluginDef *def, const char *line) {
    const char *p = line;
    while (*p && isspace((unsigned char)*p)) p++;
    if (*p == '\0' || *p == '"') return 0;
    if (strncmp(p, "syntax", 6) == 0) {
        const char *q = p + 6;
        while (*q && isspace((unsigned char)*q)) q++;
        if (strncmp(q, "keyword", 7) == 0) return vim_parse_syntax_keyword(def, p);
        if (strncmp(q, "match", 5) == 0)   return vim_parse_syntax_match(def, p);
        if (strncmp(q, "region", 6) == 0)  return vim_parse_syntax_region(def, p);
    }
    if (strncmp(p, "hi ", 3) == 0 || strncmp(p, "highlight ", 10) == 0)
        return vim_parse_highlight(def, p);
    if (strncmp(p, "autocmd", 7) == 0)
        return vim_parse_autocmd(pm, p);
    return 0;
}

int vim_load_plugin_file(PluginManager *pm, const char *path) {
    FILE *f = fopen(path, "r");
    if (!f) return -1;
    VimPluginDef def;
    vim_plugin_def_init(&def);
    const char *base = strrchr(path, '/');
    base = base ? base + 1 : path;
    char ft[PLUGIN_FT_MAX];
    strncpy(ft, base, sizeof(ft) - 1);
    ft[sizeof(ft) - 1] = '\0';
    char *dot = strrchr(ft, '.');
    if (dot && strcmp(dot, ".vim") == 0) *dot = '\0';
    strncpy(def.filetype, ft, sizeof(def.filetype) - 1);
    char tmp[MAX_LINE_LEN];
    int parsed = 0;
    while (fgets(tmp, sizeof(tmp), f)) {
        int len = (int)strlen(tmp);
        if (len > 0 && tmp[len - 1] == '\n') tmp[len - 1] = '\0';
        if (vim_parse_syntax_keyword(&def, tmp) ||
            vim_parse_syntax_match(&def, tmp) ||
            vim_parse_syntax_region(&def, tmp) ||
            vim_parse_highlight(&def, tmp))
            parsed++;
    }
    fclose(f);
    if (parsed > 0) {
        vim_plugin_register_from_def(pm, &def);
    }
    return parsed;
}

int vim_load_plugin_dir(PluginManager *pm, const char *dirpath) {
    DIR *d = opendir(dirpath);
    if (!d) return 0;
    int loaded = 0;
    struct dirent *ent;
    while ((ent = readdir(d)) != NULL) {
        int len = (int)strlen(ent->d_name);
        if (len > 4 && strcmp(ent->d_name + len - 4, ".vim") == 0) {
            char path[VIM_PLUGIN_DIR_MAX];
            snprintf(path, sizeof(path), "%s/%s", dirpath, ent->d_name);
            if (vim_load_plugin_file(pm, path) > 0) loaded++;
        }
    }
    closedir(d);
    return loaded;
}

int vim_load_syntax_dir(PluginManager *pm, const char *dirpath, const char *filetype) {
    char path[VIM_PLUGIN_DIR_MAX];
    snprintf(path, sizeof(path), "%s/%s.vim", dirpath, filetype);
    struct stat st;
    if (stat(path, &st) == 0 && S_ISREG(st.st_mode)) {
        return vim_load_plugin_file(pm, path) > 0 ? 1 : 0;
    }
    return 0;
}

static void apply_rules_to_line(VimPluginDef *def, const char *line, HlLine *hl) {
    int len = (int)strlen(line);
    for (int ri = 0; ri < def->rule_count; ri++) {
        VimSyntaxRule *r = &def->rules[ri];
        if (r->type == VIM_RULE_KEYWORD) {
            for (int ki = 0; ki < r->keyword_count; ki++) {
                int klen = (int)strlen(r->keywords[ki]);
                for (int pos = 0; pos <= len - klen; pos++) {
                    if (pos > 0 && (isalnum((unsigned char)line[pos-1]) || line[pos-1] == '_')) continue;
                    if (pos + klen < len && (isalnum((unsigned char)line[pos+klen]) || line[pos+klen] == '_')) continue;
                    if (strncmp(line + pos, r->keywords[ki], klen) == 0) {
                        if (hl->count < MAX_HL_SEGMENTS) {
                            hl->segs[hl->count].start = pos;
                            hl->segs[hl->count].len = klen;
                            hl->segs[hl->count].kind = r->hl_kind;
                            hl->count++;
                        }
                    }
                }
            }
        }
    }
}

int vim_plugin_register_from_def(PluginManager *pm, VimPluginDef *def) {
    VimPluginDef *heap_def = malloc(sizeof(VimPluginDef));
    if (!heap_def) return -1;
    memcpy(heap_def, def, sizeof(VimPluginDef));
    char name[PLUGIN_NAME_MAX];
    snprintf(name, sizeof(name), "%s_syntax", def->filetype);
    return plugin_register(pm, name, def->filetype,
        c_plugin_match,
        (PluginSyntaxFn)(void*)heap_def);
}

int vim_generate_vim_file(VimPluginDef *def, const char *path) {
    FILE *f = fopen(path, "w");
    if (!f) return 0;
    fprintf(f, "\" Vim syntax file\n");
    fprintf(f, "\" Language: %s\n", def->filetype);
    fprintf(f, "\" Generated by vim-like editor plugin system\n\n");
    fprintf(f, "if exists(\"b:current_syntax\")\n");
    fprintf(f, "  finish\n");
    fprintf(f, "endif\n\n");
    for (int i = 0; i < def->rule_count; i++) {
        VimSyntaxRule *r = &def->rules[i];
        switch (r->type) {
        case VIM_RULE_KEYWORD:
            fprintf(f, "syntax keyword %s", r->group);
            for (int k = 0; k < r->keyword_count; k++)
                fprintf(f, " %s", r->keywords[k]);
            fprintf(f, "\n");
            break;
        case VIM_RULE_MATCH:
            fprintf(f, "syntax match %s /%s/\n", r->group, r->pattern);
            break;
        case VIM_RULE_REGION:
            fprintf(f, "syntax region %s", r->group);
            if (r->start_pat[0]) fprintf(f, " start=/%s/", r->start_pat);
            if (r->skip_pat[0])  fprintf(f, " skip=/%s/", r->skip_pat);
            if (r->end_pat[0])   fprintf(f, " end=/%s/", r->end_pat);
            fprintf(f, "\n");
            break;
        }
    }
    fprintf(f, "\n");
    for (int i = 0; i < def->group_count; i++) {
        VimHiGroup *g = &def->groups[i];
        fprintf(f, "hi %s", g->group);
        if (g->ctermfg >= 0) {
            const char *cnames[] = {"black","red","green","yellow","blue","magenta","cyan","white"};
            if (g->ctermfg < 8) fprintf(f, " ctermfg=%s", cnames[g->ctermfg]);
        }
        if (g->ctermbg >= 0) {
            const char *cnames[] = {"black","red","green","yellow","blue","magenta","cyan","white"};
            if (g->ctermbg < 8) fprintf(f, " ctermbg=%s", cnames[g->ctermbg]);
        }
        if (g->cterm_bold || g->cterm_italic || g->cterm_underline) {
            fprintf(f, " cterm=");
            int first = 1;
            if (g->cterm_bold)      { if (!first) fprintf(f, ","); fprintf(f, "bold"); first = 0; }
            if (g->cterm_italic)    { if (!first) fprintf(f, ","); fprintf(f, "italic"); first = 0; }
            if (g->cterm_underline) { if (!first) fprintf(f, ","); fprintf(f, "underline"); first = 0; }
        }
        fprintf(f, "\n");
    }
    fprintf(f, "\nlet b:current_syntax = \"%s\"\n", def->filetype);
    fclose(f);
    return 1;
}

int vim_plugin_auto_load(PluginManager *pm) {
    int loaded = 0;
    const char *home = getenv("HOME");
    if (!home) home = "/tmp";
    char path[VIM_PLUGIN_DIR_MAX];
    snprintf(path, sizeof(path), "%s/.vim/plugin", home);
    loaded += vim_load_plugin_dir(pm, path);
    snprintf(path, sizeof(path), "%s/.vim/syntax", home);
    struct stat st;
    if (stat(path, &st) == 0 && S_ISDIR(st.st_mode)) {
        loaded += vim_load_plugin_dir(pm, path);
    }
    snprintf(path, sizeof(path), "./vimfiles/plugin");
    if (stat(path, &st) == 0 && S_ISDIR(st.st_mode))
        loaded += vim_load_plugin_dir(pm, path);
    snprintf(path, sizeof(path), "./vimfiles/syntax");
    if (stat(path, &st) == 0 && S_ISDIR(st.st_mode))
        loaded += vim_load_plugin_dir(pm, path);
    return loaded;
}
