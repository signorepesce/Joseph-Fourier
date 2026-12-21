#pragma once
#include <stdint.h>
#include <stddef.h>
typedef struct { double x, y, w, h; } NessRect;
static inline NessRect ness_rect(double x, double y, double w, double h) { NessRect r = { x, y, w, h }; return r; }
static inline int ness_rect_contains(NessRect r, double x, double y) { return x >= r.x && x < r.x + r.w && y >= r.y && y < r.y + r.h; }
static inline NessRect ness_rect_inset(NessRect r, double dx, double dy) { return ness_rect(r.x + dx, r.y + dy, r.w - 2 * dx, r.h - 2 * dy); }
typedef struct NessCanvasData *NessCanvas;
typedef struct NessImageData *NessImage;
NessCanvas ness_canvas_new(double w, double h, double scale);
void ness_canvas_free(NessCanvas c);
NessCanvas ness_canvas_resize(NessCanvas c, double w, double h, double scale);
uint8_t *ness_canvas_pixels(NessCanvas c, size_t *stride, int *pw, int *ph);
NessImage ness_canvas_image(NessCanvas c);
void ness_save(NessCanvas c);
void ness_restore(NessCanvas c);
void ness_clip(NessCanvas c, NessRect r);
void ness_clip_path(NessCanvas c);
NessRect ness_clip_bounds(NessCanvas c);
void ness_translate(NessCanvas c, double dx, double dy);
void ness_scale(NessCanvas c, double sx, double sy);
void ness_alpha(NessCanvas c, double a);
void ness_fill_color(NessCanvas c, uint32_t hex, double a);
void ness_stroke_color(NessCanvas c, uint32_t hex, double a);
void ness_line_width(NessCanvas c, double w);
void ness_round_caps(NessCanvas c);
void ness_round_joins(NessCanvas c);
void ness_line_dash(NessCanvas c, double phase, const double *len, int n);
void ness_shadow(NessCanvas c, double dx, double dy, double blur, uint32_t hex, double a);
void ness_move_to(NessCanvas c, double x, double y);
void ness_line_to(NessCanvas c, double x, double y);
void ness_curve_to(NessCanvas c, double x1, double y1, double x2, double y2, double x, double y);
void ness_arc(NessCanvas c, double cx, double cy, double r, double a0, double a1, int clockwise);
void ness_arc_to(NessCanvas c, double x1, double y1, double x2, double y2, double r);
void ness_close_path(NessCanvas c);
void ness_add_rect(NessCanvas c, NessRect r);
void ness_add_ellipse(NessCanvas c, NessRect r);
void ness_add_rounded_rect(NessCanvas c, NessRect r, double rad);
void ness_fill_path(NessCanvas c);
void ness_stroke_path(NessCanvas c);
void ness_fill_stroke_path(NessCanvas c);
void ness_fill_ellipse(NessCanvas c, NessRect r);
void ness_stroke_ellipse(NessCanvas c, NessRect r);
void ness_stroke_rect(NessCanvas c, NessRect r);
void ness_gradient_rect(NessCanvas c, NessRect r, int n, const uint32_t *cols, const double *locs);
void ness_gradient_fill(NessCanvas c, NessRect r, int n, const uint32_t *cols, const double *locs);
#define NESS_GRADIENT2(a, b) 2, (const uint32_t[]){ (a), (b) }, NULL
#define NESS_GRADIENT4(a, b, c_, d, m) 4, (const uint32_t[]){ (a), (b), (c_), (d) }, (const double[]){ 0, (m), (m), 1 }
NessImage ness_image_load(const char *path, int max_px);
int ness_image_width(NessImage im);
int ness_image_height(NessImage im);
NessImage ness_image_crop(NessImage im, NessRect px);
int ness_image_save_png(NessImage im, const char *path);
void ness_image_free(NessImage im);
void ness_draw_image(NessCanvas c, NessImage im, NessRect r);
