#include "nessc_canvas_impl.h"
#include "nessc_font.h"
typedef struct { const NesscFace *f; double size; } Font;
static Font FONTS[NESSC_FONT_COUNT];
double PK = 1;
double GCW = 0;
static const uint32_t PAL[NESSC_TOKEN_COUNT] = {
    [NESSC_TOKEN_TEXT] = 0x000000, [NESSC_TOKEN_KEYWORD] = 0xAA0D91, [NESSC_TOKEN_TYPE] = 0x5C2699, [NESSC_TOKEN_STRING] = 0xC41A16,
    [NESSC_TOKEN_NUMBER] = 0x1C00CF, [NESSC_TOKEN_COMMENT] = 0x007400, [NESSC_TOKEN_PREPROC] = 0x643820, [NESSC_TOKEN_FUNC] = 0x2E0D6E,
    [NESSC_TOKEN_CONST] = 0x643820,
};
#if defined(_WIN32)
static const char *const DIRS[] = { "C:/Windows/Fonts/" };
static const char *const SRC[5][2] = { { "segoeui.ttf", "" }, { "segoeuib.ttf", "" }, { "consola.ttf", "" }, { "consolab.ttf", "" }, { "consolai.ttf", "" } };
#elif defined(__APPLE__)
static const char *const DIRS[] = { "/System/Library/Fonts/" };
static const char *const SRC[5][2] = { { "HelveticaNeue.ttc", "HelveticaNeue" }, { "HelveticaNeue.ttc", "HelveticaNeue-Bold" }, { "Menlo.ttc", "Menlo-Regular" }, { "Menlo.ttc", "Menlo-Bold" }, { "Menlo.ttc", "Menlo-Italic" } };
#else
static const char *const DIRS[] = { "/usr/share/fonts/truetype/dejavu/", "/usr/share/fonts/dejavu-sans-fonts/", "/usr/share/fonts/dejavu-sans-mono-fonts/", "/usr/share/fonts/TTF/", "/usr/share/fonts/dejavu/", "/usr/local/share/fonts/" };
static const char *const SRC[5][2] = { { "DejaVuSans.ttf", "" }, { "DejaVuSans-Bold.ttf", "" }, { "DejaVuSansMono.ttf", "" }, { "DejaVuSansMono-Bold.ttf", "" }, { "DejaVuSansMono-Oblique.ttf", "" } };
#endif
static const NesscFace *face(int k) {
    static const NesscFace *F[5];
    static int tried[5];
    char path[512];
    for (size_t d = 0; !tried[k] && d < NESSC_COUNT_OF(DIRS) && !F[k]; d++) {
        snprintf(path, sizeof(path), "%s%s", DIRS[d], SRC[k][0]);
        F[k] = nessc_face_open(path, SRC[k][1]);
    }
    tried[k] = 1;
    for (int i = 0; !F[k] && i < 5; i++) if (i != k && tried[i] && F[i]) return F[i];
    return F[k];
}
int nessc_utf8_decode(const unsigned char *s, int n, uint32_t *cp) {
    unsigned c = s[0];
    if (c < 0x80) { *cp = c; return 1; }
    if ((c >> 5) == 6 && n >= 2 && (s[1] & 0xC0) == 0x80) {
        *cp = ((c & 0x1F) << 6) | (s[1] & 0x3F);
        if (*cp >= 0x80) return 2;
    } else if ((c >> 4) == 14 && n >= 3 && (s[1] & 0xC0) == 0x80 && (s[2] & 0xC0) == 0x80) {
        *cp = ((c & 0x0F) << 12) | ((s[1] & 0x3F) << 6) | (s[2] & 0x3F);
        if (*cp >= 0x800 && !(*cp >= 0xD800 && *cp <= 0xDFFF)) return 3;
    } else if ((c >> 3) == 30 && n >= 4 && (s[1] & 0xC0) == 0x80 && (s[2] & 0xC0) == 0x80 && (s[3] & 0xC0) == 0x80) {
        *cp = ((c & 0x07) << 18) | ((s[1] & 0x3F) << 12) | ((s[2] & 0x3F) << 6) | (s[3] & 0x3F);
        if (*cp >= 0x10000 && *cp <= 0x10FFFF) return 4;
    }
    *cp = 0xFFFD;
    return 1;
}
typedef struct { const NesscFace *f; int g; } Gl;
static Gl glyph(const NesscFace *f, uint32_t cp) {
    int g = nessc_face_glyph(f, cp);
    if (g || cp < 0x20) return (Gl){ f, g };
    const NesscFace *m = face(2) != f ? face(2) : face(0);
    g = nessc_face_glyph(m, cp);
    return g ? (Gl){ m, g } : (Gl){ f, 0 };
}
double nessc_glyph_advance(int font, uint32_t cp) {
    const Font *F = &FONTS[font];
    if (!F->f) return 0;
    Gl q = glyph(F->f, cp);
    return nessc_face_advance(q.f, q.g) * F->size;
}
static Font mk(int k, double size) { return (Font){ face(k), size }; }
double nessc_font_ascent(int font) { return FONTS[font].f ? nessc_face_ascent(FONTS[font].f) * FONTS[font].size : 0; }
static double descent(int font) { return FONTS[font].f ? nessc_face_descent(FONTS[font].f) * FONTS[font].size : 0; }
void nessc_fonts_init(double size) {
    double ms = size / NESSC_ZOOM, zk = size / 12.0;
    FONTS[NESSC_FONT_MONO] = mk(2, ms); FONTS[NESSC_FONT_UI] = mk(0, 12.5); FONTS[NESSC_FONT_UI_BOLD] = mk(1, 12); FONTS[NESSC_FONT_TITLE] = mk(1, 15);
    FONTS[NESSC_FONT_SMALL] = mk(0, 11); FONTS[NESSC_FONT_SMALL_BOLD] = mk(1, 10.5); FONTS[NESSC_FONT_BIG] = mk(1, 40);
    FONTS[NESSC_FONT_GUTTER] = mk(2, NESSC_MAX(8.0, size - 2) / NESSC_ZOOM); FONTS[NESSC_FONT_MONO_BOLD] = mk(3, ms); FONTS[NESSC_FONT_MONO_ITALIC] = mk(4, ms);
    FONTS[NESSC_FONT_ZUI] = mk(0, 12.5 * zk); FONTS[NESSC_FONT_ZUI_BOLD] = mk(1, 12 * zk); FONTS[NESSC_FONT_ZTITLE] = mk(1, 15 * zk);
    FONTS[NESSC_FONT_ZSMALL] = mk(0, 11 * zk); FONTS[NESSC_FONT_ZSMALL_BOLD] = mk(1, 10.5 * zk);
    NESSC_STATE.asc = nessc_font_ascent(NESSC_FONT_MONO);
    NESSC_STATE.desc = descent(NESSC_FONT_MONO);
    NESSC_STATE.lh = round((NESSC_STATE.asc + NESSC_STATE.desc) * NESSC_ZOOM + 2.5) / NESSC_ZOOM;
    NESSC_STATE.cw = nessc_glyph_advance(NESSC_FONT_MONO, 'M');
    GCW = nessc_glyph_advance(NESSC_FONT_GUTTER, 'M');
}
void nessc_horizontal_line(NesscCanvas c, double x0, double x1, double y, uint32_t hex, double a) { nessc_fill_rect(c, nessc_rect(x0, y, x1 - x0, 1), hex, a); }
void nessc_vertical_line(NesscCanvas c, double x, double y0, double y1, uint32_t hex, double a) { nessc_fill_rect(c, nessc_rect(x, y0, 1, y1 - y0), hex, a); }
static double run(NesscCanvas c, int font, const char *s, size_t n, double x, double base, uint32_t col, double a, double stop_at, size_t *stop) {
    const Font *F = &FONTS[font];
    const unsigned char *u = (const unsigned char *)s;
    const NesscGState *st = c ? &c->st[c->sp] : NULL;
    double pen = 0, px = F->size * (st ? (fabs(st->m.sx) + fabs(st->m.sy)) / 2 : 1);
    int prev = 0;
    if (stop) *stop = n;
    for (size_t i = 0; F->f && i < n && u[i];) {
        uint32_t cp;
        int len = nessc_utf8_decode(u + i, (int)(n - i), &cp);
        Gl q = glyph(F->f, cp);
        double adv = nessc_face_advance(q.f, q.g) * F->size + (prev && q.f == F->f ? nessc_face_kern(F->f, prev, q.g) * F->size : 0);
        if (stop && pen + adv > stop_at) { *stop = i; return pen; }
        if (c) nessc_face_draw(c, q.f, q.g, px, (x + pen + adv - nessc_face_advance(q.f, q.g) * F->size) * st->m.sx + st->m.tx, base * st->m.sy + st->m.ty, col, a);
        pen += adv;
        prev = q.f == F->f ? q.g : 0;
        i += (size_t)len;
    }
    return pen;
}
double nessc_text_width(int font, const char *s) { return s ? run(NULL, font, s, strlen(s), 0, 0, 0, 0, 0, NULL) : 0; }
static int u16len(const char *s) {
    int k = 0;
    for (const unsigned char *u = (const unsigned char *)s; *u; u++) k += (*u & 0xC0) != 0x80 ? ((*u >> 3) == 30 ? 2 : 1) : 0;
    return k;
}
static double offset16(int font, const char *s, int k16) {
    const unsigned char *u = (const unsigned char *)s;
    size_t i = 0, n = strlen(s);
    for (int k = 0; i < n && k < k16;) { uint32_t cp; int len = nessc_utf8_decode(u + i, (int)(n - i), &cp); k += cp >= 0x10000 ? 2 : 1; i += (size_t)len; }
    return run(NULL, font, s, i, 0, 0, 0, 0, 0, NULL);
}
static int index16(int font, const char *s, double px) {
    const unsigned char *u = (const unsigned char *)s;
    size_t n = strlen(s);
    int k = 0;
    double pos = 0;
    for (size_t i = 0; i < n;) {
        uint32_t cp;
        int len = nessc_utf8_decode(u + i, (int)(n - i), &cp);
        double adv = run(NULL, font, s + i, (size_t)len, 0, 0, 0, 0, 0, NULL);
        if (px < pos + adv / 2) return k;
        pos += adv;
        k += cp >= 0x10000 ? 2 : 1;
        i += (size_t)len;
    }
    return k;
}
double TT_NAT = 0;
static int NO_TRUNC, TBN;
static char TBUF[1 << 17];
typedef struct { NesscRect r, clip; int owner, off, len, n16, font; } XRun;
static XRun XR[4096];
static int NXR, XBN, NO_XREC;
static char XBUF[1 << 18];
static struct { int on, owner; NesscRect clip; double ax, ay, bx, by; } XS;
static struct { double x, y; int kind, owner; char s[32]; } NAMES[512];
static int NNAMES, POP_X = -1, POP_B, POP_N;
static NesscRect inter(NesscRect a, NesscRect b) {
    double x0 = NESSC_MAX(a.x, b.x), y0 = NESSC_MAX(a.y, b.y), x1 = NESSC_MIN(a.x + a.w, b.x + b.w), y1 = NESSC_MIN(a.y + a.h, b.y + b.h);
    return x1 < x0 || y1 < y0 ? nessc_rect(0, 0, -1, -1) : nessc_rect(x0, y0, x1 - x0, y1 - y0);
}
static void trunc_note(NesscCanvas c, double x, double base, double w, const char *s) {
    if (NO_TRUNC || POP_X >= 0 || NESSC_STATE.ntrunc >= (int)NESSC_COUNT_OF(NESSC_STATE.trunc) || !s || !*s) return;
    NesscRect r = inter(nessc_rect(x, base - 13, w, 17), nessc_clip_bounds(c));
    size_t n = NESSC_MIN(strlen(s), (size_t)4000);
    if (r.w < 4 || (size_t)TBN + n + 1 > sizeof(TBUF)) return;
    memcpy(TBUF + TBN, s, n);
    TBUF[TBN + (int)n] = 0;
    NESSC_STATE.trunc[NESSC_STATE.ntrunc++] = (NesscCutText){ r, NESSC_STATE.hot_owner, TBN, (int)n };
    TBN += (int)n + 1;
}
void nessc_cut_text_mute(int on) { NO_TRUNC = on; }
void nessc_cut_text_keep(const int *redo) {
    int k = 0, tb = 0;
    for (int i = 0; i < NESSC_STATE.ntrunc; i++) {
        if (redo[NESSC_STATE.trunc[i].owner]) continue;
        NesscCutText t = NESSC_STATE.trunc[i];
        memmove(TBUF + tb, TBUF + t.off, (size_t)t.len + 1);
        t.off = tb;
        tb += t.len + 1;
        NESSC_STATE.trunc[k++] = t;
    }
    NESSC_STATE.ntrunc = k;
    TBN = tb;
    k = tb = 0;
    for (int i = 0; i < NXR; i++) {
        if (redo[XR[i].owner]) continue;
        XRun t = XR[i];
        memmove(XBUF + tb, XBUF + t.off, (size_t)t.len + 1);
        t.off = tb;
        tb += t.len + 1;
        XR[k++] = t;
    }
    NXR = k;
    XBN = tb;
    k = 0;
    for (int i = 0; i < NNAMES; i++) if (!redo[NAMES[i].owner]) NAMES[k++] = NAMES[i];
    NNAMES = k;
}
static void xrec(NesscCanvas c, int font, const char *s, double x, double base, double w, int n16) {
    if (NO_XREC || NO_TRUNC || !c || NXR >= (int)NESSC_COUNT_OF(XR) || !s || !*s || w < 1) return;
    NesscRect cb = nessc_clip_bounds(c);
    double asc = nessc_font_ascent(font), dsc = descent(font);
    NesscRect r = nessc_rect(x, base - asc, w, asc + dsc);
    size_t n = strlen(s);
    if (inter(r, cb).w < 0 || (size_t)XBN + n + 1 > sizeof(XBUF)) return;
    memcpy(XBUF + XBN, s, n + 1);
    XR[NXR++] = (XRun){ r, cb, NESSC_STATE.hot_owner, XBN, (int)n, n16, font };
    XBN += (int)n + 1;
}
static NesscRect xvis(const XRun *u) {
    NesscRect v = inter(u->r, u->clip);
    return v.w < 0 ? nessc_rect(0, 0, 0, 0) : v;
}
static int xat(double x, double y) {
    for (int i = NXR - 1; i >= 0; i--) {
        NesscRect v = xvis(&XR[i]);
        if (x >= v.x - 3 && x <= v.x + v.w + 3 && y >= v.y && y <= v.y + v.h) return i;
    }
    return -1;
}
static int xgroup(const XRun *u) {
    return XS.on && u->owner == XS.owner && fabs(u->clip.x - XS.clip.x) < 0.5 && fabs(u->clip.y - XS.clip.y) < 0.5 && fabs(u->clip.w - XS.clip.w) < 0.5 && fabs(u->clip.h - XS.clip.h) < 0.5;
}
static int xpos(const XRun *u, double px, double py) {
    if (py < u->r.y || (py <= u->r.y + u->r.h && px <= u->r.x)) return 0;
    if (py > u->r.y + u->r.h || px >= u->r.x + u->r.w) return u->n16;
    return NESSC_CLAMP(index16(u->font, XBUF + u->off, px - u->r.x), 0, u->n16);
}
static void xspan(const XRun *u, int *a, int *b) {
    int s = xpos(u, XS.ax, XS.ay), e = xpos(u, XS.bx, XS.by);
    *a = NESSC_MIN(s, e);
    *b = NESSC_MAX(s, e);
}
static int u8_at(const char *s, int len, int k16) {
    int i = 0;
    for (int k = 0; i < len && k < k16; k++) {
        unsigned char c = (unsigned char)s[i];
        int n = c < 0x80 ? 1 : (c >> 5) == 6 ? 2 : (c >> 4) == 14 ? 3 : 4;
        if (n == 4) k++;
        i += n;
    }
    return NESSC_MIN(i, len);
}
void nessc_access_name(double x, double y, int kind, const char *name) {
    if (NNAMES >= (int)NESSC_COUNT_OF(NAMES)) return;
    if (NNAMES && !strcmp(NAMES[NNAMES - 1].s, name) && fabs(NAMES[NNAMES - 1].x - x) < 3 && fabs(NAMES[NNAMES - 1].y - y) < 3) return;
    NAMES[NNAMES].x = x;
    NAMES[NNAMES].y = y;
    NAMES[NNAMES].kind = kind;
    NAMES[NNAMES].owner = NESSC_STATE.hot_owner;
    snprintf(NAMES[NNAMES++].s, sizeof NAMES[0].s, "%s", name);
}
void nessc_access_popup(int open) {
    if (POP_X >= 0) { NXR = POP_X; XBN = POP_B; NNAMES = POP_N; }
    POP_X = open ? NXR : -1;
    POP_B = XBN;
    POP_N = NNAMES;
}
static int access_cmp(const void *pa, const void *pb) {
    const NesscAccessItem *a = pa, *b = pb;
    int ya = (int)((a->r.y + a->r.h / 2) / 10), yb = (int)((b->r.y + b->r.h / 2) / 10);
    return ya != yb ? ya - yb : (a->r.x > b->r.x) - (a->r.x < b->r.x);
}
static char *access_add(char *at, char *end, const char *s) {
    if (*s && at < end) at += snprintf(at, (size_t)(end - at), "%s%s", at[-1] ? " " : "", s);
    return NESSC_MIN(at, end);
}
static int access_items(const NesscAccessItem **out, int popup) {
    static NesscAccessItem it[NESSC_COUNT_OF(XR) + NESSC_COUNT_OF(NESSC_STATE.hot)];
    static char buf[sizeof(XBUF) + NESSC_COUNT_OF(NESSC_STATE.hot) + 64];
    static int zone[NESSC_COUNT_OF(XR)];
    int n = 0;
    char *at = buf + 1, *end = buf + sizeof(buf) - 1;
    for (int k = NESSC_MAX(POP_X, 0); k < NXR; k++) {
        NesscRect v = xvis(&XR[k]);
        zone[k] = popup ? -1 : v.w < 1 ? -2 : nessc_click_zone_at(v.x + v.w / 2, v.y + v.h / 2);
    }
    for (int z = 0; !popup && z < NESSC_STATE.nhot; z++) {
        if (!NESSC_STATE.hot[z].enabled) continue;
        *at = 0;
        it[n] = (NesscAccessItem){ NESSC_STATE.hot[z].r, at, NESSC_ACCESS_BUTTON };
        for (int k = 0; k < NXR; k++) if (zone[k] == z) at = access_add(at, end, XBUF + XR[k].off);
        for (int i = 0; i < NNAMES; i++) if (nessc_click_zone_at(NAMES[i].x, NAMES[i].y) == z) { it[n].kind = NAMES[i].kind; at = access_add(at, end, NAMES[i].s); }
        if (at == it[n].label && it[n].kind != NESSC_ACCESS_FIELD) continue;
        if (at < end) at++;
        n++;
    }
    for (int k = NESSC_MAX(POP_X, 0); k < NXR; k++) {
        if (zone[k] != -1) continue;
        it[n] = (NesscAccessItem){ xvis(&XR[k]), XBUF + XR[k].off, NESSC_ACCESS_TEXT };
        for (int i = popup ? POP_N : NNAMES; i < NNAMES; i++) if (nessc_rect_contains(it[n].r, NAMES[i].x, NAMES[i].y)) { it[n].kind = NAMES[i].kind; if (NAMES[i].s[0]) it[n].label = NAMES[i].s; }
        if (it[n].r.w >= 1) n++;
    }
    for (int i = 0; !popup && i < n; i++) it[i].r = nessc_rect(it[i].r.x * NESSC_ZOOM, it[i].r.y * NESSC_ZOOM, it[i].r.w * NESSC_ZOOM, it[i].r.h * NESSC_ZOOM);
    qsort(it, (size_t)n, sizeof *it, access_cmp);
    *out = it;
    return n;
}
int nessc_access_items(const NesscAccessItem **out) { return POP_X >= 0 ? 0 : access_items(out, 0); }
int nessc_access_popup_items(const NesscAccessItem **out) { return POP_X >= 0 ? access_items(out, 1) : 0; }
int nessc_selection_hit(double x, double y) { return xat(x, y) >= 0; }
int nessc_selection_active(void) { return XS.on; }
void nessc_selection_clear(void) { XS.on = 0; }
void nessc_selection_begin(double x, double y) {
    int i = xat(x, y);
    if (i < 0) return;
    XS.on = 1;
    XS.owner = XR[i].owner;
    XS.clip = XR[i].clip;
    XS.ax = XS.bx = x;
    XS.ay = XS.by = y;
}
void nessc_selection_move(double x, double y) { XS.bx = x; XS.by = y; }
int nessc_selection_contains(double x, double y) {
    int i = xat(x, y), a, b;
    if (i < 0 || !xgroup(&XR[i])) return 0;
    xspan(&XR[i], &a, &b);
    return a < b;
}
static int xcmp(const void *pa, const void *pb) {
    const XRun *a = &XR[*(const int *)pa], *b = &XR[*(const int *)pb];
    double ya = a->r.y + a->r.h / 2, yb = b->r.y + b->r.h / 2;
    if (fabs(ya - yb) > 4) return ya < yb ? -1 : 1;
    return a->r.x < b->r.x ? -1 : a->r.x > b->r.x;
}
char *nessc_selection_text(void) {
    static int ix[NESSC_COUNT_OF(XR)];
    int n = 0;
    for (int i = 0; i < NXR; i++) if (xgroup(&XR[i])) ix[n++] = i;
    qsort(ix, (size_t)n, sizeof(int), xcmp);
    char *o = nessc_calloc((size_t)XBN + (size_t)n + 1, 1);
    size_t on = 0;
    const XRun *prev = NULL;
    for (int k = 0; k < n; k++) {
        const XRun *u = &XR[ix[k]];
        int a, b;
        xspan(u, &a, &b);
        if (a >= b) continue;
        if (prev && prev->r.x == u->r.x && prev->r.y == u->r.y && !strcmp(XBUF + prev->off, XBUF + u->off)) continue;
        if (prev) o[on++] = fabs((prev->r.y + prev->r.h / 2) - (u->r.y + u->r.h / 2)) > 4 ? '\n' : u->r.x - (prev->r.x + prev->r.w) > 12 ? '\t' : ' ';
        const char *t = XBUF + u->off;
        int b0 = u8_at(t, u->len, a), b1 = u8_at(t, u->len, b);
        memcpy(o + on, t + b0, (size_t)(b1 - b0));
        on += (size_t)(b1 - b0);
        prev = u;
    }
    return o;
}
void nessc_selection_draw(NesscCanvas c) {
    if (!XS.on) return;
    for (int i = 0; i < NXR; i++) {
        const XRun *u = &XR[i];
        int a, b;
        if (!xgroup(u)) continue;
        xspan(u, &a, &b);
        if (a >= b) continue;
        NesscRect v = xvis(u);
        double x0 = NESSC_MAX(v.x, u->r.x + offset16(u->font, XBUF + u->off, a)), x1 = NESSC_MIN(v.x + v.w, u->r.x + offset16(u->font, XBUF + u->off, b));
        if (x1 > x0) nessc_fill_rect(c, nessc_rect(x0, v.y, x1 - x0, v.h), 0x2f6fe0, 0.28);
    }
}
int nessc_selection_find(const char *s, NesscRect *r) {
    for (int i = NXR - 1; i >= 0; i--) if (!strcmp(XBUF + XR[i].off, s)) { *r = xvis(&XR[i]); return 1; }
    return 0;
}
const char *nessc_cut_text_full(int i) { return i >= 0 && i < NESSC_STATE.ntrunc ? TBUF + NESSC_STATE.trunc[i].off : ""; }
double nessc_draw_text_cut(NesscCanvas c, int font, const char *s, double x, double base, double maxw, uint32_t col, double a) {
    TT_NAT = 0;
    if (!s) return 0;
    size_t n = strlen(s), fit;
    double w = run(NULL, font, s, n, 0, 0, 0, 0, 0, NULL);
    TT_NAT = w;
    if (maxw > 0 && w > maxw) {
        if (a > 0.5) trunc_note(c, x, base, maxw, s);
        if (maxw <= 12) return 0;
        double ew = nessc_text_width(font, "…"), pw = run(NULL, font, s, n, 0, 0, 0, 0, maxw - ew, &fit);
        run(c, font, s, fit, x, base, col, a, 0, NULL);
        run(c, font, "…", strlen("…"), x + pw, base, col, a, 0, NULL);
        w = maxw;
    } else run(c, font, s, n, x, base, col, a, 0, NULL);
    xrec(c, font, s, x, base, w, u16len(s));
    return w;
}
double nessc_draw_text(NesscCanvas c, int font, const char *s, double x, double base, uint32_t col, double a) {
    return nessc_draw_text_cut(c, font, s, x, base, 0, col, a);
}
double nessc_draw_text_embossed(NesscCanvas c, int font, const char *s, double x, double base, double maxw,
                       uint32_t col, uint32_t sh, double sha, double dy) {
    NO_XREC = 1;
    nessc_draw_text_cut(c, font, s, x, base + dy, maxw, sh, sha);
    NO_XREC = 0;
    return nessc_draw_text_cut(c, font, s, x, base, maxw, col, 1);
}
void nessc_draw_mono(NesscCanvas c, int font, double x0, double base, const char *s, int n,
                      const uint8_t *cls, uint32_t solid, int64_t col0, int64_t ncols, double cw) {
    nessc_draw_mono_gaps(c, font, x0, base, s, n, cls, solid, col0, ncols, cw, NULL, NULL, 0);
}
void nessc_draw_mono_gaps(NesscCanvas c, int font, double x0, double base, const char *s, int n, const uint8_t *cls, uint32_t solid,
                   int64_t col0, int64_t ncols, double cw, const int *gb, const int *gw, int ng) {
    const unsigned char *u = (const unsigned char *)s;
    const Font *F = &FONTS[font];
    const NesscGState *st = &c->st[c->sp];
    int gi = 0;
    int64_t col = 0, sh = 0;
    double px = F->size * (fabs(st->m.sx) + fabs(st->m.sy)) / 2, y = base * st->m.sy + st->m.ty;
    for (int i = 0; F->f && i < n;) {
        while (gi < ng && gb[gi] <= i) sh += gw[gi++];
        unsigned char b = u[i];
        if (b == '\t') { col = (col / NESSC_TAB_WIDTH + 1) * NESSC_TAB_WIDTH; i++; continue; }
        if ((b & 0xC0) == 0x80 || b == '\r') { i++; continue; }
        if (col + sh >= col0 + ncols) break;
        uint32_t cp;
        int len = nessc_utf8_decode(u + i, n - i, &cp);
        if (col + sh >= col0 && cp != ' ') {
            if (cp < 0x20) cp = 0x2400 + cp;
            else if (cp == 0x7f) cp = 0x2421;
            Gl q = glyph(F->f, cp);
            nessc_face_draw(c, q.f, q.g, px, (x0 + (double)(col + sh - col0) * cw) * st->m.sx + st->m.tx, y, cls ? PAL[cls[i]] : solid, 1);
        }
        col++;
        i += len;
    }
}
void nessc_click_zone(NesscRect r, int id, int arg, int enabled) {
    if (NESSC_STATE.nhot >= (int)NESSC_COUNT_OF(NESSC_STATE.hot)) return;
    NESSC_STATE.hot[NESSC_STATE.nhot++] = (NesscClickZone){ r, id, arg, enabled, NESSC_STATE.hot_owner };
}
void nessc_scrollbar_thumb(NesscCanvas c, NesscRect th, int on) {
    nessc_add_rounded_rect(c, th, 3.5);
    nessc_fill_color(c, 0x000000, on ? 0.55 : 0.38);
    nessc_fill_path(c);
    nessc_add_rounded_rect(c, th, 3.5);
    nessc_stroke_color(c, 0xffffff, 0.35);
    nessc_line_width(c, 1);
    nessc_stroke_path(c);
}
static void sb_geom(const NesscScrollbar *s, double *t0, double *tl) {
    double a = s->hz ? s->tr.x : s->tr.y, len = (s->hz ? s->tr.w : s->tr.h) - 6;
    double t = NESSC_MIN(len, NESSC_MAX(30.0, len * s->frac));
    double p = s->vmax > 0 ? NESSC_CLAMP(*s->v / s->vmax, 0.0, 1.0) : 0;
    *t0 = a + 3 + (len - t) * (s->inv ? 1 - p : p);
    *tl = t;
}
void nessc_scrollbar_at(NesscCanvas c, NesscRect view, NesscRect tr, double frac, double *v, double vmax, int inv, int hz) {
    if (vmax <= 0 || frac >= 1 || (hz ? tr.w : tr.h) < 40) return;
    NesscScrollbar s = { view, tr, v, vmax, frac, inv, hz, NESSC_STATE.hot_owner };
    if (NESSC_STATE.nsb < (int)NESSC_COUNT_OF(NESSC_STATE.sb)) NESSC_STATE.sb[NESSC_STATE.nsb++] = s;
    double t0, tl;
    sb_geom(&s, &t0, &tl);
    nessc_scrollbar_thumb(c, hz ? nessc_rect(t0, tr.y + 2, tl, 7) : nessc_rect(tr.x + 2, t0, 7, tl), NESSC_STATE.drag == NESSC_DRAG_SCROLLBAR && NESSC_STATE.sbd.v == v);
}
void nessc_scrollbar(NesscCanvas c, NesscRect view, double content, double *sy) {
    double mx = NESSC_MAX(0.0, content - view.h);
    *sy = NESSC_CLAMP(*sy, 0.0, mx);
    if (mx > 0) nessc_scrollbar_at(c, view, nessc_rect(view.x + view.w - 11, view.y, 11, view.h), view.h / content, sy, mx, 0, 0);
}
int nessc_scrollbar_wheel(double x, double y, double dx, double dy) {
    int hit = 0, done[2] = { 0, 0 };
    for (int i = NESSC_STATE.nsb - 1; i >= 0; i--) {
        const NesscScrollbar *s = &NESSC_STATE.sb[i];
        if (s->inv || done[s->hz] || !nessc_rect_contains(s->view, x, y)) continue;
        *s->v = NESSC_CLAMP(*s->v - (s->hz ? dx : dy), 0.0, s->vmax);
        done[s->hz] = hit = 1;
    }
    return hit;
}
int nessc_scrollbar_hit(double x, double y) {
    int fl = (NESSC_STATE.float_at && NESSC_STATE.float_at(x, y)) || (NESSC_STATE.hover_visible && nessc_rect_contains(NESSC_STATE.hover_r, x, y));
    for (int i = NESSC_STATE.nsb - 1; i >= 0; i--)
        if (nessc_rect_contains(NESSC_STATE.sb[i].tr, x, y) && (!fl || NESSC_STATE.sb[i].owner == NESSC_PART_FLOAT)) return i;
    return -1;
}
int nessc_scrollbar_press(double x, double y) {
    int i = nessc_scrollbar_hit(x, y);
    if (i < 0) return 0;
    const NesscScrollbar *s = &NESSC_STATE.sb[i];
    double t0, tl, p = s->hz ? x : y;
    sb_geom(s, &t0, &tl);
    NESSC_STATE.sbd = *s;
    NESSC_STATE.drag_off = p >= t0 && p <= t0 + tl ? p - t0 : tl / 2;
    NESSC_STATE.drag = NESSC_DRAG_SCROLLBAR;
    nessc_scrollbar_drag(x, y);
    return 1;
}
void nessc_scrollbar_drag(double x, double y) {
    const NesscScrollbar *s = &NESSC_STATE.sbd;
    double t0, tl;
    sb_geom(s, &t0, &tl);
    double a = s->hz ? s->tr.x : s->tr.y, len = (s->hz ? s->tr.w : s->tr.h) - 6;
    double f = NESSC_CLAMP(((s->hz ? x : y) - NESSC_STATE.drag_off - a - 3) / NESSC_MAX(1.0, len - tl), 0.0, 1.0);
    *s->v = (s->inv ? 1 - f : f) * s->vmax;
}
int nessc_is_pressed(int id, int arg) { return NESSC_STATE.pressed == id && NESSC_STATE.pressed_arg == arg && NESSC_STATE.pressed_inside; }
double nessc_draw_mono_cut(NesscCanvas c, double x, double base, const char *s, uint32_t col, double maxw) {
    size_t n = NESSC_MIN(strlen(s), (size_t)2000);
    int64_t cols = 0, fit = (int64_t)NESSC_MAX(1.0, maxw / NESSC_STATE.cw);
    for (size_t i = 0; i < n; i++) cols += ((unsigned char)s[i] & 0xC0) != 0x80;
    nessc_draw_mono(c, NESSC_FONT_MONO, x, base, s, (int)n, NULL, col, 0, fit, NESSC_STATE.cw);
    if (cols > fit) trunc_note(c, x, base, (double)fit * NESSC_STATE.cw, s);
    return (double)cols * NESSC_STATE.cw;
}
void nessc_icon(NesscCanvas c, int ic, double cx, double cy, double s, uint32_t col, double a) {
    static const char *const NAME[] = { "", "Play", "Pause", "Stop", "Debug", "Sidebar", "Console", "Step Over", "Step Into", "Step Out", "Search", "Map" };
    if (ic > 0 && ic < (int)NESSC_COUNT_OF(NAME)) nessc_access_name(cx, cy, NESSC_ACCESS_BUTTON, NAME[ic]);
    nessc_fill_color(c, col, a); nessc_stroke_color(c, col, a);
    nessc_round_caps(c); nessc_round_joins(c);
    switch (ic) {
    case NESSC_ICON_PLAY:
        nessc_move_to(c, cx - s * 0.30, cy - s * 0.40); nessc_line_to(c, cx + s * 0.42, cy); nessc_line_to(c, cx - s * 0.30, cy + s * 0.40);
        nessc_close_path(c); nessc_fill_path(c); break;
    case NESSC_ICON_PAUSE: {
        double w = s * 0.22, h = s * 0.74;
        nessc_add_rounded_rect(c, nessc_rect(cx - s * 0.30, cy - h / 2, w, h), 1); nessc_add_rounded_rect(c, nessc_rect(cx + s * 0.08, cy - h / 2, w, h), 1);
        nessc_fill_path(c); break;
    }
    case NESSC_ICON_STOP: {
        nessc_add_rounded_rect(c, nessc_rect(cx - s * 0.32, cy - s * 0.32, s * 0.64, s * 0.64), 1.5); nessc_fill_path(c); break;
    }
    case NESSC_ICON_BUG:
        nessc_fill_ellipse(c, nessc_rect(cx - s * 0.23, cy - s * 0.18, s * 0.46, s * 0.60)); nessc_fill_ellipse(c, nessc_rect(cx - s * 0.14, cy - s * 0.42, s * 0.28, s * 0.26));
        nessc_line_width(c, 1.4);
        for (int k = 0; k < 3; k++) {
            double yy = cy - s * 0.06 + k * s * 0.19, dy = (k - 1) * s * 0.10;
            nessc_move_to(c, cx - s * 0.20, yy); nessc_line_to(c, cx - s * 0.44, yy + dy);
            nessc_move_to(c, cx + s * 0.20, yy); nessc_line_to(c, cx + s * 0.44, yy + dy);
        }
        nessc_move_to(c, cx - s * 0.08, cy - s * 0.40); nessc_line_to(c, cx - s * 0.22, cy - s * 0.52);
        nessc_move_to(c, cx + s * 0.08, cy - s * 0.40); nessc_line_to(c, cx + s * 0.22, cy - s * 0.52);
        nessc_stroke_path(c); break;
    case NESSC_ICON_SIDEBAR: case NESSC_ICON_CONSOLE: {
        NesscRect r = nessc_rect(cx - s * 0.48, cy - s * 0.38, s * 0.96, s * 0.76);
        nessc_line_width(c, 1.2); nessc_add_rounded_rect(c, r, 2); nessc_stroke_path(c); 
        nessc_add_rect(c, ic == NESSC_ICON_SIDEBAR ? nessc_rect(NESSC_STATE.side_right ? r.x + r.w * 0.66 : r.x, r.y, r.w * 0.34, r.h) : nessc_rect(r.x, r.y + r.h * 0.62, r.w, r.h * 0.38)); nessc_fill_path(c); break;
    }
    case NESSC_ICON_MAP: {
        double b = s * 0.26;
        nessc_line_width(c, 1.1);
        nessc_stroke_rect(c, nessc_rect(cx - s * 0.48, cy - s * 0.36, b, b)); nessc_stroke_rect(c, nessc_rect(cx + s * 0.22, cy - s * 0.48, b, b)); nessc_stroke_rect(c, nessc_rect(cx + s * 0.22, cy + s * 0.2, b, b));
        nessc_move_to(c, cx - s * 0.48 + b, cy - s * 0.36 + b / 2); nessc_line_to(c, cx + s * 0.22, cy - s * 0.48 + b / 2);
        nessc_move_to(c, cx - s * 0.48 + b, cy - s * 0.36 + b / 2); nessc_line_to(c, cx + s * 0.22, cy + s * 0.2 + b / 2);
        nessc_stroke_path(c); break;
    }
    case NESSC_ICON_STEP_OVER: case NESSC_ICON_STEP_INTO: case NESSC_ICON_STEP_OUT:
        nessc_line_width(c, 1.6);
        if (ic == NESSC_ICON_STEP_OVER) {
            nessc_arc(c, cx, cy + s * 0.05, s * 0.32, M_PI, 2 * M_PI, 0); nessc_stroke_path(c);
            nessc_move_to(c, cx + s * 0.32, cy + s * 0.20); nessc_line_to(c, cx + s * 0.18, cy - s * 0.02); nessc_line_to(c, cx + s * 0.46, cy - s * 0.02);
        } else {
            int up = ic == NESSC_ICON_STEP_OUT;
            double y0 = up ? cy + s * 0.30 : cy - s * 0.42, y1 = up ? cy - s * 0.30 : cy + s * 0.14, tip = up ? y1 - s * 0.10 : y1 + s * 0.12;
            nessc_move_to(c, cx, y0); nessc_line_to(c, cx, y1); nessc_stroke_path(c);
            nessc_move_to(c, cx - s * 0.17, y1); nessc_line_to(c, cx + s * 0.17, y1); nessc_line_to(c, cx, tip);
        }
        nessc_close_path(c); nessc_fill_path(c);
        nessc_add_rect(c, nessc_rect(cx - s * 0.30, cy + s * 0.36, s * 0.60, 1.6)); nessc_fill_path(c); break;
    case NESSC_ICON_SEARCH:
        nessc_line_width(c, 1.8); nessc_stroke_ellipse(c, nessc_rect(cx - s * 0.40, cy - s * 0.40, s * 0.56, s * 0.56));
        nessc_move_to(c, cx + s * 0.08, cy + s * 0.08); nessc_line_to(c, cx + s * 0.40, cy + s * 0.40); nessc_stroke_path(c); break;
    }
}
double nessc_push_button_width(int ic, const char *label) {
    double w = 14;
    if (ic) w += 12;
    if (label) w += nessc_text_width(NESSC_FONT_SMALL_BOLD, label) + (ic ? 5 : 0);
    return NESSC_MAX(w, 28);
}
double nessc_push_button(NesscCanvas c, double x, double y, double h, int ic, const char *label, int style,
                     int enabled, int id, int arg) {
    double w = nessc_push_button_width(ic, label);
    NesscRect r = nessc_rect(x, y, w, h);
    int pr = enabled && nessc_is_pressed(id, arg);
    nessc_add_rounded_rect(c, nessc_rect(x, y + 1, w, h), 4);
    nessc_fill_color(c, 0xffffff, 0.55);
    nessc_fill_path(c);
    uint32_t border, fg, sh;
    double sha, shy;
    if (style == NESSC_BUTTON_BLUE) {
        nessc_add_rounded_rect(c, r, 4);
        if (pr) nessc_gradient_fill(c, r, NESSC_GRADIENT2(0x2c5fbf, 0x2350a8));
        else nessc_gradient_fill(c, r, NESSC_GRADIENT4(0x8db2f2, 0x5d8fe7, 0x4479e0, 0x3269d6, 0.5));
        border = 0x1f4e9f; fg = 0xffffff; sh = 0x000000; sha = 0.35; shy = -1;
    } else if (style == NESSC_BUTTON_RED) {
        nessc_add_rounded_rect(c, r, 4);
        if (pr) nessc_gradient_fill(c, r, NESSC_GRADIENT2(0xb02327, 0x951a1d));
        else nessc_gradient_fill(c, r, NESSC_GRADIENT4(0xf3908f, 0xe25a5b, 0xd53e40, 0xc22d30, 0.5));
        border = 0x7c1a1c; fg = 0xffffff; sh = 0x000000; sha = 0.35; shy = -1;
    } else {
        nessc_add_rounded_rect(c, r, 4);
        if (pr) nessc_gradient_fill(c, r, NESSC_GRADIENT2(0xbdbdbd, 0xa5a5a5));
        else nessc_gradient_fill(c, r, NESSC_GRADIENT4(0xfdfdfd, 0xe9e9e9, 0xdadada, 0xc7c7c7, 0.5));
        border = 0x6f6f6f; fg = 0x3b3b3b; sh = 0xffffff; sha = 0.85; shy = 1;
    }
    if (!pr) {
        nessc_save(c);
        nessc_add_rounded_rect(c, r, 4);
        nessc_clip_path(c);
        nessc_horizontal_line(c, x, x + w, y + 1, 0xffffff, style == NESSC_BUTTON_NORMAL ? 0.9 : 0.35);
        nessc_restore(c);
    }
    nessc_add_rounded_rect(c, nessc_rect(x + 0.5, y + 0.5, w - 1, h - 1), 3.5);
    nessc_stroke_color(c, border, 1);
    nessc_line_width(c, 1);
    nessc_stroke_path(c);
    nessc_save(c);
    if (!enabled) nessc_alpha(c, 0.4);
    double cx = x + 7, cy = y + h / 2;
    if (ic) {
        double icx = label ? cx + 6 : x + w / 2;
        nessc_icon(c, ic, icx, cy + shy, 11, sh, sha);
        nessc_icon(c, ic, icx, cy, 11, fg, 1);
        cx += 17;
    }
    if (label) nessc_draw_text_embossed(c, NESSC_FONT_SMALL_BOLD, label, ic ? cx : x + 7, y + h / 2 + 3.6, 0, fg, sh, sha, shy);
    nessc_restore(c);
    nessc_click_zone(r, id, arg, enabled);
    return w;
}
void nessc_marker(NesscCanvas c, NesscRect r, uint32_t top, uint32_t bot, uint32_t brd) {
    double tip = NESSC_MIN(7.0, r.h / 2);
    for (int pass = 0; pass < 2; pass++) {
        nessc_move_to(c, r.x + 2, r.y);
        nessc_line_to(c, r.x + r.w - tip, r.y);
        nessc_line_to(c, r.x + r.w, r.y + r.h / 2);
        nessc_line_to(c, r.x + r.w - tip, r.y + r.h);
        nessc_line_to(c, r.x + 2, r.y + r.h);
        nessc_arc_to(c, r.x, r.y + r.h, r.x, r.y + r.h - 2, 2);
        nessc_line_to(c, r.x, r.y + 2);
        nessc_arc_to(c, r.x, r.y, r.x + 2, r.y, 2);
        nessc_close_path(c);
        if (!pass) nessc_gradient_fill(c, r, NESSC_GRADIENT2(top, bot));
    }
    nessc_stroke_color(c, brd, 1);
    nessc_line_width(c, 1);
    nessc_stroke_path(c);
}
double nessc_draw_text_wrapped(NesscCanvas c, int font, const char *s, double x, double y, double w, double lh, uint32_t col) {
    char line[1024];
    int ln = 0;
    for (const char *p = s; *p;) {
        const char *e = p;
        while (*e && *e != ' ' && *e != '\n') e++;
        char cand[1024];
        int cl = snprintf(cand, sizeof(cand), "%.*s%s%.*s", ln, line, ln ? " " : "", (int)(e - p), p);
        if (ln && nessc_text_width(font, cand) > w) {
            line[ln] = 0;
            if (c) nessc_draw_text(c, font, line, x, y, col, 1);
            y += lh;
            ln = snprintf(line, sizeof(line), "%.*s", (int)(e - p), p);
        } else {
            ln = NESSC_MIN(cl, (int)sizeof(line) - 1);
            memcpy(line, cand, (size_t)ln);
        }
        if (*e == '\n' && ln) { line[ln] = 0; if (c) nessc_draw_text(c, font, line, x, y, col, 1); y += lh; ln = 0; }
        p = *e ? e + 1 : e;
    }
    if (ln) { line[ln] = 0; if (c) nessc_draw_text(c, font, line, x, y, col, 1); y += lh; }
    return y;
}
double nessc_segmented_tabs(NesscCanvas c, double x, double y, double h, const char **labels, const int *ids, int n, int sel, int hot_id, double maxw) {
    double ws[16], tot = 0;
    n = NESSC_MIN(n, 16);
    for (int i = 0; i < n; i++) { ws[i] = nessc_text_width(NESSC_FONT_SMALL_BOLD, labels[i]) + 22; tot += ws[i]; }
    if (tot > maxw && tot > 0) {
        double k = maxw / tot;
        tot = 0;
        for (int i = 0; i < n; i++) { ws[i] = NESSC_MAX(34.0, floor(ws[i] * k)); tot += ws[i]; }
    }
    NesscRect all = nessc_rect(x, y, tot, h);
    nessc_add_rounded_rect(c, nessc_rect(x, y + 1, all.w, h), 5);
    nessc_fill_color(c, 0xffffff, 0.55);
    nessc_fill_path(c);
    nessc_add_rounded_rect(c, all, 5); nessc_gradient_fill(c, all, NESSC_GRADIENT2(0xfdfdfd, 0xdcdcdc));
    nessc_save(c);
    nessc_add_rounded_rect(c, all, 5);
    nessc_clip_path(c);
    double sx = x;
    for (int i = 0; i < n; i++) {
        NesscRect s = nessc_rect(sx, y, ws[i], h);
        int id = ids ? ids[i] : i, on = id == sel;
        if (on) nessc_gradient_rect(c, s, NESSC_GRADIENT4(0x7aa7ee, 0x4f86e3, 0x3b74dc, 0x2f66d2, 0.5));
        if (i > 0) nessc_vertical_line(c, s.x, y, y + h, 0x8f8f8f, 1);
        double lw = NESSC_MIN(nessc_text_width(NESSC_FONT_SMALL_BOLD, labels[i]), ws[i] - 8);
        if (on) nessc_draw_text_embossed(c, NESSC_FONT_SMALL_BOLD, labels[i], s.x + (ws[i] - lw) / 2, y + h / 2 + 4, ws[i] - 8, 0xffffff, 0x000000, 0.3, -1);
        else nessc_draw_text_embossed(c, NESSC_FONT_SMALL_BOLD, labels[i], s.x + (ws[i] - lw) / 2, y + h / 2 + 4, ws[i] - 8, 0x555555, 0xffffff, 0.9, 1);
        nessc_click_zone(s, hot_id, id, 1);
        sx += ws[i];
    }
    nessc_restore(c);
    nessc_add_rounded_rect(c, nessc_rect(all.x + 0.5, all.y + 0.5, all.w - 1, all.h - 1), 4.5);
    nessc_stroke_color(c, 0x777777, 1);
    nessc_line_width(c, 1);
    nessc_stroke_path(c);
    return tot;
}
void nessc_small_button(NesscCanvas c, NesscRect br, const char *label, int id, int arg) {
    int pr = nessc_is_pressed(id, arg);
    nessc_add_rounded_rect(c, br, 5);
    if (pr) nessc_gradient_fill(c, br, NESSC_GRADIENT2(0xbdbdbd, 0xa5a5a5));
    else nessc_gradient_fill(c, br, NESSC_GRADIENT4(0xfdfdfd, 0xe9e9e9, 0xdadada, 0xc7c7c7, 0.5));
    nessc_add_rounded_rect(c, nessc_rect(br.x + 0.5, br.y + 0.5, br.w - 1, br.h - 1), 4.5);
    nessc_stroke_color(c, 0x777777, 1);
    nessc_line_width(c, 1);
    nessc_stroke_path(c);
    double lw = nessc_text_width(NESSC_FONT_SMALL_BOLD, label);
    nessc_draw_text_embossed(c, NESSC_FONT_SMALL_BOLD, label, br.x + (br.w - lw) / 2, br.y + br.h / 2 + 4, 0, 0x444444, 0xffffff, 0.9, 1);
    nessc_click_zone(br, id, arg, 1);
}
void nessc_section_header(NesscCanvas c, NesscRect r, const char *t) {
    nessc_gradient_rect(c, nessc_rect(r.x, r.y, r.w, 20), NESSC_GRADIENT2(0xf2f4f7, 0xe3e7ec));
    nessc_horizontal_line(c, r.x, r.x + r.w, r.y + 19, 0xc9ced6, 1);
    nessc_draw_text_embossed(c, NESSC_FONT_SMALL_BOLD, t, r.x + 10, r.y + 14, r.w - 20, 0x5a6478, 0xffffff, 0.9, 1);
}
void nessc_segmented_buttons(NesscCanvas c, double *x, double y, const char *const *labels, const int *args, int n, int sel, int hot) {
    double tot = 0, ws[8];
    for (int i = 0; i < n; i++) { ws[i] = nessc_text_width(NESSC_FONT_SMALL_BOLD, labels[i]) + 16; tot += ws[i]; }
    NesscRect all = nessc_rect(*x, y, tot, 22);
    nessc_add_rounded_rect(c, all, 5); nessc_gradient_fill(c, all, NESSC_GRADIENT2(0xfdfdfd, 0xdcdcdc));
    nessc_save(c);
    nessc_add_rounded_rect(c, all, 5);
    nessc_clip_path(c);
    double sx = *x;
    for (int i = 0; i < n; i++) {
        NesscRect s = nessc_rect(sx, y, ws[i], 22);
        int on = args[i] == sel;
        if (on) nessc_gradient_rect(c, s, NESSC_GRADIENT4(0x7aa7ee, 0x4f86e3, 0x3b74dc, 0x2f66d2, 0.5));
        if (i) nessc_vertical_line(c, s.x, y, y + 22, 0x8f8f8f, 1);
        nessc_draw_text(c, NESSC_FONT_SMALL_BOLD, labels[i], s.x + 8, y + 15, on ? 0xffffff : 0x444444, 1);
        nessc_click_zone(s, hot, args[i], 1);
        sx += ws[i];
    }
    nessc_restore(c);
    nessc_add_rounded_rect(c, all, 5);
    nessc_stroke_color(c, 0x777777, 1);
    nessc_line_width(c, 1);
    nessc_stroke_path(c);
    *x += tot + 8;
}
void nessc_severity_icon(NesscCanvas c, int sev, double x, double y) {
    if (sev == 1) {
        nessc_fill_color(c, 0xe0453a, 1);
        nessc_fill_ellipse(c, nessc_rect(x, y, 12, 12));
        nessc_stroke_color(c, 0xffffff, 1);
        nessc_line_width(c, 1.5);
        nessc_move_to(c, x + 3.8, y + 3.8); nessc_line_to(c, x + 8.2, y + 8.2);
        nessc_move_to(c, x + 8.2, y + 3.8); nessc_line_to(c, x + 3.8, y + 8.2);
        nessc_stroke_path(c);
    } else if (sev == 2) {
        nessc_fill_color(c, 0xe0a100, 1);
        nessc_move_to(c, x + 6, y); nessc_line_to(c, x + 12.5, y + 11.5); nessc_line_to(c, x - 0.5, y + 11.5);
        nessc_close_path(c);
        nessc_fill_path(c);
        nessc_fill_rect(c, nessc_rect(x + 5.3, y + 3.5, 1.4, 4.5), 0xffffff, 1);
        nessc_fill_rect(c, nessc_rect(x + 5.3, y + 9, 1.4, 1.4), 0xffffff, 1);
    } else {
        nessc_fill_color(c, 0x4a86e8, 1);
        nessc_fill_ellipse(c, nessc_rect(x, y, 12, 12));
        nessc_fill_rect(c, nessc_rect(x + 5.3, y + 2.6, 1.5, 1.5), 0xffffff, 1);
        nessc_fill_rect(c, nessc_rect(x + 5.3, y + 5, 1.5, 4.6), 0xffffff, 1);
    }
}
void nessc_disclosure_triangle(NesscCanvas c, double x, double y, int open) {
    nessc_fill_color(c, 0x6a7690, 1);
    if (open) { nessc_move_to(c, x, y + 3); nessc_line_to(c, x + 9, y + 3); nessc_line_to(c, x + 4.5, y + 9); }
    else { nessc_move_to(c, x + 2, y + 1); nessc_line_to(c, x + 2, y + 11); nessc_line_to(c, x + 8, y + 6); }
    nessc_close_path(c);
    nessc_fill_path(c);
}
void nessc_format_bytes(char *o, size_t cap, double b) {
    if (b >= 1e9) snprintf(o, cap, "%.2f GB", b / 1e9);
    else if (b >= 1e6) snprintf(o, cap, "%.1f MB", b / 1e6);
    else snprintf(o, cap, "%.0f KB", b / 1e3);
}
void nessc_tooltip(NesscCanvas c) {
    NO_TRUNC = 1;
    double w = NESSC_MIN(nessc_text_width(NESSC_FONT_UI, NESSC_STATE.tip_text) + 24, NESSC_MIN(640.0, NESSC_STATE.w - 40));
    double h = nessc_draw_text_wrapped(NULL, NESSC_FONT_UI, NESSC_STATE.tip_text, 0, 0, w - 24, 17, 0) + 12;
    double x = NESSC_MIN(NESSC_STATE.hover_x + 12, NESSC_STATE.w - w - 8), y = NESSC_STATE.hover_y + 20;
    if (y + h > NESSC_STATE.h - 8) y = NESSC_MAX(4.0, NESSC_STATE.hover_y - h - 8);
    NesscRect pr = nessc_rect(x, y, w, h);
    nessc_save(c);
    nessc_shadow(c, 0, 3, 8, 0x000000, 0.35);
    nessc_add_rounded_rect(c, pr, 5);
    nessc_fill_color(c, 0xfffdf3, 1);
    nessc_fill_path(c);
    nessc_restore(c);
    nessc_add_rounded_rect(c, pr, 5);
    nessc_stroke_color(c, 0xb9b39a, 1);
    nessc_line_width(c, 1);
    nessc_stroke_path(c);
    nessc_save(c);
    nessc_clip(c, nessc_rect(x + 4, y, w - 8, h));
    nessc_draw_text_wrapped(c, NESSC_FONT_UI, NESSC_STATE.tip_text, x + 12, y + 18, w - 24, 17, 0x1d1d1d);
    nessc_restore(c);
    NO_TRUNC = 0;
}
