#include "nessc_canvas_impl.h"
#define ST(c) (&(c)->st[(c)->sp])
typedef struct { int grad, n; float r, g, b, a, y0, y1, cols[5][3], locs[5]; } Paint;
static void state_reset(NesscCanvas c) {
    NesscGState *s = &c->st[0];
    memset(s, 0, sizeof(*s));
    s->m = (NesscXform){ c->scale, c->scale, 0, 0 };
    s->cx1 = c->pw;
    s->cy1 = c->ph;
    s->fill_a = s->stroke_a = s->alpha = s->lw = 1;
    c->sp = 0;
}
NesscCanvas nessc_canvas_new(double w, double h, double scale) {
    int pw = (int)lround(w * scale), ph = (int)lround(h * scale);
    if (pw <= 0 || ph <= 0 || scale <= 0) return NULL;
    NesscCanvas c = nessc_calloc(1, sizeof(*c));
    c->pw = pw;
    c->ph = ph;
    c->stride = (size_t)pw * 4;
    c->scale = scale;
    c->px = nessc_calloc((size_t)ph, c->stride);
    state_reset(c);
    return c;
}
static void masks_free(NesscCanvas c) {
    for (int i = 0; i <= c->sp; i++)
        if (c->st[i].mask_own && c->st[i].mask) { free(c->st[i].mask->a); free(c->st[i].mask); }
}
void nessc_canvas_free(NesscCanvas c) {
    if (!c) return;
    masks_free(c);
    free(c->px); free(c->acc); free(c->acc2);
    free(c->path.p); free(c->path.ring); free(c->path.closed);
    free(c->tmp.p); free(c->tmp.ring); free(c->tmp.closed);
    free(c->aux.p); free(c->aux.ring); free(c->aux.closed);
    free(c);
}
NesscCanvas nessc_canvas_resize(NesscCanvas c, double w, double h, double scale) {
    if (c && c->pw == (int)lround(w * scale) && c->ph == (int)lround(h * scale) && c->scale == scale) {
        masks_free(c);
        state_reset(c);
        c->path.n = c->path.nr = 0;
        return c;
    }
    nessc_canvas_free(c);
    return nessc_canvas_new(w, h, scale);
}
uint8_t *nessc_canvas_pixels(NesscCanvas c, size_t *stride, int *pw, int *ph) {
    if (!c) return NULL;
    if (stride) *stride = c->stride;
    if (pw) *pw = c->pw;
    if (ph) *ph = c->ph;
    return c->px;
}
NesscImage nessc_image_new(int w, int h) {
    if (w <= 0 || h <= 0) return NULL;
    NesscImage im = nessc_malloc(sizeof(*im));
    im->w = w;
    im->h = h;
    im->px = nessc_calloc((size_t)w * (size_t)h, 4);
    im->scaled = NULL;
    return im;
}
NesscImage nessc_canvas_image(NesscCanvas c) {
    NesscImage im = c ? nessc_image_new(c->pw, c->ph) : NULL;
    if (im) memcpy(im->px, c->px, (size_t)c->ph * c->stride);
    return im;
}
int nessc_image_width(NesscImage im) { return im ? im->w : 0; }
int nessc_image_height(NesscImage im) { return im ? im->h : 0; }
NesscImage nessc_image_crop(NesscImage im, NesscRect r) {
    if (!im) return NULL;
    int x0 = NESSC_CLAMP((int)r.x, 0, im->w), y0 = NESSC_CLAMP((int)r.y, 0, im->h), x1 = NESSC_CLAMP((int)(r.x + r.w), x0, im->w), y1 = NESSC_CLAMP((int)(r.y + r.h), y0, im->h);
    NesscImage o = nessc_image_new(x1 - x0, y1 - y0);
    for (int y = 0; o && y < o->h; y++) memcpy(o->px + (size_t)y * (size_t)o->w * 4, im->px + ((size_t)(y0 + y) * (size_t)im->w + (size_t)x0) * 4, (size_t)o->w * 4);
    return o;
}
void nessc_image_free(NesscImage im) {
    if (!im) return;
    nessc_image_free(im->scaled);
    free(im->px);
    free(im);
}
void nessc_save(NesscCanvas c) {
    if (c->sp + 1 >= (int)NESSC_COUNT_OF(c->st)) { c->overflow++; return; }
    c->st[c->sp + 1] = c->st[c->sp];
    c->sp++;
    ST(c)->mask_own = 0;
}
void nessc_restore(NesscCanvas c) {
    if (c->overflow) { c->overflow--; return; }
    if (c->sp <= 0) return;
    NesscGState *s = ST(c);
    if (s->mask_own && s->mask) { free(s->mask->a); free(s->mask); }
    c->sp--;
}
static double ux(NesscCanvas c, double x) { return x * ST(c)->m.sx + ST(c)->m.tx; }
static double uy(NesscCanvas c, double y) { return y * ST(c)->m.sy + ST(c)->m.ty; }
static double uscale(NesscCanvas c) { return (fabs(ST(c)->m.sx) + fabs(ST(c)->m.sy)) / 2; }
void nessc_clip(NesscCanvas c, NesscRect r) {
    NesscGState *s = ST(c);
    double a = ux(c, r.x), b = ux(c, r.x + r.w), d = uy(c, r.y), e = uy(c, r.y + r.h);
    s->cx0 = NESSC_MAX(s->cx0, (int)lround(NESSC_MIN(a, b)));
    s->cx1 = NESSC_MIN(s->cx1, (int)lround(NESSC_MAX(a, b)));
    s->cy0 = NESSC_MAX(s->cy0, (int)lround(NESSC_MIN(d, e)));
    s->cy1 = NESSC_MIN(s->cy1, (int)lround(NESSC_MAX(d, e)));
}
NesscRect nessc_clip_bounds(NesscCanvas c) {
    NesscGState *s = ST(c);
    double x0 = (s->cx0 - s->m.tx) / s->m.sx, x1 = (s->cx1 - s->m.tx) / s->m.sx, y0 = (s->cy0 - s->m.ty) / s->m.sy, y1 = (s->cy1 - s->m.ty) / s->m.sy;
    if (s->cx1 <= s->cx0 || s->cy1 <= s->cy0) return nessc_rect(0, 0, 0, 0);
    return nessc_rect(NESSC_MIN(x0, x1), NESSC_MIN(y0, y1), fabs(x1 - x0), fabs(y1 - y0));
}
void nessc_translate(NesscCanvas c, double dx, double dy) {
    NesscXform *m = &ST(c)->m;
    m->tx += dx * m->sx;
    m->ty += dy * m->sy;
}
void nessc_scale(NesscCanvas c, double sx, double sy) {
    ST(c)->m.sx *= sx;
    ST(c)->m.sy *= sy;
}
void nessc_alpha(NesscCanvas c, double a) { ST(c)->alpha = NESSC_CLAMP(a, 0.0, 1.0); }
void nessc_fill_color(NesscCanvas c, uint32_t hex, double a) { ST(c)->fill = hex; ST(c)->fill_a = a; }
void nessc_stroke_color(NesscCanvas c, uint32_t hex, double a) { ST(c)->stroke = hex; ST(c)->stroke_a = a; }
void nessc_line_width(NesscCanvas c, double w) { ST(c)->lw = w; }
void nessc_round_caps(NesscCanvas c) { ST(c)->cap_round = 1; }
void nessc_round_joins(NesscCanvas c) { ST(c)->join_round = 1; }
void nessc_line_dash(NesscCanvas c, double phase, const double *len, int n) {
    NesscGState *s = ST(c);
    s->ndash = NESSC_CLAMP(n, 0, 8);
    for (int i = 0; i < s->ndash; i++) s->dash[i] = len[i];
    s->dash_phase = phase;
}
void nessc_shadow(NesscCanvas c, double dx, double dy, double blur, uint32_t hex, double a) {
    NesscGState *s = ST(c);
    s->sh_dx = dx; s->sh_dy = dy; s->sh_blur = blur; s->sh_col = hex; s->sh_a = a;
}
void nessc_poly_point(NesscPoly *p, double x, double y) {
    NESSC_GROW(p->p, p->cap, 2 * p->n + 2);
    p->p[2 * p->n] = (float)x;
    p->p[2 * p->n + 1] = (float)y;
    p->n++;
}
void nessc_poly_ring(NesscPoly *p, int closed) {
    if (p->nr + 1 > p->capr) {
        p->capr = p->capr ? p->capr * 2 : 16;
        p->ring = nessc_realloc(p->ring, (size_t)p->capr * sizeof(int));
        p->closed = nessc_realloc(p->closed, (size_t)p->capr);
    }
    p->ring[p->nr] = p->n;
    p->closed[p->nr++] = (unsigned char)closed;
}
static int ring_end(const NesscPoly *p, int i) { return i + 1 < p->nr ? p->ring[i + 1] : p->n; }
static void dev_move(NesscCanvas c, double x, double y) { nessc_poly_ring(&c->path, 0); nessc_poly_point(&c->path, x, y); c->has_cur = 1; }
void nessc_move_to(NesscCanvas c, double x, double y) { dev_move(c, ux(c, x), uy(c, y)); c->curx = x; c->cury = y; }
void nessc_line_to(NesscCanvas c, double x, double y) {
    if (!c->has_cur || !c->path.nr || c->path.closed[c->path.nr - 1]) { nessc_move_to(c, c->has_cur ? c->curx : x, c->has_cur ? c->cury : y); }
    nessc_poly_point(&c->path, ux(c, x), uy(c, y));
    c->curx = x;
    c->cury = y;
}
void nessc_curve_to(NesscCanvas c, double x1, double y1, double x2, double y2, double x, double y) {
    double x0 = c->has_cur ? c->curx : x1, y0 = c->has_cur ? c->cury : y1;
    double len = (hypot(x1 - x0, y1 - y0) + hypot(x2 - x1, y2 - y1) + hypot(x - x2, y - y2)) * uscale(c);
    int n = NESSC_CLAMP((int)(sqrt(len) * 2), 4, 200);
    for (int i = 1; i <= n; i++) {
        double t = (double)i / n, u = 1 - t;
        nessc_line_to(c, u * u * u * x0 + 3 * u * u * t * x1 + 3 * u * t * t * x2 + t * t * t * x, u * u * u * y0 + 3 * u * u * t * y1 + 3 * u * t * t * y2 + t * t * t * y);
    }
}
static int arc_steps(NesscCanvas c, double r, double sweep) {
    double rd = NESSC_MAX(r * uscale(c), 0.5), step = 2 * acos(NESSC_MAX(-1.0, 1 - 0.15 / rd));
    return NESSC_CLAMP((int)ceil(fabs(sweep) / NESSC_MAX(step, 1e-3)), 2, 400);
}
void nessc_arc(NesscCanvas c, double cx, double cy, double r, double a0, double a1, int clockwise) {
    double sw = a1 - a0;
    if (!clockwise) while (sw < 0) sw += 2 * M_PI;
    else while (sw > 0) sw -= 2 * M_PI;
    if (fabs(sw) > 2 * M_PI) sw = clockwise ? -2 * M_PI : 2 * M_PI;
    int n = arc_steps(c, r, sw);
    if (c->has_cur && c->path.nr && !c->path.closed[c->path.nr - 1]) nessc_line_to(c, cx + r * cos(a0), cy + r * sin(a0));
    else nessc_move_to(c, cx + r * cos(a0), cy + r * sin(a0));
    for (int i = 1; i <= n; i++) nessc_line_to(c, cx + r * cos(a0 + sw * i / n), cy + r * sin(a0 + sw * i / n));
}
void nessc_arc_to(NesscCanvas c, double x1, double y1, double x2, double y2, double r) {
    double x0 = c->curx, y0 = c->cury, ax = x0 - x1, ay = y0 - y1, bx = x2 - x1, by = y2 - y1, la = hypot(ax, ay), lb = hypot(bx, by);
    if (!c->has_cur || la < 1e-9 || lb < 1e-9 || r <= 0) { nessc_line_to(c, x1, y1); return; }
    ax /= la; ay /= la; bx /= lb; by /= lb;
    double cosv = NESSC_CLAMP(ax * bx + ay * by, -1.0, 1.0), th = acos(cosv);
    if (th < 1e-6 || th > M_PI - 1e-6) { nessc_line_to(c, x1, y1); return; }
    double d = r / tan(th / 2), mx = ax + bx, my = ay + by, ml = hypot(mx, my), h = r / sin(th / 2);
    double tx = x1 + ax * d, ty = y1 + ay * d, ox = x1 + mx / ml * h, oy = y1 + my / ml * h;
    double s0 = atan2(ty - oy, tx - ox), s1 = atan2(y1 + by * d - oy, x1 + bx * d - ox), sw = s1 - s0;
    while (sw > M_PI) sw -= 2 * M_PI;
    while (sw < -M_PI) sw += 2 * M_PI;
    nessc_arc(c, ox, oy, r, s0, s0 + sw, sw < 0);
}
void nessc_close_path(NesscCanvas c) {
    if (!c->path.nr) return;
    c->path.closed[c->path.nr - 1] = 1;
    int s = c->path.ring[c->path.nr - 1];
    c->curx = (c->path.p[2 * s] - ST(c)->m.tx) / ST(c)->m.sx;
    c->cury = (c->path.p[2 * s + 1] - ST(c)->m.ty) / ST(c)->m.sy;
}
void nessc_add_rect(NesscCanvas c, NesscRect r) {
    nessc_move_to(c, r.x, r.y); nessc_line_to(c, r.x + r.w, r.y); nessc_line_to(c, r.x + r.w, r.y + r.h); nessc_line_to(c, r.x, r.y + r.h);
    nessc_close_path(c);
}
void nessc_add_ellipse(NesscCanvas c, NesscRect r) {
    double cx = r.x + r.w / 2, cy = r.y + r.h / 2, rx = r.w / 2, ry = r.h / 2;
    int n = arc_steps(c, NESSC_MAX(rx, ry), 2 * M_PI);
    nessc_move_to(c, cx + rx, cy);
    for (int i = 1; i < n; i++) nessc_line_to(c, cx + rx * cos(2 * M_PI * i / n), cy + ry * sin(2 * M_PI * i / n));
    nessc_close_path(c);
}
void nessc_add_rounded_rect(NesscCanvas c, NesscRect r, double rad) {
    rad = NESSC_MAX(0.0, NESSC_MIN(rad, NESSC_MIN(r.w, r.h) / 2));
    if (r.w <= 0 || r.h <= 0) return;
    if (rad <= 0) { nessc_add_rect(c, r); return; }
    nessc_move_to(c, r.x + rad, r.y);
    nessc_arc(c, r.x + r.w - rad, r.y + rad, rad, -M_PI / 2, 0, 0);
    nessc_arc(c, r.x + r.w - rad, r.y + r.h - rad, rad, 0, M_PI / 2, 0);
    nessc_arc(c, r.x + rad, r.y + r.h - rad, rad, M_PI / 2, M_PI, 0);
    nessc_arc(c, r.x + rad, r.y + rad, rad, M_PI, 3 * M_PI / 2, 0);
    nessc_close_path(c);
}
static void acc_seg(float *acc, int w, int h, double x0, double y0, double x1, double y1) {
    if (y0 == y1) return;
    double dir = 1;
    if (y0 > y1) { double t = x0; x0 = x1; x1 = t; t = y0; y0 = y1; y1 = t; dir = -1; }
    double dxdy = (x1 - x0) / (y1 - y0), x = x0;
    if (y0 < 0) { x -= y0 * dxdy; y0 = 0; }
    if (y1 > h) y1 = h;
    for (int y = (int)floor(y0); y < (int)ceil(y1) && y < h; y++) {
        float *row = acc + (size_t)y * (size_t)(w + 2);
        double dy = NESSC_MIN((double)y + 1, y1) - NESSC_MAX((double)y, y0), xn = x + dxdy * dy, d = dy * dir;
        double xa = NESSC_CLAMP(NESSC_MIN(x, xn), 0.0, (double)w), xb = NESSC_CLAMP(NESSC_MAX(x, xn), 0.0, (double)w), fa = floor(xa);
        int ia = (int)fa, ib = (int)ceil(xb);
        if (ib <= ia + 1) {
            double xm = 0.5 * (NESSC_CLAMP(x, 0.0, (double)w) + NESSC_CLAMP(xn, 0.0, (double)w)) - fa;
            row[ia] += (float)(d - d * xm);
            row[ia + 1] += (float)(d * xm);
        } else {
            double s = 1 / (xb - xa), f0 = xa - fa, a0 = 0.5 * s * (1 - f0) * (1 - f0), f1 = xb - ib + 1, am = 0.5 * s * f1 * f1;
            row[ia] += (float)(d * a0);
            if (ib == ia + 2) row[ia + 1] += (float)(d * (1 - a0 - am));
            else {
                double a1 = s * (1.5 - f0);
                row[ia + 1] += (float)(d * (a1 - a0));
                for (int k = ia + 2; k < ib - 1; k++) row[k] += (float)(d * s);
                row[ib - 1] += (float)(d * (1 - (a1 + (ib - ia - 3) * s) - am));
            }
            row[ib] += (float)(d * am);
        }
        x = xn;
    }
}
static void acc_line(float *acc, int w, int h, double x0, double y0, double x1, double y1) {
    double xs[2] = { 0, w };
    for (int k = 0; k < 2; k++) {
        if ((x0 - xs[k]) * (x1 - xs[k]) < 0) {
            double ym = y0 + (y1 - y0) * (xs[k] - x0) / (x1 - x0);
            acc_line(acc, w, h, x0, y0, xs[k], ym);
            acc_line(acc, w, h, xs[k], ym, x1, y1);
            return;
        }
    }
    acc_seg(acc, w, h, NESSC_CLAMP(x0, 0.0, (double)w), y0, NESSC_CLAMP(x1, 0.0, (double)w), y1);
}
static float *raster(NesscCanvas c, const NesscPoly *p, int x0, int y0, int w, int h, int second) {
    size_t need = (size_t)(w + 2) * (size_t)h;
    float **buf = second ? &c->acc2 : &c->acc;
    size_t *cap = second ? &c->capacc2 : &c->capacc;
    if (need > *cap) { free(*buf); *buf = nessc_malloc(need * sizeof(float)); *cap = need; }
    memset(*buf, 0, need * sizeof(float));
    for (int r = 0; r < p->nr; r++) {
        int a = p->ring[r], b = ring_end(p, r);
        for (int i = a; i < b; i++) {
            int j = i + 1 < b ? i + 1 : a;
            acc_line(*buf, w, h, p->p[2 * i] - x0, p->p[2 * i + 1] - y0, p->p[2 * j] - x0, p->p[2 * j + 1] - y0);
        }
    }
    return *buf;
}
static int bounds(const NesscPoly *p, double grow, int *x0, int *y0, int *x1, int *y1) {
    if (!p->n) return 0;
    double a = p->p[0], b = p->p[1], d = a, e = b;
    for (int i = 1; i < p->n; i++) { a = NESSC_MIN(a, p->p[2 * i]); d = NESSC_MAX(d, p->p[2 * i]); b = NESSC_MIN(b, p->p[2 * i + 1]); e = NESSC_MAX(e, p->p[2 * i + 1]); }
    *x0 = (int)floor(a - grow); *y0 = (int)floor(b - grow); *x1 = (int)ceil(d + grow); *y1 = (int)ceil(e + grow);
    return 1;
}
static inline uint8_t mul255(int a, int b) { int t = a * b + 128; return (uint8_t)((t + (t >> 8)) >> 8); }
static void paint_row(const Paint *pt, float y, float *rgba) {
    rgba[0] = pt->r; rgba[1] = pt->g; rgba[2] = pt->b; rgba[3] = pt->a;
    if (!pt->grad) return;
    float t = pt->y1 > pt->y0 ? (y - pt->y0) / (pt->y1 - pt->y0) : 0;
    if (t < 0 || t > 1) { rgba[3] = 0; return; }
    int k = 0;
    while (k + 1 < pt->n - 1 && t > pt->locs[k + 1]) k++;
    float span = pt->locs[k + 1] - pt->locs[k], f = span > 0 ? NESSC_CLAMP((t - pt->locs[k]) / span, 0.0f, 1.0f) : 0;
    for (int i = 0; i < 3; i++) rgba[i] = (pt->cols[k][i] + (pt->cols[k + 1][i] - pt->cols[k][i]) * f) * pt->a;
}
static const uint8_t *mask_row(const NesscGState *s, int y) { return s->mask->a + (size_t)(y - s->mask->y0) * (size_t)(s->mask->x1 - s->mask->x0) - s->mask->x0; }
static float mask_at(const NesscGState *s, int x, int y) {
    if (!s->mask) return 1;
    const NesscMask *m = s->mask;
    if (x < m->x0 || x >= m->x1 || y < m->y0 || y >= m->y1) return 0;
    return m->a[(size_t)(y - m->y0) * (size_t)(m->x1 - m->x0) + (size_t)(x - m->x0)] / 255.0f;
}
static inline uint32_t scale32(uint32_t s, uint32_t k) { return ((((s & 0xFF00FFu) * k) >> 8) & 0xFF00FFu) | ((((s >> 8) & 0xFF00FFu) * k) & 0xFF00FF00u); }
static inline uint32_t over32(uint32_t d, uint32_t s) {
    uint32_t inv = 255 - (s >> 24), rb = (d & 0xFF00FFu) * inv + 0x800080u, ag = ((d >> 8) & 0xFF00FFu) * inv + 0x800080u;
    rb = ((rb + ((rb >> 8) & 0xFF00FFu)) >> 8) & 0xFF00FFu;
    ag = (ag + ((ag >> 8) & 0xFF00FFu)) & 0xFF00FF00u;
    return s + (rb | ag);
}
static inline void put(uint8_t *d, uint32_t s, int k) {
    uint32_t v, q = k >= 256 ? s : scale32(s, (uint32_t)NESSC_MAX(k, 0));
    if (!(q >> 24)) return;
    memcpy(&v, d, 4);
    v = over32(v, q);
    memcpy(d, &v, 4);
}
static void span(uint8_t *line, int x0, int x1, uint32_t s) {
    uint32_t *p = (uint32_t *)(void *)(line + (size_t)x0 * 4);
    if ((s >> 24) >= 255) { for (int x = x0; x < x1; x++) *p++ = s; return; }
    for (int x = x0; x < x1; x++, p++) *p = over32(*p, s);
}
static uint32_t pack(const float *rgba) {
    uint8_t b[4];
    for (int i = 0; i < 4; i++) b[i] = (uint8_t)NESSC_CLAMP((int)(rgba[i] * 255 + 0.5f), 0, 255);
    for (int i = 0; i < 3; i++) b[i] = NESSC_MIN(b[i], b[3]);
    uint32_t v;
    memcpy(&v, b, 4);
    return v;
}
static void blend(uint8_t *d, const float *rgba, float cov) {
    int a = (int)(rgba[3] * cov * 255 + 0.5f);
    if (a <= 0) return;
    int inv = 255 - a;
    d[0] = (uint8_t)NESSC_MIN(255, (int)(rgba[0] * cov * 255 + 0.5f) + mul255(d[0], inv));
    d[1] = (uint8_t)NESSC_MIN(255, (int)(rgba[1] * cov * 255 + 0.5f) + mul255(d[1], inv));
    d[2] = (uint8_t)NESSC_MIN(255, (int)(rgba[2] * cov * 255 + 0.5f) + mul255(d[2], inv));
    d[3] = (uint8_t)NESSC_MIN(255, a + mul255(d[3], inv));
}
static void composite(NesscCanvas c, const float *acc, int ax, int ay, int aw, int ah, const Paint *pt, int dx, int dy) {
    const NesscGState *s = ST(c);
    float rgba[4];
    for (int y = 0; y < ah; y++) {
        int Y = ay + y + dy;
        if (Y < s->cy0 || Y >= s->cy1) continue;
        const float *row = acc + (size_t)y * (size_t)(aw + 2);
        paint_row(pt, (float)Y + 0.5f, rgba);
        if (rgba[3] <= 0) continue;
        uint32_t si = pack(rgba);
        float sum = 0;
        uint8_t *line = c->px + (size_t)Y * c->stride;
        const uint8_t *mrow = s->mask ? mask_row(s, Y) : NULL;
        for (int x = 0; x < aw; x++) {
            sum += row[x];
            int X = ax + x + dx;
            float cov = NESSC_MIN(1.0f, fabsf(sum));
            if (cov >= 1 && !s->mask && x + 1 < aw && row[x + 1] == 0) {
                int e = x + 1;
                while (e < aw && row[e] == 0) e++;
                int a = NESSC_MAX(X, s->cx0), b = NESSC_MIN(ax + e + dx, s->cx1);
                if (b > a) span(line, a, b, si);
                x = e - 1;
                continue;
            }
            if (cov < 1.0f / 512 || X < s->cx0 || X >= s->cx1) continue;
            if (s->mask) cov *= mrow[X] / 255.0f;
            put(line + (size_t)X * 4, si, (int)(cov * 256 + 0.5f));
        }
    }
}
static int rect_of(const NesscPoly *p, double *r) {
    if (p->nr != 1 || p->n != 4) return 0;
    const float *q = p->p;
    int a = q[1] == q[3] && q[2] == q[4] && q[5] == q[7] && q[6] == q[0], b = q[0] == q[2] && q[3] == q[5] && q[4] == q[6] && q[7] == q[1];
    if (!a && !b) return 0;
    r[0] = NESSC_MIN(NESSC_MIN(q[0], q[2]), q[4]); r[1] = NESSC_MIN(NESSC_MIN(q[1], q[3]), q[5]);
    r[2] = NESSC_MAX(NESSC_MAX(q[0], q[2]), q[4]); r[3] = NESSC_MAX(NESSC_MAX(q[1], q[3]), q[5]);
    return r[2] > r[0] && r[3] > r[1];
}
static double cover(int i, double a, double b) { return NESSC_MAX(0.0, NESSC_MIN((double)i + 1, b) - NESSC_MAX((double)i, a)); }
static void fill_rect_fast(NesscCanvas c, const double *r, const Paint *pt) {
    const NesscGState *s = ST(c);
    int x0 = NESSC_MAX((int)floor(r[0]), s->cx0), x1 = NESSC_MIN((int)ceil(r[2]), s->cx1), y0 = NESSC_MAX((int)floor(r[1]), s->cy0), y1 = NESSC_MIN((int)ceil(r[3]), s->cy1);
    int ix0 = NESSC_MAX((int)ceil(r[0]), x0), ix1 = NESSC_MIN((int)floor(r[2]), x1);
    float rgba[4];
    for (int y = y0; y < y1; y++) {
        paint_row(pt, (float)y + 0.5f, rgba);
        if (rgba[3] <= 0) continue;
        uint32_t si = pack(rgba);
        double vc = cover(y, r[1], r[3]);
        uint8_t *line = c->px + (size_t)y * c->stride;
        if (vc >= 1 && s->mask && ix1 > ix0) {
            const uint8_t *m = mask_row(s, y);
            for (int x = x0; x < x1; x++) {
                if (x >= ix0 && x < ix1 && m[x] == 255) {
                    int e = x + 1;
                    while (e < ix1 && m[e] == 255) e++;
                    span(line, x, e, si);
                    x = e - 1;
                    continue;
                }
                int k = (int)(cover(x, r[0], r[2]) * (m[x] / 255.0f) * 256 + 0.5);
                if (k) put(line + (size_t)x * 4, si, k);
            }
            continue;
        }
        if (vc >= 1 && !s->mask && ix1 > ix0) {
            span(line, ix0, ix1, si);
            for (int x = x0; x < ix0; x++) put(line + (size_t)x * 4, si, (int)(cover(x, r[0], r[2]) * 256 + 0.5));
            for (int x = ix1; x < x1; x++) put(line + (size_t)x * 4, si, (int)(cover(x, r[0], r[2]) * 256 + 0.5));
            continue;
        }
        for (int x = x0; x < x1; x++) {
            double k = vc * cover(x, r[0], r[2]) * (s->mask ? mask_at(s, x, y) : 1);
            if (k > 0) put(line + (size_t)x * 4, si, (int)(k * 256 + 0.5));
        }
    }
}
static Paint solid(const NesscGState *s, uint32_t hex, double a) {
    float k = (float)(a * s->alpha);
    Paint p = { 0, 0, ((hex >> 16) & 255) / 255.0f * k, ((hex >> 8) & 255) / 255.0f * k, (hex & 255) / 255.0f * k, k, 0, 0, { { 0 } }, { 0 } };
    return p;
}
static void box_blur(float *a, int w, int h, int r, int stride, int step, int n) {
    float *tmp = nessc_malloc((size_t)n * sizeof(float));
    for (int line = 0; line < h; line++) {
        float *p = a + (size_t)line * (size_t)stride;
        for (int pass = 0; pass < 3; pass++) {
            double sum = 0;
            for (int i = -r; i <= r; i++) sum += i >= 0 && i < w ? p[(size_t)i * (size_t)step] : 0;
            for (int i = 0; i < w; i++) {
                tmp[i] = (float)(sum / (2 * r + 1));
                int o = i - r, q = i + r + 1;
                sum += (q < w ? p[(size_t)q * (size_t)step] : 0) - (o >= 0 ? p[(size_t)o * (size_t)step] : 0);
            }
            for (int i = 0; i < w; i++) p[(size_t)i * (size_t)step] = tmp[i];
        }
    }
    free(tmp);
}
static void shadow(NesscCanvas c, const NesscPoly *p) {
    NesscGState *s = ST(c);
    double k = uscale(c), sig = s->sh_blur * k / 2;
    int r = (int)ceil(sig * 0.95), x0, y0, x1, y1;
    if (!bounds(p, r * 3 + 1, &x0, &y0, &x1, &y1)) return;
    x0 = NESSC_MAX(x0, -c->pw); y0 = NESSC_MAX(y0, -c->ph); x1 = NESSC_MIN(x1, 2 * c->pw); y1 = NESSC_MIN(y1, 2 * c->ph);
    int w = x1 - x0, h = y1 - y0;
    if (w <= 0 || h <= 0) return;
    float *a = raster(c, p, x0, y0, w, h, 1);
    for (int y = 0; y < h; y++) { float sum = 0, *row = a + (size_t)y * (size_t)(w + 2); for (int x = 0; x < w + 2; x++) { sum += row[x]; row[x] = NESSC_MIN(1.0f, fabsf(sum)); } }
    if (r > 0) { box_blur(a, w, h, r, w + 2, 1, w); box_blur(a, h, w, r, 1, w + 2, h); }
    for (int y = 0; y < h; y++) { float prev = 0, *row = a + (size_t)y * (size_t)(w + 2); for (int x = 0; x < w + 2; x++) { float v = row[x]; row[x] = v - prev; prev = v; } }
    Paint pt = solid(s, s->sh_col, s->sh_a);
    composite(c, a, x0, y0, w, h, &pt, (int)lround(s->sh_dx * k), (int)lround(s->sh_dy * k));
}
static void fill_poly(NesscCanvas c, const NesscPoly *p, const Paint *pt) {
    const NesscGState *s = ST(c);
    int x0, y0, x1, y1;
    double rr[4];
    if (s->sh_a > 0) shadow(c, p);
    if (rect_of(p, rr)) { fill_rect_fast(c, rr, pt); return; }
    if (!bounds(p, 0, &x0, &y0, &x1, &y1)) return;
    x0 = NESSC_MAX(x0, s->cx0); y0 = NESSC_MAX(y0, s->cy0); x1 = NESSC_MIN(x1, s->cx1); y1 = NESSC_MIN(y1, s->cy1);
    if (x1 <= x0 || y1 <= y0) return;
    composite(c, raster(c, p, x0, y0, x1 - x0, y1 - y0, 0), x0, y0, x1 - x0, y1 - y0, pt, 0, 0);
}
static void path_done(NesscCanvas c) { c->path.n = c->path.nr = 0; c->has_cur = 0; }
void nessc_fill_path(NesscCanvas c) {
    Paint pt = solid(ST(c), ST(c)->fill, ST(c)->fill_a);
    fill_poly(c, &c->path, &pt);
    path_done(c);
}
static void quad(NesscPoly *o, double ax, double ay, double bx, double by, double cx, double cy, double dx, double dy) {
    double area = (bx - ax) * (cy - ay) - (cx - ax) * (by - ay) + (cx - ax) * (dy - ay) - (dx - ax) * (cy - ay);
    nessc_poly_ring(o, 1);
    if (area >= 0) { nessc_poly_point(o, ax, ay); nessc_poly_point(o, bx, by); nessc_poly_point(o, cx, cy); nessc_poly_point(o, dx, dy); }
    else { nessc_poly_point(o, dx, dy); nessc_poly_point(o, cx, cy); nessc_poly_point(o, bx, by); nessc_poly_point(o, ax, ay); }
}
static void disc(NesscPoly *o, double x, double y, double r) {
    int n = NESSC_CLAMP((int)(r * 2), 8, 64);
    nessc_poly_ring(o, 1);
    for (int i = 0; i < n; i++) nessc_poly_point(o, x + r * cos(2 * M_PI * i / n), y + r * sin(2 * M_PI * i / n));
}
static void join(NesscPoly *o, const float *p, const float *q, const float *r, double hw, int round) {
    double ux1 = q[0] - p[0], uy1 = q[1] - p[1], ux2 = r[0] - q[0], uy2 = r[1] - q[1], l1 = hypot(ux1, uy1), l2 = hypot(ux2, uy2);
    if (l1 < 1e-9 || l2 < 1e-9) return;
    if (round) { disc(o, q[0], q[1], hw); return; }
    ux1 /= l1; uy1 /= l1; ux2 /= l2; uy2 /= l2;
    double cr = ux1 * uy2 - uy1 * ux2, sd = cr > 0 ? -1 : 1;
    double ax = q[0] - uy1 * hw * sd, ay = q[1] + ux1 * hw * sd, bx = q[0] - uy2 * hw * sd, by = q[1] + ux2 * hw * sd;
    double mx = -uy1 - uy2, my = ux1 + ux2, ml = hypot(mx, my), cosh = ml / 2;
    if (fabs(cr) < 1e-9 && ux1 * ux2 + uy1 * uy2 > 0) return;
    if (cosh > 0.1) quad(o, q[0], q[1], ax, ay, q[0] + mx / ml * hw / cosh * sd, q[1] + my / ml * hw / cosh * sd, bx, by);
    else quad(o, q[0], q[1], ax, ay, bx, by, bx, by);
}
static void stroke_line(NesscPoly *o, const float *pts, int n, int closed, double hw, int caps, int joins) {
    for (int i = 0; i + 1 < n || (closed && i < n && n > 2); i++) {
        const float *a = pts + 2 * i, *b = pts + 2 * ((i + 1) % n);
        double dx = b[0] - a[0], dy = b[1] - a[1], l = hypot(dx, dy);
        if (l < 1e-9) continue;
        double nx = -dy / l * hw, ny = dx / l * hw;
        quad(o, a[0] + nx, a[1] + ny, b[0] + nx, b[1] + ny, b[0] - nx, b[1] - ny, a[0] - nx, a[1] - ny);
    }
    for (int i = closed ? 0 : 1; i < (closed ? n : n - 1); i++)
        join(o, pts + 2 * ((i + n - 1) % n), pts + 2 * i, pts + 2 * ((i + 1) % n), hw, joins);
    if (caps && !closed && n > 0) { disc(o, pts[0], pts[1], hw); disc(o, pts[2 * n - 2], pts[2 * n - 1], hw); }
}
static void dashed(NesscCanvas c, NesscPoly *o, const float *pts, int n, int closed, double hw) {
    const NesscGState *s = ST(c);
    double k = uscale(c), total = 0;
    for (int i = 0; i < s->ndash; i++) total += s->dash[i] * k;
    if (total <= 0) { stroke_line(o, pts, n, closed, hw, s->cap_round, s->join_round); return; }
    int di = 0, on = 1, segs = closed ? n : n - 1;
    double ph = fmod(s->dash_phase * k, total);
    if (ph < 0) ph += total;
    while (ph >= s->dash[di] * k && ph > 0) { ph -= s->dash[di] * k; di = (di + 1) % s->ndash; on = !on; }
    double left = s->dash[di] * k - ph;
    float run[4];
    for (int i = 0; i < segs; i++) {
        const float *a = pts + 2 * i, *b = pts + 2 * ((i + 1) % n);
        double l = hypot(b[0] - a[0], b[1] - a[1]), t = 0;
        while (l > 0 && t < l) {
            double step = NESSC_MIN(left, l - t);
            run[0] = (float)(a[0] + (b[0] - a[0]) * t / l); run[1] = (float)(a[1] + (b[1] - a[1]) * t / l);
            run[2] = (float)(a[0] + (b[0] - a[0]) * (t + step) / l); run[3] = (float)(a[1] + (b[1] - a[1]) * (t + step) / l);
            if (on) stroke_line(o, run, 2, 0, hw, s->cap_round, 0);
            t += step; left -= step;
            if (left <= 1e-9) { di = (di + 1) % s->ndash; on = !on; left = s->dash[di] * k; }
        }
    }
}
static void outline(NesscCanvas c, const NesscPoly *p, NesscPoly *o) {
    const NesscGState *s = ST(c);
    double hw = NESSC_MAX(s->lw * uscale(c), 0.01) / 2;
    o->n = o->nr = 0;
    for (int r = 0; r < p->nr; r++) {
        int a = p->ring[r], n = ring_end(p, r) - a;
        if (s->ndash) dashed(c, o, p->p + 2 * a, n, p->closed[r], hw);
        else stroke_line(o, p->p + 2 * a, n, p->closed[r], hw, s->cap_round, s->join_round);
    }
}
void nessc_stroke_path(NesscCanvas c) {
    outline(c, &c->path, &c->tmp);
    Paint pt = solid(ST(c), ST(c)->stroke, ST(c)->stroke_a);
    fill_poly(c, &c->tmp, &pt);
    path_done(c);
}
void nessc_fill_stroke_path(NesscCanvas c) {
    Paint f = solid(ST(c), ST(c)->fill, ST(c)->fill_a), s = solid(ST(c), ST(c)->stroke, ST(c)->stroke_a);
    outline(c, &c->path, &c->tmp);
    fill_poly(c, &c->path, &f);
    fill_poly(c, &c->tmp, &s);
    path_done(c);
}
static void alone(NesscCanvas c, NesscRect r, int ellipse, int stroke) {
    NesscPoly keep = c->path;
    int hc = c->has_cur;
    double cx = c->curx, cy = c->cury;
    c->path = c->aux;
    c->path.n = c->path.nr = 0;
    if (ellipse) nessc_add_ellipse(c, r);
    else nessc_add_rect(c, r);
    if (stroke) nessc_stroke_path(c);
    else nessc_fill_path(c);
    c->aux = c->path;
    c->path = keep;
    c->has_cur = hc;
    c->curx = cx;
    c->cury = cy;
}
void nessc_fill_rect(NesscCanvas c, NesscRect r, uint32_t hex, double a) {
    if (r.w <= 0 || r.h <= 0) return;
    nessc_fill_color(c, hex, a);
    alone(c, r, 0, 0);
}
void nessc_fill_ellipse(NesscCanvas c, NesscRect r) { alone(c, r, 1, 0); }
void nessc_stroke_ellipse(NesscCanvas c, NesscRect r) { alone(c, r, 1, 1); }
void nessc_stroke_rect(NesscCanvas c, NesscRect r) { alone(c, r, 0, 1); }
static int rects_mask(const NesscPoly *p, NesscMask *m) {
    int w = m->x1 - m->x0;
    for (int r = 0; r < p->nr; r++) {
        const float *q = p->p + 2 * p->ring[r];
        if (ring_end(p, r) - p->ring[r] != 4) return 0;
        for (int i = 0; i < 8; i++) if (q[i] != floorf(q[i])) return 0;
        if (!((q[1] == q[3] && q[2] == q[4] && q[5] == q[7] && q[6] == q[0]) || (q[0] == q[2] && q[3] == q[5] && q[4] == q[6] && q[7] == q[1]))) return 0;
    }
    memset(m->a, 0, (size_t)w * (size_t)(m->y1 - m->y0));
    for (int r = 0; r < p->nr; r++) {
        const float *q = p->p + 2 * p->ring[r];
        int a = NESSC_MAX((int)NESSC_MIN(q[0], q[4]), m->x0), b = NESSC_MIN((int)NESSC_MAX(q[0], q[4]), m->x1), y0 = NESSC_MAX((int)NESSC_MIN(q[1], q[5]), m->y0), y1 = NESSC_MIN((int)NESSC_MAX(q[1], q[5]), m->y1);
        for (int y = y0; y < y1 && b > a; y++) memset(m->a + (size_t)(y - m->y0) * (size_t)w + (size_t)(a - m->x0), 255, (size_t)(b - a));
    }
    return 1;
}
void nessc_clip_path(NesscCanvas c) {
    NesscGState *s = ST(c);
    int x0, y0, x1, y1;
    double rr[4];
    if (rect_of(&c->path, rr) && rr[0] == floor(rr[0]) && rr[1] == floor(rr[1]) && rr[2] == floor(rr[2]) && rr[3] == floor(rr[3])) {
        s->cx0 = NESSC_MAX(s->cx0, (int)rr[0]); s->cy0 = NESSC_MAX(s->cy0, (int)rr[1]); s->cx1 = NESSC_MIN(s->cx1, (int)rr[2]); s->cy1 = NESSC_MIN(s->cy1, (int)rr[3]);
        path_done(c);
        return;
    }
    if (!bounds(&c->path, 0, &x0, &y0, &x1, &y1)) { s->cx1 = s->cx0; path_done(c); return; }
    x0 = NESSC_MAX(x0, s->cx0); y0 = NESSC_MAX(y0, s->cy0); x1 = NESSC_MIN(x1, s->cx1); y1 = NESSC_MIN(y1, s->cy1);
    if (x1 <= x0 || y1 <= y0) { s->cx1 = s->cx0; path_done(c); return; }
    int w = x1 - x0, h = y1 - y0;
    NesscMask *m = nessc_malloc(sizeof(*m));
    *m = (NesscMask){ x0, y0, x1, y1, nessc_malloc((size_t)w * (size_t)h) };
    if (!s->mask && rects_mask(&c->path, m)) {
        s->mask = m;
        s->mask_own = 1;
        s->cx0 = x0; s->cy0 = y0; s->cx1 = x1; s->cy1 = y1;
        path_done(c);
        return;
    }
    const float *a = raster(c, &c->path, x0, y0, w, h, 0);
    for (int y = 0; y < h; y++) {
        float sum = 0;
        const float *row = a + (size_t)y * (size_t)(w + 2);
        uint8_t *o = m->a + (size_t)y * (size_t)w;
        for (int x = 0; x < w; x++) {
            sum += row[x];
            float v = NESSC_MIN(1.0f, fabsf(sum));
            if (!s->mask && x + 1 < w && row[x + 1] == 0) {
                int e = x + 1;
                while (e < w && row[e] == 0) e++;
                memset(o + x, (int)(v * 255 + 0.5f), (size_t)(e - x));
                x = e - 1;
                continue;
            }
            if (s->mask) v *= mask_at(s, x0 + x, y0 + y);
            o[x] = (uint8_t)(v * 255 + 0.5f);
        }
    }
    if (s->mask_own && s->mask) { free(s->mask->a); free(s->mask); }
    s->mask = m;
    s->mask_own = 1;
    s->cx0 = x0; s->cy0 = y0; s->cx1 = x1; s->cy1 = y1;
    path_done(c);
}
static Paint gradient(const NesscGState *s, NesscCanvas c, NesscRect r, int n, const uint32_t *cols, const double *locs) {
    Paint p = solid(s, 0, 1);
    p.grad = 1;
    p.n = NESSC_CLAMP(n, 2, 5);
    double a = uy(c, r.y), b = uy(c, r.y + r.h);
    p.y0 = (float)NESSC_MIN(a, b);
    p.y1 = (float)NESSC_MAX(a, b);
    for (int i = 0; i < p.n; i++) {
        uint32_t h = cols[NESSC_MIN(i, n - 1)];
        p.cols[i][0] = ((h >> 16) & 255) / 255.0f; p.cols[i][1] = ((h >> 8) & 255) / 255.0f; p.cols[i][2] = (h & 255) / 255.0f;
        p.locs[i] = (float)(locs ? locs[NESSC_MIN(i, n - 1)] : (double)i / (p.n - 1));
    }
    if (a > b) for (int i = 0; i < p.n / 2; i++) for (int k = 0; k < 3; k++) { float t = p.cols[i][k]; p.cols[i][k] = p.cols[p.n - 1 - i][k]; p.cols[p.n - 1 - i][k] = t; }
    return p;
}
void nessc_gradient_rect(NesscCanvas c, NesscRect r, int n, const uint32_t *cols, const double *locs) {
    if (r.w <= 0 || r.h <= 0) return;
    Paint pt = gradient(ST(c), c, r, n, cols, locs);
    NesscPoly keep = c->path;
    int hc = c->has_cur;
    c->path = c->aux;
    c->path.n = c->path.nr = 0;
    nessc_add_rect(c, r);
    fill_poly(c, &c->path, &pt);
    c->aux = c->path;
    c->path = keep;
    c->has_cur = hc;
}
void nessc_gradient_fill(NesscCanvas c, NesscRect r, int n, const uint32_t *cols, const double *locs) {
    Paint pt = gradient(ST(c), c, r, n, cols, locs);
    fill_poly(c, &c->path, &pt);
    path_done(c);
}
static void sample(NesscImage im, double u0, double v0, double u1, double v1, float *o) {
    int x0 = NESSC_CLAMP((int)floor(u0), 0, im->w - 1), x1 = NESSC_CLAMP((int)ceil(u1), x0 + 1, im->w), y0 = NESSC_CLAMP((int)floor(v0), 0, im->h - 1), y1 = NESSC_CLAMP((int)ceil(v1), y0 + 1, im->h);
    if (x1 - x0 <= 2 && y1 - y0 <= 2) {
        double u = NESSC_CLAMP((u0 + u1) / 2 - 0.5, 0.0, im->w - 1.0), v = NESSC_CLAMP((v0 + v1) / 2 - 0.5, 0.0, im->h - 1.0), fu = u - floor(u), fv = v - floor(v);
        int a = (int)u, b = (int)v, a2 = NESSC_MIN(a + 1, im->w - 1), b2 = NESSC_MIN(b + 1, im->h - 1);
        for (int k = 0; k < 4; k++) {
            double p00 = im->px[((size_t)b * (size_t)im->w + (size_t)a) * 4 + (size_t)k], p10 = im->px[((size_t)b * (size_t)im->w + (size_t)a2) * 4 + (size_t)k];
            double p01 = im->px[((size_t)b2 * (size_t)im->w + (size_t)a) * 4 + (size_t)k], p11 = im->px[((size_t)b2 * (size_t)im->w + (size_t)a2) * 4 + (size_t)k];
            o[k] = (float)(((p00 * (1 - fu) + p10 * fu) * (1 - fv) + (p01 * (1 - fu) + p11 * fu) * fv) / 255);
        }
        return;
    }
    double s[4] = { 0 };
    for (int y = y0; y < y1; y++) for (int x = x0; x < x1; x++) for (int k = 0; k < 4; k++) s[k] += im->px[((size_t)y * (size_t)im->w + (size_t)x) * 4 + (size_t)k];
    for (int k = 0; k < 4; k++) o[k] = (float)(s[k] / ((double)(x1 - x0) * (y1 - y0) * 255));
}
NesscImage nessc_image_scaled(NesscImage im, int tw, int th) {
    NesscImage o = nessc_image_new(tw, th);
    float q[4];
    for (int y = 0; o && y < th; y++)
        for (int x = 0; x < tw; x++) {
            sample(im, (double)x * im->w / tw, (double)y * im->h / th, (double)(x + 1) * im->w / tw, (double)(y + 1) * im->h / th, q);
            for (int k = 0; k < 4; k++) o->px[((size_t)y * (size_t)tw + (size_t)x) * 4 + (size_t)k] = (uint8_t)(q[k] * 255 + 0.5f);
        }
    return o;
}
void nessc_draw_image(NesscCanvas c, NesscImage im, NesscRect r) {
    const NesscGState *s = ST(c);
    if (!im || r.w <= 0 || r.h <= 0) return;
    double a = ux(c, r.x), b = ux(c, r.x + r.w), d = uy(c, r.y), e = uy(c, r.y + r.h), dx0 = NESSC_MIN(a, b), dy0 = NESSC_MIN(d, e), dw = fabs(b - a), dh = fabs(e - d);
    int x0 = NESSC_MAX((int)floor(dx0), s->cx0), x1 = NESSC_MIN((int)ceil(dx0 + dw), s->cx1), y0 = NESSC_MAX((int)floor(dy0), s->cy0), y1 = NESSC_MIN((int)ceil(dy0 + dh), s->cy1);
    int tw = (int)lround(dw), th = (int)lround(dh);
    if ((im->w > tw * 3 / 2 || im->h > th * 3 / 2) && tw > 0 && th > 0) {
        if (!im->scaled || im->scaled->w != tw || im->scaled->h != th) {
            nessc_image_free(im->scaled);
            im->scaled = nessc_image_scaled(im, tw, th);
        }
        im = im->scaled;
    }
    double ku = im->w / dw, kv = im->h / dh;
    float px[4];
    for (int y = y0; y < y1; y++)
        for (int x = x0; x < x1; x++) {
            double cx = x + 0.5, cy = y + 0.5;
            if (cx < dx0 || cx >= dx0 + dw || cy < dy0 || cy >= dy0 + dh) continue;
            sample(im, (x - dx0) * ku, (y - dy0) * kv, (x + 1 - dx0) * ku, (y + 1 - dy0) * kv, px);
            float k = (float)s->alpha * mask_at(s, x, y);
            blend(c->px + (size_t)y * c->stride + (size_t)x * 4, px, k);
        }
}
void nessc_coverage(const NesscPoly *p, int x0, int y0, int w, int h, uint8_t *out) {
    static float *acc;
    static size_t cap;
    size_t need = (size_t)(w + 2) * (size_t)h;
    if (need > cap) { free(acc); acc = nessc_malloc(need * sizeof(float)); cap = need; }
    memset(acc, 0, need * sizeof(float));
    for (int r = 0; r < p->nr; r++) {
        int a = p->ring[r], b = ring_end(p, r);
        for (int i = a; i < b; i++) {
            int j = i + 1 < b ? i + 1 : a;
            acc_line(acc, w, h, p->p[2 * i] - x0, p->p[2 * i + 1] - y0, p->p[2 * j] - x0, p->p[2 * j + 1] - y0);
        }
    }
    for (int y = 0; y < h; y++) {
        float sum = 0;
        for (int x = 0; x < w; x++) {
            sum += acc[(size_t)y * (size_t)(w + 2) + (size_t)x];
            out[(size_t)y * (size_t)w + (size_t)x] = (uint8_t)(NESSC_MIN(1.0f, fabsf(sum)) * 255 + 0.5f);
        }
    }
}
void nessc_canvas_coverage_blit(NesscCanvas c, const uint8_t *cov, int w, int h, int x, int y, uint32_t hex, double a) {
    const NesscGState *s = ST(c);
    float rgba[4];
    Paint pt = solid(s, hex, a);
    paint_row(&pt, 0, rgba);
    uint32_t si = pack(rgba);
    int ya = NESSC_MAX(y, s->cy0), yb = NESSC_MIN(y + h, s->cy1), xa = NESSC_MAX(x, s->cx0), xb = NESSC_MIN(x + w, s->cx1);
    for (int Y = ya; Y < yb; Y++) {
        const uint8_t *row = cov + (size_t)(Y - y) * (size_t)w;
        uint8_t *line = c->px + (size_t)Y * c->stride;
        for (int X = xa; X < xb; X++) {
            int k = row[X - x];
            if (!k) continue;
            if (s->mask) k = (int)(k * mask_at(s, X, Y));
            put(line + (size_t)X * 4, si, k + (k >> 7));
        }
    }
}
