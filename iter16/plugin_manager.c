#include "editor.h"
#include <string.h>
#include <ctype.h>

void plugin_mgr_init(PluginManager *pm) {
    memset(pm, 0, sizeof(PluginManager));
    pm->count = 0;
    pm->filetype[0] = '\0';
    pm->syntax[0] = '\0';
    pm->active_plugin = -1;
}

int plugin_register(PluginManager *pm, const char *name, const char *filetype,
                    PluginMatchFn match, PluginSyntaxFn syntax_fn) {
    if (pm->count >= MAX_PLUGINS) return -1;
    Plugin *p = &pm->plugins[pm->count];
    strncpy(p->name, name, PLUGIN_NAME_MAX - 1);
    p->name[PLUGIN_NAME_MAX - 1] = '\0';
    strncpy(p->filetype, filetype, PLUGIN_FT_MAX - 1);
    p->filetype[PLUGIN_FT_MAX - 1] = '\0';
    p->match = match;
    p->syntax_line = syntax_fn;
    p->enabled = 1;
    p->data = NULL;
    return pm->count++;
}

int plugin_detect_filetype(PluginManager *pm, const char *filename, const char *first_line) {
    for (int i = 0; i < pm->count; i++) {
        Plugin *p = &pm->plugins[i];
        if (!p->enabled || !p->match) continue;
        if (p->match(filename, first_line)) {
            strncpy(pm->filetype, p->filetype, PLUGIN_FT_MAX - 1);
            pm->filetype[PLUGIN_FT_MAX - 1] = '\0';
            pm->active_plugin = i;
            return i;
        }
    }
    pm->filetype[0] = '\0';
    pm->active_plugin = -1;
    return -1;
}

void plugin_set_filetype(PluginManager *pm, const char *ft) {
    strncpy(pm->filetype, ft, PLUGIN_FT_MAX - 1);
    pm->filetype[PLUGIN_FT_MAX - 1] = '\0';
    pm->active_plugin = -1;
    for (int i = 0; i < pm->count; i++) {
        if (strcmp(pm->plugins[i].filetype, ft) == 0) {
            pm->active_plugin = i;
            break;
        }
    }
}

void plugin_set_syntax(PluginManager *pm, const char *syn) {
    strncpy(pm->syntax, syn, PLUGIN_FT_MAX - 1);
    pm->syntax[PLUGIN_FT_MAX - 1] = '\0';
}

void plugin_highlight_line(PluginManager *pm, const char *line, int line_num, HlLine *hl) {
    hl->count = 0;
    if (pm->active_plugin < 0 || pm->active_plugin >= pm->count) return;
    Plugin *p = &pm->plugins[pm->active_plugin];
    if (!p->enabled) return;
    if (p->data) {
        VimPluginDef *def = (VimPluginDef *)p->data;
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
        return;
    }
    if (p->syntax_line) p->syntax_line(line, line_num, hl);
}

int plugin_enable(PluginManager *pm, const char *name) {
    Plugin *p = plugin_find(pm, name);
    if (!p) return -1;
    p->enabled = 1;
    return 0;
}

int plugin_disable(PluginManager *pm, const char *name) {
    Plugin *p = plugin_find(pm, name);
    if (!p) return -1;
    p->enabled = 0;
    return 0;
}

Plugin *plugin_find(PluginManager *pm, const char *name) {
    for (int i = 0; i < pm->count; i++) {
        if (strcmp(pm->plugins[i].name, name) == 0)
            return &pm->plugins[i];
    }
    return NULL;
}

const char *hl_kind_name(HlKind kind) {
    switch (kind) {
    case HL_NONE:       return "none";
    case HL_KEYWORD:    return "keyword";
    case HL_TYPE:       return "type";
    case HL_STRING:     return "string";
    case HL_COMMENT:    return "comment";
    case HL_NUMBER:     return "number";
    case HL_PREPROC:    return "preproc";
    case HL_FUNC:       return "func";
    case HL_OPERATOR:   return "operator";
    case HL_IDENTIFIER: return "identifier";
    case HL_CONSTANT:   return "constant";
    }
    return "unknown";
}
