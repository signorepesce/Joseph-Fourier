#include "nessc_core.h"
#include "nessc_common.h"
#include <ctype.h>
#include <strings.h>
#include <pthread.h>
#include <dirent.h>
#include <limits.h>
#ifdef __clang__
#pragma clang diagnostic ignored "-Wc23-extensions"
#elif defined(__GNUC__)
#pragma GCC diagnostic ignored "-Wpedantic"
#endif
#if defined(__has_embed) && !defined(NESSC_NO_EMBED)
static const char L_ada[] = {
#embed "languages/ada.lang"
};
static const char L_asm[] = {
#embed "languages/asm.lang"
};
static const char L_c[] = {
#embed "languages/c.lang"
};
static const char L_cmake[] = {
#embed "languages/cmake.lang"
};
static const char L_cpp[] = {
#embed "languages/cpp.lang"
};
static const char L_fortran[] = {
#embed "languages/fortran.lang"
};
static const char L_go[] = {
#embed "languages/go.lang"
};
static const char L_latex[] = {
#embed "languages/latex.lang"
};
static const char L_make[] = {
#embed "languages/make.lang"
};
static const char L_man[] = {
#embed "languages/man.lang"
};
static const char L_markdown[] = {
#embed "languages/markdown.lang"
};
static const char L_shell[] = {
#embed "languages/shell.lang"
};
static const char L_sql[] = {
#embed "languages/sql.lang"
};
static const char L_text[] = {
#embed "languages/text.lang"
};
static const struct { const char *s; size_t n; } BUILTIN[] = { { L_ada, sizeof(L_ada) }, { L_asm, sizeof(L_asm) }, { L_c, sizeof(L_c) }, { L_cmake, sizeof(L_cmake) }, { L_cpp, sizeof(L_cpp) }, { L_fortran, sizeof(L_fortran) }, { L_go, sizeof(L_go) }, { L_latex, sizeof(L_latex) }, { L_make, sizeof(L_make) }, { L_man, sizeof(L_man) }, { L_markdown, sizeof(L_markdown) }, { L_shell, sizeof(L_shell) }, { L_sql, sizeof(L_sql) }, { L_text, sizeof(L_text) } };
#else
#define NESSC_LANG_FILES 1
static const struct { const char *s; size_t n; } BUILTIN[] = { { "", 0 } };
#endif
static NesscLang *LANGS;
static int NLANGS, CAPLANGS;
static pthread_once_t ONCE = PTHREAD_ONCE_INIT;
typedef struct { char *key; int lang; } MapSlot;
static MapSlot *EXTMAP, *FILEMAP;
static uint32_t EXTCAP, FILECAP;
static uint32_t hash_str(const char *s, size_t n, int ci) {
    uint32_t h = 2166136261u;
    for (size_t i = 0; i < n; i++) {
        unsigned char c = (unsigned char)s[i];
        if (ci) c = (unsigned char)tolower(c);
        h = (h ^ c) * 16777619u;
    }
    return h;
}
static void map_put(MapSlot **map, uint32_t *cap, const char *key, int lang, int ci) {
    if (!*cap) { *cap = 1024; *map = nessc_calloc(*cap, sizeof(MapSlot)); }
    uint32_t i = hash_str(key, strlen(key), ci) & (*cap - 1);
    while ((*map)[i].key) {
        if (ci ? !strcasecmp((*map)[i].key, key) : !strcmp((*map)[i].key, key)) {
            (*map)[i].lang = lang;
            return;
        }
        i = (i + 1) & (*cap - 1);
    }
    (*map)[i].key = nessc_strdup(key);
    (*map)[i].lang = lang;
}
static int map_get(MapSlot *map, uint32_t cap, const char *key, size_t n, int ci) {
    if (!cap) return -1;
    uint32_t i = hash_str(key, n, ci) & (cap - 1);
    while (map[i].key) {
        const char *k = map[i].key;
        if (strlen(k) == n && (ci ? !strncasecmp(k, key, n) : !memcmp(k, key, n))) return map[i].lang;
        i = (i + 1) & (cap - 1);
    }
    return -1;
}
static char **split_words(const char *v, int *n) {
    char **out = NULL;
    int cnt = 0, cap = 0;
    const char *p = v;
    while (*p) {
        while (*p && isspace((unsigned char)*p)) p++;
        if (!*p) break;
        const char *s = p;
        while (*p && !isspace((unsigned char)*p)) p++;
        NESSC_GROW(out, cap, cnt + 1);
        out[cnt] = nessc_malloc((size_t)(p - s) + 1);
        memcpy(out[cnt], s, (size_t)(p - s));
        out[cnt][p - s] = 0;
        cnt++;
    }
    *n = cnt;
    return out;
}
static void free_words(char **w, int n) {
    for (int i = 0; i < n; i++) free(w[i]);
    free(w);
}
static int truthy(const char *v) { return !strcasecmp(v, "yes") || !strcasecmp(v, "true") || !strcmp(v, "1"); }
static int class_of(const char *name) {
    static const char *names[] = { "text", "keyword", "type", "string", "number", "comment", "preproc", "func", "const" };
    for (int i = 0; i < (int)NESSC_COUNT_OF(names); i++)
        if (!strcasecmp(name, names[i])) return i;
    return NESSC_TOKEN_TEXT;
}
static uint32_t kw_slot(const NesscLang *L, const char *w, size_t n) {
    uint32_t i = hash_str(w, n, L->ci_kw) & (L->kwcap - 1);
    while (L->kw[i].w && !(L->kw[i].len == n && (L->ci_kw ? !strncasecmp(L->kw[i].w, w, n) : !memcmp(L->kw[i].w, w, n)))) i = (i + 1) & (L->kwcap - 1);
    return i;
}
static void kw_add(NesscLang *L, const char *w, int cls) {
    size_t n = strlen(w);
    if (!n || n > 0xFFFF) return;
    if ((L->nkw + 1) * 2 > L->kwcap) {
        uint32_t nc = L->kwcap ? L->kwcap * 2 : 64;
        NesscKeyword *old = L->kw;
        uint32_t oc = L->kwcap;
        L->kw = nessc_calloc(nc, sizeof(NesscKeyword));
        L->kwcap = nc;
        for (uint32_t k = 0; k < oc; k++) if (old[k].w) L->kw[kw_slot(L, old[k].w, old[k].len)] = old[k];
        free(old);
    }
    uint32_t i = kw_slot(L, w, n);
    if (L->kw[i].w) return;
    L->kw[i].w = nessc_strdup(w);
    L->kw[i].len = (uint16_t)n;
    L->kw[i].cls = (uint8_t)cls;
    L->nkw++;
}
int nessc_lang_keyword_class(const NesscLang *L, const char *s, int n) {
    if (!L->kwcap) return -1;
    uint32_t i = hash_str(s, (size_t)n, L->ci_kw) & (L->kwcap - 1);
    while (L->kw[i].w) {
        const NesscKeyword *k = &L->kw[i];
        if (k->len == n && (L->ci_kw ? !strncasecmp(k->w, s, (size_t)n) : !memcmp(k->w, s, (size_t)n))) return k->cls;
        i = (i + 1) & (L->kwcap - 1);
    }
    return -1;
}
static void lang_set_more(NesscLang *L, const char *k, const char *v) {
    if (!strcmp(k, "triple")) L->triple = truthy(v);
    else if (!strcmp(k, "preprocessor")) L->preproc = truthy(v);
    else if (!strcmp(k, "dollar_vars")) L->dollar_var = truthy(v);
    else if (!strcmp(k, "multiline_backtick")) L->backtick_ml = truthy(v);
    else if (!strcmp(k, "capitalized_types")) L->caps_types = truthy(v);
    else if (!strcmp(k, "case_insensitive")) L->ci_kw = truthy(v);
    else if (!strcmp(k, "json_keys")) L->json_keys = truthy(v);
    else if (!strcmp(k, "colon_keys")) L->colon_keys = truthy(v);
    else if (!strcmp(k, "eq_keys")) L->eq_keys = truthy(v);
    else if (!strcmp(k, "tags")) L->tags = truthy(v);
    else if (!strcmp(k, "c_types")) L->c_types = truthy(v);
    else if (!strcmp(k, "macro_bang")) L->macro_bang = truthy(v);
    else if (!strcmp(k, "at_words")) L->at_words = !strcmp(v, "decorator") ? NESSC_AT_DECORATOR : !strcmp(v, "keyword") ? NESSC_AT_KEYWORD : NESSC_AT_NONE;
    else if (!strcmp(k, "build")) { free(L->build); L->build = nessc_strdup(v); }
    else if (!strcmp(k, "debug_build")) { free(L->debug_build); L->debug_build = nessc_strdup(v); }
    else if (!strcmp(k, "run")) { free(L->run); L->run = nessc_strdup(v); }
    else if (!strcmp(k, "debug")) { free(L->debug); L->debug = nessc_strdup(v); }
    else if (!strcmp(k, "lsp")) { free(L->lsp); L->lsp = nessc_strdup(v); }
    else if (!strcmp(k, "install.lsp")) { free(L->install_lsp); L->install_lsp = nessc_strdup(v); }
    else if (!strcmp(k, "lsp.options")) { free(L->lsp_options); L->lsp_options = nessc_strdup(v); }
    else if (!strcmp(k, "install.debug")) { free(L->install_debug); L->install_debug = nessc_strdup(v); }
    else if (!strncmp(k, "snippet", 7) && isspace((unsigned char)k[7])) {
        const char *t = k + 7;
        while (isspace((unsigned char)*t)) t++;
        if (!*t) return;
        for (int i = 0; i < L->nsnip; i++)
            if (!strcmp(L->snip[i].trigger, t)) { free(L->snip[i].body); L->snip[i].body = nessc_strdup(v); return; }
        NESSC_GROW(L->snip, L->capsnip, L->nsnip + 1);
        L->snip[L->nsnip].trigger = nessc_strdup(t);
        L->snip[L->nsnip].body = nessc_strdup(v);
        L->nsnip++;
    }
}
static void lang_set(NesscLang *L, const char *k, const char *v) {
    int n;
    char **w;
    if (!strcmp(k, "name")) { free(L->name); L->name = nessc_strdup(v); }
    else if (!strcmp(k, "extensions")) { free_words(L->exts, L->nexts); L->exts = split_words(v, &L->nexts); }
    else if (!strcmp(k, "filenames")) { free_words(L->files, L->nfiles); L->files = split_words(v, &L->nfiles); }
    else if (!strcmp(k, "shebang")) { free_words(L->shebang, L->nshebang); L->shebang = split_words(v, &L->nshebang); }
    else if (!strcmp(k, "headers")) { free_words(L->headers, L->nheaders); L->headers = split_words(v, &L->nheaders); }
    else if (!strcmp(k, "comment")) {
        w = split_words(v, &n);
        for (int i = 0; i < 3; i++) { free(L->line[i]); L->line[i] = i < n ? nessc_strdup(w[i]) : NULL; }
        free_words(w, n);
    } else if (!strcmp(k, "block")) {
        w = split_words(v, &n);
        free(L->bopen); free(L->bclose);
        L->bopen = n >= 2 ? nessc_strdup(w[0]) : NULL;
        L->bclose = n >= 2 ? nessc_strdup(w[1]) : NULL;
        free_words(w, n);
    } else if (!strcmp(k, "strings")) {
        w = split_words(v, &n);
        int q = 0;
        for (int i = 0; i < n && q < 7; i++) if (strlen(w[i]) == 1) L->quotes[q++] = w[i][0];
        L->quotes[q] = 0;
        free_words(w, n);
    } else if (!strcmp(k, "keywords") || !strcmp(k, "constants")) {
        w = split_words(v, &n);
        for (int i = 0; i < n; i++) kw_add(L, w[i], NESSC_TOKEN_KEYWORD);
        free_words(w, n);
    } else if (!strcmp(k, "types") || !strcmp(k, "builtins")) {
        w = split_words(v, &n);
        for (int i = 0; i < n; i++) kw_add(L, w[i], NESSC_TOKEN_TYPE);
        free_words(w, n);
    } else if (!strcmp(k, "indent_after")) {
        w = split_words(v, &n);
        int q = 0;
        for (int i = 0; i < n && q < 15; i++) if (strlen(w[i]) == 1) L->indent_after[q++] = w[i][0];
        L->indent_after[q] = 0;
        free_words(w, n);
    } else if (!strcmp(k, "color")) L->color = (uint32_t)strtoul(v[0] == '#' ? v + 1 : v, NULL, 16);
    else if (!strcmp(k, "mode")) {
        L->mode = !strcmp(v, "markdown") ? NESSC_LANG_MARKDOWN : !strcmp(v, "chars") ? NESSC_LANG_CHARS
                : !strcmp(v, "latex") ? NESSC_LANG_LATEX : !strcmp(v, "diff") ? NESSC_LANG_DIFF : NESSC_LANG_CODE;
    } else if (!strncmp(k, "chars.", 6)) {
        int cls = class_of(k + 6);
        if (!strcmp(k + 6, "other")) { L->chars_other = (uint8_t)class_of(v); return; }
        w = split_words(v, &n);
        for (int i = 0; i < n; i++)
            if (strlen(w[i]) == 1 && (unsigned char)w[i][0] < 128) L->charcls[(unsigned char)w[i][0]] = (uint8_t)cls;
        free_words(w, n);
    }
    else lang_set_more(L, k, v);
}
static void lang_reset(NesscLang *L) {
    memset(L, 0, sizeof(*L));
    memset(L->charcls, 0xFF, sizeof(L->charcls));
    L->chars_other = NESSC_TOKEN_TEXT;
}
static NesscLang *lang_slot(const char *id) {
    if (!strcmp(id, "text")) return &LANGS[0];
    for (int i = 0; i < NLANGS; i++)
        if (LANGS[i].id && !strcmp(LANGS[i].id, id)) return &LANGS[i];
    NESSC_GROW(LANGS, CAPLANGS, NLANGS + 1);
    NesscLang *L = &LANGS[NLANGS++];
    lang_reset(L);
    L->id = nessc_strdup(id);
    return L;
}
static void parse_defs(const char *text, size_t len, const char *default_id) {
    NesscLang *L = NULL;
    char pending_id[128] = "";
    const char *p = text, *end = text + len;
    char line[8192];
    while (p < end) {
        const char *nl = memchr(p, '\n', (size_t)(end - p));
        size_t ll = nl ? (size_t)(nl - p) : (size_t)(end - p);
        if (ll >= sizeof(line)) ll = sizeof(line) - 1;
        memcpy(line, p, ll);
        line[ll] = 0;
        p = nl ? nl + 1 : end;
        char *s = line;
        while (isspace((unsigned char)*s)) s++;
        size_t sl = strlen(s);
        while (sl && isspace((unsigned char)s[sl - 1])) s[--sl] = 0;
        if (!strcmp(s, "%%")) { L = NULL; pending_id[0] = 0; continue; }
        if (!*s || *s == '#') continue;
        char *eq = strchr(s, '=');
        if (!eq) continue;
        *eq = 0;
        char *k = s, *v = eq + 1;
        size_t kl = strlen(k);
        while (kl && isspace((unsigned char)k[kl - 1])) k[--kl] = 0;
        while (isspace((unsigned char)*v)) v++;
        if (!strcmp(k, "id")) {
            snprintf(pending_id, sizeof(pending_id), "%s", v);
            L = lang_slot(pending_id);
            continue;
        }
        if (!L && default_id) L = lang_slot(default_id);
        if (L) lang_set(L, k, v);
    }
}
static int load_dir(const char *dir) {
    DIR *d = opendir(dir);
    if (!d) return 0;
    struct dirent *de;
    while ((de = readdir(d))) {
        size_t n = strlen(de->d_name);
        if (n < 6 || strcmp(de->d_name + n - 5, ".lang")) continue;
        char path[PATH_MAX];
        snprintf(path, sizeof(path), "%s/%s", dir, de->d_name);
        FILE *f = fopen(path, "rb");
        if (!f) continue;
        fseek(f, 0, SEEK_END);
        long sz = ftell(f);
        fseek(f, 0, SEEK_SET);
        if (sz > 0 && sz < (1 << 20)) {
            char *buf = nessc_malloc((size_t)sz);
            if (fread(buf, 1, (size_t)sz, f) == (size_t)sz) {
                char id[128];
                snprintf(id, sizeof(id), "%.*s", (int)(n - 5), de->d_name);
                parse_defs(buf, (size_t)sz, id);
            }
            free(buf);
        }
        fclose(f);
    }
    closedir(d);
    return 1;
}
static void load_files(void) {
    char dir[PATH_MAX];
#ifdef NESSC_LANG_FILES
    snprintf(dir, sizeof(dir), "%s", __FILE__);
    char *slash = strrchr(dir, '/');
    snprintf(slash ? slash + 1 : dir, 16, "languages");
    char own[PATH_MAX];
    if (!nessc_resource("languages", own, sizeof(own)) || !load_dir(own)) load_dir(dir);
#endif
    nessc_app_support_dir(dir, sizeof(dir));
    snprintf(dir + strlen(dir), sizeof(dir) - strlen(dir), "/languages");
    load_dir(dir);
}
static void init_once(void) {
    CAPLANGS = 256;
    LANGS = nessc_calloc((size_t)CAPLANGS, sizeof(NesscLang));
    lang_reset(&LANGS[0]);
    LANGS[0].id = nessc_strdup("text");
    LANGS[0].name = nessc_strdup("Plain Text");
    NLANGS = 1;
    for (size_t i = 0; i < NESSC_COUNT_OF(BUILTIN); i++) parse_defs(BUILTIN[i].s, BUILTIN[i].n, NULL);
    load_files();
    for (int i = 0; i < NLANGS; i++) {
        NesscLang *L = &LANGS[i];
        if (!L->name) L->name = nessc_strdup(L->id);
        for (int k = 0; k < L->nexts; k++)
            if (map_get(EXTMAP, EXTCAP, L->exts[k], strlen(L->exts[k]), 1) < 0) map_put(&EXTMAP, &EXTCAP, L->exts[k], i, 1);
        for (int k = 0; k < L->nfiles; k++) map_put(&FILEMAP, &FILECAP, L->files[k], i, 0);
    }
}
static void lang_init(void) { pthread_once(&ONCE, init_once); }
int nessc_lang_count(void) { lang_init(); return NLANGS; }
const NesscLang *nessc_lang_get(int id) {
    lang_init();
    if (id < 0 || id >= NLANGS) id = 0;
    return &LANGS[id];
}
int nessc_lang_by_id(const char *id) {
    lang_init();
    for (int i = 0; i < NLANGS; i++) if (!strcmp(LANGS[i].id, id)) return i;
    return -1;
}
const char *nessc_lang_label(int id) { return nessc_lang_get(id)->name; }
int nessc_lang_from_name(const char *name) {
    lang_init();
    if (!name) return NESSC_LANG_NONE;
    const char *base = strrchr(name, '/');
    base = base ? base + 1 : name;
    int r = map_get(FILEMAP, FILECAP, base, strlen(base), 0);
    if (r >= 0) return r;
    const char *dot = strrchr(base, '.');
    if (!dot) return NESSC_LANG_NONE;
    if (dot == base) {
        r = map_get(EXTMAP, EXTCAP, base + 1, strlen(base + 1), 1);
        return r >= 0 ? r : NESSC_LANG_NONE;
    }
    r = map_get(EXTMAP, EXTCAP, dot + 1, strlen(dot + 1), 1);
    return r >= 0 ? r : NESSC_LANG_NONE;
}
int nessc_lang_shebang_command(const char *head, size_t n, char *out, size_t cap) {
    if (n < 3 || head[0] != '#' || head[1] != '!') return 0;
    size_t i = 2, k = 0;
    while (i < n && head[i] == ' ') i++;
    while (i < n && head[i] != '\n' && head[i] != '\r' && k + 1 < cap) out[k++] = head[i++];
    while (k && isspace((unsigned char)out[k - 1])) k--;
    out[k] = 0;
    return k > 0;
}
int nessc_lang_detect(const char *name, const char *head, size_t n) {
    int r = nessc_lang_from_name(name);
    if (r != NESSC_LANG_NONE || !head) return r;
    char cmd[512];
    if (!nessc_lang_shebang_command(head, n, cmd, sizeof(cmd))) return NESSC_LANG_NONE;
    char *words[8];
    int nw = 0;
    char *save = NULL;
    for (char *t = strtok_r(cmd, " \t", &save); t && nw < 8; t = strtok_r(NULL, " \t", &save)) words[nw++] = t;
    if (!nw) return NESSC_LANG_NONE;
    char *interp = strrchr(words[0], '/') ? strrchr(words[0], '/') + 1 : words[0];
    if (!strcmp(interp, "env")) {
        interp = NULL;
        for (int i = 1; i < nw; i++) if (words[i][0] != '-') { interp = words[i]; break; }
        if (!interp) return NESSC_LANG_NONE;
    }
    char base[128];
    snprintf(base, sizeof(base), "%s", interp);
    for (int pass = 0; pass < 2; pass++) {
        for (int i = 0; i < NLANGS; i++)
            for (int k = 0; k < LANGS[i].nshebang; k++)
                if (!strcmp(LANGS[i].shebang[k], base)) return i;
        size_t bl = strlen(base);
        while (bl && (isdigit((unsigned char)base[bl - 1]) || base[bl - 1] == '.')) base[--bl] = 0;
    }
    return NESSC_LANG_NONE;
}
int nessc_lang_is_header(const NesscLang *L, const char *name) {
    const char *dot = name ? strrchr(name, '.') : NULL;
    if (!dot) return 0;
    for (int i = 0; i < L->nheaders; i++) if (!strcasecmp(L->headers[i], dot + 1)) return 1;
    return 0;
}
const NesscSnippet *nessc_lang_snippet(const NesscLang *L, const char *trigger, size_t n) {
    for (int i = 0; i < L->nsnip; i++)
        if (strlen(L->snip[i].trigger) == n && !memcmp(L->snip[i].trigger, trigger, n)) return &L->snip[i];
    return NULL;
}
