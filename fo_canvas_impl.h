#pragma once
#include "fo_core.h"
typedef struct { double sx, sy, tx, ty; } FoXform;
typedef struct { int x0, y0, x1, y1; uint8_t *a; } FoMask;
typedef struct {
    FoXform m;
    int cx0, cy0, cx1, cy1, mask_own;
    FoMask *mask;
    uint32_t fill, stroke, sh_col;
    double fill_a, stroke_a, alpha, lw, dash[8], dash_phase, sh_dx, sh_dy, sh_blur, sh_a;
    int cap_round, join_round, ndash;
} FoGState;
typedef struct { float *p; int n, cap, *ring, nr, capr; unsigned char *closed; } FoPoly;
struct FoCanvasData {
    uint8_t *px;
    int pw, ph, sp, overflow, has_cur;
    size_t stride;
    double scale, curx, cury;
    FoGState st[64];
    FoPoly path, tmp, aux;
    float *acc, *acc2;
    size_t capacc, capacc2;
};
struct FoImageData { int w, h; uint8_t *px; FoImage scaled; };
FoImage fo_image_new(int w, int h);
FoImage fo_image_scaled(FoImage im, int w, int h);
FoImage fo_png_decode(const uint8_t *d, size_t n);
FoImage fo_jpeg_decode(const uint8_t *d, size_t n);
FoImage fo_image_decode_platform(const char *path, int max_px);
void fo_poly_point(FoPoly *p, double x, double y);
void fo_poly_ring(FoPoly *p, int closed);
void fo_coverage(const FoPoly *p, int x0, int y0, int w, int h, uint8_t *out);
void fo_canvas_coverage_blit(FoCanvas c, const uint8_t *cov, int w, int h, int x, int y, uint32_t hex, double a);
