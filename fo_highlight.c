#include "fo_core.h"
#include <strings.h>
enum { L_C, L_PY, L_JS, L_GO, L_SH, L_SQL, L_RUST, L_COUNT };
static const char *const KW[L_COUNT] = {
    " auto break case char const continue default do double else enum extern float for goto if inline int long register restrict return short"
    " signed sizeof static struct switch typedef union unsigned void volatile while bool true false NULL nullptr class public private protected"
    " template typename namespace using new delete virtual override this std size_t uint8_t uint32_t int64_t uint64_t ",
    " def class return if elif else for while in not and or is None True False import from as with try except finally raise lambda pass"
    " yield break continue global nonlocal async await self print ",
    " function const let var return if else for while do switch case break continue class extends new this super import export from default"
    " null undefined true false async await try catch finally throw typeof instanceof of in interface type enum ",
    " func package import var const type struct interface map chan go defer return if else for range switch case default break continue"
    " select fallthrough nil true false string int int64 uint8 byte rune error bool float64 make len append ",
    " if then else elif fi for while until do done case esac function in return local export echo exit set unset source cd ",
    " select from where insert into values update set delete create table drop alter index join left right inner outer on and or not null"
    " order by group having limit as distinct primary key foreign references int integer text varchar real ",
    " fn let mut const static struct enum impl trait pub use mod crate self super match if else loop while for in return break continue"
    " true false as ref move async await where type Some None Ok Err String Vec Option Result ",
};
static int lang_of(const char *tag) {
    static const struct { const char *t; int l; } M[] = {
        { "c", L_C }, { "h", L_C }, { "cpp", L_C }, { "c++", L_C }, { "cc", L_C }, { "objc", L_C }, { "java", L_C }, { "cs", L_C }, { "swift", L_C },
        { "python", L_PY }, { "py", L_PY }, { "js", L_JS }, { "javascript", L_JS }, { "ts", L_JS }, { "typescript", L_JS }, { "json", L_JS },
        { "go", L_GO }, { "sh", L_SH }, { "bash", L_SH }, { "zsh", L_SH }, { "shell", L_SH }, { "console", L_SH }, { "sql", L_SQL },
        { "rust", L_RUST }, { "rs", L_RUST },
    };
    for (size_t i = 0; i < FO_COUNT_OF(M); i++) if (!strcasecmp(tag, M[i].t)) return M[i].l;
    return L_C;
}
static int is_word(unsigned char ch) { return isalnum(ch) || ch == '_' || ch >= 0x80; }
static int keyword(int l, const char *s, int n) {
    char w[40];
    if (n <= 0 || n > 36) return 0;
    w[0] = ' ';
    for (int i = 0; i < n; i++) w[i + 1] = l == L_SQL ? (char)tolower((unsigned char)s[i]) : s[i];
    w[n + 1] = ' ';
    w[n + 2] = 0;
    return strstr(KW[l], w) != NULL;
}
void fo_highlight_line(const char *tag, const char *s, int n, uint8_t *cls, int *state) {
    int l = lang_of(tag), hash = l == L_PY || l == L_SH, dash = l == L_SQL, slash = !hash && !dash, block = l == L_C || l == L_JS || l == L_GO || l == L_RUST;
    memset(cls, FO_TOKEN_TEXT, (size_t)n);
    int i = 0;
    if (*state) {
        for (; i < n; i++) { cls[i] = FO_TOKEN_COMMENT; if (i > 0 && s[i - 1] == '*' && s[i] == '/') { *state = 0; i++; break; } }
        if (*state) return;
    }
    int lead = i;
    while (lead < n && (s[lead] == ' ' || s[lead] == '\t')) lead++;
    if (l == L_C && lead < n && s[lead] == '#') { memset(cls + lead, FO_TOKEN_PREPROC, (size_t)(n - lead)); return; }
    while (i < n) {
        unsigned char ch = (unsigned char)s[i];
        if ((hash && ch == '#') || (slash && ch == '/' && i + 1 < n && s[i + 1] == '/') || (dash && ch == '-' && i + 1 < n && s[i + 1] == '-')) {
            memset(cls + i, FO_TOKEN_COMMENT, (size_t)(n - i));
            return;
        }
        if (block && ch == '/' && i + 1 < n && s[i + 1] == '*') {
            int j = i + 2;
            while (j < n && !(s[j - 1] == '*' && s[j] == '/')) j++;
            if (j >= n) { memset(cls + i, FO_TOKEN_COMMENT, (size_t)(n - i)); *state = 1; return; }
            memset(cls + i, FO_TOKEN_COMMENT, (size_t)(j + 1 - i));
            i = j + 1;
            continue;
        }
        if (ch == '"' || ch == '\'' || (ch == '`' && (l == L_JS || l == L_SH || l == L_GO))) {
            int j = i + 1;
            while (j < n && (unsigned char)s[j] != ch) j += s[j] == '\\' ? 2 : 1;
            j = FO_MIN(j, n - 1);
            memset(cls + i, FO_TOKEN_STRING, (size_t)(j + 1 - i));
            i = j + 1;
            continue;
        }
        if (isdigit(ch) && (i == 0 || !is_word((unsigned char)s[i - 1]))) {
            int j = i;
            while (j < n && (isalnum((unsigned char)s[j]) || s[j] == '.' || s[j] == '_')) j++;
            memset(cls + i, FO_TOKEN_NUMBER, (size_t)(j - i));
            i = j;
            continue;
        }
        if (is_word(ch)) {
            int j = i;
            while (j < n && is_word((unsigned char)s[j])) j++;
            int k = j;
            while (k < n && s[k] == ' ') k++;
            uint8_t t = keyword(l, s + i, j - i) ? FO_TOKEN_KEYWORD : (k < n && s[k] == '(') ? FO_TOKEN_FUNC : FO_TOKEN_TEXT;
            memset(cls + i, t, (size_t)(j - i));
            i = j;
            continue;
        }
        i++;
    }
}
