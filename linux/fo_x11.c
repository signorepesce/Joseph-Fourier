#include "fo_app.h"
#include "fo_canvas_impl.h"
#include <sys/socket.h>
#include <sys/un.h>
#include <poll.h>
#include <unistd.h>
#include <fcntl.h>
#include <pthread.h>
#include <sys/wait.h>
static int X = -1, WAKE[2] = { -1, -1 }, DIRTY = 1, QUIT, MINKC, MAXKC, KPK, DEAD, DEPTH = 24;
static uint32_t ROOT, VISUAL, WIN, GC, RID, RMASK, MAXREQ, SEQ, *KS, A_PROTO, A_DELETE, A_UTF8, A_CLIP, A_PROP, A_NAME, A_TARGETS;
static uint8_t QUEUE[64][32];
static int NQ, W = 1280, H = 820;
static uint32_t SW = 1920, SH = 1080, POP;
static double SCALE = 1;
static FoCanvas CV;
static char *CLIP;
static size_t CLIPN;
static void wr(const void *p, size_t n) {
    const uint8_t *b = p;
    while (n) { ssize_t k = write(X, b, n); if (k <= 0) { QUIT = 1; return; } b += k; n -= (size_t)k; }
}
static int rd(void *p, size_t n) {
    uint8_t *b = p;
    while (n) { ssize_t k = read(X, b, n); if (k <= 0) { QUIT = 1; return 0; } b += k; n -= (size_t)k; }
    return 1;
}
static void req(const uint8_t *h, size_t hn, const void *d, size_t dn) {
    static const uint8_t pad[4] = { 0 };
    wr(h, hn);
    if (dn) wr(d, dn);
    if ((hn + dn) & 3) wr(pad, 4 - ((hn + dn) & 3));
    SEQ++;
}
static void put16(uint8_t *p, unsigned v) { p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); }
static void put32(uint8_t *p, uint32_t v) { put16(p, v & 0xffff); put16(p + 2, v >> 16); }
static unsigned get16(const uint8_t *p) { return (unsigned)p[0] | (unsigned)p[1] << 8; }
static uint32_t get32(const uint8_t *p) { return get16(p) | (uint32_t)get16(p + 2) << 16; }
static uint8_t *reply(void) {
    uint8_t h[32];
    for (;;) {
        if (!rd(h, 32)) return NULL;
        if (h[0] == 1) {
            uint32_t extra = get32(h + 4) * 4;
            uint8_t *r = fo_malloc(32 + extra);
            memcpy(r, h, 32);
            if (extra && !rd(r + 32, extra)) { free(r); return NULL; }
            return r;
        }
        if (h[0] == 0) return NULL;
        if (NQ < (int)FO_COUNT_OF(QUEUE)) memcpy(QUEUE[NQ++], h, 32);
    }
}
static uint32_t atom(const char *name) {
    uint8_t h[8] = { 16, 0 };
    size_t n = strlen(name);
    put16(h + 2, (unsigned)(2 + (n + 3) / 4));
    put16(h + 4, (unsigned)n);
    req(h, 8, name, n);
    uint8_t *r = reply();
    uint32_t a = r ? get32(r + 8) : 0;
    free(r);
    return a;
}
static void prop(uint32_t win, uint32_t p, uint32_t type, int fmt, const void *d, size_t n) {
    uint8_t h[24] = { 18, 0 };
    size_t bytes = n * (size_t)fmt / 8;
    put16(h + 2, (unsigned)(6 + (bytes + 3) / 4));
    put32(h + 4, win); put32(h + 8, p); put32(h + 12, type);
    h[16] = (uint8_t)fmt;
    put32(h + 20, (uint32_t)n);
    req(h, 24, d, bytes);
}
static int auth(const char *num, char *name, uint8_t *data, int *dn) {
    char path[1024];
    const char *xa = getenv("XAUTHORITY"), *home = getenv("HOME");
    snprintf(path, sizeof(path), "%s", xa ? xa : "");
    if (!xa) snprintf(path, sizeof(path), "%s/.Xauthority", home ? home : "");
    FILE *f = fopen(path, "rb");
    uint8_t b[2];
    char fld[4][256];
    unsigned len[4];
    while (f && fread(b, 1, 2, f) == 2) {
        int ok = 1;
        for (int i = 0; i < 4 && ok; i++) {
            uint8_t l[2];
            ok = fread(l, 1, 2, f) == 2 && (len[i] = (unsigned)(l[0] << 8 | l[1])) < 256 && fread(fld[i], 1, len[i], f) == len[i];
            if (ok) fld[i][len[i]] = 0;
        }
        if (!ok) break;
        if ((!strcmp(fld[1], num) || !len[1]) && !strcmp(fld[2], "MIT-MAGIC-COOKIE-1") && len[3] <= 16) {
            strcpy(name, fld[2]); memcpy(data, fld[3], len[3]); *dn = (int)len[3];
            fclose(f);
            return 1;
        }
    }
    if (f) fclose(f);
    return 0;
}
static int open_display(void) {
    const char *d = getenv("DISPLAY");
    const char *colon = d ? strrchr(d, ':') : NULL;
    if (!colon) return 0;
    char num[16];
    snprintf(num, sizeof(num), "%d", atoi(colon + 1));
    struct sockaddr_un a = { 0 };
    a.sun_family = AF_UNIX;
    if (d[0] == '/') snprintf(a.sun_path, sizeof(a.sun_path), "%s", d);
    else snprintf(a.sun_path, sizeof(a.sun_path), "/tmp/.X11-unix/X%s", num);
    X = socket(AF_UNIX, SOCK_STREAM, 0);
    if (X < 0 || connect(X, (struct sockaddr *)&a, sizeof(a)) < 0) return 0;
    char name[32] = "";
    uint8_t data[16], h[12] = { 'l', 0, 11, 0, 0, 0 };
    int dn = 0;
    auth(num, name, data, &dn);
    put16(h + 6, (unsigned)strlen(name));
    put16(h + 8, (unsigned)dn);
    uint8_t body[64] = { 0 };
    size_t nl = (strlen(name) + 3) & ~(size_t)3;
    memcpy(body, name, strlen(name));
    memcpy(body + nl, data, (size_t)dn);
    wr(h, 12);
    wr(body, nl + (((size_t)dn + 3) & ~(size_t)3));
    return 1;
}
static int setup(void) {
    uint8_t h[8];
    if (!rd(h, 8) || h[0] != 1) return 0;
    size_t n = get16(h + 6) * 4;
    uint8_t *s = fo_malloc(n);
    if (!rd(s, n)) { free(s); return 0; }
    RID = get32(s + 4); RMASK = get32(s + 8); MAXREQ = get16(s + 18);
    MINKC = s[26]; MAXKC = s[27];
    size_t scr = 32 + ((get16(s + 16) + 3) & ~3u) + 8 * (size_t)s[21];
    ROOT = get32(s + scr); VISUAL = get32(s + scr + 32); DEPTH = s[scr + 38]; SW = get16(s + scr + 20); SH = get16(s + scr + 22);
    free(s);
    return 1;
}
static void keymap(void) {
    uint8_t h[8] = { 101, 0, 2, 0 };
    h[4] = (uint8_t)MINKC;
    h[5] = (uint8_t)(MAXKC - MINKC + 1);
    req(h, 8, NULL, 0);
    uint8_t *r = reply();
    if (!r) return;
    KPK = r[1];
    size_t n = (size_t)(MAXKC - MINKC + 1) * (size_t)KPK;
    KS = fo_malloc(n * 4);
    for (size_t i = 0; i < n; i++) KS[i] = get32(r + 32 + 4 * i);
    free(r);
}
static void make_window(void) {
    uint8_t h[40] = { 1, 0 };
    WIN = RID | 1;
    GC = RID | 2;
    put16(h + 2, 10);
    put32(h + 4, WIN); put32(h + 8, ROOT);
    put16(h + 16, (unsigned)W); put16(h + 18, (unsigned)H); put16(h + 22, 1);
    put32(h + 24, 0); put32(h + 28, 0x2 | 0x800);
    put32(h + 32, 0xebebeb);
    put32(h + 36, 1u | 2u | 4u | 8u | 0x40u | 0x8000u | 0x20000u);
    req(h, 40, NULL, 0);
    uint8_t g[16] = { 55, 0, 4, 0 };
    put32(g + 4, GC); put32(g + 8, WIN);
    req(g, 16, NULL, 0);
    A_PROTO = atom("WM_PROTOCOLS"); A_DELETE = atom("WM_DELETE_WINDOW"); A_UTF8 = atom("UTF8_STRING");
    A_CLIP = atom("CLIPBOARD"); A_PROP = atom("FO_SELECTION"); A_NAME = atom("_NET_WM_NAME"); A_TARGETS = atom("TARGETS");
    prop(WIN, A_PROTO, 4, 32, &A_DELETE, 1);
    prop(WIN, A_NAME, A_UTF8, 8, APP_NAME, strlen(APP_NAME));
    uint8_t m[8] = { 8, 0, 2, 0 };
    put32(m + 4, WIN);
    req(m, 8, NULL, 0);
}
static void present_to(uint32_t win, FoCanvas cv) {
    int pw, ph;
    size_t stride;
    uint8_t *px = fo_canvas_pixels(cv, &stride, &pw, &ph);
    int rows = FO_MAX(1, (int)((MAXREQ * 4 - 28) / ((size_t)pw * 4)));
    uint8_t *buf = fo_malloc((size_t)pw * 4 * (size_t)rows);
    for (int y = 0; y < ph; y += rows) {
        int n = FO_MIN(rows, ph - y);
        for (int r = 0; r < n; r++)
            for (int x = 0; x < pw; x++) {
                const uint8_t *s = px + (size_t)(y + r) * stride + (size_t)x * 4;
                uint8_t *o = buf + ((size_t)r * (size_t)pw + (size_t)x) * 4;
                o[0] = s[2]; o[1] = s[1]; o[2] = s[0]; o[3] = 0;
            }
        uint8_t h[24] = { 72, 2 };
        put16(h + 2, (unsigned)(6 + (size_t)pw * (size_t)n));
        put32(h + 4, win); put32(h + 8, GC);
        put16(h + 12, (unsigned)pw); put16(h + 14, (unsigned)n); put16(h + 18, (unsigned)y);
        h[21] = (uint8_t)DEPTH;
        req(h, 24, buf, (size_t)pw * 4 * (size_t)n);
    }
    free(buf);
}
static void draw(void) {
    CV = fo_canvas_resize(CV, W / SCALE, H / SCALE, SCALE);
    if (!CV) return;
    DIRTY = 0;
    fo_app_draw(CV, W / SCALE, H / SCALE);
    present_to(WIN, CV);
}
static uint32_t keysym(int kc, int shift) {
    if (!KS || kc < MINKC || kc > MAXKC) return 0;
    const uint32_t *k = KS + (size_t)(kc - MINKC) * (size_t)KPK;
    uint32_t s = shift && KPK > 1 && k[1] ? k[1] : k[0];
    if (shift && KPK > 1 && !k[1] && s >= 'a' && s <= 'z') s -= 32;
    return s;
}
static uint32_t greek(uint32_t k) {
    static const uint16_t ACC[] = { 0x386, 0x388, 0x389, 0x38a, 0x3aa, 0, 0x38c, 0x38e, 0x3ab, 0, 0x38f, 0, 0, 0, 0, 0, 0x3ac, 0x3ad, 0x3ae, 0x3af, 0x3ca, 0x390, 0x3cc, 0x3cd, 0x3cb, 0x3b0, 0x3ce };
    if (k >= 0x7a1 && k <= 0x7bb) return ACC[k - 0x7a1];
    if (k >= 0x7c1 && k <= 0x7d1) return 0x391 + k - 0x7c1;
    if (k == 0x7d2) return 0x3a3;
    if (k >= 0x7d4 && k <= 0x7d9) return 0x3a4 + k - 0x7d4;
    if (k >= 0x7e1 && k <= 0x7f1) return 0x3b1 + k - 0x7e1;
    if (k == 0x7f2) return 0x3c3;
    if (k == 0x7f3) return 0x3c2;
    if (k >= 0x7f4 && k <= 0x7f9) return 0x3c4 + k - 0x7f4;
    return 0;
}
static uint32_t to_unicode(uint32_t k) {
    if ((k >= 0x20 && k <= 0x7e) || (k >= 0xa0 && k <= 0xff)) return k;
    if (k >= 0x1000000) return k - 0x1000000;
    return greek(k);
}
static uint32_t compose(int dead, uint32_t u) {
    static const uint32_t T[][3] = { { 0x3b1, 0x3ac, 0 }, { 0x3b5, 0x3ad, 0 }, { 0x3b7, 0x3ae, 0 }, { 0x3b9, 0x3af, 0x3ca }, { 0x3bf, 0x3cc, 0 }, { 0x3c5, 0x3cd, 0x3cb }, { 0x3c9, 0x3ce, 0 },
                                     { 0x391, 0x386, 0 }, { 0x395, 0x388, 0 }, { 0x397, 0x389, 0 }, { 0x399, 0x38a, 0x3aa }, { 0x39f, 0x38c, 0 }, { 0x3a5, 0x38e, 0x3ab }, { 0x3a9, 0x38f, 0 },
                                     { 'a', 0xe1, 0xe4 }, { 'e', 0xe9, 0xeb }, { 'i', 0xed, 0xef }, { 'o', 0xf3, 0xf6 }, { 'u', 0xfa, 0xfc } };
    for (size_t i = 0; i < FO_COUNT_OF(T); i++) if (T[i][0] == u && T[i][dead]) return T[i][dead];
    return u;
}
static FoCanvas PC;
static double POPT;
static int CUR = -1;
static int utf8_put(char *s, uint32_t u) {
    if (u < 0x80) { s[0] = (char)u; return 1; }
    if (u < 0x800) { s[0] = (char)(0xc0 | u >> 6); s[1] = (char)(0x80 | (u & 63)); return 2; }
    s[0] = (char)(0xe0 | u >> 12); s[1] = (char)(0x80 | ((u >> 6) & 63)); s[2] = (char)(0x80 | (u & 63));
    return 3;
}
static void set_cursor(int k) {
    static const uint16_t GLYPH[5] = { 68, 152, 108, 68, 60 };
    static int made[5], font;
    if (k == CUR || k < 0 || k > 4) return;
    if (!font) {
        uint8_t h[20] = { 45, 0, 5, 0 };
        put32(h + 4, RID | 9);
        put16(h + 8, 6);
        memcpy(h + 12, "cursor", 6);
        req(h, 20, NULL, 0);
        font = 1;
    }
    if (!made[k]) {
        uint8_t g[32] = { 94, 0, 8, 0 };
        put32(g + 4, RID | (uint32_t)(10 + k)); put32(g + 8, RID | 9); put32(g + 12, RID | 9);
        put16(g + 16, GLYPH[k]); put16(g + 18, GLYPH[k] + 1u); put16(g + 26, 0xffff); put16(g + 28, 0xffff); put16(g + 30, 0xffff);
        req(g, 32, NULL, 0);
        made[k] = 1;
    }
    uint8_t c[16] = { 2, 0, 4, 0 };
    put32(c + 4, WIN); put32(c + 8, 0x4000); put32(c + 12, RID | (uint32_t)(10 + k));
    req(c, 16, NULL, 0);
    CUR = k;
}
static void pop_open(double x, double y, double w, double h) {
    uint8_t t[16] = { 40, 0, 4, 0 };
    put32(t + 4, WIN); put32(t + 8, ROOT); put16(t + 12, (unsigned)(int)(x * SCALE)); put16(t + 14, (unsigned)(int)(y * SCALE));
    req(t, 16, NULL, 0);
    uint8_t *r = reply();
    int rx = r ? (int16_t)get16(r + 12) : 0, ry = r ? (int16_t)get16(r + 14) : 0, pw = (int)lround(w * SCALE), ph = (int)lround(h * SCALE);
    free(r);
    rx = FO_MAX(0, FO_MIN(rx, (int)SW - pw));
    ry = FO_MAX(0, FO_MIN(ry, (int)SH - ph));
    POP = RID | 3;
    uint8_t c[44] = { 1, 0, 11, 0 };
    put32(c + 4, POP); put32(c + 8, ROOT); put16(c + 12, (unsigned)rx); put16(c + 14, (unsigned)ry); put16(c + 16, (unsigned)pw); put16(c + 18, (unsigned)ph); put16(c + 22, 1);
    put32(c + 28, 0x2 | 0x200 | 0x800); put32(c + 32, 0xf6f6f6); put32(c + 36, 1); put32(c + 40, 4u | 8u | 0x40u | 0x8000u);
    req(c, 44, NULL, 0);
    uint8_t m[8] = { 8, 0, 2, 0 };
    put32(m + 4, POP);
    req(m, 8, NULL, 0);
    uint8_t g[24] = { 26, 0, 6, 0 };
    put32(g + 4, POP); put16(g + 8, 0x4c); g[10] = 1; g[11] = 1;
    req(g, 24, NULL, 0);
    free(reply());
    PC = fo_canvas_resize(PC, w, h, SCALE);
    POPT = fo_now_ms();
}
static void pop_close(void) {
    uint8_t u[8] = { 27, 0, 2, 0 }, d[8] = { 4, 0, 2, 0 };
    req(u, 8, NULL, 0);
    put32(d + 4, POP);
    req(d, 8, NULL, 0);
    DIRTY = 1;
}
static void pop_run(int (*on)(const uint8_t *e, void *ctx), void (*paint)(void *ctx), void *ctx) {
    paint(ctx);
    present_to(POP, PC);
    for (int done = 0; !done && !QUIT;) {
        uint8_t e[32];
        if (!rd(e, 32)) return;
        int t = e[0] & 0x7f;
        if (t == 12 && get32(e + 4) == POP) { paint(ctx); present_to(POP, PC); }
        else if (t >= 2 && t <= 6) { done = on(e, ctx); if (!done) { paint(ctx); present_to(POP, PC); } }
        else if (t > 1 && NQ < (int)FO_COUNT_OF(QUEUE)) memcpy(QUEUE[NQ++], e, 32);
    }
}
enum { MI_ACT, MI_OFF, MI_SEP, MI_OPT, MI_HEAD };
typedef struct { const char *s; int idx, kind, on, depth; double y, h; } Mi;
typedef struct { Mi m[256]; int n, hi, pick; double w; unsigned char *tog; } Menu;
static double menu_height(const Menu *u) { return u->n ? u->m[u->n - 1].y + u->m[u->n - 1].h + 5 : 10; }
static void menu_build(Menu *u, const char *const *items, int n) {
    double y = 5;
    int depth = 0;
    u->n = 0; u->w = 120; u->hi = -1; u->pick = -1;
    for (int i = 0; i < n && u->n < 256; i++) {
        const char *s = items[i];
        if (!strcmp(s, "<")) { depth = FO_MAX(0, depth - 1); continue; }
        Mi *m = &u->m[u->n++];
        *m = (Mi){ s, i, MI_ACT, 0, depth, y, 22 };
        if (!strcmp(s, "-")) { m->kind = MI_SEP; m->h = 9; }
        else if (s[0] == '>') { m->kind = MI_HEAD; m->s = s + 1; depth++; }
        else if (s[0] == '!') { m->kind = MI_OFF; m->s = s + 1; }
        else if (s[0] == '~') { m->kind = MI_OPT; m->s = s + 1; if (!strncmp(m->s, "✓ ", strlen("✓ "))) { m->on = 1; m->s += strlen("✓ "); } }
        if (m->kind != MI_SEP) u->w = FO_MAX(u->w, fo_text_width(m->kind == MI_HEAD ? FO_FONT_UI_BOLD : FO_FONT_UI, m->s) + 44 + 14 * m->depth);
        y += m->h;
    }
}
static void menu_paint(void *ctx) {
    const Menu *u = ctx;
    double h = menu_height(u);
    fo_fill_rect(PC, fo_rect(0, 0, u->w, h), 0xf6f6f6, 1);
    fo_stroke_color(PC, 0xb9bec7, 1);
    fo_line_width(PC, 1);
    fo_stroke_rect(PC, fo_rect(0.5, 0.5, u->w - 1, h - 1));
    for (int i = 0; i < u->n; i++) {
        const Mi *m = &u->m[i];
        if (m->kind == MI_SEP) { fo_horizontal_line(PC, 8, u->w - 8, m->y + 4, 0xd6d9de, 1); continue; }
        int lit = i == u->hi && (m->kind == MI_ACT || m->kind == MI_OPT);
        if (lit) { fo_add_rounded_rect(PC, fo_rect(5, m->y, u->w - 10, m->h), 4); fo_fill_color(PC, 0x3b74dc, 1); fo_fill_path(PC); }
        uint32_t col = lit ? 0xffffff : m->kind == MI_OFF || m->kind == MI_HEAD ? 0x9aa0aa : 0x1d2330;
        double x = 24 + 14 * m->depth;
        if (m->on) fo_draw_text(PC, FO_FONT_UI, "✓", x - 15, m->y + 15, col, 1);
        fo_draw_text(PC, m->kind == MI_HEAD ? FO_FONT_UI_BOLD : FO_FONT_UI, m->s, x, m->y + 15, col, 1);
    }
}
static int menu_at(const Menu *u, double x, double y) {
    for (int i = 0; x >= 0 && x < u->w && i < u->n; i++) if (y >= u->m[i].y && y < u->m[i].y + u->m[i].h) return i;
    return -1;
}
static int activate(Menu *u, int i) {
    if (i < 0) return 0;
    Mi *m = &u->m[i];
    if (m->kind == MI_OPT) { m->on = !m->on; if (u->tog) u->tog[m->idx]++; return 0; }
    if (m->kind != MI_ACT) return 0;
    u->pick = m->idx;
    return 1;
}
static int menu_on(const uint8_t *e, void *ctx) {
    Menu *u = ctx;
    int t = e[0] & 0x7f;
    double x = (int16_t)get16(e + 24) / SCALE, y = (int16_t)get16(e + 26) / SCALE;
    if (t == 6) { u->hi = menu_at(u, x, y); return 0; }
    if (t == 4) return menu_at(u, x, y) < 0;
    if (t == 5) return fo_now_ms() - POPT > 300 && activate(u, menu_at(u, x, y));
    if (t != 2) return 0;
    uint32_t k = keysym(e[1], 0);
    if (k == 0xff1b) return 1;
    if (k == 0xff0d || k == 0xff8d) return activate(u, u->hi);
    int d = k == 0xff54 ? 1 : k == 0xff52 ? -1 : 0, i = u->hi < 0 ? (d > 0 ? -1 : u->n) : u->hi;
    for (int s = 0; d && s < u->n; s++) {
        i = (i + d + u->n) % u->n;
        if (u->m[i].kind == MI_ACT || u->m[i].kind == MI_OPT) { u->hi = i; break; }
    }
    return 0;
}
static int h_menu(void *w, const char *const *items, int n, double x, double y, unsigned char *toggled) {
    static Menu u;
    if (!WIN) return -1;
    menu_build(&u, items, n);
    u.tog = toggled;
    pop_open(x, y, u.w, menu_height(&u));
    pop_run(menu_on, menu_paint, &u);
    pop_close();
    return u.pick;
}
typedef struct { const char *msg, *info, *btn[3]; int nb, pick; char *field; size_t cap; double w, h, fy, by, bx[3], bw[3]; } Dlg;
static void dlg_layout(Dlg *d) {
    d->w = 420;
    double y = fo_draw_text_wrapped(NULL, FO_FONT_UI_BOLD, d->msg, 20, 30, d->w - 40, 17, 0);
    if (d->info && *d->info) y = fo_draw_text_wrapped(NULL, FO_FONT_SMALL, d->info, 20, y + 4, d->w - 40, 15, 0);
    d->fy = y;
    if (d->field) y += 36;
    d->by = y + 6;
    d->h = d->by + 40;
    double x = d->w - 20;
    for (int i = 0; i < d->nb; i++) { d->bw[i] = FO_MAX(80.0, fo_text_width(FO_FONT_UI, d->btn[i]) + 28); x -= d->bw[i]; d->bx[i] = x; x -= 10; }
}
static void dlg_paint(void *ctx) {
    const Dlg *d = ctx;
    fo_fill_rect(PC, fo_rect(0, 0, d->w, d->h), 0xf2f2f2, 1);
    fo_stroke_color(PC, 0xb0b5bd, 1);
    fo_line_width(PC, 1);
    fo_stroke_rect(PC, fo_rect(0.5, 0.5, d->w - 1, d->h - 1));
    double y = fo_draw_text_wrapped(PC, FO_FONT_UI_BOLD, d->msg, 20, 30, d->w - 40, 17, 0x1d2330);
    if (d->info && *d->info) fo_draw_text_wrapped(PC, FO_FONT_SMALL, d->info, 20, y + 4, d->w - 40, 15, 0x4a5262);
    if (d->field) {
        FoRect f = fo_rect(20, d->fy + 4, d->w - 40, 24);
        fo_fill_rect(PC, f, 0xffffff, 1);
        fo_stroke_rect(PC, fo_rect(f.x + 0.5, f.y + 0.5, f.w - 1, f.h - 1));
        double tw = fo_draw_text_cut(PC, FO_FONT_UI, d->field, f.x + 6, f.y + 16, f.w - 14, 0x1d2330, 1);
        fo_vertical_line(PC, f.x + 7 + tw, f.y + 5, f.y + f.h - 5, 0x3b74dc, 1);
    }
    for (int i = 0; i < d->nb; i++) {
        FoRect b = fo_rect(d->bx[i], d->by, d->bw[i], 24);
        fo_add_rounded_rect(PC, b, 5);
        fo_fill_color(PC, i == 0 ? 0x3b74dc : 0xffffff, 1);
        fo_fill_path(PC);
        fo_add_rounded_rect(PC, fo_rect(b.x + 0.5, b.y + 0.5, b.w - 1, b.h - 1), 5);
        fo_stroke_color(PC, i == 0 ? 0x2c5fbf : 0xb0b5bd, 1);
        fo_stroke_path(PC);
        fo_draw_text(PC, FO_FONT_UI, d->btn[i], b.x + (b.w - fo_text_width(FO_FONT_UI, d->btn[i])) / 2, b.y + 16, i == 0 ? 0xffffff : 0x1d2330, 1);
    }
}
static int dlg_key(Dlg *d, const uint8_t *e) {
    unsigned st = get16(e + 28);
    uint32_t k = keysym(e[1], st & 1), u;
    if (k == 0xff0d || k == 0xff8d) { d->pick = 0; return 1; }
    if (k == 0xff1b) {
        d->pick = d->nb - 1;
        for (int i = 0; i < d->nb; i++) if (!strcmp(d->btn[i], "Cancel")) d->pick = i;
        return 1;
    }
    size_t n = d->field ? strlen(d->field) : 0;
    if (d->field && k == 0xff08) { while (n && (d->field[n - 1] & 0xC0) == 0x80) n--; if (n) d->field[n - 1] = 0; }
    else if (d->field && !(st & 4) && (u = to_unicode(k)) >= 0x20 && n + 4 < d->cap) d->field[n + (size_t)utf8_put(d->field + n, u)] = 0;
    return 0;
}
static int dlg_on(const uint8_t *e, void *ctx) {
    Dlg *d = ctx;
    int t = e[0] & 0x7f;
    double x = (int16_t)get16(e + 24) / SCALE, y = (int16_t)get16(e + 26) / SCALE;
    if (t == 2) return dlg_key(d, e);
    if (t != 5) return 0;
    for (int i = 0; i < d->nb; i++) if (x >= d->bx[i] && x < d->bx[i] + d->bw[i] && y >= d->by && y < d->by + 24) { d->pick = i; return 1; }
    return 0;
}
static int dialog(Dlg *d) {
    if (!WIN) { fprintf(stderr, "%s %s\n", d->msg, d->info ? d->info : ""); return 0; }
    dlg_layout(d);
    d->pick = 0;
    pop_open((W / SCALE - d->w) / 2, (H / SCALE - d->h) / 3, d->w, d->h);
    pop_run(dlg_on, dlg_paint, d);
    pop_close();
    return d->pick;
}
static int h_alert(void *w, const char *msg, const char *info, const char *b1, const char *b2, const char *b3) {
    Dlg d = { msg ? msg : "", info, { b1 ? b1 : "OK", b2, b3 }, b1 && b2 ? (b3 ? 3 : 2) : 1, 0, NULL, 0, 0, 0, 0, 0, { 0 }, { 0 } };
    return dialog(&d);
}
static char *ask(const char *msg, const char *def) {
    char buf[1024];
    snprintf(buf, sizeof(buf), "%s", def ? def : "");
    Dlg d = { msg ? msg : "", NULL, { "OK", "Cancel", NULL }, 2, 0, buf, sizeof(buf), 0, 0, 0, 0, { 0 }, { 0 } };
    return dialog(&d) == 0 && buf[0] ? fo_strdup(buf) : NULL;
}
static char *h_prompt(void *w, const char *msg, const char *def) { return ask(msg, def); }
static char *h_open_panel(void *w) {
    char cwd[900] = "", def[1024];
    snprintf(def, sizeof(def), "%s/", getcwd(cwd, sizeof(cwd)) ? cwd : "");
    return ask("Open file or folder:", def);
}
static char *h_save_panel(void *w, const char *name) {
    char cwd[900] = "", def[1024];
    snprintf(def, sizeof(def), "%s/%s", getcwd(cwd, sizeof(cwd)) ? cwd : "", name ? name : "untitled");
    return ask("Save as:", def);
}
static void xdg_open(const char *path) {
    pid_t p = fork();
    if (p == 0) {
        if (fork() == 0) { execlp("xdg-open", "xdg-open", path, (char *)NULL); _exit(127); }
        _exit(0);
    }
    if (p > 0) waitpid(p, NULL, 0);
}
static void h_open_path(void *w, const char *path) { if (path && *path) xdg_open(path); }
static void h_reveal(void *w, const char *path) {
    char dir[1024];
    snprintf(dir, sizeof(dir), "%s", path ? path : "");
    char *slash = strrchr(dir, '/');
    if (slash && slash != dir) *slash = 0;
    if (*dir) xdg_open(dir);
}
static int mods(unsigned st) { return (st & 1 ? FO_KEY_SHIFT : 0) | (st & 4 ? FO_KEY_CMD : 0) | (st & 8 ? FO_KEY_ALT : 0); }
static int shortcut(uint32_t k, int m) {
    if (!(m & FO_KEY_CMD)) return 0;
    for (int i = 0; i < FO_APP_MENU_COUNT; i++) {
        const FoMenuItem *it = &FO_APP_MENUS[i];
        if (it->tag && it->key && it->key[0] && !it->key[1] && (uint32_t)(it->key[0] | 0x20) == (k | 0x20) && it->mods == m) { fo_app_menu(it->tag); return 1; }
    }
    return 0;
}
static void command(uint32_t k, int m) {
    static const struct { uint32_t k; const char *sel, *shifted; } C[] = {
        { 0xff0d, "insertNewline:", "insertNewlineShift:" }, { 0xff8d, "insertNewline:", "insertNewlineShift:" }, { 0xff08, "deleteBackward:", "deleteBackward:" }, { 0xffff, "deleteForward:", "deleteForward:" },
        { 0xff51, "moveLeft:", "moveLeftAndModifySelection:" }, { 0xff53, "moveRight:", "moveRightAndModifySelection:" }, { 0xff52, "moveUp:", "moveUpAndModifySelection:" }, { 0xff54, "moveDown:", "moveDownAndModifySelection:" },
        { 0xff50, "moveToBeginningOfLine:", "moveToBeginningOfLineAndModifySelection:" }, { 0xff57, "moveToEndOfLine:", "moveToEndOfLineAndModifySelection:" },
        { 0xff55, "pageUp:", "pageUpAndModifySelection:" }, { 0xff56, "pageDown:", "pageDownAndModifySelection:" }, { 0xff09, "insertTab:", "insertBacktab:" }, { 0xff1b, "cancelOperation:", "cancelOperation:" } };
    for (size_t i = 0; i < FO_COUNT_OF(C); i++) if (C[i].k == k) { fo_app_key_command(m & FO_KEY_SHIFT ? C[i].shifted : C[i].sel); return; }
}
static void key(const uint8_t *e) {
    unsigned st = get16(e + 28);
    int m = mods(st);
    uint32_t k = keysym(e[1], st & 1), u;
    if (k == 0xfe51 || k == 0xfe57) { DEAD = k == 0xfe51 ? 1 : 2; return; }
    if (shortcut(keysym(e[1], 0), m)) return;
    if (!(m & FO_KEY_CMD) && (u = to_unicode(k)) != 0) {
        if (DEAD) u = compose(DEAD, u);
        DEAD = 0;
        char s[5] = { 0 };
        if (u < 0x80) s[0] = (char)u;
        else if (u < 0x800) { s[0] = (char)(0xc0 | u >> 6); s[1] = (char)(0x80 | (u & 63)); }
        else { s[0] = (char)(0xe0 | u >> 12); s[1] = (char)(0x80 | ((u >> 6) & 63)); s[2] = (char)(0x80 | (u & 63)); }
        fo_app_typed(s);
        return;
    }
    command(k, m);
}
static void selection_request(const uint8_t *e) {
    uint32_t req_win = get32(e + 12), target = get32(e + 20), p = get32(e + 24);
    if (target == A_TARGETS) { uint32_t t[2] = { A_TARGETS, A_UTF8 }; prop(req_win, p, 4, 32, t, 2); }
    else if (CLIP && (target == A_UTF8 || target == 31)) prop(req_win, p, target, 8, CLIP, CLIPN);
    else p = 0;
    uint8_t ev[44] = { 25, 0, 11, 0 }, *n = ev + 12;
    put32(ev + 4, req_win);
    put32(ev + 8, 0);
    n[0] = 31; put32(n + 4, get32(e + 4)); put32(n + 8, req_win); put32(n + 12, get32(e + 16)); put32(n + 16, target); put32(n + 20, p);
    req(ev, 44, NULL, 0);
}
static void event(const uint8_t *e) {
    int t = e[0] & 0x7f;
    double x = (int16_t)get16(e + 24) / SCALE, y = (int16_t)get16(e + 26) / SCALE;
    if (t == 2) key(e);
    else if (t == 4 && e[1] >= 4 && e[1] <= 7) fo_app_scroll(x, y, e[1] == 6 ? 40 : e[1] == 7 ? -40 : 0, e[1] == 4 ? 40 : e[1] == 5 ? -40 : 0);
    else if ((t == 4 && e[1] <= 3) || (t == 5 && e[1] == 1)) {
        static double last;
        static int clicks;
        if (t == 4) { clicks = fo_now_ms() - last < 400 ? clicks + 1 : 1; last = fo_now_ms(); }
        fo_app_mouse(t == 4 ? (e[1] == 3 ? FO_MOUSE_RIGHT_DOWN : FO_MOUSE_DOWN) : FO_MOUSE_UP, x, y, clicks, mods(get16(e + 28)));
    } else if (t == 6) { if (get16(e + 28) & 0x100) fo_app_mouse(FO_MOUSE_DRAG, x, y, 1, mods(get16(e + 28))); else fo_app_mouse_moved(x, y); set_cursor(fo_app_cursor(x, y)); }
    else if (t == 12 && !get16(e + 16)) DIRTY = 1;
    else if (t == 22 && ((int)get16(e + 20) != W || (int)get16(e + 22) != H)) { W = (int)get16(e + 20); H = (int)get16(e + 22); DIRTY = 1; }
    else if (t == 33 && get32(e + 12) == A_DELETE) QUIT = fo_app_can_quit();
    else if (t == 30) selection_request(e);
    else if (t == 34) { free(KS); KS = NULL; keymap(); }
    if (t >= 2 && t <= 6) DIRTY = 1;
}
static void h_redraw(void *w) { DIRTY = 1; }
static void h_redraw_rect(void *w, double x, double y, double ww, double h) { DIRTY = 1; }
static void h_set_title(void *w, const char *t) { if (WIN) prop(WIN, A_NAME, A_UTF8, 8, t, strlen(t)); }
static void h_clipboard_set(void *w, const char *s, size_t n) {
    free(CLIP);
    CLIP = fo_malloc(n + 1);
    memcpy(CLIP, s, n);
    CLIPN = n;
    uint8_t h[16] = { 22, 0, 4, 0 };
    put32(h + 4, WIN); put32(h + 8, A_CLIP); put32(h + 12, 0);
    req(h, 16, NULL, 0);
}
static char *h_clipboard_get(void *w, size_t *n) {
    uint8_t h[24] = { 24, 0, 6, 0 };
    put32(h + 4, WIN); put32(h + 8, A_CLIP); put32(h + 12, A_UTF8); put32(h + 16, A_PROP); put32(h + 20, 0);
    req(h, 24, NULL, 0);
    for (int tries = 0; tries < 200 && !QUIT; tries++) {
        struct pollfd p = { X, POLLIN, 0 };
        if (poll(&p, 1, 10) <= 0) continue;
        uint8_t e[32];
        if (!rd(e, 32)) return NULL;
        if ((e[0] & 0x7f) != 31) { if (NQ < (int)FO_COUNT_OF(QUEUE)) memcpy(QUEUE[NQ++], e, 32); continue; }
        if (!get32(e + 20)) return NULL;
        uint8_t g[24] = { 20, 1, 6, 0 };
        put32(g + 4, WIN); put32(g + 8, A_PROP); put32(g + 12, 0); put32(g + 16, 0); put32(g + 20, 1 << 20);
        req(g, 24, NULL, 0);
        uint8_t *r = reply();
        if (!r) return NULL;
        *n = get32(r + 16);
        char *s = fo_malloc(*n + 1);
        memcpy(s, r + 32, *n);
        s[*n] = 0;
        free(r);
        return s;
    }
    return NULL;
}
static void h_watch(void *w, const char *root) {}
static int h_trash(void *w, const char *path) { return -1; }
static void h_path(void *w, const char *path) {}
static int h_resource(void *w, const char *name, char *out, size_t cap) { return 0; }
static void h_set_key(void *w, int tag, const char *key, int mods) {}
static void h_new_window(void *w) {}
static int h_clipboard_image(void *w, const char *png_out) { return 0; }
static void h_window_close(void *w) { QUIT = fo_app_can_quit(); }
static const FoPlatform HOST = { h_redraw, h_redraw_rect, h_set_title, h_clipboard_set, h_clipboard_get, h_open_panel, h_save_panel, h_alert, h_menu,
                                 h_watch, h_trash, h_reveal, h_resource, h_set_key, h_new_window, h_prompt, h_open_path, h_clipboard_image, h_path, h_window_close };
double fo_gpu_memory(void) { return 0; }
FoImage fo_image_decode_platform(const char *path, int max_px) { return NULL; }
void fo_wakeup_from_thread(void) { if (WAKE[1] >= 0 && write(WAKE[1], "w", 1) < 0) return; }
static void loop(void) {
    while (!QUIT) {
        while (NQ && !QUIT) { uint8_t e[32]; memcpy(e, QUEUE[0], 32); memmove(QUEUE[0], QUEUE[1], (size_t)--NQ * 32); event(e); }
        if (DIRTY) draw();
        struct pollfd p[2] = { { X, POLLIN, 0 }, { WAKE[0], POLLIN, 0 } };
        if (poll(p, 2, DIRTY ? 0 : -1) <= 0) continue;
        if (p[1].revents & POLLIN) { char b[64]; if (read(WAKE[0], b, sizeof(b)) > 0) { fo_app_wakeup(); DIRTY = 1; } }
        if (p[0].revents & (POLLIN | POLLHUP)) { uint8_t e[32]; if (rd(e, 32)) event(e); }
    }
}
int main(int argc, char **argv) {
    fo_platform_bind(&HOST, NULL);
    int h = fo_app_headless(argc, argv);
    if (h >= 0) return h;
    if (!open_display() || !setup()) { fprintf(stderr, "%s: cannot open the X display (DISPLAY=%s)\n", APP_NAME, getenv("DISPLAY") ? getenv("DISPLAY") : ""); return 1; }
    if (getenv("GDK_SCALE")) SCALE = FO_CLAMP(atof(getenv("GDK_SCALE")), 1.0, 4.0);
    if (pipe(WAKE) == 0) fcntl(WAKE[0], F_SETFL, O_NONBLOCK);
    keymap();
    make_window();
    fo_app_init();
    loop();
    return 0;
}
