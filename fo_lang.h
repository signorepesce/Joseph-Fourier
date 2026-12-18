#pragma once
#include <stdint.h>
#include <stddef.h>
#define FO_LANG_NONE 0
enum { FO_LANG_CODE, FO_LANG_MARKDOWN, FO_LANG_CHARS, FO_LANG_LATEX, FO_LANG_DIFF };
enum { FO_AT_NONE, FO_AT_KEYWORD, FO_AT_DECORATOR };
typedef struct { const char *w; uint16_t len; uint8_t cls; } FoKeyword;
typedef struct { char *trigger, *body; } FoSnippet;
typedef struct FoLang {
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
    FoKeyword *kw;
    uint32_t kwcap, nkw;
    char *build, *debug_build, *run, *debug, *lsp, *install_lsp, *install_debug, *lsp_options;
    FoSnippet *snip; int nsnip, capsnip;
} FoLang;
int fo_lang_count(void);
const FoLang *fo_lang_get(int id);
int fo_lang_by_id(const char *id);
int fo_lang_from_name(const char *filename);
int fo_lang_detect(const char *filename, const char *head, size_t n);
const char *fo_lang_label(int id);
int fo_lang_keyword_class(const FoLang *L, const char *s, int n);
int fo_lang_is_header(const FoLang *L, const char *filename);
const FoSnippet *fo_lang_snippet(const FoLang *L, const char *trigger, size_t n);
int fo_lang_shebang_command(const char *head, size_t n, char *out, size_t cap);
#include "fo_tokens.h"
int fo_lex_line(int lang, const char *s, int n, uint8_t *cls, int state);
void fo_highlight_line(const char *tag, const char *s, int n, uint8_t *cls, int *state);
