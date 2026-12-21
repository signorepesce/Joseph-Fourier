#include "nessc_lang.h"
#include "nessc_common.h"
#include <string.h>
#include <strings.h>
#include <ctype.h>
enum { ST_NORMAL = 0, ST_BLOCK = 1, ST_TRIPLE_DQ = 2, ST_TRIPLE_SQ = 3, ST_BACKTICK = 4, ST_FENCE = 5 };
#define LMIN(a, b) ((a) < (b) ? (a) : (b))
#define SET(a, b, t) do { if (cls && (b) > (a)) memset(cls + (a), (t), (size_t)((b) - (a))); } while (0)
static inline int is_id_start(unsigned char c) { return c == '_' || isalpha(c) || c >= 0x80; }
static inline int is_id(unsigned char c) { return c == '_' || isalnum(c) || c >= 0x80; }
static inline int starts(const char *s, int n, const char *w) {
    int k = (int)strlen(w);
    return k <= n && memcmp(s, w, (size_t)k) == 0;
}
static int find_sub(const char *s, int n, int from, const char *w) {
    int k = (int)strlen(w);
    for (int i = from; i + k <= n; i++)
        if (s[i] == w[0] && memcmp(s + i, w, (size_t)k) == 0) return i;
    return -1;
}
static int lex_markdown(const char *s, int n, uint8_t *cls, int state) {
    int i = 0;
    while (i < n && (s[i] == ' ' || s[i] == '\t')) i++;
    if (n - i >= 3 && !memcmp(s + i, "```", 3)) {
        SET(0, n, NESSC_TOKEN_STRING);
        return state == ST_FENCE ? ST_NORMAL : ST_FENCE;
    }
    if (state == ST_FENCE) { SET(0, n, NESSC_TOKEN_STRING); return ST_FENCE; }
    SET(0, n, NESSC_TOKEN_TEXT);
    if (i < n && (s[i] == '#' || s[i] == '=')) { SET(0, n, NESSC_TOKEN_KEYWORD); return ST_NORMAL; }
    if (i < n && s[i] == '>') { SET(0, n, NESSC_TOKEN_COMMENT); return ST_NORMAL; }
    if (i + 1 < n && (s[i] == '-' || s[i] == '*' || s[i] == '+') && s[i + 1] == ' ') SET(i, i + 1, NESSC_TOKEN_KEYWORD);
    for (int j = i; j < n; j++) {
        if (s[j] == '`') {
            int e = j + 1;
            while (e < n && s[e] != '`') e++;
            SET(j, LMIN(e + 1, n), NESSC_TOKEN_STRING);
            j = e;
        } else if (s[j] == '*' && j + 1 < n && s[j + 1] == '*') {
            int e = find_sub(s, n, j + 2, "**");
            if (e > 0) { SET(j, e + 2, NESSC_TOKEN_TYPE); j = e + 1; }
        } else if (s[j] == '[') {
            int e = find_sub(s, n, j, "](");
            if (e > 0) {
                int c = find_sub(s, n, e, ")");
                if (c > 0) { SET(j, e + 1, NESSC_TOKEN_FUNC); SET(e + 1, c + 1, NESSC_TOKEN_CONST); j = c; }
            }
        }
    }
    return ST_NORMAL;
}
static int lex_chars(const NesscLang *L, const char *s, int n, uint8_t *cls) {
    if (!cls) return 0;
    for (int i = 0; i < n; i++) {
        unsigned char c = (unsigned char)s[i];
        uint8_t k = c < 128 ? L->charcls[c] : 0xFF;
        cls[i] = k == 0xFF ? L->chars_other : k;
    }
    return 0;
}
static int lex_latex(const NesscLang *L, const char *s, int n, uint8_t *cls) {
    SET(0, n, NESSC_TOKEN_TEXT);
    for (int i = 0; i < n; i++) {
        if (s[i] == '%' && (i == 0 || s[i - 1] != '\\')) { SET(i, n, NESSC_TOKEN_COMMENT); break; }
        if (s[i] == '\\') {
            int j = i + 1;
            while (j < n && isalpha((unsigned char)s[j])) j++;
            if (j == i + 1 && j < n) j++;
            SET(i, j, NESSC_TOKEN_KEYWORD);
            i = j - 1;
        } else if (s[i] == '$') {
            int j = i + 1;
            while (j < n && s[j] != '$') j++;
            SET(i, LMIN(j + 1, n), NESSC_TOKEN_STRING);
            i = j;
        } else if (s[i] == '{' || s[i] == '}' || s[i] == '[' || s[i] == ']') {
            SET(i, i + 1, NESSC_TOKEN_TYPE);
        }
    }
    (void)L;
    return 0;
}
static int lex_diff(const char *s, int n, uint8_t *cls) {
    int t = NESSC_TOKEN_TEXT;
    if (n >= 2 && s[0] == '@' && s[1] == '@') t = NESSC_TOKEN_TYPE;
    else if (n >= 3 && (!strncmp(s, "+++", 3) || !strncmp(s, "---", 3))) t = NESSC_TOKEN_PREPROC;
    else if (n && s[0] == '+') t = NESSC_TOKEN_COMMENT;
    else if (n && s[0] == '-') t = NESSC_TOKEN_STRING;
    else if (n >= 4 && !strncmp(s, "diff", 4)) t = NESSC_TOKEN_KEYWORD;
    SET(0, n, t);
    return 0;
}
static int lex_resume(const NesscLang *L, const char *s, int n, uint8_t *cls, int *state) {
    int e = -1, w = 3;
    if (*state == ST_BLOCK) { e = L->bclose ? find_sub(s, n, 0, L->bclose) : -1; w = L->bclose ? (int)strlen(L->bclose) : 0; }
    else if (*state == ST_TRIPLE_DQ || *state == ST_TRIPLE_SQ) e = find_sub(s, n, 0, *state == ST_TRIPLE_DQ ? "\"\"\"" : "'''");
    else if (*state == ST_BACKTICK) {
        int j = 0;
        while (j < n && s[j] != '`') { if (s[j] == '\\') j++; j++; }
        e = j < n ? j : -1; w = 1;
    } else return 0;
    if (e < 0) { SET(0, n, *state == ST_BLOCK ? NESSC_TOKEN_COMMENT : NESSC_TOKEN_STRING); return -1; }
    SET(0, e + w, *state == ST_BLOCK ? NESSC_TOKEN_COMMENT : NESSC_TOKEN_STRING);
    *state = ST_NORMAL;
    return e + w;
}
static int lex_key(const NesscLang *L, const char *s, int n, uint8_t *cls, int i) {
    int j = i;
    while (j < n && (s[j] == ' ' || s[j] == '\t' || s[j] == '-')) j++;
    int k0 = j;
    while (j < n && (is_id((unsigned char)s[j]) || s[j] == '.' || s[j] == '-' || s[j] == '[' || s[j] == ']')) j++;
    int k = j;
    while (k < n && (s[k] == ' ' || s[k] == '\t')) k++;
    if (j <= k0 || k >= n || !((L->eq_keys && s[k] == '=') || (L->colon_keys && s[k] == ':'))) return i;
    SET(i, k0, NESSC_TOKEN_TEXT); SET(k0, j, NESSC_TOKEN_KEYWORD);
    return j;
}
static int line_comment(const NesscLang *L, const char *s, int n, int i) {
    for (int k = 0; k < 3 && L->line[k]; k++)
        if (starts(s + i, n - i, L->line[k])) return !(L->dollar_var && s[i] == '#' && i > 0 && s[i - 1] == '$');
    return 0;
}
static int lex_preproc(const char *s, int n, uint8_t *cls, int i) {
    int j = i + 1;
    while (j < n && (s[j] == ' ' || s[j] == '\t')) j++;
    int w0 = j;
    while (j < n && is_id((unsigned char)s[j])) j++;
    SET(i, j, NESSC_TOKEN_PREPROC);
    if (!((j - w0 == 7 && !memcmp(s + w0, "include", 7)) || (j - w0 == 6 && !memcmp(s + w0, "import", 6)))) return j;
    int k = j;
    while (k < n && (s[k] == ' ' || s[k] == '\t')) k++;
    if (k >= n || s[k] != '<') return j;
    int e = k;
    while (e < n && s[e] != '>') e++;
    SET(j, LMIN(e + 1, n), NESSC_TOKEN_STRING);
    return LMIN(e + 1, n);
}
static int lex_string(const NesscLang *L, const char *s, int n, uint8_t *cls, int i, int *state) {
    unsigned char c = (unsigned char)s[i];
    if (L->triple && i + 2 < n && s[i + 1] == (char)c && s[i + 2] == (char)c && c != '`') {
        int e = find_sub(s, n, i + 3, c == '"' ? "\"\"\"" : "'''");
        if (e < 0) { SET(i, n, NESSC_TOKEN_STRING); *state = c == '"' ? ST_TRIPLE_DQ : ST_TRIPLE_SQ; return n; }
        SET(i, e + 3, NESSC_TOKEN_STRING);
        return e + 3;
    }
    int j = i + 1, t = NESSC_TOKEN_STRING;
    while (j < n && (unsigned char)s[j] != c) { if (s[j] == '\\') j++; j++; }
    if (j >= n && c == '`' && L->backtick_ml) { SET(i, n, NESSC_TOKEN_STRING); *state = ST_BACKTICK; return n; }
    j = j < n ? j + 1 : n;
    int k = j;
    while (L->json_keys && k < n && (s[k] == ' ' || s[k] == '\t')) k++;
    if (L->json_keys && k < n && s[k] == ':') t = NESSC_TOKEN_KEYWORD;
    SET(i, j, t);
    return j;
}
static int lex_number(const char *s, int n, uint8_t *cls, int i) {
    int j = i + 1, hex = i + 1 < n && s[i] == '0' && (s[i + 1] == 'x' || s[i + 1] == 'X');
    while (j < n) {
        unsigned char d = (unsigned char)s[j];
        if (isalnum(d) || d == '.' || d == '_' || d == '\'') j++;
        else if ((d == '+' || d == '-') && !hex && (s[j - 1] == 'e' || s[j - 1] == 'E' || s[j - 1] == 'p' || s[j - 1] == 'P')) j++;
        else break;
    }
    SET(i, j, NESSC_TOKEN_NUMBER);
    return j;
}
static int tag_end(const char *s, int n, int i) {
    int j = i + 1;
    if (j < n && (s[j] == '/' || s[j] == '!' || s[j] == '?')) j++;
    int w0 = j;
    while (j < n && (is_id((unsigned char)s[j]) || s[j] == '-' || s[j] == ':')) j++;
    return j > w0 ? j : 0;
}
static int word_class(const NesscLang *L, const char *s, int n, int i, int j) {
    int k = j, len = j - i, caps = len >= 2, alpha = 0;
    while (k < n && (s[k] == ' ' || s[k] == '\t')) k++;
    for (int q = i; q < j; q++) {
        unsigned char d = (unsigned char)s[q];
        if (islower(d)) { caps = 0; break; }
        if (isupper(d)) alpha = 1;
    }
    if ((L->colon_keys && k < n && s[k] == ':') || (L->eq_keys && k < n && s[k] == '=' && (k + 1 >= n || s[k + 1] != '='))) return NESSC_TOKEN_KEYWORD;
    if (k < n && s[k] == '(') return NESSC_TOKEN_FUNC;
    if (caps && alpha) return NESSC_TOKEN_CONST;
    if (L->caps_types && isupper((unsigned char)s[i])) return NESSC_TOKEN_TYPE;
    if (L->c_types && len > 2 && s[j - 2] == '_' && s[j - 1] == 't') return NESSC_TOKEN_TYPE;
    if (L->macro_bang && k < n && s[k] == '!') return NESSC_TOKEN_FUNC;
    return NESSC_TOKEN_TEXT;
}
static int lex_word(const NesscLang *L, const char *s, int n, uint8_t *cls, int i) {
    unsigned char c = (unsigned char)s[i];
    int j = i + 1;
    if (c == '$' && j < n && (s[j] == '(' || s[j] == '{')) {
        char close = s[j] == '(' ? ')' : '}';
        int e = j;
        while (e < n && s[e] != close) e++;
        SET(i, LMIN(e + 1, n), NESSC_TOKEN_CONST);
        return LMIN(e + 1, n);
    }
    while (j < n && is_id((unsigned char)s[j])) j++;
    int t = c == '$' ? NESSC_TOKEN_CONST : c == '@' ? (L->at_words == NESSC_AT_DECORATOR ? NESSC_TOKEN_PREPROC : NESSC_TOKEN_KEYWORD) : nessc_lang_keyword_class(L, s + i, j - i);
    SET(i, j, t >= 0 ? t : word_class(L, s, n, i, j));
    return j;
}
int nessc_lex_line(int lang, const char *s, int n, uint8_t *cls, int state) {
    const NesscLang *L = nessc_lang_get(lang);
    switch (L->mode) {
    case NESSC_LANG_MARKDOWN: return lex_markdown(s, n, cls, state);
    case NESSC_LANG_CHARS: return lex_chars(L, s, n, cls);
    case NESSC_LANG_LATEX: return lex_latex(L, s, n, cls);
    case NESSC_LANG_DIFF: return lex_diff(s, n, cls);
    default: break;
    }
    if (lang == NESSC_LANG_NONE || (!L->nkw && !L->line[0] && !L->bopen && !L->quotes[0])) { SET(0, n, NESSC_TOKEN_TEXT); return 0; }
    int i = lex_resume(L, s, n, cls, &state), seen_code = 0, t;
    if (i < 0) return state;
    for (int k = 0; k < i; k++) if (s[k] != ' ' && s[k] != '\t') { seen_code = 1; break; }
    if ((L->eq_keys || L->colon_keys) && !seen_code) { int j = lex_key(L, s, n, cls, i); seen_code = j != i; i = j; }
    while (i < n) {
        unsigned char c = (unsigned char)s[i];
        int j = i + 1;
        if (c == ' ' || c == '\t') SET(i, j, NESSC_TOKEN_TEXT);
        else if (L->bopen && starts(s + i, n - i, L->bopen)) {
            int e = find_sub(s, n, i + (int)strlen(L->bopen), L->bclose);
            if (e < 0) { SET(i, n, NESSC_TOKEN_COMMENT); return ST_BLOCK; }
            j = e + (int)strlen(L->bclose);
            SET(i, j, NESSC_TOKEN_COMMENT);
        } else if (line_comment(L, s, n, i)) { SET(i, n, NESSC_TOKEN_COMMENT); return ST_NORMAL; }
        else if (L->preproc && c == '#' && !seen_code) j = lex_preproc(s, n, cls, i);
        else if (L->quotes[0] && c && strchr(L->quotes, c)) j = lex_string(L, s, n, cls, i, &state);
        else if ((isdigit(c) || (c == '.' && i + 1 < n && isdigit((unsigned char)s[i + 1]))) && (i == 0 || !is_id((unsigned char)s[i - 1]))) j = lex_number(s, n, cls, i);
        else if (L->tags && c == '<' && (t = tag_end(s, n, i))) { SET(i, t, NESSC_TOKEN_KEYWORD); j = t; }
        else if (is_id_start(c) || (c == '@' && L->at_words) || (c == '$' && L->dollar_var)) j = lex_word(L, s, n, cls, i);
        else SET(i, j, NESSC_TOKEN_TEXT);
        if (c != ' ' && c != '\t') seen_code = 1;
        i = j;
    }
    return state;
}
void nessc_highlight_line(const char *tag, const char *s, int n, uint8_t *cls, int *state) {
    static const char *const ALIAS[][2] = { { "c++", "cpp" }, { "cc", "cpp" }, { "objc", "c" }, { "h", "c" }, { "java", "c" }, { "cs", "c" }, { "swift", "c" },
                                            { "sh", "shell" }, { "bash", "shell" }, { "zsh", "shell" }, { "console", "shell" }, { "md", "markdown" } };
    char low[24];
    size_t k = 0;
    for (const char *t = tag && *tag ? tag : "c"; *t && k + 1 < sizeof(low); t++) low[k++] = (char)tolower((unsigned char)*t);
    low[k] = 0;
    const char *id = low;
    for (size_t i = 0; i < NESSC_COUNT_OF(ALIAS); i++) if (!strcmp(id, ALIAS[i][0])) id = ALIAS[i][1];
    int l = nessc_lang_by_id(id);
    *state = nessc_lex_line(l >= 0 ? l : nessc_lang_by_id("c"), s, n, cls, *state);
}
