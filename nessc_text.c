#include "nessc_core.h"
#include "nessc_font.h"
static struct { char *const *owner; size_t off, len; } CODES[64];
static int NCODES;
void nessc_frame_begin(void) { NCODES = 0; }
int nessc_markdown_code(int i, const char **s, size_t *n);
int nessc_markdown_code(int i, const char **s, size_t *n) {
    if (i < 0 || i >= NCODES || !CODES[i].owner || !*CODES[i].owner) return 0;
    const char *t = *CODES[i].owner;
    if (CODES[i].off + CODES[i].len > strlen(t)) return 0;
    *s = t + CODES[i].off;
    *n = CODES[i].len;
    return 1;
}
size_t nessc_line_starts[NESSC_MAX_LINES], nessc_line_ends[NESSC_MAX_LINES];
static int NL;
static void line_out(size_t a, size_t b) {
    if (NL >= NESSC_MAX_LINES) return;
    nessc_line_starts[NL] = a;
    nessc_line_ends[NL] = b;
    NL++;
}
static size_t wrap_para(int font, const char *s, size_t p, size_t e, double w) {
    const unsigned char *u = (const unsigned char *)s;
    double pos = 0;
    size_t i = p, brk = p;
    while (i < e) {
        uint32_t cp;
        int len = nessc_utf8_decode(u + i, (int)(e - i), &cp);
        double adv = nessc_glyph_advance(font, cp);
        if (pos + adv > w && i > p) {
            if (cp == ' ') { while (i < e && s[i] == ' ') i++; return i; }
            return brk > p ? brk : i;
        }
        pos += adv;
        i += (size_t)len;
        if (cp == ' ' || cp == '-') brk = i;
    }
    return e;
}
int nessc_wrap(int font, const char *s, size_t n, double w) {
    NL = 0;
    w = NESSC_MAX(w, 20.0);
    for (size_t p = 0; p <= n && NL < NESSC_MAX_LINES;) {
        size_t e = p;
        while (e < n && s[e] != '\n') e++;
        if (e == p) line_out(p, p);
        for (size_t b = p; b < e && NL < NESSC_MAX_LINES;) {
            size_t be = wrap_para(font, s, b, e, w);
            line_out(b, be);
            b = be;
        }
        if (e >= n) break;
        p = e + 1;
    }
    return NL;
}
double nessc_wrap_lines(int font, const char *s, size_t n, double w, size_t *brk, int maxb, int *nb) {
    int k = nessc_wrap(font, s, n, w);
    *nb = NESSC_MIN(k, maxb);
    for (int i = 0; i < *nb; i++) brk[i] = nessc_line_starts[i];
    return k * NESSC_LINE_HEIGHT;
}
void nessc_text_line(NesscCanvas c, int font, const char *s, size_t a, size_t b, double x, double base, uint32_t col) {
    char buf[4096];
    size_t n = NESSC_MIN(b - a, sizeof(buf) - 1);
    while (n && (s[a + n - 1] == '\n')) n--;
    memcpy(buf, s + a, n);
    buf[n] = 0;
    if (n) nessc_draw_text(c, font, buf, x, base, col, 1);
}
double nessc_paragraph(NesscCanvas c, int font, const char *s, double x, double y, double w, uint32_t col, NesscRect clip) {
    if (!s) return y;
    int n = nessc_wrap(font, s, strlen(s), w);
    for (int i = 0; i < n; i++, y += NESSC_LINE_HEIGHT)
        if (c && y + NESSC_LINE_HEIGHT >= clip.y && y <= clip.y + clip.h) nessc_text_line(c, font, s, nessc_line_starts[i], nessc_line_ends[i], x, y + 13, col);
    return y;
}
static const char *const TEX[][2] = {
    { "rightarrow", "→" }, { "to", "→" }, { "leftarrow", "←" }, { "gets", "←" }, { "leftrightarrow", "↔" }, { "Rightarrow", "⇒" },
    { "Leftarrow", "⇐" }, { "Leftrightarrow", "⇔" }, { "implies", "⇒" }, { "iff", "⇔" }, { "mapsto", "↦" }, { "uparrow", "↑" },
    { "downarrow", "↓" }, { "times", "×" }, { "cdot", "·" }, { "div", "÷" }, { "pm", "±" }, { "approx", "≈" }, { "sim", "∼" },
    { "neq", "≠" }, { "ne", "≠" }, { "leq", "≤" }, { "le", "≤" }, { "geq", "≥" }, { "ge", "≥" }, { "ll", "«" }, { "gg", "»" },
    { "equiv", "≡" }, { "infty", "∞" }, { "deg", "°" }, { "circ", "°" }, { "ldots", "…" }, { "dots", "…" }, { "cdots", "⋯" },
    { "in", "∈" }, { "notin", "∉" }, { "subset", "⊂" }, { "cup", "∪" }, { "cap", "∩" }, { "forall", "∀" }, { "exists", "∃" },
    { "neg", "¬" }, { "land", "∧" }, { "lor", "∨" }, { "sqrt", "√" }, { "sum", "Σ" }, { "prod", "Π" }, { "partial", "∂" },
    { "alpha", "α" }, { "beta", "β" }, { "gamma", "γ" }, { "delta", "δ" }, { "Delta", "Δ" }, { "epsilon", "ε" }, { "theta", "θ" },
    { "lambda", "λ" }, { "mu", "μ" }, { "pi", "π" }, { "sigma", "σ" }, { "Sigma", "Σ" }, { "omega", "ω" }, { "Omega", "Ω" },
    { "quad", " " }, { "qquad", "  " }, { ",", " " }, { "%", "%" }, { "$", "$" }, { "{", "{" }, { "}", "}" },
};
static size_t tex_span(const char *s, size_t n, size_t i) {
    if (i + 2 >= n || s[i + 1] == ' ' || s[i + 1] == '$') return 0;
    int cmd = 0;
    for (size_t j = i + 1; j < n && j < i + 80; j++) {
        if (s[j] == '\\') cmd = 1;
        if (s[j] == '$') return cmd && s[j - 1] != ' ' ? j : 0;
    }
    return 0;
}
static size_t tex(const char *s, size_t a, size_t b, char *out, size_t k, size_t cap) {
    for (size_t i = a; i < b && k + 4 < cap; i++) {
        if (s[i] == '{' || s[i] == '}') continue;
        if (s[i] != '\\') { out[k++] = s[i]; continue; }
        size_t e = i + 1;
        while (e < b && isalpha((unsigned char)s[e])) e++;
        if (e == i + 1 && e < b) e++;
        const char *u = NULL;
        for (size_t t = 0; t < NESSC_COUNT_OF(TEX) && !u; t++)
            if (strlen(TEX[t][0]) == e - i - 1 && !strncmp(TEX[t][0], s + i + 1, e - i - 1)) u = TEX[t][1];
        if (u) for (; *u && k + 1 < cap; u++) out[k++] = *u;
        else for (size_t t = i + 1; t < e && k + 1 < cap; t++) out[k++] = s[t];
        i = e - 1;
    }
    return k;
}
static size_t emph(const char *s, size_t n, size_t i) {
    if (i + 2 >= n || isspace((unsigned char)s[i + 1]) || (i > 0 && isalnum((unsigned char)s[i - 1]))) return 0;
    for (size_t j = i + 2; j < n; j++)
        if (s[j] == s[i] && !isspace((unsigned char)s[j - 1]) && (j + 1 >= n || !isalnum((unsigned char)s[j + 1]))) return j;
    return 0;
}
static int closes(const char *s, size_t n, size_t i, char ch) {
    for (; i + 1 < n; i++) if (s[i] == ch && s[i + 1] == ch) return 1;
    return 0;
}
static size_t strip_inline(const char *s, size_t n, char *out, size_t cap, uint8_t *sty) {
    size_t k = 0, shut = 0, j;
    int code = 0, strong = 0;
    for (size_t i = 0; i < n && k + 1 < cap; i++) {
        size_t k0 = k;
        if (s[i] == '`') code = !code;
        else if (code) out[k++] = s[i];
        else if ((s[i] == '*' || s[i] == '_') && i + 1 < n && s[i + 1] == s[i]) { strong = !strong && closes(s, n, i + 2, s[i]); i++; }
        else if ((s[i] == '*' || s[i] == '_') && shut && i == shut) shut = 0;
        else if ((s[i] == '*' || s[i] == '_') && !shut && (shut = emph(s, n, i)) != 0) {}
        else if ((j = s[i] == '$' ? tex_span(s, n, i) : 0) != 0) { k = tex(s, i + 1, j, out, k, cap); i = j; }
        else out[k++] = s[i];
        if (sty) memset(sty + k0, code ? 2 : strong, k - k0);
    }
    out[k] = 0;
    return k;
}
static double pieces(NesscCanvas c, int base, const char *t, const uint8_t *sty, size_t a, size_t b, double x, double y, uint32_t col) {
    char buf[512];
    while (a < b) {
        size_t e = a;
        while (e < b && sty[e] == sty[a]) e++;
        size_t n = NESSC_MIN(e - a, sizeof(buf) - 1);
        memcpy(buf, t + a, n);
        buf[n] = 0;
        int f = sty[a] == 2 ? NESSC_FONT_MONO : sty[a] == 1 && base == NESSC_FONT_UI ? NESSC_FONT_UI_BOLD : base;
        double pw = nessc_text_width(f, buf);
        if (c && sty[a] == 2) nessc_fill_rect(c, nessc_rect(x - 1, y + 2, pw + 2, NESSC_LINE_HEIGHT - 3), 0xeef1f5, 1);
        if (c) nessc_draw_text(c, f, buf, x, y + 13, col, 1);
        x += pw;
        a = e;
    }
    return x;
}
static double md_line(NesscCanvas c, const char *t, const uint8_t *sty, size_t n, int base, double x, double y, double w, uint32_t col, NesscRect clip) {
    double cx = 0;
    for (size_t i = 0; i < n;) {
        size_t e = i, we;
        while (e < n && t[e] != ' ') e++;
        we = e;
        while (e < n && t[e] == ' ') e++;
        double ww = pieces(NULL, base, t, sty, i, we, 0, 0, 0);
        if (cx > 0 && cx + ww > w) { y += NESSC_LINE_HEIGHT; cx = 0; }
        NesscCanvas v = c && y + NESSC_LINE_HEIGHT >= clip.y && y <= clip.y + clip.h ? c : NULL;
        if (cx == 0 && ww > w) {
            size_t m = i, q;
            do {
                q = m + 1;
                while (q < we && ((unsigned char)t[q] & 0xC0) == 0x80) q++;
                if (m > i && pieces(NULL, base, t, sty, i, q, 0, 0, 0) > w) break;
                m = q;
            } while (m < we);
            pieces(v, base, t, sty, i, m, x, y, col);
            y += NESSC_LINE_HEIGHT;
            i = m;
            continue;
        }
        cx = pieces(v, base, t, sty, i, e, x + cx, y, col) - x;
        i = e;
    }
    return y + NESSC_LINE_HEIGHT;
}
size_t nessc_markdown_plain(const char *s, char *out, size_t cap) { return strip_inline(s, strlen(s), out, cap, NULL); }
static int is_rule_row(const char *s, size_t n) {
    for (size_t i = 0; i < n; i++) if (!strchr("|-: \t", s[i])) return 0;
    return 1;
}
static int cells(const char *s, size_t n, const char **cs, size_t *cn, int max) {
    size_t a = 0, b = n;
    while (a < b && (s[a] == ' ' || s[a] == '|')) { if (s[a] == '|') { a++; break; } a++; }
    while (b > a && (s[b - 1] == ' ' || s[b - 1] == '\r')) b--;
    if (b > a && s[b - 1] == '|') b--;
    int k = 0;
    size_t st = a;
    for (size_t i = a; i <= b && k < max; i++)
        if (i == b || s[i] == '|') {
            size_t x = st, y = i;
            while (x < y && s[x] == ' ') x++;
            while (y > x && s[y - 1] == ' ') y--;
            cs[k] = s + x;
            cn[k++] = y - x;
            st = i + 1;
        }
    return k;
}
static const char *md_table(NesscCanvas c, const char *t, double x, double *py, double w, uint32_t col, NesscRect clip) {
    enum { MC = 8 };
    const char *rows[256], *cs[MC];
    size_t rn[256], cn[MC];
    int nr = 0, ncol = 1;
    while (*t && nr < 256) {
        const char *le = strchr(t, '\n'), *u = t;
        size_t k = le ? (size_t)(le - t) : strlen(t);
        while (k && *u == ' ') { u++; k--; }
        if (!k || *u != '|') break;
        rows[nr] = u; rn[nr++] = k; t = le ? le + 1 : t + strlen(t);
    }
    for (int r = 0; r < nr; r++) ncol = NESSC_MAX(ncol, cells(rows[r], rn[r], cs, cn, MC));
    double cw = w / ncol, y = *py;
    char buf[4096];
    uint8_t sty[sizeof(buf)];
    for (int r = 0, shown = 0; r < nr; r++) {
        if (is_rule_row(rows[r], rn[r])) continue;
        int k = cells(rows[r], rn[r], cs, cn, MC);
        double h = 0;
        for (int i = 0; i < k; i++) {
            size_t m = strip_inline(cs[i], cn[i], buf, sizeof(buf), sty);
            h = NESSC_MAX(h, md_line(NULL, buf, sty, m, shown ? NESSC_FONT_UI : NESSC_FONT_UI_BOLD, 0, 0, cw - 12, 0, clip));
        }
        h += 8;
        if (c && y + h >= clip.y && y <= clip.y + clip.h) {
            if (!shown) nessc_fill_rect(c, nessc_rect(x, y, w, h), 0xeef1f5, 1);
            for (int i = 0; i < k; i++) {
                size_t m = strip_inline(cs[i], cn[i], buf, sizeof(buf), sty);
                md_line(c, buf, sty, m, shown ? NESSC_FONT_UI : NESSC_FONT_UI_BOLD, x + i * cw + 6, y + 4, cw - 12, col, clip);
            }
            nessc_horizontal_line(c, x, x + w, y + h, 0xd6dbe3, 1);
            for (int i = 1; i < ncol; i++) nessc_vertical_line(c, x + i * cw, y, y + h, 0xd6dbe3, 1);
        }
        y += h;
        shown++;
    }
    *py = y + 8;
    return t;
}
static const char *md_code(NesscCanvas c, const char *s, const char *l, const char *q, double x, double *py, double w, NesscRect clip, char *const *owner) {
    const char *end = q;
    int nl = 0;
    while (*end) {
        const char *le = strchr(end, '\n'), *t = end;
        size_t k = le ? (size_t)(le - end) : strlen(end);
        while (k && *t == ' ') { t++; k--; }
        if (k >= 3 && !strncmp(t, "```", 3)) break;
        nl++; end = le ? le + 1 : end + strlen(end);
    }
    const char *nx = !*end ? end : strchr(end, '\n') ? strchr(end, '\n') + 1 : end + strlen(end);
    double y = *py, h = nl * 16 + 30;
    *py = y + h + 8;
    if (!c || y + h < clip.y || y > clip.y + clip.h) return nx;
    char tag[24] = "";
    size_t tl = 0;
    for (const char *t = l + 3; tl + 1 < sizeof(tag) && *t && *t != '\n' && *t != ' ' && *t != '`'; t++) tag[tl++] = *t;
    nessc_fill_color(c, 0xf6f8fa, 1); nessc_add_rounded_rect(c, nessc_rect(x, y + 2, w, h), 6); nessc_fill_path(c);
    nessc_stroke_color(c, 0xd6dbe3, 1); nessc_add_rounded_rect(c, nessc_rect(x, y + 2, w, h), 6); nessc_stroke_path(c); 
    nessc_horizontal_line(c, x, x + w, y + 22, 0xe1e5eb, 1);
    nessc_draw_text(c, NESSC_FONT_SMALL, tag[0] ? tag : "code", x + 10, y + 16, 0x8a93a3, 1);
    if (NCODES < (int)NESSC_COUNT_OF(CODES) && owner) {
        CODES[NCODES].owner = owner; CODES[NCODES].off = (size_t)(q - s); CODES[NCODES].len = (size_t)(end - q);
        double bw = nessc_text_width(NESSC_FONT_SMALL_BOLD, "Copy") + 14;
        NesscRect br = nessc_rect(x + w - bw - 6, y + 5, bw, 16);
        nessc_fill_rect(c, br, nessc_is_pressed(NESSC_ZONE_CODE_COPY, NCODES) ? 0xd6dbe3 : 0xeef1f5, 1);
        nessc_draw_text(c, NESSC_FONT_SMALL_BOLD, "Copy", br.x + 7, br.y + 12, 0x3b4352, 1);
        nessc_click_zone(br, NESSC_ZONE_CODE_COPY, NCODES++, 1);
    }
    nessc_save(c);
    nessc_clip(c, nessc_rect(x, y + 22, w - 6, h - 20));
    double ly = y + 28, cw = nessc_text_width(NESSC_FONT_MONO, "M");
    int st = 0;
    uint8_t cls[4096];
    char buf[sizeof(cls) + 1];
    for (const char *t = q; t < end; ly += 16) {
        const char *le = strchr(t, '\n');
        size_t k = NESSC_MIN(le ? (size_t)(le - t) : strlen(t), sizeof(cls));
        memcpy(buf, t, k); buf[k] = 0;
        if (k) { nessc_highlight_line(tag, buf, (int)k, cls, &st); nessc_draw_text(c, NESSC_FONT_MONO, buf, x + 10, ly + 12, 0, 0); nessc_draw_mono(c, NESSC_FONT_MONO, x + 10, ly + 12, buf, (int)k, cls, 0x1d2330, 0, 4000, cw); }
        t = le ? le + 1 : t + strlen(t);
    }
    nessc_restore(c);
    return nx;
}
double nessc_markdown(NesscCanvas c, const char *s, double x, double y, double w, uint32_t col, NesscRect clip, char *const *owner) {
    if (!s) return y;
    char buf[8192];
    uint8_t sty[sizeof(buf)];
    for (const char *p = s; *p;) {
        const char *e = strchr(p, '\n');
        size_t n = e ? (size_t)(e - p) : strlen(p), ind = 0;
        const char *nx = e ? e + 1 : p + n;
        while (ind < n && p[ind] == ' ') ind++;
        const char *l = p + ind;
        size_t ln = n - ind, h = 0;
        if (ln >= 3 && !strncmp(l, "```", 3)) { p = md_code(c, s, l, nx, x, &y, w, clip, owner); continue; }
        if (ln && l[0] == '|') { p = md_table(c, p, x, &y, w, col, clip); continue; }
        if (!ln) { y += 8; p = nx; continue; }
        int font = NESSC_FONT_UI, quote = 0;
        const char *bullet = NULL;
        char num[16];
        while (ln && l[0] == '>') { quote++; l++; ln--; if (ln && l[0] == ' ') { l++; ln--; } }
        double dx = 14.0 * quote;
        while (h < ln && l[h] == '#') h++;
        if (h && h < ln && l[h] == ' ') { l += h + 1; ln -= h + 1; font = h <= 2 ? NESSC_FONT_TITLE : NESSC_FONT_UI_BOLD; y += 4; }
        else if (ln > 2 && (l[0] == '-' || l[0] == '*' || l[0] == '+') && l[1] == ' ') { bullet = "•"; l += 2; ln -= 2; dx += 16 + ind * 4; }
        else {
            size_t d = 0;
            while (d < ln && d < 3 && l[d] >= '0' && l[d] <= '9') d++;
            if (d && d + 1 < ln && (l[d] == '.' || l[d] == ')') && l[d + 1] == ' ') { snprintf(num, sizeof(num), "%.*s.", (int)d, l); bullet = num; l += d + 2; ln -= d + 2; dx += 22 + ind * 4; }
        }
        size_t k = strip_inline(l, ln, buf, sizeof(buf), sty);
        if (bullet && c && y + NESSC_LINE_HEIGHT >= clip.y && y <= clip.y + clip.h) nessc_draw_text(c, NESSC_FONT_UI, bullet, x + dx - 14, y + 13, col, 1);
        double qy = y;
        if (quote && !ln) y += NESSC_LINE_HEIGHT;
        else y = md_line(c, buf, sty, k, font, x + dx, y, w - dx, quote ? 0x5a6478 : col, clip);
        if (quote && c) for (int q = 0; q < quote; q++) nessc_fill_rect(c, nessc_rect(x + q * 14, qy + 1, 3, y - qy - 2), 0xc9ced6, 1);
        if (font == NESSC_FONT_TITLE) y += 4;
        p = nx;
    }
    return y;
}
