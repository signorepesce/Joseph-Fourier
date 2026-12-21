#pragma once
#include <stdint.h>
#include <stddef.h>
#define NESSC_LANG_NONE 0
enum { NESSC_LANG_CODE, NESSC_LANG_MARKDOWN, NESSC_LANG_CHARS, NESSC_LANG_LATEX, NESSC_LANG_DIFF };
enum { NESSC_AT_NONE, NESSC_AT_KEYWORD, NESSC_AT_DECORATOR };
typedef struct { const char *w; uint16_t len; uint8_t cls; } NesscKeyword;
typedef struct { char *trigger, *body; } NesscSnippet;
typedef struct NesscLang {
    char *id, *name;
    char **exts;      int nexts;
    char **files;     int nfiles;
    char **shebang;   int nshebang;
    char **headers;   int nheaders;
    char *line[3];
    char *bopen, *bclose;
    char quotes[8];
    char indent_after[16];
    uint32_t color;
    int mode;
    int triple, preproc, dollar_var, backtick_ml, caps_types, ci_kw, json_keys, colon_keys, eq_keys,
        tags, at_words, c_types, macro_bang;
    uint8_t charcls[128];
    uint8_t chars_other;
    NesscKeyword *kw;
    uint32_t kwcap, nkw;
    char *build, *debug_build, *run, *debug, *lsp, *install_lsp, *install_debug, *lsp_options;
    NesscSnippet *snip; int nsnip, capsnip;
} NesscLang;
int nessc_lang_count(void);
const NesscLang *nessc_lang_get(int id);
int nessc_lang_by_id(const char *id);
int nessc_lang_from_name(const char *filename);
int nessc_lang_detect(const char *filename, const char *head, size_t n);
const char *nessc_lang_label(int id);
int nessc_lang_keyword_class(const NesscLang *L, const char *s, int n);
int nessc_lang_is_header(const NesscLang *L, const char *filename);
const NesscSnippet *nessc_lang_snippet(const NesscLang *L, const char *trigger, size_t n);
int nessc_lang_shebang_command(const char *head, size_t n, char *out, size_t cap);
#include "nessc_tokens.h"
int nessc_lex_line(int lang, const char *s, int n, uint8_t *cls, int state);
void nessc_highlight_line(const char *tag, const char *s, int n, uint8_t *cls, int *state);
