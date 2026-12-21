#include "nessc_canvas_impl.h"
#include "nessc_font.h"
struct NesscFace {
    const uint8_t *d;
    size_t n;
    uint32_t base, cmap, glyf, loca, hmtx, kern, kern_end;
    int upem, loca_long, nhm, nglyphs, asc, desc, cmap_fmt;
};
static struct { char path[256]; uint8_t *d; size_t n; } FILES[16];
static int u16(const NesscFace *f, size_t o) { return o + 2 <= f->n ? (f->d[o] << 8) | f->d[o + 1] : 0; }
static int i16(const NesscFace *f, size_t o) { return (int16_t)(uint16_t)u16(f, o); }
static uint32_t u32(const NesscFace *f, size_t o) { return o + 4 <= f->n ? ((uint32_t)f->d[o] << 24) | ((uint32_t)f->d[o + 1] << 16) | ((uint32_t)f->d[o + 2] << 8) | f->d[o + 3] : 0; }
static const uint8_t *load(const char *path, size_t *n) {
    int k = 0;
    for (; k < (int)NESSC_COUNT_OF(FILES) && FILES[k].d; k++) if (!strcmp(FILES[k].path, path)) { *n = FILES[k].n; return FILES[k].d; }
    FILE *fp = k < (int)NESSC_COUNT_OF(FILES) ? fopen(path, "rb") : NULL;
    if (!fp) return NULL;
    fseek(fp, 0, SEEK_END);
    long sz = ftell(fp);
    fseek(fp, 0, SEEK_SET);
    uint8_t *d = sz > 12 && sz < (64L << 20) ? nessc_malloc((size_t)sz) : NULL;
    if (d && fread(d, 1, (size_t)sz, fp) != (size_t)sz) { free(d); d = NULL; }
    fclose(fp);
    if (!d) return NULL;
    snprintf(FILES[k].path, sizeof(FILES[k].path), "%s", path);
    FILES[k].d = d;
    FILES[k].n = *n = (size_t)sz;
    return d;
}
static uint32_t table(const NesscFace *f, const char *tag, uint32_t *len) {
    int nt = u16(f, f->base + 4);
    for (int i = 0; i < nt; i++) {
        size_t r = f->base + 12 + 16 * (size_t)i;
        if (r + 16 <= f->n && !memcmp(f->d + r, tag, 4)) {
            uint32_t o = u32(f, r + 8), l = u32(f, r + 12);
            if ((size_t)o + l > f->n) return 0;
            if (len) *len = l;
            return o;
        }
    }
    return 0;
}
static int named(const NesscFace *f, const char *ps) {
    uint32_t nm = table(f, "name", NULL);
    if (!nm || !ps || !*ps) return 1;
    int cnt = u16(f, nm + 2), so = u16(f, nm + 4);
    for (int i = 0; i < cnt; i++) {
        size_t r = nm + 6 + 12 * (size_t)i;
        int plat = u16(f, r), id = u16(f, r + 6), len = u16(f, r + 8), off = u16(f, r + 10), step = plat == 3 || plat == 0 ? 2 : 1, k = 0;
        if (id != 6) continue;
        size_t s = nm + (size_t)so + (size_t)off;
        for (; k < len / step && ps[k] && s + (size_t)(k + 1) * (size_t)step <= f->n; k++) if (f->d[s + (size_t)k * (size_t)step + (size_t)(step - 1)] != (uint8_t)ps[k]) break;
        if (k == len / step && !ps[k]) return 1;
    }
    return 0;
}
static void pick_cmap(NesscFace *f) {
    uint32_t cm = table(f, "cmap", NULL);
    int best = 0, nt = u16(f, cm + 2);
    for (int i = 0; cm && i < nt; i++) {
        int pl = u16(f, cm + 4 + 8 * (size_t)i), en = u16(f, cm + 6 + 8 * (size_t)i);
        uint32_t sub = cm + u32(f, cm + 8 + 8 * (size_t)i);
        int fmt = u16(f, sub), score = fmt == 12 && (pl == 0 || (pl == 3 && en == 10)) ? 3 : fmt == 4 && (pl == 0 || (pl == 3 && en == 1)) ? 2 : 0;
        if (score > best) { best = score; f->cmap = sub; f->cmap_fmt = fmt; }
    }
}
static void kerning(NesscFace *f) {
    uint32_t len = 0, k = table(f, "kern", &len);
    if (!k || len < 8) return;
    int apple = u32(f, k) == 0x00010000;
    uint32_t sub = k + (apple ? 8 : 4);
    int fmt = apple ? u16(f, sub + 4) & 0xff : u16(f, sub + 4) >> 8;
    if (fmt != 0) return;
    uint32_t pairs = sub + (apple ? 8 : 6);
    f->kern = pairs + 8;
    f->kern_end = f->kern + 6 * (uint32_t)u16(f, pairs);
    if (f->kern_end > k + len) f->kern = f->kern_end = 0;
}
NesscFace *nessc_face_open(const char *path, const char *ps) {
    size_t n = 0;
    const uint8_t *d = load(path, &n);
    if (!d) return NULL;
    NesscFace t = { d, n, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }, *f = &t;
    if (!memcmp(d, "ttcf", 4)) {
        uint32_t cnt = u32(f, 8), i = 0;
        for (; i < cnt && i < 64; i++) { t.base = u32(f, 12 + 4 * (size_t)i); if (named(f, ps)) break; }
        if (i == cnt || i == 64) t.base = u32(f, 12);
    }
    uint32_t head = table(f, "head", NULL), hhea = table(f, "hhea", NULL), maxp = table(f, "maxp", NULL);
    t.glyf = table(f, "glyf", NULL); t.loca = table(f, "loca", NULL); t.hmtx = table(f, "hmtx", NULL);
    if (!head || !hhea || !maxp || !t.glyf || !t.loca || !t.hmtx) return NULL;
    t.upem = NESSC_MAX(16, u16(f, head + 18)); t.loca_long = i16(f, head + 50); t.asc = i16(f, hhea + 4); t.desc = -i16(f, hhea + 6);
    t.nhm = NESSC_MAX(1, u16(f, hhea + 34)); t.nglyphs = u16(f, maxp + 4);
    pick_cmap(f);
    kerning(f);
    if (!t.cmap) return NULL;
    NesscFace *o = nessc_malloc(sizeof(*o));
    *o = t;
    return o;
}
int nessc_face_glyph(const NesscFace *f, uint32_t cp) {
    if (!f) return 0;
    if (f->cmap_fmt == 12) {
        uint32_t ng = u32(f, f->cmap + 12), lo = 0, hi = ng;
        while (lo < hi) {
            uint32_t m = (lo + hi) / 2, g = f->cmap + 16 + 12 * m, s = u32(f, g), e = u32(f, g + 4);
            if (cp < s) hi = m; else if (cp > e) lo = m + 1; else return (int)(u32(f, g + 8) + cp - s);
        }
        return 0;
    }
    if (cp > 0xFFFF) return 0;
    int seg = u16(f, f->cmap + 6) / 2, lo = 0, hi = seg;
    while (lo < hi) { int m = (lo + hi) / 2; if (u16(f, f->cmap + 14 + 2 * (size_t)m) < (int)cp) lo = m + 1; else hi = m; }
    if (lo >= seg) return 0;
    size_t ends = f->cmap + 14, starts = ends + 2 * (size_t)seg + 2, deltas = starts + 2 * (size_t)seg, ranges = deltas + 2 * (size_t)seg;
    int start = u16(f, starts + 2 * (size_t)lo), delta = u16(f, deltas + 2 * (size_t)lo), ro = u16(f, ranges + 2 * (size_t)lo);
    if ((int)cp < start) return 0;
    if (!ro) return ((int)cp + delta) & 0xFFFF;
    int g = u16(f, ranges + 2 * (size_t)lo + (size_t)ro + 2 * ((size_t)cp - (size_t)start));
    return g ? (g + delta) & 0xFFFF : 0;
}
double nessc_face_advance(const NesscFace *f, int g) {
    int k = NESSC_MIN(g, f->nhm - 1);
    return u16(f, f->hmtx + 4 * (size_t)NESSC_MAX(k, 0)) / (double)f->upem;
}
double nessc_face_kern(const NesscFace *f, int l, int r) {
    if (!f->kern) return 0;
    uint32_t key = ((uint32_t)l << 16) | (uint32_t)r, lo = 0, hi = (f->kern_end - f->kern) / 6;
    while (lo < hi) {
        uint32_t m = (lo + hi) / 2, p = f->kern + 6 * m, k = ((uint32_t)u16(f, p) << 16) | (uint32_t)u16(f, p + 2);
        if (k < key) lo = m + 1; else if (k > key) hi = m; else return i16(f, p + 4) / (double)f->upem;
    }
    return 0;
}
double nessc_face_ascent(const NesscFace *f) { return f->asc / (double)f->upem; }
double nessc_face_descent(const NesscFace *f) { return f->desc / (double)f->upem; }
static uint32_t glyph_at(const NesscFace *f, int g, uint32_t *len) {
    if (g < 0 || g >= f->nglyphs) return 0;
    uint32_t a = f->loca_long ? u32(f, f->loca + 4 * (size_t)g) : 2u * (uint32_t)u16(f, f->loca + 2 * (size_t)g);
    uint32_t b = f->loca_long ? u32(f, f->loca + 4 * (size_t)g + 4) : 2u * (uint32_t)u16(f, f->loca + 2 * (size_t)g + 2);
    *len = b > a ? b - a : 0;
    return *len && (size_t)f->glyf + b <= f->n ? f->glyf + a : 0;
}
typedef struct { double a, b, c, d, e, f, k, ox, oy; } Xf;
static void emit(NesscPoly *p, const Xf *m, double x, double y) { nessc_poly_point(p, m->ox + m->k * (m->a * x + m->c * y + m->e), m->oy - m->k * (m->b * x + m->d * y + m->f)); }
static void quad(NesscPoly *p, const Xf *m, double x0, double y0, double cx, double cy, double x1, double y1) {
    double len = (hypot(cx - x0, cy - y0) + hypot(x1 - cx, y1 - cy)) * m->k;
    int n = NESSC_CLAMP((int)(len / 2.5) + 1, 1, 16);
    for (int i = 1; i <= n; i++) {
        double t = (double)i / n, u = 1 - t;
        emit(p, m, u * u * x0 + 2 * u * t * cx + t * t * x1, u * u * y0 + 2 * u * t * cy + t * t * y1);
    }
}
static void contour(NesscPoly *p, const Xf *m, const int *x, const int *y, const uint8_t *on, int n) {
    if (n < 2) return;
    double sx, sy, cx = 0, cy = 0, px, py;
    int s = on[0] ? 0 : on[n - 1] ? n - 1 : -1, pend = 0;
    if (s >= 0) { sx = x[s]; sy = y[s]; } else { sx = (x[0] + x[1]) / 2.0; sy = (y[0] + y[1]) / 2.0; }
    nessc_poly_ring(p, 1);
    emit(p, m, sx, sy);
    px = sx; py = sy;
    for (int k = 1; k <= n; k++) {
        int i = ((s >= 0 ? s : 0) + k) % n;
        double qx = k == n && s < 0 ? sx : x[i], qy = k == n && s < 0 ? sy : y[i];
        int qon = k == n ? 1 : on[i];
        if (k == n && s >= 0) { qx = sx; qy = sy; qon = 1; }
        if (qon) { if (pend) quad(p, m, px, py, cx, cy, qx, qy); else emit(p, m, qx, qy); px = qx; py = qy; pend = 0; }
        else if (pend) { double mx = (cx + qx) / 2, my = (cy + qy) / 2; quad(p, m, px, py, cx, cy, mx, my); px = mx; py = my; cx = qx; cy = qy; }
        else { cx = qx; cy = qy; pend = 1; }
    }
}
static void simple(const NesscFace *f, uint32_t g, int nc, const Xf *m, NesscPoly *p) {
    static int *X, *Y, cap;
    static uint8_t *F;
    int npts = u16(f, g + 10 + 2 * (size_t)(nc - 1)) + 1;
    if (npts <= 0 || npts > 65535) return;
    if (npts > cap) { cap = npts; X = nessc_realloc(X, (size_t)cap * sizeof(int)); Y = nessc_realloc(Y, (size_t)cap * sizeof(int)); F = nessc_realloc(F, (size_t)cap); }
    size_t o = g + 10 + 2 * (size_t)nc;
    o += 2 + (size_t)u16(f, o);
    for (int i = 0; i < npts && o < f->n;) {
        uint8_t fl = f->d[o++];
        int rep = fl & 8 && o < f->n ? f->d[o++] : 0;
        for (int r = 0; r <= rep && i < npts; r++) F[i++] = fl;
    }
    for (int i = 0, v = 0; i < npts; i++) {
        if (F[i] & 2) { int dv = o < f->n ? f->d[o++] : 0; v += F[i] & 16 ? dv : -dv; }
        else if (!(F[i] & 16)) { v += i16(f, o); o += 2; }
        X[i] = v;
    }
    for (int i = 0, v = 0; i < npts; i++) {
        if (F[i] & 4) { int dv = o < f->n ? f->d[o++] : 0; v += F[i] & 32 ? dv : -dv; }
        else if (!(F[i] & 32)) { v += i16(f, o); o += 2; }
        Y[i] = v;
    }
    for (int i = 0; i < npts; i++) F[i] &= 1;
    for (int c = 0, a = 0; c < nc; c++) {
        int e = u16(f, g + 10 + 2 * (size_t)c) + 1;
        if (e > a && e <= npts) contour(p, m, X + a, Y + a, F + a, e - a);
        a = e;
    }
}
static void outline(const NesscFace *f, int gi, const Xf *m, NesscPoly *p, int depth) {
    uint32_t len, g = glyph_at(f, gi, &len);
    if (!g || depth > 8) return;
    int nc = i16(f, g);
    if (nc > 0) { simple(f, g, nc, m, p); return; }
    size_t o = g + 10;
    for (int more = 1; more && o + 4 <= f->n;) {
        int fl = u16(f, o), sub = u16(f, o + 2);
        double dx, dy, a = 1, b = 0, c = 0, d = 1;
        o += 4;
        if (fl & 1) { dx = i16(f, o); dy = i16(f, o + 2); o += 4; } else { dx = (int8_t)f->d[o]; dy = (int8_t)f->d[o + 1]; o += 2; }
        if (!(fl & 2)) dx = dy = 0;
        if (fl & 8) { a = d = i16(f, o) / 16384.0; o += 2; }
        else if (fl & 64) { a = i16(f, o) / 16384.0; d = i16(f, o + 2) / 16384.0; o += 4; }
        else if (fl & 128) { a = i16(f, o) / 16384.0; b = i16(f, o + 2) / 16384.0; c = i16(f, o + 4) / 16384.0; d = i16(f, o + 6) / 16384.0; o += 8; }
        Xf n = { m->a * a + m->c * b, m->b * a + m->d * b, m->a * c + m->c * d, m->b * c + m->d * d, m->a * dx + m->c * dy + m->e, m->b * dx + m->d * dy + m->f, m->k, m->ox, m->oy };
        outline(f, sub, &n, p, depth + 1);
        more = fl & 32;
    }
}
typedef struct { const NesscFace *f; int g, size, sub, w, h, left, top; uint8_t *cov; } Cached;
static Cached CACHE[8192];
static const Cached *raster(const NesscFace *f, int g, double size_px, int sub) {
    int key = (int)lround(size_px * 8);
    unsigned hsh = ((unsigned)(uintptr_t)f * 31u + (unsigned)g * 2654435761u + (unsigned)key * 97u + (unsigned)sub) & (NESSC_COUNT_OF(CACHE) - 1);
    Cached *e = &CACHE[hsh];
    if (e->f == f && e->g == g && e->size == key && e->sub == sub) return e;
    free(e->cov);
    *e = (Cached){ f, g, key, sub, 0, 0, 0, 0, NULL };
    uint32_t len, at = glyph_at(f, g, &len);
    if (!at) return e;
    double k = size_px / f->upem;
    int x0 = (int)floor(i16(f, at + 2) * k + sub / 4.0) - 1, y1 = (int)ceil(i16(f, at + 8) * k) + 1, x1 = (int)ceil(i16(f, at + 6) * k + sub / 4.0) + 1, y0 = (int)floor(i16(f, at + 4) * k) - 1;
    e->w = x1 - x0; e->h = y1 - y0; e->left = x0; e->top = y1;
    if (e->w <= 0 || e->h <= 0 || e->w > 2048 || e->h > 2048) { e->w = e->h = 0; return e; }
    static NesscPoly p;
    p.n = p.nr = 0;
    Xf m = { 1, 0, 0, 1, 0, 0, k, sub / 4.0 - x0, y1 };
    outline(f, g, &m, &p, 0);
    e->cov = nessc_malloc((size_t)e->w * (size_t)e->h);
    nessc_coverage(&p, 0, 0, e->w, e->h, e->cov);
    return e;
}
void nessc_face_draw(NesscCanvas c, const NesscFace *f, int g, double size_px, double x, double y, uint32_t hex, double a) {
    if (!f || !g || size_px <= 0.5) return;
    double fx = floor(x);
    int sub = NESSC_CLAMP((int)((x - fx) * 4), 0, 3);
    const Cached *e = raster(f, g, size_px, sub);
    if (e->cov) nessc_canvas_coverage_blit(c, e->cov, e->w, e->h, (int)fx + e->left, (int)lround(y) - e->top, hex, a);
}
