#pragma once
#include <stdint.h>
#include <stddef.h>
typedef struct { double x, y, w, h; } FoRect;
static inline FoRect fo_rect(double x, double y, double w, double h) { FoRect r = { x, y, w, h }; return r; }
static inline int fo_rect_contains(FoRect r, double x, double y) { return x >= r.x && x < r.x + r.w && y >= r.y && y < r.y + r.h; }
static inline FoRect fo_rect_inset(FoRect r, double dx, double dy) { return fo_rect(r.x + dx, r.y + dy, r.w - 2 * dx, r.h - 2 * dy); }
typedef struct FoCanvasData *FoCanvas;
typedef struct FoImageData *FoImage;
FoCanvas fo_canvas_new(double w, double h, double scale);
void fo_canvas_free(FoCanvas c);
FoCanvas fo_canvas_resize(FoCanvas c, double w, double h, double scale);
uint8_t *fo_canvas_pixels(FoCanvas c, size_t *stride, int *pw, int *ph);
FoImage fo_canvas_image(FoCanvas c);
void fo_save(FoCanvas c);
void fo_restore(FoCanvas c);
void fo_clip(FoCanvas c, FoRect r);
void fo_clip_path(FoCanvas c);
FoRect fo_clip_bounds(FoCanvas c);
void fo_translate(FoCanvas c, double dx, double dy);
void fo_scale(FoCanvas c, double sx, double sy);
void fo_alpha(FoCanvas c, double a);
void fo_fill_color(FoCanvas c, uint32_t hex, double a);
void fo_stroke_color(FoCanvas c, uint32_t hex, double a);
void fo_line_width(FoCanvas c, double w);
void fo_round_caps(FoCanvas c);
void fo_round_joins(FoCanvas c);
void fo_line_dash(FoCanvas c, double phase, const double *len, int n);
void fo_shadow(FoCanvas c, double dx, double dy, double blur, uint32_t hex, double a);
void fo_move_to(FoCanvas c, double x, double y);
void fo_line_to(FoCanvas c, double x, double y);
void fo_curve_to(FoCanvas c, double x1, double y1, double x2, double y2, double x, double y);
void fo_arc(FoCanvas c, double cx, double cy, double r, double a0, double a1, int clockwise);
void fo_arc_to(FoCanvas c, double x1, double y1, double x2, double y2, double r);
void fo_close_path(FoCanvas c);
void fo_add_rect(FoCanvas c, FoRect r);
void fo_add_ellipse(FoCanvas c, FoRect r);
void fo_add_rounded_rect(FoCanvas c, FoRect r, double rad);
void fo_fill_path(FoCanvas c);
void fo_stroke_path(FoCanvas c);
void fo_fill_stroke_path(FoCanvas c);
void fo_fill_ellipse(FoCanvas c, FoRect r);
void fo_stroke_ellipse(FoCanvas c, FoRect r);
void fo_stroke_rect(FoCanvas c, FoRect r);
void fo_gradient_rect(FoCanvas c, FoRect r, int n, const uint32_t *cols, const double *locs);
void fo_gradient_fill(FoCanvas c, FoRect r, int n, const uint32_t *cols, const double *locs);
#define FO_GRADIENT2(a, b) 2, (const uint32_t[]){ (a), (b) }, NULL
#define FO_GRADIENT4(a, b, c_, d, m) 4, (const uint32_t[]){ (a), (b), (c_), (d) }, (const double[]){ 0, (m), (m), 1 }
FoImage fo_image_load(const char *path, int max_px);
int fo_image_width(FoImage im);
int fo_image_height(FoImage im);
FoImage fo_image_crop(FoImage im, FoRect px);
int fo_image_save_png(FoImage im, const char *path);
void fo_image_free(FoImage im);
void fo_draw_image(FoCanvas c, FoImage im, FoRect r);
