#include "fo_core.h"
static CTFontRef FONTS[FO_FONT_COUNT];
double PK = 1;
static CGColorSpaceRef CS;
double GCW = 0;
static const uint32_t PAL[FO_TOKEN_COUNT] = {
    [FO_TOKEN_TEXT] = 0x000000, [FO_TOKEN_KEYWORD] = 0xAA0D91, [FO_TOKEN_TYPE] = 0x5C2699, [FO_TOKEN_STRING] = 0xC41A16,
    [FO_TOKEN_NUMBER] = 0x1C00CF, [FO_TOKEN_COMMENT] = 0x007400, [FO_TOKEN_PREPROC] = 0x643820, [FO_TOKEN_FUNC] = 0x2E0D6E,
    [FO_TOKEN_CONST] = 0x643820,
};
static CTFontRef mkfont(CFStringRef name, double size) { return CTFontCreateWithName(name, size, NULL); }
CTFontRef fo_font(int font) { return FONTS[font]; }
void fo_fonts_init(double size) {
    for (int i = 0; i < FO_FONT_COUNT; i++) if (FONTS[i]) { CFRelease(FONTS[i]); FONTS[i] = NULL; }
    if (!CS) CS = CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    double ms = size / FO_ZOOM;
    FONTS[FO_FONT_MONO] = mkfont(CFSTR("Menlo-Regular"), ms);
    FONTS[FO_FONT_UI] = mkfont(CFSTR("HelveticaNeue"), 12.5);
    FONTS[FO_FONT_UI_BOLD] = mkfont(CFSTR("HelveticaNeue-Bold"), 12);
    FONTS[FO_FONT_TITLE] = mkfont(CFSTR("HelveticaNeue-Bold"), 15);
    FONTS[FO_FONT_SMALL] = mkfont(CFSTR("HelveticaNeue"), 11);
    FONTS[FO_FONT_SMALL_BOLD] = mkfont(CFSTR("HelveticaNeue-Bold"), 10.5);
    FONTS[FO_FONT_BIG] = mkfont(CFSTR("HelveticaNeue-Bold"), 40);
    FONTS[FO_FONT_GUTTER] = mkfont(CFSTR("Menlo-Regular"), FO_MAX(8.0, size - 2) / FO_ZOOM);
    FONTS[FO_FONT_MONO_BOLD] = mkfont(CFSTR("Menlo-Bold"), ms);
    FONTS[FO_FONT_MONO_ITALIC] = mkfont(CFSTR("Menlo-Italic"), ms);
    double zk = size / 12.0;
    FONTS[FO_FONT_ZUI] = mkfont(CFSTR("HelveticaNeue"), 12.5 * zk);
    FONTS[FO_FONT_ZUI_BOLD] = mkfont(CFSTR("HelveticaNeue-Bold"), 12 * zk);
    FONTS[FO_FONT_ZTITLE] = mkfont(CFSTR("HelveticaNeue-Bold"), 15 * zk);
    FONTS[FO_FONT_ZSMALL] = mkfont(CFSTR("HelveticaNeue"), 11 * zk);
    FONTS[FO_FONT_ZSMALL_BOLD] = mkfont(CFSTR("HelveticaNeue-Bold"), 10.5 * zk);
    CTFontRef m = FONTS[FO_FONT_MONO];
    FO_STATE.asc = CTFontGetAscent(m);
    FO_STATE.desc = CTFontGetDescent(m);
    FO_STATE.lh = round((FO_STATE.asc + FO_STATE.desc) * FO_ZOOM + 2.5) / FO_ZOOM;
    UniChar ch = 'M';
    CGGlyph g;
    CGSize adv;
    CTFontGetGlyphsForCharacters(m, &ch, &g, 1);
    CTFontGetAdvancesForGlyphs(m, kCTFontOrientationHorizontal, &g, &adv, 1);
    FO_STATE.cw = adv.width;
    CTFontGetGlyphsForCharacters(FONTS[FO_FONT_GUTTER], &ch, &g, 1);
    CTFontGetAdvancesForGlyphs(FONTS[FO_FONT_GUTTER], kCTFontOrientationHorizontal, &g, &adv, 1);
    GCW = adv.width;
}
void fo_fill_rect(CGContextRef c, FoRect r, uint32_t hex, double a) {
    if (r.w <= 0 || r.h <= 0) return;
    fo_fill_color(c, hex, a);
    CGContextFillRect(c, fo_cgrect(r));
}
void fo_horizontal_line(CGContextRef c, double x0, double x1, double y, uint32_t hex, double a) { fo_fill_rect(c, fo_rect(x0, y, x1 - x0, 1), hex, a); }
void fo_vertical_line(CGContextRef c, double x, double y0, double y1, uint32_t hex, double a) { fo_fill_rect(c, fo_rect(x, y0, 1, y1 - y0), hex, a); }
static FoGradientCache GCACHE[96];
static int NGC;
static CGGradientRef gradient(int n, const uint32_t *cols, const CGFloat *locs) {
    CGFloat L[5];
    for (int i = 0; i < n; i++) L[i] = locs ? locs[i] : (n > 1 ? (CGFloat)i / (n - 1) : 0);
    for (int i = 0; i < NGC; i++) {
        FoGradientCache *e = &GCACHE[i];
        if (e->n == n && !memcmp(e->cols, cols, (size_t)n * sizeof(uint32_t)) && !memcmp(e->locs, L, (size_t)n * sizeof(CGFloat))) return e->g;
    }
    CGFloat comps[20];
    for (int i = 0; i < n; i++) {
        comps[i * 4 + 0] = ((cols[i] >> 16) & 255) / 255.0;
        comps[i * 4 + 1] = ((cols[i] >> 8) & 255) / 255.0;
        comps[i * 4 + 2] = (cols[i] & 255) / 255.0;
        comps[i * 4 + 3] = 1.0;
    }
    CGGradientRef g = CGGradientCreateWithColorComponents(CS, comps, L, (size_t)n);
    FoGradientCache *e;
    if (NGC < (int)FO_COUNT_OF(GCACHE)) e = &GCACHE[NGC++];
    else { e = &GCACHE[(unsigned)rand() % FO_COUNT_OF(GCACHE)]; CGGradientRelease(e->g); }
    e->n = n;
    memcpy(e->cols, cols, (size_t)n * sizeof(uint32_t));
    memcpy(e->locs, L, (size_t)n * sizeof(CGFloat));
    e->g = g;
    return g;
}
void fo_gradient_rect(CGContextRef c, FoRect r, int n, const uint32_t *cols, const CGFloat *locs) {
    if (r.w <= 0 || r.h <= 0) return;
    CGContextSaveGState(c);
    CGContextClipToRect(c, fo_cgrect(r));
    CGContextDrawLinearGradient(c, gradient(n, cols, locs), CGPointMake(0, r.y), CGPointMake(0, r.y + r.h), 0);
    CGContextRestoreGState(c);
}
void fo_gradient_path(CGContextRef c, CGPathRef p, FoRect r, int n, const uint32_t *cols, const CGFloat *locs) {
    CGContextSaveGState(c);
    CGContextAddPath(c, p);
    CGContextClip(c);
    CGContextDrawLinearGradient(c, gradient(n, cols, locs), CGPointMake(0, r.y), CGPointMake(0, r.y + r.h), 0);
    CGContextRestoreGState(c);
}
CGPathRef fo_rounded_rect(FoRect r, double rad) {
    rad = FO_MIN(rad, FO_MIN(r.w, r.h) / 2);
    return CGPathCreateWithRoundedRect(fo_cgrect(r), rad, rad, NULL);
}
static CTLineRef mk_line(int font, const char *s) {
    CFStringRef str = CFStringCreateWithCString(NULL, s, kCFStringEncodingUTF8);
    if (!str) str = CFStringCreateWithCString(NULL, s, kCFStringEncodingISOLatin1);
    if (!str) return NULL;
    const void *keys[] = { kCTFontAttributeName, kCTForegroundColorFromContextAttributeName };
    const void *vals[] = { FONTS[font], kCFBooleanTrue };
    CFDictionaryRef at = CFDictionaryCreate(NULL, keys, vals, 2, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
    CFAttributedStringRef as = CFAttributedStringCreate(NULL, str, at);
    CTLineRef line = CTLineCreateWithAttributedString(as);
    CFRelease(as);
    CFRelease(at);
    CFRelease(str);
    return line;
}
double fo_text_width(int font, const char *s) {
    CTLineRef l = mk_line(font, s);
    if (!l) return 0;
    double w = CTLineGetTypographicBounds(l, NULL, NULL, NULL);
    CFRelease(l);
    return w;
}
double TT_NAT = 0;
static int NO_TRUNC, TBN;
static char TBUF[1 << 17];
typedef struct { FoRect r, clip; int owner, off, len, n16, font; } XRun;
static XRun XR[4096];
static int NXR, XBN, NO_XREC;
static char XBUF[1 << 18];
static struct { int on, owner; FoRect clip; double ax, ay, bx, by; } XS;
static void trunc_note(CGContextRef c, double x, double base, double w, const char *s) {
    if (NO_TRUNC || FO_STATE.ntrunc >= (int)FO_COUNT_OF(FO_STATE.trunc) || !s || !*s) return;
    CGRect cb = CGContextGetClipBoundingBox(c), r = CGRectIntersection(CGRectMake(x, base - 13, w, 17), cb);
    size_t n = FO_MIN(strlen(s), (size_t)4000);
    if (CGRectIsNull(r) || r.size.width < 4 || (size_t)TBN + n + 1 > sizeof(TBUF)) return;
    memcpy(TBUF + TBN, s, n);
    TBUF[TBN + (int)n] = 0;
    FO_STATE.trunc[FO_STATE.ntrunc++] = (FoCutText){ fo_rect(r.origin.x, r.origin.y, r.size.width, r.size.height), FO_STATE.hot_owner, TBN, (int)n };
    TBN += (int)n + 1;
}
void fo_cut_text_mute(int on) { NO_TRUNC = on; }
void fo_cut_text_keep(const int *redo) {
    int k = 0, tb = 0;
    for (int i = 0; i < FO_STATE.ntrunc; i++) {
        if (redo[FO_STATE.trunc[i].owner]) continue;
        FoCutText t = FO_STATE.trunc[i];
        memmove(TBUF + tb, TBUF + t.off, (size_t)t.len + 1);
        t.off = tb;
        tb += t.len + 1;
        FO_STATE.trunc[k++] = t;
    }
    FO_STATE.ntrunc = k;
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
}
static void xrec(CGContextRef c, int font, const char *s, double x, double base, double w, int n16) {
    if (NO_XREC || NO_TRUNC || !c || NXR >= (int)FO_COUNT_OF(XR) || !s || !*s || w < 1) return;
    CGRect cb = CGContextGetClipBoundingBox(c);
    double asc = CTFontGetAscent(FONTS[font]), dsc = CTFontGetDescent(FONTS[font]);
    FoRect r = fo_rect(x, base - asc, w, asc + dsc);
    size_t n = strlen(s);
    if (CGRectIsNull(CGRectIntersection(fo_cgrect(r), cb)) || (size_t)XBN + n + 1 > sizeof(XBUF)) return;
    memcpy(XBUF + XBN, s, n + 1);
    XR[NXR++] = (XRun){ r, fo_rect(cb.origin.x, cb.origin.y, cb.size.width, cb.size.height), FO_STATE.hot_owner, XBN, (int)n, n16, font };
    XBN += (int)n + 1;
}
static FoRect xvis(const XRun *u) {
    CGRect v = CGRectIntersection(fo_cgrect(u->r), fo_cgrect(u->clip));
    return CGRectIsNull(v) ? fo_rect(0, 0, 0, 0) : fo_rect(v.origin.x, v.origin.y, v.size.width, v.size.height);
}
static int xat(double x, double y) {
    for (int i = NXR - 1; i >= 0; i--) {
        FoRect v = xvis(&XR[i]);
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
    CTLineRef l = mk_line(u->font, XBUF + u->off);
    CFIndex i = l ? CTLineGetStringIndexForPosition(l, CGPointMake(px - u->r.x, 0)) : 0;
    if (l) CFRelease(l);
    return (int)FO_CLAMP(i, 0, u->n16);
}
static void xspan(const XRun *u, int *a, int *b) {
    int s = xpos(u, XS.ax, XS.ay), e = xpos(u, XS.bx, XS.by);
    *a = FO_MIN(s, e);
    *b = FO_MAX(s, e);
}
static int u8_at(const char *s, int len, int k16) {
    int i = 0;
    for (int k = 0; i < len && k < k16; k++) {
        unsigned char c = (unsigned char)s[i];
        int n = c < 0x80 ? 1 : (c >> 5) == 6 ? 2 : (c >> 4) == 14 ? 3 : 4;
        if (n == 4) k++;
        i += n;
    }
    return FO_MIN(i, len);
}
int fo_selection_hit(double x, double y) { return xat(x, y) >= 0; }
int fo_selection_active(void) { return XS.on; }
void fo_selection_clear(void) { XS.on = 0; }
void fo_selection_begin(double x, double y) {
    int i = xat(x, y);
    if (i < 0) return;
    XS.on = 1;
    XS.owner = XR[i].owner;
    XS.clip = XR[i].clip;
    XS.ax = XS.bx = x;
    XS.ay = XS.by = y;
}
void fo_selection_move(double x, double y) { XS.bx = x; XS.by = y; }
int fo_selection_contains(double x, double y) {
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
char *fo_selection_text(void) {
    static int ix[FO_COUNT_OF(XR)];
    int n = 0;
    for (int i = 0; i < NXR; i++) if (xgroup(&XR[i])) ix[n++] = i;
    qsort(ix, (size_t)n, sizeof(int), xcmp);
    char *o = fo_calloc((size_t)XBN + (size_t)n + 1, 1);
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
void fo_selection_draw(CGContextRef c) {
    if (!XS.on) return;
    for (int i = 0; i < NXR; i++) {
        const XRun *u = &XR[i];
        int a, b;
        if (!xgroup(u)) continue;
        xspan(u, &a, &b);
        if (a >= b) continue;
        CTLineRef l = mk_line(u->font, XBUF + u->off);
        if (!l) continue;
        FoRect v = xvis(u);
        double x0 = FO_MAX(v.x, u->r.x + CTLineGetOffsetForStringIndex(l, a, NULL)), x1 = FO_MIN(v.x + v.w, u->r.x + CTLineGetOffsetForStringIndex(l, b, NULL));
        CFRelease(l);
        if (x1 > x0) fo_fill_rect(c, fo_rect(x0, v.y, x1 - x0, v.h), 0x2f6fe0, 0.28);
    }
}
int fo_selection_find(const char *s, FoRect *r) {
    for (int i = NXR - 1; i >= 0; i--) if (!strcmp(XBUF + XR[i].off, s)) { *r = xvis(&XR[i]); return 1; }
    return 0;
}
const char *fo_cut_text_full(int i) { return i >= 0 && i < FO_STATE.ntrunc ? TBUF + FO_STATE.trunc[i].off : ""; }
double fo_draw_text_cut(CGContextRef c, int font, const char *s, double x, double base, double maxw, uint32_t col, double a) {
    CTLineRef l = mk_line(font, s);
    TT_NAT = 0;
    if (!l) return 0;
    double w = CTLineGetTypographicBounds(l, NULL, NULL, NULL);
    int n16 = (int)CTLineGetStringRange(l).length;
    TT_NAT = w;
    if (maxw > 0 && w > maxw) {
        if (a > 0.5) trunc_note(c, x, base, maxw, s);
        CTLineRef ell = mk_line(font, "…");
        CTLineRef t = maxw > 12 ? CTLineCreateTruncatedLine(l, maxw, kCTLineTruncationEnd, ell) : NULL;
        CFRelease(ell);
        CFRelease(l);
        if (!t) return 0;
        l = t;
        w = maxw;
    }
    fo_fill_color(c, col, a);
    CGContextSetTextPosition(c, x, base);
    CTLineDraw(l, c);
    CFRelease(l);
    xrec(c, font, s, x, base, w, n16);
    return w;
}
double fo_draw_text(CGContextRef c, int font, const char *s, double x, double base, uint32_t col, double a) {
    return fo_draw_text_cut(c, font, s, x, base, 0, col, a);
}
double fo_draw_text_embossed(CGContextRef c, int font, const char *s, double x, double base, double maxw,
                       uint32_t col, uint32_t sh, double sha, double dy) {
    NO_XREC = 1;
    fo_draw_text_cut(c, font, s, x, base + dy, maxw, sh, sha);
    NO_XREC = 0;
    return fo_draw_text_cut(c, font, s, x, base, maxw, col, 1);
}
static UniChar U[FO_MAX_GLYPHS];
static CGGlyph GL[FO_MAX_GLYPHS];
static CGPoint P[FO_MAX_GLYPHS];
static uint8_t K[FO_MAX_GLYPHS];
static FoFontFallback FB[512];
static void draw_fallback(CGContextRef c, CTFontRef base, const UniChar *u, int len, CGPoint p) {
    uint32_t cp = len == 2 ? 0x10000 + (((uint32_t)u[0] - 0xD800) << 10) + ((uint32_t)u[1] - 0xDC00) : u[0];
    FoFontFallback *e = &FB[cp & 511];
    if (e->cp != cp || e->base != base || !e->f) {
        if (e->f) CFRelease(e->f);
        CFStringRef s = CFStringCreateWithCharacters(NULL, u, len);
        e->f = CTFontCreateForString(base, s, CFRangeMake(0, len));
        CFRelease(s);
        CGGlyph g[2] = { 0, 0 };
        CTFontGetGlyphsForCharacters(e->f, u, g, len);
        e->g = g[0];
        e->cp = cp;
        e->base = base;
    }
    if (e->g) CTFontDrawGlyphs(e->f, &e->g, &p, 1, c);
}
static int utf8_dec(const unsigned char *s, int n, uint32_t *cp) {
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
void fo_draw_mono(CGContextRef c, int font, double x0, double base, const char *s, int n,
                      const uint8_t *cls, uint32_t solid, int64_t col0, int64_t ncols, double cw) {
    fo_draw_mono_gaps(c, font, x0, base, s, n, cls, solid, col0, ncols, cw, NULL, NULL, 0);
}
void fo_draw_mono_gaps(CGContextRef c, int font, double x0, double base, const char *s, int n, const uint8_t *cls, uint32_t solid,
                   int64_t col0, int64_t ncols, double cw, const int *gb, const int *gw, int ng) {
    const unsigned char *u = (const unsigned char *)s;
    int k = 0, gi = 0;
    int64_t col = 0, sh = 0;
    for (int i = 0; i < n;) {
        while (gi < ng && gb[gi] <= i) sh += gw[gi++];
        unsigned char b = u[i];
        if (b == '\t') { col = (col / FO_TAB_WIDTH + 1) * FO_TAB_WIDTH; i++; continue; }
        if ((b & 0xC0) == 0x80 || b == '\r') { i++; continue; }
        if (col + sh >= col0 + ncols) break;
        uint32_t cp;
        int len = utf8_dec(u + i, n - i, &cp);
        if (col + sh >= col0 && k < FO_MAX_GLYPHS - 2 && cp != ' ') {
            if (cp < 0x20) cp = 0x2400 + cp;
            else if (cp == 0x7f) cp = 0x2421;
            double px = x0 + (double)(col + sh - col0) * cw;
            uint8_t t = cls ? cls[i] : 0;
            if (cp >= 0x10000) {
                uint32_t v = cp - 0x10000;
                U[k] = (UniChar)(0xD800 + (v >> 10));
                U[k + 1] = (UniChar)(0xDC00 + (v & 0x3FF));
                P[k] = P[k + 1] = CGPointMake(px, -base);
                K[k] = K[k + 1] = t;
                k += 2;
            } else {
                U[k] = (UniChar)cp;
                P[k] = CGPointMake(px, -base);
                K[k] = t;
                k++;
            }
        }
        col++;
        i += len;
    }
    if (!k) return;
    CTFontRef f = FONTS[font];
    CGContextSetTextPosition(c, 0, 0);
    CTFontGetGlyphsForCharacters(f, U, GL, k);
    int i = 0;
    while (i < k) {
        int j = i;
        uint8_t t = K[i];
        while (j < k && K[j] == t) j++;
        fo_fill_color(c, cls ? PAL[t] : solid, 1);
        int a = i;
        for (int q = i; q <= j; q++) {
            if (q == j || GL[q] == 0) {
                if (q > a) CTFontDrawGlyphs(f, GL + a, P + a, (size_t)(q - a), c);
                if (q < j && !(U[q] >= 0xDC00 && U[q] <= 0xDFFF)) {
                    int l2 = (U[q] >= 0xD800 && U[q] <= 0xDBFF && q + 1 < k) ? 2 : 1;
                    draw_fallback(c, f, U + q, l2, P[q]);
                }
                a = q + 1;
            }
        }
        i = j;
    }
}
void fo_click_zone(FoRect r, int id, int arg, int enabled) {
    if (FO_STATE.nhot >= (int)FO_COUNT_OF(FO_STATE.hot)) return;
    FO_STATE.hot[FO_STATE.nhot++] = (FoClickZone){ r, id, arg, enabled, FO_STATE.hot_owner };
}
void fo_scrollbar_thumb(CGContextRef c, FoRect th, int on) {
    CGPathRef p = fo_rounded_rect(th, 3.5);
    CGContextAddPath(c, p);
    fo_fill_color(c, 0x000000, on ? 0.55 : 0.38);
    CGContextFillPath(c);
    CGContextAddPath(c, p);
    fo_stroke_color(c, 0xffffff, 0.35);
    CGContextSetLineWidth(c, 1);
    CGContextStrokePath(c);
    CGPathRelease(p);
}
static void sb_geom(const FoScrollbar *s, double *t0, double *tl) {
    double a = s->hz ? s->tr.x : s->tr.y, len = (s->hz ? s->tr.w : s->tr.h) - 6;
    double t = FO_MIN(len, FO_MAX(30.0, len * s->frac));
    double p = s->vmax > 0 ? FO_CLAMP(*s->v / s->vmax, 0.0, 1.0) : 0;
    *t0 = a + 3 + (len - t) * (s->inv ? 1 - p : p);
    *tl = t;
}
void fo_scrollbar_at(CGContextRef c, FoRect view, FoRect tr, double frac, double *v, double vmax, int inv, int hz) {
    if (vmax <= 0 || frac >= 1 || (hz ? tr.w : tr.h) < 40) return;
    FoScrollbar s = { view, tr, v, vmax, frac, inv, hz, FO_STATE.hot_owner };
    if (FO_STATE.nsb < (int)FO_COUNT_OF(FO_STATE.sb)) FO_STATE.sb[FO_STATE.nsb++] = s;
    double t0, tl;
    sb_geom(&s, &t0, &tl);
    fo_scrollbar_thumb(c, hz ? fo_rect(t0, tr.y + 2, tl, 7) : fo_rect(tr.x + 2, t0, 7, tl), FO_STATE.drag == FO_DRAG_SCROLLBAR && FO_STATE.sbd.v == v);
}
void fo_scrollbar(CGContextRef c, FoRect view, double content, double *sy) {
    double mx = FO_MAX(0.0, content - view.h);
    *sy = FO_CLAMP(*sy, 0.0, mx);
    if (mx > 0) fo_scrollbar_at(c, view, fo_rect(view.x + view.w - 11, view.y, 11, view.h), view.h / content, sy, mx, 0, 0);
}
int fo_scrollbar_wheel(double x, double y, double dx, double dy) {
    int hit = 0, done[2] = { 0, 0 };
    for (int i = FO_STATE.nsb - 1; i >= 0; i--) {
        const FoScrollbar *s = &FO_STATE.sb[i];
        if (s->inv || done[s->hz] || !fo_rect_contains(s->view, x, y)) continue;
        *s->v = FO_CLAMP(*s->v - (s->hz ? dx : dy), 0.0, s->vmax);
        done[s->hz] = hit = 1;
    }
    return hit;
}
int fo_scrollbar_hit(double x, double y) {
    int fl = (FO_STATE.float_at && FO_STATE.float_at(x, y)) || (FO_STATE.hover_visible && fo_rect_contains(FO_STATE.hover_r, x, y));
    for (int i = FO_STATE.nsb - 1; i >= 0; i--)
        if (fo_rect_contains(FO_STATE.sb[i].tr, x, y) && (!fl || FO_STATE.sb[i].owner == FO_PART_FLOAT)) return i;
    return -1;
}
int fo_scrollbar_press(double x, double y) {
    int i = fo_scrollbar_hit(x, y);
    if (i < 0) return 0;
    const FoScrollbar *s = &FO_STATE.sb[i];
    double t0, tl, p = s->hz ? x : y;
    sb_geom(s, &t0, &tl);
    FO_STATE.sbd = *s;
    FO_STATE.drag_off = p >= t0 && p <= t0 + tl ? p - t0 : tl / 2;
    FO_STATE.drag = FO_DRAG_SCROLLBAR;
    fo_scrollbar_drag(x, y);
    return 1;
}
void fo_scrollbar_drag(double x, double y) {
    const FoScrollbar *s = &FO_STATE.sbd;
    double t0, tl;
    sb_geom(s, &t0, &tl);
    double a = s->hz ? s->tr.x : s->tr.y, len = (s->hz ? s->tr.w : s->tr.h) - 6;
    double f = FO_CLAMP(((s->hz ? x : y) - FO_STATE.drag_off - a - 3) / FO_MAX(1.0, len - tl), 0.0, 1.0);
    *s->v = (s->inv ? 1 - f : f) * s->vmax;
}
int fo_is_pressed(int id, int arg) { return FO_STATE.pressed == id && FO_STATE.pressed_arg == arg && FO_STATE.pressed_inside; }
double fo_draw_mono_cut(CGContextRef c, double x, double base, const char *s, uint32_t col, double maxw) {
    size_t n = FO_MIN(strlen(s), (size_t)2000);
    int64_t cols = 0, fit = (int64_t)FO_MAX(1.0, maxw / FO_STATE.cw);
    for (size_t i = 0; i < n; i++) cols += ((unsigned char)s[i] & 0xC0) != 0x80;
    fo_draw_mono(c, FO_FONT_MONO, x, base, s, (int)n, NULL, col, 0, fit, FO_STATE.cw);
    if (cols > fit) trunc_note(c, x, base, (double)fit * FO_STATE.cw, s);
    return (double)cols * FO_STATE.cw;
}
void fo_icon(CGContextRef c, int ic, double cx, double cy, double s, uint32_t col, double a) {
    fo_fill_color(c, col, a); fo_stroke_color(c, col, a);
    CGContextSetLineCap(c, kCGLineCapRound); CGContextSetLineJoin(c, kCGLineJoinRound);
    switch (ic) {
    case FO_ICON_PLAY:
        CGContextMoveToPoint(c, cx - s * 0.30, cy - s * 0.40); CGContextAddLineToPoint(c, cx + s * 0.42, cy); CGContextAddLineToPoint(c, cx - s * 0.30, cy + s * 0.40);
        CGContextClosePath(c); CGContextFillPath(c); break;
    case FO_ICON_PAUSE: {
        double w = s * 0.22, h = s * 0.74;
        CGPathRef p1 = fo_rounded_rect(fo_rect(cx - s * 0.30, cy - h / 2, w, h), 1), p2 = fo_rounded_rect(fo_rect(cx + s * 0.08, cy - h / 2, w, h), 1);
        CGContextAddPath(c, p1); CGContextAddPath(c, p2); CGContextFillPath(c); CGPathRelease(p1); CGPathRelease(p2); break;
    }
    case FO_ICON_STOP: {
        CGPathRef p = fo_rounded_rect(fo_rect(cx - s * 0.32, cy - s * 0.32, s * 0.64, s * 0.64), 1.5);
        CGContextAddPath(c, p); CGContextFillPath(c); CGPathRelease(p); break;
    }
    case FO_ICON_BUG:
        CGContextFillEllipseInRect(c, CGRectMake(cx - s * 0.23, cy - s * 0.18, s * 0.46, s * 0.60)); CGContextFillEllipseInRect(c, CGRectMake(cx - s * 0.14, cy - s * 0.42, s * 0.28, s * 0.26));
        CGContextSetLineWidth(c, 1.4);
        for (int k = 0; k < 3; k++) {
            double yy = cy - s * 0.06 + k * s * 0.19, dy = (k - 1) * s * 0.10;
            CGContextMoveToPoint(c, cx - s * 0.20, yy); CGContextAddLineToPoint(c, cx - s * 0.44, yy + dy);
            CGContextMoveToPoint(c, cx + s * 0.20, yy); CGContextAddLineToPoint(c, cx + s * 0.44, yy + dy);
        }
        CGContextMoveToPoint(c, cx - s * 0.08, cy - s * 0.40); CGContextAddLineToPoint(c, cx - s * 0.22, cy - s * 0.52);
        CGContextMoveToPoint(c, cx + s * 0.08, cy - s * 0.40); CGContextAddLineToPoint(c, cx + s * 0.22, cy - s * 0.52);
        CGContextStrokePath(c); break;
    case FO_ICON_SIDEBAR: case FO_ICON_CONSOLE: {
        FoRect r = fo_rect(cx - s * 0.48, cy - s * 0.38, s * 0.96, s * 0.76);
        CGPathRef p = fo_rounded_rect(r, 2);
        CGContextSetLineWidth(c, 1.2); CGContextAddPath(c, p); CGContextStrokePath(c); CGPathRelease(p);
        CGContextFillRect(c, ic == FO_ICON_SIDEBAR ? CGRectMake(FO_STATE.side_right ? r.x + r.w * 0.66 : r.x, r.y, r.w * 0.34, r.h) : CGRectMake(r.x, r.y + r.h * 0.62, r.w, r.h * 0.38)); break;
    }
    case FO_ICON_MAP: {
        double b = s * 0.26;
        CGContextSetLineWidth(c, 1.1);
        CGContextStrokeRect(c, CGRectMake(cx - s * 0.48, cy - s * 0.36, b, b)); CGContextStrokeRect(c, CGRectMake(cx + s * 0.22, cy - s * 0.48, b, b)); CGContextStrokeRect(c, CGRectMake(cx + s * 0.22, cy + s * 0.2, b, b));
        CGContextMoveToPoint(c, cx - s * 0.48 + b, cy - s * 0.36 + b / 2); CGContextAddLineToPoint(c, cx + s * 0.22, cy - s * 0.48 + b / 2);
        CGContextMoveToPoint(c, cx - s * 0.48 + b, cy - s * 0.36 + b / 2); CGContextAddLineToPoint(c, cx + s * 0.22, cy + s * 0.2 + b / 2);
        CGContextStrokePath(c); break;
    }
    case FO_ICON_STEP_OVER: case FO_ICON_STEP_INTO: case FO_ICON_STEP_OUT:
        CGContextSetLineWidth(c, 1.6);
        if (ic == FO_ICON_STEP_OVER) {
            CGContextAddArc(c, cx, cy + s * 0.05, s * 0.32, M_PI, 2 * M_PI, 0); CGContextStrokePath(c);
            CGContextMoveToPoint(c, cx + s * 0.32, cy + s * 0.20); CGContextAddLineToPoint(c, cx + s * 0.18, cy - s * 0.02); CGContextAddLineToPoint(c, cx + s * 0.46, cy - s * 0.02);
        } else {
            int up = ic == FO_ICON_STEP_OUT;
            double y0 = up ? cy + s * 0.30 : cy - s * 0.42, y1 = up ? cy - s * 0.30 : cy + s * 0.14, tip = up ? y1 - s * 0.10 : y1 + s * 0.12;
            CGContextMoveToPoint(c, cx, y0); CGContextAddLineToPoint(c, cx, y1); CGContextStrokePath(c);
            CGContextMoveToPoint(c, cx - s * 0.17, y1); CGContextAddLineToPoint(c, cx + s * 0.17, y1); CGContextAddLineToPoint(c, cx, tip);
        }
        CGContextClosePath(c); CGContextFillPath(c);
        CGContextFillRect(c, CGRectMake(cx - s * 0.30, cy + s * 0.36, s * 0.60, 1.6)); break;
    case FO_ICON_SEARCH:
        CGContextSetLineWidth(c, 1.8); CGContextStrokeEllipseInRect(c, CGRectMake(cx - s * 0.40, cy - s * 0.40, s * 0.56, s * 0.56));
        CGContextMoveToPoint(c, cx + s * 0.08, cy + s * 0.08); CGContextAddLineToPoint(c, cx + s * 0.40, cy + s * 0.40); CGContextStrokePath(c); break;
    }
}
double fo_push_button_width(int ic, const char *label) {
    double w = 14;
    if (ic) w += 12;
    if (label) w += fo_text_width(FO_FONT_SMALL_BOLD, label) + (ic ? 5 : 0);
    return FO_MAX(w, 28);
}
double fo_push_button(CGContextRef c, double x, double y, double h, int ic, const char *label, int style,
                     int enabled, int id, int arg) {
    double w = fo_push_button_width(ic, label);
    FoRect r = fo_rect(x, y, w, h);
    int pr = enabled && fo_is_pressed(id, arg);
    CGPathRef shadow = fo_rounded_rect(fo_rect(x, y + 1, w, h), 4);
    CGContextAddPath(c, shadow);
    fo_fill_color(c, 0xffffff, 0.55);
    CGContextFillPath(c);
    CGPathRelease(shadow);
    CGPathRef p = fo_rounded_rect(r, 4);
    uint32_t border, fg, sh;
    double sha, shy;
    if (style == FO_BUTTON_BLUE) {
        if (pr) fo_gradient_path(c, p, r, FO_GRADIENT2(0x2c5fbf, 0x2350a8));
        else fo_gradient_path(c, p, r, FO_GRADIENT4(0x8db2f2, 0x5d8fe7, 0x4479e0, 0x3269d6, 0.5));
        border = 0x1f4e9f; fg = 0xffffff; sh = 0x000000; sha = 0.35; shy = -1;
    } else if (style == FO_BUTTON_RED) {
        if (pr) fo_gradient_path(c, p, r, FO_GRADIENT2(0xb02327, 0x951a1d));
        else fo_gradient_path(c, p, r, FO_GRADIENT4(0xf3908f, 0xe25a5b, 0xd53e40, 0xc22d30, 0.5));
        border = 0x7c1a1c; fg = 0xffffff; sh = 0x000000; sha = 0.35; shy = -1;
    } else {
        if (pr) fo_gradient_path(c, p, r, FO_GRADIENT2(0xbdbdbd, 0xa5a5a5));
        else fo_gradient_path(c, p, r, FO_GRADIENT4(0xfdfdfd, 0xe9e9e9, 0xdadada, 0xc7c7c7, 0.5));
        border = 0x6f6f6f; fg = 0x3b3b3b; sh = 0xffffff; sha = 0.85; shy = 1;
    }
    if (!pr) {
        CGContextSaveGState(c);
        CGContextAddPath(c, p);
        CGContextClip(c);
        fo_horizontal_line(c, x, x + w, y + 1, 0xffffff, style == FO_BUTTON_NORMAL ? 0.9 : 0.35);
        CGContextRestoreGState(c);
    }
    CGPathRelease(p);
    CGPathRef pb = fo_rounded_rect(fo_rect(x + 0.5, y + 0.5, w - 1, h - 1), 3.5);
    CGContextAddPath(c, pb);
    fo_stroke_color(c, border, 1);
    CGContextSetLineWidth(c, 1);
    CGContextStrokePath(c);
    CGPathRelease(pb);
    CGContextSaveGState(c);
    if (!enabled) CGContextSetAlpha(c, 0.4);
    double cx = x + 7, cy = y + h / 2;
    if (ic) {
        double icx = label ? cx + 6 : x + w / 2;
        fo_icon(c, ic, icx, cy + shy, 11, sh, sha);
        fo_icon(c, ic, icx, cy, 11, fg, 1);
        cx += 17;
    }
    if (label) fo_draw_text_embossed(c, FO_FONT_SMALL_BOLD, label, ic ? cx : x + 7, y + h / 2 + 3.6, 0, fg, sh, sha, shy);
    CGContextRestoreGState(c);
    fo_click_zone(r, id, arg, enabled);
    return w;
}
void fo_marker(CGContextRef c, FoRect r, uint32_t top, uint32_t bot, uint32_t brd) {
    CGMutablePathRef p = CGPathCreateMutable();
    double tip = FO_MIN(7.0, r.h / 2);
    CGPathMoveToPoint(p, NULL, r.x + 2, r.y);
    CGPathAddLineToPoint(p, NULL, r.x + r.w - tip, r.y);
    CGPathAddLineToPoint(p, NULL, r.x + r.w, r.y + r.h / 2);
    CGPathAddLineToPoint(p, NULL, r.x + r.w - tip, r.y + r.h);
    CGPathAddLineToPoint(p, NULL, r.x + 2, r.y + r.h);
    CGPathAddArcToPoint(p, NULL, r.x, r.y + r.h, r.x, r.y + r.h - 2, 2);
    CGPathAddLineToPoint(p, NULL, r.x, r.y + 2);
    CGPathAddArcToPoint(p, NULL, r.x, r.y, r.x + 2, r.y, 2);
    CGPathCloseSubpath(p);
    fo_gradient_path(c, p, r, FO_GRADIENT2(top, bot));
    CGContextAddPath(c, p);
    fo_stroke_color(c, brd, 1);
    CGContextSetLineWidth(c, 1);
    CGContextStrokePath(c);
    CGPathRelease(p);
}
double fo_draw_text_wrapped(CGContextRef c, int font, const char *s, double x, double y, double w, double lh, uint32_t col) {
    char line[1024];
    int ln = 0;
    for (const char *p = s; *p;) {
        const char *e = p;
        while (*e && *e != ' ' && *e != '\n') e++;
        char cand[1024];
        int cl = snprintf(cand, sizeof(cand), "%.*s%s%.*s", ln, line, ln ? " " : "", (int)(e - p), p);
        if (ln && fo_text_width(font, cand) > w) {
            line[ln] = 0;
            if (c) fo_draw_text(c, font, line, x, y, col, 1);
            y += lh;
            ln = snprintf(line, sizeof(line), "%.*s", (int)(e - p), p);
        } else {
            ln = FO_MIN(cl, (int)sizeof(line) - 1);
            memcpy(line, cand, (size_t)ln);
        }
        if (*e == '\n' && ln) { line[ln] = 0; if (c) fo_draw_text(c, font, line, x, y, col, 1); y += lh; ln = 0; }
        p = *e ? e + 1 : e;
    }
    if (ln) { line[ln] = 0; if (c) fo_draw_text(c, font, line, x, y, col, 1); y += lh; }
    return y;
}
double fo_segmented_tabs(CGContextRef c, double x, double y, double h, const char **labels, const int *ids, int n, int sel, int hot_id, double maxw) {
    double ws[16], tot = 0;
    n = FO_MIN(n, 16);
    for (int i = 0; i < n; i++) { ws[i] = fo_text_width(FO_FONT_SMALL_BOLD, labels[i]) + 22; tot += ws[i]; }
    if (tot > maxw && tot > 0) {
        double k = maxw / tot;
        tot = 0;
        for (int i = 0; i < n; i++) { ws[i] = FO_MAX(34.0, floor(ws[i] * k)); tot += ws[i]; }
    }
    FoRect all = fo_rect(x, y, tot, h);
    CGPathRef sh = fo_rounded_rect(fo_rect(x, y + 1, all.w, h), 5);
    CGContextAddPath(c, sh);
    fo_fill_color(c, 0xffffff, 0.55);
    CGContextFillPath(c);
    CGPathRelease(sh);
    CGPathRef p = fo_rounded_rect(all, 5);
    fo_gradient_path(c, p, all, FO_GRADIENT2(0xfdfdfd, 0xdcdcdc));
    CGContextSaveGState(c);
    CGContextAddPath(c, p);
    CGContextClip(c);
    double sx = x;
    for (int i = 0; i < n; i++) {
        FoRect s = fo_rect(sx, y, ws[i], h);
        int id = ids ? ids[i] : i, on = id == sel;
        if (on) fo_gradient_rect(c, s, FO_GRADIENT4(0x7aa7ee, 0x4f86e3, 0x3b74dc, 0x2f66d2, 0.5));
        if (i > 0) fo_vertical_line(c, s.x, y, y + h, 0x8f8f8f, 1);
        double lw = FO_MIN(fo_text_width(FO_FONT_SMALL_BOLD, labels[i]), ws[i] - 8);
        if (on) fo_draw_text_embossed(c, FO_FONT_SMALL_BOLD, labels[i], s.x + (ws[i] - lw) / 2, y + h / 2 + 4, ws[i] - 8, 0xffffff, 0x000000, 0.3, -1);
        else fo_draw_text_embossed(c, FO_FONT_SMALL_BOLD, labels[i], s.x + (ws[i] - lw) / 2, y + h / 2 + 4, ws[i] - 8, 0x555555, 0xffffff, 0.9, 1);
        fo_click_zone(s, hot_id, id, 1);
        sx += ws[i];
    }
    CGContextRestoreGState(c);
    CGPathRef pb = fo_rounded_rect(fo_rect(all.x + 0.5, all.y + 0.5, all.w - 1, all.h - 1), 4.5);
    CGContextAddPath(c, pb);
    fo_stroke_color(c, 0x777777, 1);
    CGContextSetLineWidth(c, 1);
    CGContextStrokePath(c);
    CGPathRelease(pb);
    CGPathRelease(p);
    return tot;
}
void fo_small_button(CGContextRef c, FoRect br, const char *label, int id, int arg) {
    int pr = fo_is_pressed(id, arg);
    CGPathRef p = fo_rounded_rect(br, 5);
    if (pr) fo_gradient_path(c, p, br, FO_GRADIENT2(0xbdbdbd, 0xa5a5a5));
    else fo_gradient_path(c, p, br, FO_GRADIENT4(0xfdfdfd, 0xe9e9e9, 0xdadada, 0xc7c7c7, 0.5));
    CGPathRelease(p);
    CGPathRef pb = fo_rounded_rect(fo_rect(br.x + 0.5, br.y + 0.5, br.w - 1, br.h - 1), 4.5);
    CGContextAddPath(c, pb);
    fo_stroke_color(c, 0x777777, 1);
    CGContextSetLineWidth(c, 1);
    CGContextStrokePath(c);
    CGPathRelease(pb);
    double lw = fo_text_width(FO_FONT_SMALL_BOLD, label);
    fo_draw_text_embossed(c, FO_FONT_SMALL_BOLD, label, br.x + (br.w - lw) / 2, br.y + br.h / 2 + 4, 0, 0x444444, 0xffffff, 0.9, 1);
    fo_click_zone(br, id, arg, 1);
}
void fo_section_header(CGContextRef c, FoRect r, const char *t) {
    fo_gradient_rect(c, fo_rect(r.x, r.y, r.w, 20), FO_GRADIENT2(0xf2f4f7, 0xe3e7ec));
    fo_horizontal_line(c, r.x, r.x + r.w, r.y + 19, 0xc9ced6, 1);
    fo_draw_text_embossed(c, FO_FONT_SMALL_BOLD, t, r.x + 10, r.y + 14, r.w - 20, 0x5a6478, 0xffffff, 0.9, 1);
}
void fo_segmented_buttons(CGContextRef c, double *x, double y, const char *const *labels, const int *args, int n, int sel, int hot) {
    double tot = 0, ws[8];
    for (int i = 0; i < n; i++) { ws[i] = fo_text_width(FO_FONT_SMALL_BOLD, labels[i]) + 16; tot += ws[i]; }
    FoRect all = fo_rect(*x, y, tot, 22);
    CGPathRef p = fo_rounded_rect(all, 5);
    fo_gradient_path(c, p, all, FO_GRADIENT2(0xfdfdfd, 0xdcdcdc));
    CGContextSaveGState(c);
    CGContextAddPath(c, p);
    CGContextClip(c);
    double sx = *x;
    for (int i = 0; i < n; i++) {
        FoRect s = fo_rect(sx, y, ws[i], 22);
        int on = args[i] == sel;
        if (on) fo_gradient_rect(c, s, FO_GRADIENT4(0x7aa7ee, 0x4f86e3, 0x3b74dc, 0x2f66d2, 0.5));
        if (i) fo_vertical_line(c, s.x, y, y + 22, 0x8f8f8f, 1);
        fo_draw_text(c, FO_FONT_SMALL_BOLD, labels[i], s.x + 8, y + 15, on ? 0xffffff : 0x444444, 1);
        fo_click_zone(s, hot, args[i], 1);
        sx += ws[i];
    }
    CGContextRestoreGState(c);
    CGContextAddPath(c, p);
    fo_stroke_color(c, 0x777777, 1);
    CGContextSetLineWidth(c, 1);
    CGContextStrokePath(c);
    CGPathRelease(p);
    *x += tot + 8;
}
void fo_severity_icon(CGContextRef c, int sev, double x, double y) {
    if (sev == 1) {
        fo_fill_color(c, 0xe0453a, 1);
        CGContextFillEllipseInRect(c, CGRectMake(x, y, 12, 12));
        fo_stroke_color(c, 0xffffff, 1);
        CGContextSetLineWidth(c, 1.5);
        CGContextMoveToPoint(c, x + 3.8, y + 3.8); CGContextAddLineToPoint(c, x + 8.2, y + 8.2);
        CGContextMoveToPoint(c, x + 8.2, y + 3.8); CGContextAddLineToPoint(c, x + 3.8, y + 8.2);
        CGContextStrokePath(c);
    } else if (sev == 2) {
        fo_fill_color(c, 0xe0a100, 1);
        CGContextMoveToPoint(c, x + 6, y); CGContextAddLineToPoint(c, x + 12.5, y + 11.5); CGContextAddLineToPoint(c, x - 0.5, y + 11.5);
        CGContextClosePath(c);
        CGContextFillPath(c);
        fo_fill_rect(c, fo_rect(x + 5.3, y + 3.5, 1.4, 4.5), 0xffffff, 1);
        fo_fill_rect(c, fo_rect(x + 5.3, y + 9, 1.4, 1.4), 0xffffff, 1);
    } else {
        fo_fill_color(c, 0x4a86e8, 1);
        CGContextFillEllipseInRect(c, CGRectMake(x, y, 12, 12));
        fo_fill_rect(c, fo_rect(x + 5.3, y + 2.6, 1.5, 1.5), 0xffffff, 1);
        fo_fill_rect(c, fo_rect(x + 5.3, y + 5, 1.5, 4.6), 0xffffff, 1);
    }
}
void fo_disclosure_triangle(CGContextRef c, double x, double y, int open) {
    fo_fill_color(c, 0x6a7690, 1);
    if (open) { CGContextMoveToPoint(c, x, y + 3); CGContextAddLineToPoint(c, x + 9, y + 3); CGContextAddLineToPoint(c, x + 4.5, y + 9); }
    else { CGContextMoveToPoint(c, x + 2, y + 1); CGContextAddLineToPoint(c, x + 2, y + 11); CGContextAddLineToPoint(c, x + 8, y + 6); }
    CGContextClosePath(c);
    CGContextFillPath(c);
}
void fo_format_bytes(char *o, size_t cap, double b) {
    if (b >= 1e9) snprintf(o, cap, "%.2f GB", b / 1e9);
    else if (b >= 1e6) snprintf(o, cap, "%.1f MB", b / 1e6);
    else snprintf(o, cap, "%.0f KB", b / 1e3);
}
void fo_tooltip(CGContextRef c) {
    NO_TRUNC = 1;
    double w = FO_MIN(fo_text_width(FO_FONT_UI, FO_STATE.tip_text) + 24, FO_MIN(640.0, FO_STATE.w - 40));
    double h = fo_draw_text_wrapped(NULL, FO_FONT_UI, FO_STATE.tip_text, 0, 0, w - 24, 17, 0) + 12;
    double x = FO_MIN(FO_STATE.hover_x + 12, FO_STATE.w - w - 8), y = FO_STATE.hover_y + 20;
    if (y + h > FO_STATE.h - 8) y = FO_MAX(4.0, FO_STATE.hover_y - h - 8);
    FoRect pr = fo_rect(x, y, w, h);
    CGContextSaveGState(c);
    CGColorRef shc = CGColorCreateGenericRGB(0, 0, 0, 0.35);
    CGContextSetShadowWithColor(c, CGSizeMake(0, 3), 8, shc);
    CGPathRef pp = fo_rounded_rect(pr, 5);
    CGContextAddPath(c, pp);
    fo_fill_color(c, 0xfffdf3, 1);
    CGContextFillPath(c);
    CGContextRestoreGState(c);
    CGColorRelease(shc);
    CGContextAddPath(c, pp);
    fo_stroke_color(c, 0xb9b39a, 1);
    CGContextSetLineWidth(c, 1);
    CGContextStrokePath(c);
    CGPathRelease(pp);
    CGContextSaveGState(c);
    CGContextClipToRect(c, fo_cgrect(fo_rect(x + 4, y, w - 8, h)));
    fo_draw_text_wrapped(c, FO_FONT_UI, FO_STATE.tip_text, x + 12, y + 18, w - 24, 17, 0x1d1d1d);
    CGContextRestoreGState(c);
    NO_TRUNC = 0;
}
