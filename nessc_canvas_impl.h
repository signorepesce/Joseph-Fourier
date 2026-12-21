#pragma once
#include "nessc_core.h"
typedef struct { double sx, sy, tx, ty; } NesscXform;
typedef struct { int x0, y0, x1, y1; uint8_t *a; } NesscMask;
typedef struct {
    NesscXform m;
    int cx0, cy0, cx1, cy1, mask_own;
    NesscMask *mask;
    uint32_t fill, stroke, sh_col;
    double fill_a, stroke_a, alpha, lw, dash[8], dash_phase, sh_dx, sh_dy, sh_blur, sh_a;
    int cap_round, join_round, ndash;
} NesscGState;
typedef struct { float *p; int n, cap, *ring, nr, capr; unsigned char *closed; } NesscPoly;
struct NesscCanvasData {
    uint8_t *px;
    int pw, ph, sp, overflow, has_cur;
    size_t stride;
    double scale, curx, cury;
    NesscGState st[64];
    NesscPoly path, tmp, aux;
    float *acc, *acc2;
    size_t capacc, capacc2;
};
struct NesscImageData { int w, h; uint8_t *px; NesscImage scaled; };
NesscImage nessc_image_new(int w, int h);
NesscImage nessc_image_scaled(NesscImage im, int w, int h);
NesscImage nessc_png_decode(const uint8_t *d, size_t n);
NesscImage nessc_jpeg_decode(const uint8_t *d, size_t n);
NesscImage nessc_image_decode_platform(const char *path, int max_px);
void nessc_poly_point(NesscPoly *p, double x, double y);
void nessc_poly_ring(NesscPoly *p, int closed);
void nessc_coverage(const NesscPoly *p, int x0, int y0, int w, int h, uint8_t *out);
void nessc_canvas_coverage_blit(NesscCanvas c, const uint8_t *cov, int w, int h, int x, int y, uint32_t hex, double a);
