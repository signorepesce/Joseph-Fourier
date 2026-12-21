#pragma once
#include "ness_core.h"
typedef struct { double sx, sy, tx, ty; } NessXform;
typedef struct { int x0, y0, x1, y1; uint8_t *a; } NessMask;
typedef struct {
    NessXform m;
    int cx0, cy0, cx1, cy1, mask_own;
    NessMask *mask;
    uint32_t fill, stroke, sh_col;
    double fill_a, stroke_a, alpha, lw, dash[8], dash_phase, sh_dx, sh_dy, sh_blur, sh_a;
    int cap_round, join_round, ndash;
} NessGState;
typedef struct { float *p; int n, cap, *ring, nr, capr; unsigned char *closed; } NessPoly;
struct NessCanvasData {
    uint8_t *px;
    int pw, ph, sp, overflow, has_cur;
    size_t stride;
    double scale, curx, cury;
    NessGState st[64];
    NessPoly path, tmp, aux;
    float *acc, *acc2;
    size_t capacc, capacc2;
};
struct NessImageData { int w, h; uint8_t *px; NessImage scaled; };
NessImage ness_image_new(int w, int h);
NessImage ness_image_scaled(NessImage im, int w, int h);
NessImage ness_png_decode(const uint8_t *d, size_t n);
NessImage ness_jpeg_decode(const uint8_t *d, size_t n);
NessImage ness_image_decode_platform(const char *path, int max_px);
void ness_poly_point(NessPoly *p, double x, double y);
void ness_poly_ring(NessPoly *p, int closed);
void ness_coverage(const NessPoly *p, int x0, int y0, int w, int h, uint8_t *out);
void ness_canvas_coverage_blit(NessCanvas c, const uint8_t *cov, int w, int h, int x, int y, uint32_t hex, double a);
