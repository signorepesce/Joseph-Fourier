#include "nessc_app.h"
#include "nessc_canvas_impl.h"
#include "nessc_files.h"
#include <sys/socket.h>
#include <sys/un.h>
#include <poll.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/ipc.h>
#include <sys/shm.h>
enum { SEG = 20, BAR_H = 26 };
typedef struct { int w, h, id; uint32_t seg, *px; } Surf;
static int X = -1, WAKE[2] = { -1, -1 }, WATCH = -1, DIRTY = 1, FULL = 1, QUIT, MINKC, MAXKC, KPK, DEAD, DEPTH = 24, SHM, BIG;
static uint32_t ROOT, VISUAL, WIN, GC, RID, RMASK, MAXREQ, SEQ, ERR = 1 << 16, *KS, A_PROTO, A_DELETE, A_UTF8, A_CLIP, A_PROP, A_NAME, A_TARGETS, A_PNG, A_INCR, CLIPT;
static uint8_t QUEUE[65][32];
static int NQ, W = 1280, H = 820;
static uint32_t SW = 1920, SH = 1080, POP;
static double SCALE = 1, BAR;
static Surf MAIN, POPS;
static NesscCanvas CV;
static uint8_t *CLIP;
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
static void put16(uint8_t *p, unsigned v) { p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); }
static void put32(uint8_t *p, uint32_t v) { put16(p, v & 0xffff); put16(p + 2, v >> 16); }
static unsigned get16(const uint8_t *p) { return (unsigned)p[0] | (unsigned)p[1] << 8; }
static uint32_t get32(const uint8_t *p) { return get16(p) | (uint32_t)get16(p + 2) << 16; }
static void req(const uint8_t *h, size_t hn, const void *d, size_t dn) {
    static const uint8_t pad[4] = { 0 };
    uint8_t b[64];
    size_t words = (hn + dn + 3) / 4, big = words > 0xffff ? 4 : 0;
    if (words + 1 > MAXREQ && MAXREQ) return;
    memcpy(b, h, 4);
    memcpy(b + 4 + big, h + 4, hn - 4);
    put16(b + 2, big ? 0 : (unsigned)words);
    if (big) put32(b + 4, (uint32_t)words + 1);
    wr(b, hn + big);
    if (dn) wr(d, dn);
    if ((hn + dn) & 3) wr(pad, 4 - ((hn + dn) & 3));
    SEQ++;
}
static void keep(const uint8_t *e) { if (NQ < (int)NESSC_COUNT_OF(QUEUE) - 1) memcpy(QUEUE[NQ++], e, 32); }
static uint8_t *reply(void) {
    uint8_t h[32];
    for (;;) {
        if (!rd(h, 32)) return NULL;
        int mine = get16(h + 2) == (SEQ & 0xffff);
        if (h[0] == 1) {
            uint32_t extra = get32(h + 4) * 4;
            uint8_t *r = nessc_malloc(32 + (size_t)extra);
            memcpy(r, h, 32);
            if (extra && !rd(r + 32, extra)) { free(r); return NULL; }
            if (mine) return r;
            free(r);
        } else if (h[0] == 0) {
            ERR = get16(h + 2);
            if (mine) return NULL;
        } else keep(h);
    }
}
static int accepted(void) {
    uint32_t s = SEQ & 0xffff;
    uint8_t h[4] = { 43, 0 };
    ERR = 1 << 16;
    req(h, 4, NULL, 0);
    free(reply());
    return ERR != s && !QUIT;
}
static int extension(const char *name) {
    uint8_t h[8] = { 98, 0 };
    put16(h + 4, (unsigned)strlen(name));
    req(h, 8, name, strlen(name));
    uint8_t *r = reply();
    int op = r && r[8] ? r[9] : 0;
    free(r);
    return op;
}
static uint32_t atom(const char *name) {
    uint8_t h[8] = { 16, 0 };
    size_t n = strlen(name);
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
    uint8_t *s = nessc_malloc(n);
    if (!rd(s, n)) { free(s); return 0; }
    RID = get32(s + 4); RMASK = get32(s + 8); MAXREQ = get16(s + 18);
    MINKC = s[26]; MAXKC = s[27];
    size_t scr = 32 + ((get16(s + 16) + 3) & ~3u) + 8 * (size_t)s[21];
    ROOT = get32(s + scr); VISUAL = get32(s + scr + 32); DEPTH = s[scr + 38]; SW = get16(s + scr + 20); SH = get16(s + scr + 22);
    free(s);
    return 1;
}
static void keymap(void) {
    uint8_t h[8] = { 101, 0 };
    h[4] = (uint8_t)MINKC;
    h[5] = (uint8_t)(MAXKC - MINKC + 1);
    req(h, 8, NULL, 0);
    uint8_t *r = reply();
    if (!r) return;
    KPK = r[1];
    size_t n = (size_t)(MAXKC - MINKC + 1) * (size_t)KPK;
    KS = nessc_malloc(n * 4);
    for (size_t i = 0; i < n; i++) KS[i] = get32(r + 32 + 4 * i);
    free(r);
}
static void extensions(void) {
    BIG = extension("BIG-REQUESTS");
    uint8_t b[4] = { (uint8_t)BIG, 0 };
    if (BIG) {
        req(b, 4, NULL, 0);
        uint8_t *r = reply();
        if (r) MAXREQ = get32(r + 8);
        free(r);
    }
    SHM = extension("MIT-SHM");
}
static void title(const char *s) {
    prop(WIN, 39, A_UTF8, 8, s, strlen(s));
    prop(WIN, A_NAME, A_UTF8, 8, s, strlen(s));
}
static void make_window(void) {
    uint8_t h[40] = { 1, 0 };
    WIN = RID | 1;
    GC = RID | 2;
    put32(h + 4, WIN); put32(h + 8, ROOT);
    put16(h + 16, (unsigned)W); put16(h + 18, (unsigned)H); put16(h + 22, 1);
    put32(h + 24, 0); put32(h + 28, 0x2 | 0x800);
    put32(h + 32, 0xebebeb);
    put32(h + 36, 1u | 4u | 8u | 0x40u | 0x8000u | 0x20000u | 0x400000u);
    req(h, 40, NULL, 0);
    uint8_t g[16] = { 55, 0 };
    put32(g + 4, GC); put32(g + 8, WIN);
    req(g, 16, NULL, 0);
    A_PROTO = atom("WM_PROTOCOLS"); A_DELETE = atom("WM_DELETE_WINDOW"); A_UTF8 = atom("UTF8_STRING");
    A_CLIP = atom("CLIPBOARD"); A_PROP = atom("NESSC_SELECTION"); A_NAME = atom("_NET_WM_NAME"); A_TARGETS = atom("TARGETS");
    A_PNG = atom("image/png"); A_INCR = atom("INCR");
    prop(WIN, A_PROTO, 4, 32, &A_DELETE, 1);
    title(APP_NAME);
    prop(WIN, 67, 31, 8, APP_NAME "\0" APP_NAME, 2 * sizeof(APP_NAME));
    uint8_t m[8] = { 8, 0 };
    put32(m + 4, WIN);
    req(m, 8, NULL, 0);
}
static void surf_free(Surf *s) {
    if (s->seg) {
        uint8_t h[8] = { (uint8_t)SHM, 2 };
        put32(h + 4, s->seg);
        req(h, 8, NULL, 0);
        shmdt(s->px);
    } else free(s->px);
    *s = (Surf){ 0 };
}
static int surf_size(Surf *s, uint32_t seg, int w, int h) {
    if (s->px && s->w == w && s->h == h) return 0;
    surf_free(s);
    size_t n = (size_t)w * (size_t)h * 4;
    *s = (Surf){ w, h, SHM ? shmget(IPC_PRIVATE, n, IPC_CREAT | 0600) : -1, 0, NULL };
    void *m = s->id >= 0 ? shmat(s->id, NULL, 0) : (void *)-1;
    if (m != (void *)-1) {
        uint8_t a[16] = { (uint8_t)SHM, 1 };
        put32(a + 4, seg); put32(a + 8, (uint32_t)s->id);
        req(a, 16, NULL, 0);
        if (accepted()) { s->seg = seg; s->px = m; }
        else { shmdt(m); SHM = 0; }
    }
    if (s->id >= 0) shmctl(s->id, IPC_RMID, NULL);
    if (!s->px) s->px = nessc_malloc(n);
    return 1;
}
static void send_rect(const Surf *s, uint32_t win, int x, int y, int w, int h) {
    if (s->seg) {
        uint8_t q[40] = { (uint8_t)SHM, 3 };
        put32(q + 4, win); put32(q + 8, GC);
        put16(q + 12, (unsigned)s->w); put16(q + 14, (unsigned)s->h); put16(q + 16, (unsigned)x); put16(q + 18, (unsigned)y);
        put16(q + 20, (unsigned)w); put16(q + 22, (unsigned)h); put16(q + 24, (unsigned)x); put16(q + 26, (unsigned)y);
        q[28] = (uint8_t)DEPTH; q[29] = 2;
        put32(q + 32, s->seg);
        req(q, 40, NULL, 0);
        accepted();
        return;
    }
    int rows = NESSC_MAX(1, (int)NESSC_MIN((size_t)h, ((size_t)MAXREQ * 4 - 32) / ((size_t)w * 4)));
    uint32_t *buf = nessc_malloc((size_t)w * 4 * (size_t)rows);
    for (int r = 0; r < h; r += rows) {
        int n = NESSC_MIN(rows, h - r);
        for (int i = 0; i < n; i++) memcpy(buf + (size_t)i * (size_t)w, s->px + (size_t)(y + r + i) * (size_t)s->w + x, (size_t)w * 4);
        uint8_t q[24] = { 72, 2 };
        put32(q + 4, win); put32(q + 8, GC);
        put16(q + 12, (unsigned)w); put16(q + 14, (unsigned)n); put16(q + 16, (unsigned)x); put16(q + 18, (unsigned)(y + r));
        q[21] = (uint8_t)DEPTH;
        req(q, 24, buf, (size_t)w * 4 * (size_t)n);
    }
    free(buf);
}
static void present(Surf *s, uint32_t seg, uint32_t win, int all, const uint8_t *px, int w, int h, size_t stride) {
    int x0 = w, y0 = h, x1 = -1, y1 = -1;
    all |= surf_size(s, seg, w, h);
    for (int y = 0; y < h; y++) {
        const uint8_t *p = px + (size_t)y * stride;
        uint32_t *o = s->px + (size_t)y * (size_t)w;
        int a = w, b = -1;
        for (int x = 0; x < w; x++, p += 4) {
            uint32_t v = (uint32_t)p[0] << 16 | (uint32_t)p[1] << 8 | p[2];
            if (o[x] == v) continue;
            o[x] = v;
            if (a == w) a = x;
            b = x;
        }
        if (b < 0) continue;
        x0 = NESSC_MIN(x0, a); x1 = NESSC_MAX(x1, b);
        y0 = NESSC_MIN(y0, y); y1 = y;
    }
    if (all) send_rect(s, win, 0, 0, w, h);
    else if (x1 >= 0) send_rect(s, win, x0, y0, x1 - x0 + 1, y1 - y0 + 1);
}
static int bar_menu(double at, double *x) {
    double pos = 8;
    for (int i = 0; BAR && i < NESSC_APP_MENU_COUNT; i++) {
        if (i && !strcmp(NESSC_APP_MENUS[i].menu, NESSC_APP_MENUS[i - 1].menu)) continue;
        double w = nessc_text_width(NESSC_FONT_UI, NESSC_APP_MENUS[i].menu) + 20;
        if (at >= pos && at < pos + w) { *x = pos; return i; }
        pos += w;
    }
    return -1;
}
static void bar_draw(NesscCanvas c, double w) {
    nessc_fill_rect(c, nessc_rect(0, 0, w, BAR), 0xf0f0f0, 1);
    nessc_horizontal_line(c, 0, w, BAR - 1, 0xc4c8ce, 1);
    double x = 8;
    for (int i = 0; i < NESSC_APP_MENU_COUNT; i++) {
        if (i && !strcmp(NESSC_APP_MENUS[i].menu, NESSC_APP_MENUS[i - 1].menu)) continue;
        x += nessc_draw_text(c, NESSC_FONT_UI, NESSC_APP_MENUS[i].menu, x + 10, 17, 0x1d2330, 1) + 20;
    }
}
static void draw(void) {
    double w = W / SCALE, h = H / SCALE;
    CV = nessc_canvas_resize(CV, w, h, SCALE);
    if (!CV) return;
    int all = FULL;
    DIRTY = FULL = 0;
    nessc_save(CV);
    if (BAR) { bar_draw(CV, w); nessc_translate(CV, 0, BAR); nessc_clip(CV, nessc_rect(0, 0, w, h - BAR)); }
    nessc_app_draw(CV, w, h - BAR);
    nessc_restore(CV);
    int pw, ph;
    size_t stride;
    const uint8_t *px = nessc_canvas_pixels(CV, &stride, &pw, &ph);
    present(&MAIN, RID | SEG, WIN, all, px, pw, ph, stride);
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
    for (size_t i = 0; i < NESSC_COUNT_OF(T); i++) if (T[i][0] == u && T[i][dead]) return T[i][dead];
    return u;
}
static int CUR = -1, POPDONE;
static NesscPopupView *POPV;
static void set_cursor(int k) {
    static const uint16_t GLYPH[5] = { 68, 152, 108, 68, 60 };
    static int made[5], font;
    if (k == CUR || k < 0 || k > 4) return;
    if (!font) {
        uint8_t h[20] = { 45, 0 };
        put32(h + 4, RID | 9);
        put16(h + 8, 6);
        memcpy(h + 12, "cursor", 6);
        req(h, 20, NULL, 0);
        font = 1;
    }
    if (!made[k]) {
        uint8_t g[32] = { 94, 0 };
        put32(g + 4, RID | (uint32_t)(10 + k)); put32(g + 8, RID | 9); put32(g + 12, RID | 9);
        put16(g + 16, GLYPH[k]); put16(g + 18, GLYPH[k] + 1u); put16(g + 26, 0xffff); put16(g + 28, 0xffff); put16(g + 30, 0xffff);
        req(g, 32, NULL, 0);
        made[k] = 1;
    }
    uint8_t c[16] = { 2, 0 };
    put32(c + 4, WIN); put32(c + 8, 0x4000); put32(c + 12, RID | (uint32_t)(10 + k));
    req(c, 16, NULL, 0);
    CUR = k;
}
static void pop_open(double x, double y, double w, double h) {
    uint8_t t[16] = { 40, 0 };
    put32(t + 4, WIN); put32(t + 8, ROOT); put16(t + 12, (unsigned)(int)(x * SCALE)); put16(t + 14, (unsigned)(int)((y + BAR) * SCALE));
    req(t, 16, NULL, 0);
    uint8_t *r = reply();
    int rx = r ? (int16_t)get16(r + 12) : 0, ry = r ? (int16_t)get16(r + 14) : 0, pw = (int)lround(w * SCALE), ph = (int)lround(h * SCALE);
    free(r);
    rx = NESSC_MAX(0, NESSC_MIN(rx, (int)SW - pw));
    ry = NESSC_MAX(0, NESSC_MIN(ry, (int)SH - ph));
    POP = RID | 3;
    uint8_t c[44] = { 1, 0 };
    put32(c + 4, POP); put32(c + 8, ROOT); put16(c + 12, (unsigned)rx); put16(c + 14, (unsigned)ry); put16(c + 16, (unsigned)pw); put16(c + 18, (unsigned)ph); put16(c + 22, 1);
    put32(c + 28, 0x2 | 0x200 | 0x800); put32(c + 32, 0xf6f6f6); put32(c + 36, 1); put32(c + 40, 4u | 8u | 0x40u | 0x8000u);
    req(c, 44, NULL, 0);
    uint8_t m[8] = { 8, 0 };
    put32(m + 4, POP);
    req(m, 8, NULL, 0);
    uint8_t g[24] = { 26, 0 };
    put32(g + 4, POP); put16(g + 8, 0x4c); g[10] = 1; g[11] = 1;
    req(g, 24, NULL, 0);
    free(reply());
}
static void pop_close(void) {
    uint8_t u[8] = { 27, 0 }, d[8] = { 4, 0, 2, 0 };
    req(u, 8, NULL, 0);
    put32(d + 4, POP);
    req(d, 8, NULL, 0);
    surf_free(&POPS);
    DIRTY = 1;
}
static void h_open_path(void *w, const char *path) { if (path && *path) nessc_linux_run("xdg-open", path); }
static void h_reveal(void *w, const char *path) {
    char dir[1024];
    snprintf(dir, sizeof(dir), "%s", path ? path : "");
    char *slash = strrchr(dir, '/');
    if (slash && slash != dir) *slash = 0;
    if (*dir) nessc_linux_run("xdg-open", dir);
}
static int mods(unsigned st) { return (st & 1 ? NESSC_KEY_SHIFT : 0) | (st & 4 ? NESSC_KEY_CMD : 0) | (st & 8 ? NESSC_KEY_ALT : 0); }
static struct { int tag, mods; char key[8]; } KEYS[64];
static int NKEYS;
static int item_key(const NesscMenuItem *it, int *m) {
    const char *k = it->key ? it->key : "";
    *m = it->mods;
    for (int i = 0; i < NKEYS; i++) if (KEYS[i].tag == it->tag) { k = KEYS[i].key; *m = KEYS[i].mods; }
    return k[0] && !k[1] ? (unsigned char)k[0] | (isalpha((unsigned char)k[0]) ? 0x20 : 0) : 0;
}
static int shortcut(uint32_t k, int m) {
    if (!(m & NESSC_KEY_CMD)) return 0;
    k = k >= 'A' && k <= 'Z' ? k | 0x20 : k == 0xff08 || k == 0xff09 || k == 0xff0d || k == 0xff1b ? k & 0xff : k;
    for (int i = 0; i < NESSC_APP_MENU_COUNT; i++) {
        int im, ik = item_key(&NESSC_APP_MENUS[i], &im);
        if (NESSC_APP_MENUS[i].tag && ik && (uint32_t)ik == k && im == m) { nessc_app_menu(NESSC_APP_MENUS[i].tag); return 1; }
    }
    return 0;
}
static void bar_open(int first, double x) {
    static char text[64][160];
    const char *items[64];
    int n = 0;
    for (int i = first; i < NESSC_APP_MENU_COUNT && n < 64 && !strcmp(NESSC_APP_MENUS[i].menu, NESSC_APP_MENUS[first].menu); i++, n++) {
        const NesscMenuItem *it = &NESSC_APP_MENUS[i];
        int m, k = item_key(it, &m);
        char key[16] = "";
        if (k) snprintf(key, sizeof key, k == 8 ? "Backspace" : k == 13 ? "Enter" : k == 9 ? "Tab" : k == 27 ? "Esc" : "%c", toupper(k));
        snprintf(text[n], sizeof text[n], "%s%s%s%s%s%s", nessc_app_menu_checked(it->tag) ? "✓ " : "", it->title, k ? "    " : "", k && m & NESSC_KEY_CMD ? "Ctrl+" : "",
                 k && m & NESSC_KEY_ALT ? "Alt+" : "", k && m & NESSC_KEY_SHIFT ? "Shift+" : "");
        strncat(text[n], key, sizeof text[n] - strlen(text[n]) - 1);
        items[n] = it->tag ? text[n] : "-";
    }
    int pick = nessc_menu_run(items, n, x, 0, NULL);
    if (pick >= 0) nessc_app_menu(NESSC_APP_MENUS[first + pick].tag);
}
static void command(uint32_t k, int m) {
    static const struct { uint32_t k; const char *sel, *shifted; } C[] = {
        { 0xff0d, "insertNewline:", "insertNewlineShift:" }, { 0xff8d, "insertNewline:", "insertNewlineShift:" }, { 0xff08, "deleteBackward:", "deleteBackward:" }, { 0xffff, "deleteForward:", "deleteForward:" },
        { 0xff51, "moveLeft:", "moveLeftAndModifySelection:" }, { 0xff53, "moveRight:", "moveRightAndModifySelection:" }, { 0xff52, "moveUp:", "moveUpAndModifySelection:" }, { 0xff54, "moveDown:", "moveDownAndModifySelection:" },
        { 0xff50, "moveToBeginningOfLine:", "moveToBeginningOfLineAndModifySelection:" }, { 0xff57, "moveToEndOfLine:", "moveToEndOfLineAndModifySelection:" },
        { 0xff55, "pageUp:", "pageUpAndModifySelection:" }, { 0xff56, "pageDown:", "pageDownAndModifySelection:" }, { 0xff09, "insertTab:", "insertBacktab:" }, { 0xff1b, "cancelOperation:", "cancelOperation:" } };
    for (size_t i = 0; i < NESSC_COUNT_OF(C); i++) {
        if (C[i].k != k) continue;
        const char *sel = m & NESSC_KEY_SHIFT ? C[i].shifted : C[i].sel;
        if (POPV) POPDONE = POPV->event(POPV, NESSC_POPUP_COMMAND, 0, 0, sel);
        else nessc_app_key_command(sel);
        return;
    }
}
static void key(const uint8_t *e) {
    unsigned st = get16(e + 28);
    int m = mods(st);
    uint32_t k = keysym(e[1], st & 1), u;
    if (k == 0xfe51 || k == 0xfe57) { DEAD = k == 0xfe51 ? 1 : 2; return; }
    if (!POPV && shortcut(keysym(e[1], 0), m)) return;
    if (!POPV && BAR && k == 0xffc7) { bar_open(0, 8); return; }
    if (!(m & NESSC_KEY_CMD) && (u = to_unicode(k)) != 0) {
        if (DEAD) u = compose(DEAD, u);
        DEAD = 0;
        char s[5] = { 0 };
        if (u < 0x80) s[0] = (char)u;
        else if (u < 0x800) { s[0] = (char)(0xc0 | u >> 6); s[1] = (char)(0x80 | (u & 63)); }
        else { s[0] = (char)(0xe0 | u >> 12); s[1] = (char)(0x80 | ((u >> 6) & 63)); s[2] = (char)(0x80 | (u & 63)); }
        if (POPV) POPDONE = POPV->event(POPV, NESSC_POPUP_TEXT, 0, 0, s);
        else nessc_app_typed(s);
        return;
    }
    command(k, m);
}
static void selection_request(const uint8_t *e) {
    uint32_t req_win = get32(e + 12), target = get32(e + 20), p = get32(e + 24);
    if (target == A_TARGETS) { uint32_t t[2] = { A_TARGETS, CLIPT }; prop(req_win, p, 4, 32, t, 2); }
    else if (CLIP && (target == CLIPT || (target == 31 && CLIPT == A_UTF8))) prop(req_win, p, target, 8, CLIP, CLIPN);
    else p = 0;
    uint8_t ev[44] = { 25, 0 }, *n = ev + 12;
    put32(ev + 4, req_win);
    put32(ev + 8, 0);
    n[0] = 31; put32(n + 4, get32(e + 4)); put32(n + 8, req_win); put32(n + 12, get32(e + 16)); put32(n + 16, target); put32(n + 20, p);
    req(ev, 44, NULL, 0);
}
static void event(const uint8_t *e) {
    int t = e[0] & 0x7f;
    double x = (int16_t)get16(e + 24) / SCALE, y = (int16_t)get16(e + 26) / SCALE - BAR, mx;
    int bar = t == 4 && e[1] == 1 && y < 0 ? bar_menu(x, &mx) : -1;
    if (bar >= 0) bar_open(bar, mx);
    else if (t == 2) key(e);
    else if (t == 4 && e[1] >= 4 && e[1] <= 7) nessc_app_scroll(x, y, e[1] == 6 ? 40 : e[1] == 7 ? -40 : 0, e[1] == 4 ? 40 : e[1] == 5 ? -40 : 0);
    else if ((t == 4 && e[1] <= 3) || (t == 5 && e[1] == 1)) {
        static double last;
        static int clicks;
        if (t == 4) { clicks = nessc_now_ms() - last < 400 ? clicks + 1 : 1; last = nessc_now_ms(); }
        nessc_app_mouse(t == 4 ? (e[1] == 3 ? NESSC_MOUSE_RIGHT_DOWN : NESSC_MOUSE_DOWN) : NESSC_MOUSE_UP, x, y, clicks, mods(get16(e + 28)));
    } else if (t == 6) { if (get16(e + 28) & 0x100) nessc_app_mouse(NESSC_MOUSE_DRAG, x, y, 1, mods(get16(e + 28))); else nessc_app_mouse_moved(x, y); set_cursor(nessc_app_cursor(x, y)); }
    else if (t == 12 && !get16(e + 16)) DIRTY = FULL = 1;
    else if (t == 22 && ((int)get16(e + 20) != W || (int)get16(e + 22) != H)) { W = (int)get16(e + 20); H = (int)get16(e + 22); DIRTY = 1; }
    else if (t == 33 && get32(e + 12) == A_DELETE) QUIT = nessc_app_can_quit();
    else if (t == 29) { free(CLIP); CLIP = NULL; }
    else if (t == 30) selection_request(e);
    else if (t == 34) { free(KS); KS = NULL; keymap(); }
}
static void pop_present(NesscPopupView *v, int all) {
    int pw, ph;
    size_t stride;
    const uint8_t *px = v->frame(v, SCALE, &pw, &ph, &stride);
    if (px) present(&POPS, RID | (SEG + 1), POP, all, px, pw, ph, stride);
}
static void unqueue(int i, uint8_t *e) {
    memcpy(e, QUEUE[i], 32);
    memmove(QUEUE[i], QUEUE[i + 1], (size_t)(--NQ - i) * 32);
}
static int pop_next(uint8_t *e) {
    for (int i = 0; i < NQ; i++) {
        int t = QUEUE[i][0] & 0x7f;
        if (t == 2 || (t >= 4 && t <= 6 && get32(QUEUE[i] + 12) == POP) || (t == 12 && get32(QUEUE[i] + 4) == POP)) { unqueue(i, e); return 1; }
    }
    return rd(e, 32);
}
static int h_popup(void *w, double x, double y, NesscPopupView *v) {
    if (!WIN) return 0;
    pop_open(x, y, v->w, v->h);
    POPV = v;
    POPDONE = 0;
    pop_present(v, 1);
    while (!POPDONE && !QUIT) {
        uint8_t e[32];
        if (!pop_next(e)) break;
        int t = e[0] & 0x7f;
        double ex = (int16_t)get16(e + 24) / SCALE, ey = (int16_t)get16(e + 26) / SCALE;
        if (t == 12 && get32(e + 4) == POP) { pop_present(v, 1); continue; }
        if (t == 2) key(e);
        else if ((t == 4 || t == 5) && (e[1] == 4 || e[1] == 5)) { if (t == 4) POPDONE = v->event(v, NESSC_POPUP_SCROLL, 0, e[1] == 4 ? -48 : 48, NULL); }
        else if ((t == 4 || t == 5) && e[1] <= 3) POPDONE = v->event(v, t == 4 ? NESSC_POPUP_DOWN : NESSC_POPUP_UP, ex, ey, NULL);
        else if (t == 6) POPDONE = v->event(v, NESSC_POPUP_MOVE, ex, ey, NULL);
        else if (t > 1) keep(e);
        if (!POPDONE && t >= 2 && t <= 6) pop_present(v, 0);
    }
    POPV = NULL;
    pop_close();
    return 1;
}
static int h_menu(void *w, const char *const *items, int n, double x, double y, unsigned char *toggled) { return nessc_menu_run(items, n, x, y, toggled); }
static int h_alert(void *w, const char *msg, const char *info, const char *b1, const char *b2, const char *b3) { return nessc_dialog_run(msg, info, b1, b2, b3, NULL, 0); }
static char *h_prompt(void *w, const char *msg, const char *def) {
    char buf[1024];
    snprintf(buf, sizeof(buf), "%s", def ? def : "");
    return nessc_dialog_run(msg, NULL, "OK", "Cancel", NULL, buf, sizeof(buf)) == 0 && buf[0] ? nessc_strdup(buf) : NULL;
}
static char *h_open_panel(void *w) { return nessc_path_dialog("Open file or folder:", NULL); }
static char *h_save_panel(void *w, const char *name) { return nessc_path_dialog("Save as:", name ? name : "untitled"); }
static void h_redraw(void *w) { DIRTY = 1; }
static void h_redraw_rect(void *w, double x, double y, double ww, double h) { DIRTY = 1; }
static void h_set_title(void *w, const char *t) { if (WIN) title(t); }
static void own_clipboard(uint8_t *data, size_t n, uint32_t type) {
    free(CLIP);
    CLIP = data;
    CLIPN = n;
    CLIPT = type;
    uint8_t h[16] = { 22, 0 };
    put32(h + 4, WIN); put32(h + 8, A_CLIP); put32(h + 12, 0);
    req(h, 16, NULL, 0);
}
static void h_clipboard_set(void *w, const char *s, size_t n) {
    uint8_t *d = nessc_malloc(n + 1);
    memcpy(d, s, n);
    own_clipboard(d, n, A_UTF8);
}
static int wait_event(int type, uint8_t *e) {
    for (double end = nessc_now_ms() + 2000; nessc_now_ms() < end && !QUIT;) {
        struct pollfd p = { X, POLLIN, 0 };
        if (poll(&p, 1, 50) <= 0) continue;
        if (!rd(e, 32)) return 0;
        if ((e[0] & 0x7f) == type) return 1;
        if (e[0] > 1) keep(e);
    }
    return 0;
}
static uint8_t *read_property(size_t *n, uint32_t *type) {
    uint8_t g[24] = { 20, 1 };
    put32(g + 4, WIN); put32(g + 8, A_PROP); put32(g + 20, 1 << 24);
    req(g, 24, NULL, 0);
    uint8_t *r = reply();
    if (!r) return NULL;
    *type = get32(r + 8);
    *n = (size_t)get32(r + 16) * (r[1] / 8);
    memmove(r, r + 32, *n);
    r = nessc_realloc(r, *n + 1);
    r[*n] = 0;
    return r;
}
static uint8_t *clipboard(uint32_t type, size_t *n) {
    uint8_t e[32], h[24] = { 24, 0 };
    if (CLIP) {
        uint8_t *own = CLIPT == type ? nessc_calloc(CLIPN + 1, 1) : NULL;
        if (own) memcpy(own, CLIP, *n = CLIPN);
        return own;
    }
    put32(h + 4, WIN); put32(h + 8, A_CLIP); put32(h + 12, type); put32(h + 16, A_PROP);
    req(h, 24, NULL, 0);
    uint32_t got;
    if (!wait_event(31, e) || !get32(e + 20)) return NULL;
    uint8_t *d = read_property(n, &got);
    if (!d || got != A_INCR) return d;
    *n = 0;
    while (wait_event(28, e)) {
        size_t k;
        if (get32(e + 8) != A_PROP || e[16]) continue;
        uint8_t *part = read_property(&k, &got);
        if (!part || !k) { free(part); break; }
        d = nessc_realloc(d, *n + k + 1);
        memcpy(d + *n, part, k + 1);
        *n += k;
        free(part);
    }
    return d;
}
static char *h_clipboard_get(void *w, size_t *n) { return (char *)clipboard(A_UTF8, n); }
static int h_clipboard_image(void *w, const char *png_out) {
    size_t n = 0;
    uint8_t *d = clipboard(A_PNG, &n);
    FILE *f = d && n > 8 ? fopen(png_out, "wb") : NULL;
    int ok = f && fwrite(d, 1, n, f) == n;
    if (f) ok &= fclose(f) == 0;
    free(d);
    return ok;
}
static void h_clipboard_set_image(void *w, const char *path) {
    char tmp[1024];
    nessc_app_support_dir(tmp, sizeof tmp - 32);
    snprintf(tmp + strlen(tmp), 32, "/clipboard-%d.png", (int)getpid());
    NesscImage im = nessc_image_load(path, 0);
    FILE *f = im && nessc_image_save_png(im, tmp) ? fopen(tmp, "rb") : NULL;
    nessc_image_free(im);
    if (!f) return;
    fseek(f, 0, SEEK_END);
    size_t n = (size_t)ftell(f);
    rewind(f);
    uint8_t *d = nessc_malloc(n);
    if (fread(d, 1, n, f) == n) own_clipboard(d, n, A_PNG);
    else free(d);
    fclose(f);
    unlink(tmp);
}
static void h_watch(void *w, const char *root) { WATCH = nessc_linux_watch(root); }
static int h_trash(void *w, const char *path) { return nessc_linux_trash(path); }
static int h_resource(void *w, const char *name, char *out, size_t cap) { return nessc_linux_resource(name, out, cap); }
static void h_set_key(void *w, int tag, const char *key, int m) {
    int i = 0;
    while (i < NKEYS && KEYS[i].tag != tag) i++;
    if (i >= (int)NESSC_COUNT_OF(KEYS)) return;
    NKEYS = NESSC_MAX(NKEYS, i + 1);
    KEYS[i].tag = tag;
    KEYS[i].mods = m;
    snprintf(KEYS[i].key, sizeof KEYS[i].key, "%s", key ? key : "");
}
static void h_new_window(void *w) {
    char exe[1024] = { 0 };
    if (readlink("/proc/self/exe", exe, sizeof exe - 1) > 0) nessc_linux_run(exe, NULL);
}
static void h_window_close(void *w) { QUIT = nessc_app_can_quit(); }
static const NesscPlatform HOST = { h_redraw, h_redraw_rect, h_set_title, h_clipboard_set, h_clipboard_get, h_open_panel, h_save_panel, h_alert, h_menu,
                                 h_watch, h_trash, h_reveal, h_resource, h_set_key, h_new_window, h_prompt, h_open_path, h_clipboard_image, h_clipboard_set_image, h_window_close, h_popup };
double nessc_gpu_memory(void) { return 0; }
NesscImage nessc_image_decode_platform(const char *path, int max_px) { return NULL; }
void nessc_wakeup_from_thread(void) { if (WAKE[1] >= 0 && write(WAKE[1], "w", 1) < 0) return; }
static void loop(void) {
    double changed = 0;
    while (!QUIT) {
        while (NQ && !QUIT) { uint8_t e[32]; unqueue(0, e); event(e); }
        if (DIRTY) draw();
        struct pollfd p[3] = { { X, POLLIN, 0 }, { WAKE[0], POLLIN, 0 }, { WATCH, POLLIN, 0 } };
        int wait = DIRTY || NQ ? 0 : changed ? NESSC_MAX(0, (int)(changed - nessc_now_ms()) + 1) : -1, got = poll(p, 3, wait);
        if (changed && nessc_now_ms() >= changed) { changed = 0; nessc_app_files_changed(); }
        if (got <= 0) continue;
        if (p[1].revents & POLLIN) { char b[64]; if (read(WAKE[0], b, sizeof(b)) > 0) nessc_app_wakeup(); }
        if (p[2].revents & POLLIN && nessc_linux_watch_read() && !changed) changed = nessc_now_ms() + 300;
        if (p[0].revents & (POLLIN | POLLHUP)) { uint8_t e[32]; if (rd(e, 32) && e[0] > 1) event(e); }
    }
}
int main(int argc, char **argv) {
    nessc_platform_bind(&HOST, NULL);
    int h = nessc_app_headless(argc, argv);
    if (h >= 0) return h;
    if (!open_display() || !setup()) { fprintf(stderr, "%s: cannot open the X display (DISPLAY=%s)\n", APP_NAME, getenv("DISPLAY") ? getenv("DISPLAY") : ""); return 1; }
    if (getenv("GDK_SCALE")) SCALE = NESSC_CLAMP(atof(getenv("GDK_SCALE")), 1.0, 4.0);
    if (pipe(WAKE) == 0) fcntl(WAKE[0], F_SETFL, O_NONBLOCK);
    extensions();
    keymap();
    BAR = NESSC_APP_MENU_COUNT > 0 ? BAR_H : 0;
    W = (int)(NESSC_APP_SIZE[0] * SCALE);
    H = (int)((NESSC_APP_SIZE[1] + BAR) * SCALE);
    make_window();
    nessc_app_init();
    loop();
    return 0;
}
