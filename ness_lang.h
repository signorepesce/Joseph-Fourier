#pragma once
#include <stdint.h>
#include <stddef.h>
#define NESS_LANG_NONE 0
enum { NESS_LANG_CODE, NESS_LANG_MARKDOWN, NESS_LANG_CHARS, NESS_LANG_LATEX, NESS_LANG_DIFF };
enum { NESS_AT_NONE, NESS_AT_KEYWORD, NESS_AT_DECORATOR };
typedef struct { const char *w; uint16_t len; uint8_t cls; } NessKeyword;
typedef struct { char *trigger, *body; } NessSnippet;
typedef struct NessLang {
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
    NessKeyword *kw;
    uint32_t kwcap, nkw;
    char *build, *debug_build, *run, *debug, *lsp, *install_lsp, *install_debug, *lsp_options;
    NessSnippet *snip; int nsnip, capsnip;
} NessLang;
int ness_lang_count(void);
const NessLang *ness_lang_get(int id);
int ness_lang_by_id(const char *id);
int ness_lang_from_name(const char *filename);
int ness_lang_detect(const char *filename, const char *head, size_t n);
const char *ness_lang_label(int id);
int ness_lang_keyword_class(const NessLang *L, const char *s, int n);
int ness_lang_is_header(const NessLang *L, const char *filename);
const NessSnippet *ness_lang_snippet(const NessLang *L, const char *trigger, size_t n);
int ness_lang_shebang_command(const char *head, size_t n, char *out, size_t cap);
#include "ness_tokens.h"
int ness_lex_line(int lang, const char *s, int n, uint8_t *cls, int state);
void ness_highlight_line(const char *tag, const char *s, int n, uint8_t *cls, int *state);
