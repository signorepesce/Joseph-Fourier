#pragma once
#include <stdint.h>
#include <stddef.h>
typedef struct { double x, y, w, h; } NesscRect;
static inline NesscRect nessc_rect(double x, double y, double w, double h) { NesscRect r = { x, y, w, h }; return r; }
static inline int nessc_rect_contains(NesscRect r, double x, double y) { return x >= r.x && x < r.x + r.w && y >= r.y && y < r.y + r.h; }
static inline NesscRect nessc_rect_inset(NesscRect r, double dx, double dy) { return nessc_rect(r.x + dx, r.y + dy, r.w - 2 * dx, r.h - 2 * dy); }
typedef struct NesscCanvasData *NesscCanvas;
typedef struct NesscImageData *NesscImage;
NesscCanvas nessc_canvas_new(double w, double h, double scale);
void nessc_canvas_free(NesscCanvas c);
NesscCanvas nessc_canvas_resize(NesscCanvas c, double w, double h, double scale);
uint8_t *nessc_canvas_pixels(NesscCanvas c, size_t *stride, int *pw, int *ph);
NesscImage nessc_canvas_image(NesscCanvas c);
void nessc_save(NesscCanvas c);
void nessc_restore(NesscCanvas c);
void nessc_clip(NesscCanvas c, NesscRect r);
void nessc_clip_path(NesscCanvas c);
NesscRect nessc_clip_bounds(NesscCanvas c);
void nessc_translate(NesscCanvas c, double dx, double dy);
void nessc_scale(NesscCanvas c, double sx, double sy);
void nessc_alpha(NesscCanvas c, double a);
void nessc_fill_color(NesscCanvas c, uint32_t hex, double a);
void nessc_stroke_color(NesscCanvas c, uint32_t hex, double a);
void nessc_line_width(NesscCanvas c, double w);
void nessc_round_caps(NesscCanvas c);
void nessc_round_joins(NesscCanvas c);
void nessc_line_dash(NesscCanvas c, double phase, const double *len, int n);
void nessc_shadow(NesscCanvas c, double dx, double dy, double blur, uint32_t hex, double a);
void nessc_move_to(NesscCanvas c, double x, double y);
void nessc_line_to(NesscCanvas c, double x, double y);
void nessc_curve_to(NesscCanvas c, double x1, double y1, double x2, double y2, double x, double y);
void nessc_arc(NesscCanvas c, double cx, double cy, double r, double a0, double a1, int clockwise);
void nessc_arc_to(NesscCanvas c, double x1, double y1, double x2, double y2, double r);
void nessc_close_path(NesscCanvas c);
void nessc_add_rect(NesscCanvas c, NesscRect r);
void nessc_add_ellipse(NesscCanvas c, NesscRect r);
void nessc_add_rounded_rect(NesscCanvas c, NesscRect r, double rad);
void nessc_fill_path(NesscCanvas c);
void nessc_stroke_path(NesscCanvas c);
void nessc_fill_stroke_path(NesscCanvas c);
void nessc_fill_ellipse(NesscCanvas c, NesscRect r);
void nessc_stroke_ellipse(NesscCanvas c, NesscRect r);
void nessc_stroke_rect(NesscCanvas c, NesscRect r);
void nessc_gradient_rect(NesscCanvas c, NesscRect r, int n, const uint32_t *cols, const double *locs);
void nessc_gradient_fill(NesscCanvas c, NesscRect r, int n, const uint32_t *cols, const double *locs);
#define NESSC_GRADIENT2(a, b) 2, (const uint32_t[]){ (a), (b) }, NULL
#define NESSC_GRADIENT4(a, b, c_, d, m) 4, (const uint32_t[]){ (a), (b), (c_), (d) }, (const double[]){ 0, (m), (m), 1 }
NesscImage nessc_image_load(const char *path, int max_px);
int nessc_image_width(NesscImage im);
int nessc_image_height(NesscImage im);
NesscImage nessc_image_crop(NesscImage im, NesscRect px);
int nessc_image_save_png(NesscImage im, const char *path);
void nessc_image_free(NesscImage im);
void nessc_draw_image(NesscCanvas c, NesscImage im, NesscRect r);
