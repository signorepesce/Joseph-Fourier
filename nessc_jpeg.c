#include "nessc_canvas_impl.h"
typedef struct { uint16_t fast[512]; int max[18], delta[17]; uint8_t sym[256]; int ok; } Huff;
typedef struct { int id, h, v, tq, td, ta, bw, bh, pred; int16_t *co; uint8_t *px; } Comp;
typedef struct {
    const uint8_t *p, *end;
    uint32_t bits;
    int nbits, w, h, nc, prog, restart, orient, rgb, hmax, vmax, mx, my, ss, se, ah, al, eobrun, dry;
    uint16_t q[4][64];
    Huff dc[4], ac[4];
    Comp c[3];
} Jpg;
static const uint8_t ZZ[64] = { 0, 1, 8, 16, 9, 2, 3, 10, 17, 24, 32, 25, 18, 11, 4, 5, 12, 19, 26, 33, 40, 48, 41, 34, 27, 20, 13, 6, 7, 14, 21, 28,
                                35, 42, 49, 56, 57, 50, 43, 36, 29, 22, 15, 23, 30, 37, 44, 51, 58, 59, 52, 45, 38, 31, 39, 46, 53, 60, 61, 54, 47, 55, 62, 63 };
static int be16(const uint8_t *p) { return p[0] << 8 | p[1]; }
static void fill(Jpg *j) {
    while (j->nbits <= 24) {
        uint32_t b = 0;
        if (j->p < j->end && *j->p != 0xff) b = *j->p++;
        else if (j->p + 1 < j->end && !j->p[1]) { b = 0xff; j->p += 2; }
        else j->dry++;
        j->bits |= b << (24 - j->nbits);
        j->nbits += 8;
    }
}
static int take(Jpg *j, int n) {
    if (!n) return 0;
    if (j->nbits < n) fill(j);
    int v = (int)(j->bits >> (32 - n));
    j->bits <<= n;
    j->nbits -= n;
    return v;
}
static int extend(int v, int n) { return n && v < 1 << (n - 1) ? v - (1 << n) + 1 : v; }
static int huff(Jpg *j, const Huff *t) {
    if (j->nbits < 16) fill(j);
    int f = t->fast[j->bits >> 23];
    if (f) { j->bits <<= f >> 8; j->nbits -= f >> 8; return f & 255; }
    int top = (int)(j->bits >> 16), n = 10;
    while (n < 17 && top >= t->max[n]) n++;
    if (n > 16) { j->bits <<= 16; j->nbits -= 16; return 0; }
    int i = (top >> (16 - n)) + t->delta[n];
    j->bits <<= n;
    j->nbits -= n;
    return t->sym[i & 255];
}
static int huff_build(Huff *t, const uint8_t *cnt, const uint8_t *sym, int total) {
    int code = 0, k = 0;
    memset(t, 0, sizeof *t);
    memcpy(t->sym, sym, (size_t)total);
    for (int n = 1; n <= 16; n++) {
        t->delta[n] = k - code;
        for (int i = 0; i < cnt[n - 1]; i++, code++, k++) {
            if (code >= 1 << n) return 0;
            for (int f = 0; n <= 9 && f < 1 << (9 - n); f++) t->fast[(code << (9 - n)) + f] = (uint16_t)(n << 8 | sym[k]);
        }
        t->max[n] = code << (16 - n);
        code <<= 1;
    }
    t->max[17] = 1 << 30;
    return t->ok = 1;
}
static void block_base(Jpg *j, Comp *c, int16_t *b) {
    int t = huff(j, &j->dc[c->td]) & 15;
    c->pred = (int16_t)(c->pred + extend(take(j, t), t));
    b[0] = (int16_t)c->pred;
    for (int k = 1; k < 64; k++) {
        int rs = huff(j, &j->ac[c->ta]), s = rs & 15, r = rs >> 4;
        if (!s) { if (r < 15) break; k += 15; continue; }
        k += r;
        int v = extend(take(j, s), s);
        if (k < 64) b[ZZ[k]] = (int16_t)v;
    }
}
static void block_first(Jpg *j, Comp *c, int16_t *b) {
    if (!j->ss) {
        int t = huff(j, &j->dc[c->td]) & 15;
        c->pred = (int16_t)(c->pred + extend(take(j, t), t));
        b[0] = (int16_t)(c->pred * (1 << j->al));
        return;
    }
    if (j->eobrun) { j->eobrun--; return; }
    for (int k = j->ss; k <= j->se; k++) {
        int rs = huff(j, &j->ac[c->ta]), s = rs & 15, r = rs >> 4;
        if (!s) {
            if (r == 15) { k += 15; continue; }
            j->eobrun = (1 << r) + take(j, r) - 1;
            return;
        }
        k += r;
        int v = extend(take(j, s), s);
        if (k < 64) b[ZZ[k]] = (int16_t)(v * (1 << j->al));
    }
}
static void refine(Jpg *j, int16_t *v) {
    int bit = 1 << j->al;
    if (take(j, 1) && !(*v & bit)) *v = (int16_t)(*v + (*v > 0 ? bit : -bit));
}
static void block_refine(Jpg *j, Comp *c, int16_t *b) {
    if (!j->ss) { if (take(j, 1)) b[0] = (int16_t)(b[0] | 1 << j->al); return; }
    int k = j->ss;
    while (!j->eobrun && k <= j->se) {
        int rs = huff(j, &j->ac[c->ta]), s = rs & 15, r = rs >> 4, v = 0;
        if (s) v = take(j, 1) ? 1 << j->al : -(1 << j->al);
        else if (r < 15) { j->eobrun = (1 << r) + take(j, r); break; }
        for (; k <= j->se; k++) {
            int16_t *o = &b[ZZ[k]];
            if (*o) refine(j, o);
            else if (!r--) { if (v) *o = (int16_t)v; k++; break; }
        }
    }
    if (!j->eobrun) return;
    for (; k <= j->se; k++) if (b[ZZ[k]]) refine(j, &b[ZZ[k]]);
    j->eobrun--;
}
static int restart(Jpg *j, Comp **cs, int n) {
    j->bits = 0;
    j->nbits = j->eobrun = j->dry = 0;
    for (int i = 0; i < n; i++) cs[i]->pred = 0;
    while (j->p + 1 < j->end && !(j->p[0] == 0xff && j->p[1] && j->p[1] != 0xff)) j->p++;
    if (j->p + 1 >= j->end || j->p[1] < 0xd0 || j->p[1] > 0xd7) return 0;
    j->p += 2;
    return 1;
}
static void scan(Jpg *j, Comp **cs, int n) {
    void (*block)(Jpg *, Comp *, int16_t *) = !j->prog ? block_base : j->ah ? block_refine : block_first;
    int one = n == 1, bx = one ? ((j->w * cs[0]->h + j->hmax - 1) / j->hmax + 7) / 8 : j->mx, by = one ? ((j->h * cs[0]->v + j->vmax - 1) / j->vmax + 7) / 8 : j->my;
    j->bits = 0;
    j->nbits = j->eobrun = j->dry = 0;
    for (int i = 0; i < n; i++) cs[i]->pred = 0;
    for (int m = 0; m < bx * by; m++) {
        if (j->restart ? m && m % j->restart == 0 && !restart(j, cs, n) : j->dry > 32) return;
        for (int i = 0; i < n; i++) {
            Comp *c = cs[i];
            for (int y = 0; y < (one ? 1 : c->v); y++)
                for (int x = 0; x < (one ? 1 : c->h); x++) {
                    int col = one ? m % bx : m % bx * c->h + x, row = one ? m / bx : m / bx * c->v + y;
                    block(j, c, c->co + 64 * ((size_t)row * (size_t)c->bw + (size_t)col));
                }
        }
    }
}
static void idct_pass(const float *in, float *out) {
    static const float C1 = 0.49039264f, C2 = 0.46193977f, C3 = 0.41573481f, C4 = 0.35355339f, C5 = 0.27778512f, C6 = 0.19134172f, C7 = 0.09754516f;
    float t[64];
    for (int i = 0; i < 8; i++) {
        const float *x = in + i;
        float e0 = C4 * (x[0] + x[32]), e1 = C4 * (x[0] - x[32]), f0 = C2 * x[16] + C6 * x[48], f1 = C6 * x[16] - C2 * x[48];
        float a = C1 * x[8] + C3 * x[24] + C5 * x[40] + C7 * x[56], b = C3 * x[8] - C7 * x[24] - C1 * x[40] - C5 * x[56];
        float c = C5 * x[8] - C1 * x[24] + C7 * x[40] + C3 * x[56], d = C7 * x[8] - C5 * x[24] + C3 * x[40] - C1 * x[56];
        t[i] = e0 + f0 + a; t[8 + i] = e1 + f1 + b; t[16 + i] = e1 - f1 + c; t[24 + i] = e0 - f0 + d;
        t[56 + i] = e0 + f0 - a; t[48 + i] = e1 + f1 - b; t[40 + i] = e1 - f1 - c; t[32 + i] = e0 - f0 - d;
    }
    for (int y = 0; y < 8; y++) for (int x = 0; x < 8; x++) out[x * 8 + y] = t[y * 8 + x];
}
static void planes(Jpg *j) {
    for (int i = 0; i < j->nc; i++) {
        Comp *c = &j->c[i];
        const uint16_t *q = j->q[c->tq];
        size_t stride = (size_t)c->bw * 8;
        c->px = nessc_malloc(stride * (size_t)c->bh * 8);
        for (int k = 0; k < c->bw * c->bh; k++) {
            const int16_t *b = c->co + (size_t)k * 64;
            uint8_t *o = c->px + (size_t)(k / c->bw) * 8 * stride + (size_t)(k % c->bw) * 8;
            float f[64], g[64];
            for (int n = 0; n < 64; n++) f[n] = (float)b[n] * (float)q[n];
            idct_pass(f, g);
            idct_pass(g, f);
            for (int n = 0; n < 64; n++) o[(size_t)(n >> 3) * stride + (size_t)(n & 7)] = (uint8_t)NESSC_CLAMP(f[n] + 128.5f, 0.0f, 255.0f);
        }
    }
}
static NesscImage colours(const Jpg *j) {
    int turn = j->orient >= 5;
    NesscImage im = nessc_image_new(turn ? j->h : j->w, turn ? j->w : j->h);
    for (int y = 0; im && y < j->h; y++) {
        const uint8_t *r[3];
        for (int i = 0; i < j->nc; i++) r[i] = j->c[i].px + (size_t)(y * j->c[i].v / j->vmax) * (size_t)j->c[i].bw * 8;
        for (int x = 0; x < j->w; x++) {
            int a = r[0][x * j->c[0].h / j->hmax], b = a, c = a;
            if (j->nc == 3) { b = r[1][x * j->c[1].h / j->hmax]; c = r[2][x * j->c[2].h / j->hmax]; }
            if (j->nc == 3 && !j->rgb) {
                int l = (a << 16) + 32768, cb = b - 128, cr = c - 128;
                a = (l + 91881 * cr) >> 16; b = (l - 22554 * cb - 46802 * cr) >> 16; c = (l + 116130 * cb) >> 16;
            }
            int u = turn ? y : x, v = turn ? x : y, o = j->orient;
            if (o == 2 || o == 3 || o == 6 || o == 7) u = im->w - 1 - u;
            if (o == 3 || o == 4 || o == 7 || o == 8) v = im->h - 1 - v;
            uint8_t *p = im->px + ((size_t)v * (size_t)im->w + (size_t)u) * 4;
            p[0] = (uint8_t)NESSC_CLAMP(a, 0, 255); p[1] = (uint8_t)NESSC_CLAMP(b, 0, 255); p[2] = (uint8_t)NESSC_CLAMP(c, 0, 255); p[3] = 255;
        }
    }
    return im;
}
static int frame(Jpg *j, const uint8_t *s, int n) {
    if (j->nc || n < 6 || s[0] != 8) return 0;
    j->h = be16(s + 1); j->w = be16(s + 3); j->nc = s[5];
    if (!j->w || !j->h || (double)j->w * j->h > 1e8 || (j->nc != 1 && j->nc != 3) || n < 6 + 3 * j->nc) return j->nc = 0;
    for (int i = 0; i < j->nc; i++) {
        Comp *c = &j->c[i];
        *c = (Comp){ .id = s[6 + 3 * i], .h = s[7 + 3 * i] >> 4, .v = s[7 + 3 * i] & 15, .tq = s[8 + 3 * i] & 3 };
        if (c->h < 1 || c->h > 4 || c->v < 1 || c->v > 4) return j->nc = 0;
        j->hmax = NESSC_MAX(j->hmax, c->h);
        j->vmax = NESSC_MAX(j->vmax, c->v);
    }
    j->mx = (j->w + 8 * j->hmax - 1) / (8 * j->hmax);
    j->my = (j->h + 8 * j->vmax - 1) / (8 * j->vmax);
    for (int i = 0; i < j->nc; i++) {
        Comp *c = &j->c[i];
        c->bw = j->mx * c->h;
        c->bh = j->my * c->v;
        c->co = nessc_calloc((size_t)c->bw * (size_t)c->bh, 64 * sizeof(int16_t));
    }
    return 1;
}
static void tables(Jpg *j, int m, const uint8_t *s, int n) {
    while (m == 0xdb && n >= 65) {
        int wide = s[0] >> 4 ? 2 : 1;
        if (n < 1 + 64 * wide) return;
        for (int i = 0; i < 64; i++) j->q[s[0] & 3][ZZ[i]] = (uint16_t)(wide == 2 ? be16(s + 1 + 2 * i) : s[1 + i]);
        s += 1 + 64 * wide;
        n -= 1 + 64 * wide;
    }
    while (m == 0xc4 && n >= 17) {
        int total = 0;
        for (int i = 1; i <= 16; i++) total += s[i];
        if (total > 256 || n < 17 + total) return;
        huff_build(&(s[0] >> 4 ? j->ac : j->dc)[s[0] & 3], s + 1, s + 17, total);
        s += 17 + total;
        n -= 17 + total;
    }
}
static int exif(const uint8_t *s, int n) {
    if (n < 14 || memcmp(s, "Exif\0", 6)) return 1;
    s += 6;
    n -= 6;
    int le = s[0] == 'I';
#define E16(o) (le ? s[o] | s[(o) + 1] << 8 : be16(s + (o)))
    int at = E16(le ? 4 : 6), cnt = at >= 8 && at + 2 <= n ? E16(at) : 0;
    for (int i = 0, e = at + 2; i < cnt && e + 12 <= n; i++, e += 12)
        if (E16(e) == 0x112) { int v = E16(e + 8); return v >= 1 && v <= 8 ? v : 1; }
#undef E16
    return 1;
}
static int start_scan(Jpg *j, const uint8_t *s, int n) {
    Comp *cs[3];
    int k = n > 0 ? s[0] : 0;
    if (!j->nc || k < 1 || k > j->nc || n < 4 + 2 * k) return 0;
    for (int i = 0; i < k; i++) {
        cs[i] = NULL;
        for (int c = 0; c < j->nc; c++) if (j->c[c].id == s[1 + 2 * i]) cs[i] = &j->c[c];
        if (!cs[i]) return 0;
        cs[i]->td = s[2 + 2 * i] >> 4 & 3;
        cs[i]->ta = s[2 + 2 * i] & 3;
    }
    j->ss = s[1 + 2 * k]; j->se = s[2 + 2 * k]; j->ah = s[3 + 2 * k] >> 4; j->al = s[3 + 2 * k] & 15;
    if (j->prog && (j->ss > j->se || j->se > 63 || j->al > 13 || (j->ss && k > 1))) return 0;
    scan(j, cs, k);
    return 1;
}
NesscImage nessc_jpeg_decode(const uint8_t *d, size_t n) {
    if (n < 4 || d[0] != 0xff || d[1] != 0xd8) return NULL;
    Jpg *j = nessc_calloc(1, sizeof *j);
    j->p = d + 2;
    j->end = d + n;
    j->orient = 1;
    int seen = 0;
    while (j->p + 4 <= j->end) {
        if (j->p[0] != 0xff || j->p[1] == 0xff || !j->p[1] || (j->p[1] >= 0xd0 && j->p[1] <= 0xd7)) { j->p++; continue; }
        int m = j->p[1], len = be16(j->p + 2);
        const uint8_t *s = j->p + 4;
        if (m == 0xd9 || len < 2 || s + len - 2 > j->end) break;
        j->p = s + len - 2;
        if (m == 0xc0 || m == 0xc1 || m == 0xc2) { j->prog = m == 0xc2; if (!frame(j, s, len - 2)) break; }
        else if (m == 0xda) { if (!start_scan(j, s, len - 2)) break; seen = 1; }
        else if (m == 0xdd && len >= 4) j->restart = be16(s);
        else if (m == 0xe1 && j->orient == 1) j->orient = exif(s, len - 2);
        else if (m == 0xee && len >= 14 && !memcmp(s, "Adobe", 5)) j->rgb = !s[11];
        else tables(j, m, s, len - 2);
    }
    NesscImage im = NULL;
    if (seen) { planes(j); im = colours(j); }
    for (int i = 0; i < j->nc; i++) { free(j->c[i].co); free(j->c[i].px); }
    free(j);
    return im;
}
