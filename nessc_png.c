#include "nessc_canvas_impl.h"
typedef struct { const uint8_t *s; size_t n, pos; uint32_t bits; int nb; uint8_t *o; size_t on, cap; int err; } Inf;
typedef struct { uint16_t count[16], sym[320]; } Huff;
static int bit(Inf *z, int n) {
    while (z->nb < n) {
        if (z->pos >= z->n) { z->err = 1; return 0; }
        z->bits |= (uint32_t)z->s[z->pos++] << z->nb;
        z->nb += 8;
    }
    int v = (int)(z->bits & ((1u << n) - 1));
    z->bits >>= n;
    z->nb -= n;
    return v;
}
static void build(Huff *h, const uint8_t *len, int n) {
    uint16_t offs[16];
    memset(h->count, 0, sizeof(h->count));
    for (int i = 0; i < n; i++) h->count[len[i]]++;
    h->count[0] = 0;
    offs[1] = 0;
    for (int i = 1; i < 15; i++) offs[i + 1] = (uint16_t)(offs[i] + h->count[i]);
    for (int i = 0; i < n; i++) if (len[i]) h->sym[offs[len[i]]++] = (uint16_t)i;
}
static int decode(Inf *z, const Huff *h) {
    int code = 0, first = 0, index = 0;
    for (int len = 1; len < 16; len++) {
        code |= bit(z, 1);
        int cnt = h->count[len];
        if (code - cnt < first) return h->sym[index + (code - first)];
        index += cnt;
        first = (first + cnt) << 1;
        code <<= 1;
    }
    z->err = 1;
    return 0;
}
static void out(Inf *z, uint8_t b) {
    if (z->on >= z->cap) { z->cap = z->cap ? z->cap * 2 : 1 << 16; z->o = nessc_realloc(z->o, z->cap); }
    z->o[z->on++] = b;
}
static const uint16_t LBASE[] = { 3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258 };
static const uint8_t LEXTRA[] = { 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0 };
static const uint16_t DBASE[] = { 1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193, 257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577 };
static const uint8_t DEXTRA[] = { 0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13 };
static void codes(Inf *z, const Huff *lt, const Huff *dt) {
    for (;;) {
        int s = decode(z, lt);
        if (z->err || s == 256) return;
        if (s < 256) { out(z, (uint8_t)s); continue; }
        s -= 257;
        if (s >= 29) { z->err = 1; return; }
        int len = LBASE[s] + bit(z, LEXTRA[s]), d = decode(z, dt);
        if (d >= 30) { z->err = 1; return; }
        size_t dist = (size_t)(DBASE[d] + bit(z, DEXTRA[d]));
        if (dist > z->on || z->err) { z->err = 1; return; }
        for (int i = 0; i < len; i++) out(z, z->o[z->on - dist]);
    }
}
static void dynamic(Inf *z) {
    static const uint8_t ORD[19] = { 16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15 };
    uint8_t len[320] = { 0 }, cl[19] = { 0 };
    int hl = bit(z, 5) + 257, hd = bit(z, 5) + 1, hc = bit(z, 4) + 4;
    Huff t, lt, dt;
    for (int i = 0; i < hc; i++) cl[ORD[i]] = (uint8_t)bit(z, 3);
    build(&t, cl, 19);
    for (int i = 0; i < hl + hd && !z->err;) {
        int s = decode(z, &t), rep = 0, v = 0;
        if (s < 16) { len[i++] = (uint8_t)s; continue; }
        if (s == 16) { if (!i) { z->err = 1; return; } v = len[i - 1]; rep = 3 + bit(z, 2); }
        else if (s == 17) rep = 3 + bit(z, 3);
        else rep = 11 + bit(z, 7);
        if (i + rep > hl + hd) { z->err = 1; return; }
        while (rep--) len[i++] = (uint8_t)v;
    }
    build(&lt, len, hl);
    build(&dt, len + hl, hd);
    codes(z, &lt, &dt);
}
static void fixed(Inf *z) {
    uint8_t len[320];
    Huff lt, dt;
    for (int i = 0; i < 288; i++) len[i] = i < 144 ? 8 : i < 256 ? 9 : i < 280 ? 7 : 8;
    build(&lt, len, 288);
    for (int i = 0; i < 30; i++) len[i] = 5;
    build(&dt, len, 30);
    codes(z, &lt, &dt);
}
static uint8_t *inflate(const uint8_t *s, size_t n, size_t *on) {
    Inf z = { s, n, 2, 0, 0, NULL, 0, 0, 0 };
    if (n < 2 || (s[0] & 15) != 8) return NULL;
    for (int last = 0; !last && !z.err;) {
        last = bit(&z, 1);
        int type = bit(&z, 2);
        if (type == 0) {
            z.bits = 0; z.nb = 0;
            if (z.pos + 4 > n) { z.err = 1; break; }
            size_t len = s[z.pos] | (size_t)s[z.pos + 1] << 8;
            z.pos += 4;
            if (z.pos + len > n) { z.err = 1; break; }
            for (size_t i = 0; i < len; i++) out(&z, s[z.pos + i]);
            z.pos += len;
        } else if (type == 1) fixed(&z);
        else if (type == 2) dynamic(&z);
        else z.err = 1;
    }
    if (z.err) { free(z.o); return NULL; }
    *on = z.on;
    return z.o;
}
static uint32_t be32(const uint8_t *p) { return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3]; }
static int paeth(int a, int b, int c) { int p = a + b - c, pa = abs(p - a), pb = abs(p - b), pc = abs(p - c); return pa <= pb && pa <= pc ? a : pb <= pc ? b : c; }
static int unfilter(uint8_t *raw, size_t rn, int h, size_t stride, int bpp) {
    if (rn < (size_t)h * (stride + 1)) return 0;
    for (int y = 0; y < h; y++) {
        uint8_t *r = raw + (size_t)y * (stride + 1), *row = r + 1, *up = y ? raw + (size_t)(y - 1) * stride : NULL;
        int ft = r[0];
        for (size_t x = 0; x < stride; x++) {
            int a = x >= (size_t)bpp ? row[x - (size_t)bpp] : 0, b = up ? up[x] : 0, c = up && x >= (size_t)bpp ? up[x - (size_t)bpp] : 0;
            int v = ft == 1 ? a : ft == 2 ? b : ft == 3 ? (a + b) / 2 : ft == 4 ? paeth(a, b, c) : 0;
            row[x] = (uint8_t)(row[x] + v);
        }
        memmove(raw + (size_t)y * stride, row, stride);
    }
    return 1;
}
static int sample_at(const uint8_t *row, int x, int depth) {
    if (depth == 8) return row[x];
    if (depth == 16) return row[2 * x];
    int per = 8 / depth, v = (row[x / per] >> ((per - 1 - x % per) * depth)) & ((1 << depth) - 1);
    return v * 255 / ((1 << depth) - 1);
}
static NesscImage to_rgba(const uint8_t *px, int w, int h, int ct, int depth, const uint8_t *pal, int npal, const uint8_t *trns, int ntrns) {
    int ch = ct == 2 ? 3 : ct == 4 ? 2 : ct == 6 ? 4 : 1;
    size_t stride = ((size_t)w * (size_t)ch * (size_t)depth + 7) / 8;
    NesscImage im = nessc_image_new(w, h);
    for (int y = 0; im && y < h; y++) {
        const uint8_t *row = px + (size_t)y * stride;
        for (int x = 0; x < w; x++) {
            uint8_t *o = im->px + ((size_t)y * (size_t)w + (size_t)x) * 4;
            int r, g, b, a = 255;
            if (ct == 3) { int i = depth == 8 ? row[x] : (row[x * depth / 8] >> (8 - depth - (x * depth) % 8)) & ((1 << depth) - 1); r = i < npal ? pal[3 * i] : 0; g = i < npal ? pal[3 * i + 1] : 0; b = i < npal ? pal[3 * i + 2] : 0; a = i < ntrns ? trns[i] : 255; }
            else if (ct == 0 || ct == 4) { r = g = b = sample_at(row, x * ch, depth); if (ct == 4) a = sample_at(row, x * ch + 1, depth); }
            else { r = sample_at(row, x * ch, depth); g = sample_at(row, x * ch + 1, depth); b = sample_at(row, x * ch + 2, depth); if (ct == 6) a = sample_at(row, x * ch + 3, depth); }
            o[0] = (uint8_t)(r * a / 255); o[1] = (uint8_t)(g * a / 255); o[2] = (uint8_t)(b * a / 255); o[3] = (uint8_t)a;
        }
    }
    return im;
}
NesscImage nessc_png_decode(const uint8_t *d, size_t n) {
    if (n < 33 || memcmp(d, "\x89PNG\r\n\x1a\n", 8)) return NULL;
    int w = (int)be32(d + 16), h = (int)be32(d + 20), depth = d[24], ct = d[25], lace = d[28], npal = 0, ntrns = 0;
    if (w <= 0 || h <= 0 || w > 16384 || h > 16384 || lace || (depth != 8 && depth != 16 && ct != 0 && ct != 3)) return NULL;
    const uint8_t *pal = NULL, *trns = NULL;
    uint8_t *z = NULL;
    size_t zn = 0;
    for (size_t p = 8; p + 12 <= n;) {
        uint32_t len = be32(d + p);
        const uint8_t *t = d + p + 4, *body = d + p + 8;
        if (p + 12 + len > n) break;
        if (!memcmp(t, "PLTE", 4)) { pal = body; npal = (int)(len / 3); }
        else if (!memcmp(t, "tRNS", 4) && ct == 3) { trns = body; ntrns = (int)len; }
        else if (!memcmp(t, "IDAT", 4)) { z = nessc_realloc(z, zn + len); memcpy(z + zn, body, len); zn += len; }
        else if (!memcmp(t, "IEND", 4)) break;
        p += 12 + len;
    }
    size_t rn = 0;
    uint8_t *raw = z ? inflate(z, zn, &rn) : NULL;
    free(z);
    int ch = ct == 2 ? 3 : ct == 4 ? 2 : ct == 6 ? 4 : 1, bpp = NESSC_MAX(1, ch * depth / 8);
    size_t stride = ((size_t)w * (size_t)ch * (size_t)depth + 7) / 8;
    NesscImage im = raw && unfilter(raw, rn, h, stride, bpp) ? to_rgba(raw, w, h, ct, depth, pal, npal, trns, ntrns) : NULL;
    free(raw);
    return im;
}
static uint32_t crc(uint32_t c, const uint8_t *p, size_t n) {
    static uint32_t T[256];
    if (!T[1]) for (uint32_t i = 0; i < 256; i++) { uint32_t v = i; for (int k = 0; k < 8; k++) v = v & 1 ? 0xEDB88320u ^ (v >> 1) : v >> 1; T[i] = v; }
    c = ~c;
    for (size_t i = 0; i < n; i++) c = T[(c ^ p[i]) & 255] ^ (c >> 8);
    return ~c;
}
typedef struct { uint8_t *o; size_t n, cap; uint32_t bits; int nb; } Bits;
static void put_bits(Bits *b, uint32_t v, int n) {
    b->bits |= v << b->nb;
    b->nb += n;
    while (b->nb >= 8) {
        if (b->n >= b->cap) { b->cap = b->cap ? b->cap * 2 : 1 << 16; b->o = nessc_realloc(b->o, b->cap); }
        b->o[b->n++] = (uint8_t)b->bits;
        b->bits >>= 8;
        b->nb -= 8;
    }
}
static void put_code(Bits *b, int code, int len) { uint32_t r = 0; for (int i = 0; i < len; i++) r |= (uint32_t)((code >> i) & 1) << (len - 1 - i); put_bits(b, r, len); }
static void lit(Bits *b, int s) {
    if (s < 144) put_code(b, 0x30 + s, 8);
    else if (s < 256) put_code(b, 0x190 + s - 144, 9);
    else if (s < 280) put_code(b, s - 256, 7);
    else put_code(b, 0xC0 + s - 280, 8);
}
static void match(Bits *b, int len, int dist) {
    int s = 28;
    while (LBASE[s] > len) s--;
    lit(b, 257 + s);
    put_bits(b, (uint32_t)(len - LBASE[s]), LEXTRA[s]);
    int d = 29;
    while (DBASE[d] > dist) d--;
    put_code(b, d, 5);
    put_bits(b, (uint32_t)(dist - DBASE[d]), DEXTRA[d]);
}
static void deflate(Bits *b, const uint8_t *s, size_t n) {
    static int32_t head[1 << 15];
    memset(head, 0xff, sizeof(head));
    put_bits(b, 1, 1);
    put_bits(b, 1, 2);
    for (size_t i = 0; i < n;) {
        int best = 0, dist = 0;
        if (i + 3 <= n) {
            uint32_t h = ((uint32_t)s[i] << 10 ^ (uint32_t)s[i + 1] << 5 ^ s[i + 2]) & 0x7FFF;
            int32_t c = head[h];
            head[h] = (int32_t)i;
            if (c >= 0 && i - (size_t)c <= 32768) {
                int m = 0;
                while (m < 258 && i + (size_t)m < n && s[(size_t)c + (size_t)m] == s[i + (size_t)m]) m++;
                if (m >= 3) { best = m; dist = (int)(i - (size_t)c); }
            }
        }
        if (best) { match(b, best, dist); i += (size_t)best; } else lit(b, s[i++]);
    }
    lit(b, 256);
    if (b->nb) put_bits(b, 0, 8 - b->nb);
}
static void chunk(FILE *f, const char *tag, const uint8_t *d, size_t n) {
    uint8_t h[8] = { (uint8_t)(n >> 24), (uint8_t)(n >> 16), (uint8_t)(n >> 8), (uint8_t)n };
    memcpy(h + 4, tag, 4);
    uint32_t c = crc(crc(0, h + 4, 4), d, n);
    uint8_t t[4] = { (uint8_t)(c >> 24), (uint8_t)(c >> 16), (uint8_t)(c >> 8), (uint8_t)c };
    fwrite(h, 1, 8, f); fwrite(d, 1, n, f); fwrite(t, 1, 4, f);
}
static uint8_t *slurp(const char *path, size_t *n) {
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    fseek(f, 0, SEEK_SET);
    uint8_t *d = sz > 0 && sz < (256L << 20) ? nessc_malloc((size_t)sz) : NULL;
    if (d && fread(d, 1, (size_t)sz, f) != (size_t)sz) { free(d); d = NULL; }
    fclose(f);
    *n = d ? (size_t)sz : 0;
    return d;
}
static NesscImage icns(const uint8_t *d, size_t n) {
    size_t best = 0, bl = 0;
    for (size_t p = 8; p + 8 <= n;) {
        size_t len = be32(d + p + 4);
        if (len < 8 || p + len > n) break;
        if (len > bl && len >= 16 && !memcmp(d + p + 8, "\x89PNG", 4)) { bl = len; best = p; }
        p += len;
    }
    return bl ? nessc_png_decode(d + best + 8, bl - 8) : NULL;
}
NesscImage nessc_image_load(const char *path, int max_px) {
    size_t n = 0;
    uint8_t *d = slurp(path, &n);
    NesscImage im = d && n > 8 && !memcmp(d, "icns", 4) ? icns(d, n) : d ? nessc_png_decode(d, n) : NULL;
    NesscImage sys = im ? NULL : nessc_image_decode_platform(path, max_px);
    if (d && !im && !sys) im = nessc_jpeg_decode(d, n);
    free(d);
    if (!im) return sys;
    if (max_px > 0 && (im->w > max_px || im->h > max_px)) {
        double k = (double)max_px / NESSC_MAX(im->w, im->h);
        NesscImage s = nessc_image_scaled(im, NESSC_MAX(1, (int)lround(im->w * k)), NESSC_MAX(1, (int)lround(im->h * k)));
        nessc_image_free(im);
        im = s;
    }
    return im;
}
int nessc_image_save_png(NesscImage im, const char *path) {
    FILE *f = im ? fopen(path, "wb") : NULL;
    if (!f) return 0;
    size_t stride = (size_t)im->w * 4 + 1, n = stride * (size_t)im->h;
    uint8_t *raw = nessc_malloc(n), hdr[13] = { (uint8_t)(im->w >> 24), (uint8_t)(im->w >> 16), (uint8_t)(im->w >> 8), (uint8_t)im->w, (uint8_t)(im->h >> 24), (uint8_t)(im->h >> 16), (uint8_t)(im->h >> 8), (uint8_t)im->h, 8, 6, 0, 0, 0 };
    for (int y = 0; y < im->h; y++) {
        uint8_t *r = raw + (size_t)y * stride, *src = im->px + (size_t)y * (size_t)im->w * 4;
        r[0] = 1;
        for (size_t x = 0; x < (size_t)im->w * 4; x++) {
            int a = src[x | 3], v = (x & 3) == 3 || !a ? src[x] : NESSC_MIN(255, src[x] * 255 / a);
            int left = x >= 4 ? ((x & 3) == 3 || !src[(x - 4) | 3] ? src[x - 4] : NESSC_MIN(255, src[x - 4] * 255 / src[(x - 4) | 3])) : 0;
            r[1 + x] = (uint8_t)(v - left);
        }
    }
    Bits b = { NULL, 0, 0, 0, 0 };
    put_bits(&b, 0x78, 8);
    put_bits(&b, 0x01, 8);
    deflate(&b, raw, n);
    uint32_t s1 = 1, s2 = 0;
    for (size_t i = 0; i < n; i++) { s1 = (s1 + raw[i]) % 65521; s2 = (s2 + s1) % 65521; }
    uint32_t ad = s2 << 16 | s1;
    for (int k = 24; k >= 0; k -= 8) put_bits(&b, (ad >> k) & 255, 8);
    fwrite("\x89PNG\r\n\x1a\n", 1, 8, f);
    chunk(f, "IHDR", hdr, 13);
    chunk(f, "IDAT", b.o, b.n);
    chunk(f, "IEND", NULL, 0);
    free(raw);
    free(b.o);
    return fclose(f) == 0;
}
