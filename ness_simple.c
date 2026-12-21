#include "nessc.h"
#include "ness_app.h"
#include <stdarg.h>
#define NESS_WEAK __attribute__((weak))
enum { NESS_HK = NESS_ZONE + 0x100 };
static NessState STATE;
NESS_WEAK NessState *const ness_state = &STATE;
NESS_WEAK const NessMenuItem NESS_APP_MENUS[1] = { { 0 } };
NESS_WEAK const int NESS_APP_MENU_COUNT = 0;
NESS_WEAK const double NESS_APP_SIZE[2] = { 1280, 820 };
static NessCanvas CTX, ACT;
static struct { double x, y, px, py, rx, ry; int down, released, n; } IN;
NESS_WEAK void ness_on_start(void) {}
NESS_WEAK void ness_on_draw(void) {}

NESS_WEAK int ness_app_headless(int argc, char **argv) { return -1; }
NESS_WEAK void ness_app_init(void) {
    NESS_STATE.ui_zoom = 1;
    ness_fonts_init(13);
    ness_on_start();
}
static void frame(NessCanvas c, double w, double h) {
    CTX = c;
    NESS_STATE.w = w;
    NESS_STATE.h = h;
    NESS_STATE.nhot = 0;
    NESS_STATE.pressed = 0;
    IN.n = 0;
    ness_cut_text_keep((const int[]){ 1 });
    ness_fill_rect(c, ness_rect(0, 0, w, h), 0xf2f4f7, 1);
    ness_on_draw();
}
NESS_WEAK void ness_app_draw(NessCanvas c, double w, double h) { frame(c, w, h); }
NESS_WEAK void ness_app_mouse(int type, double x, double y, int clicks, int mods) {
    IN.x = x;
    IN.y = y;
    if (type == NESS_MOUSE_DOWN) { IN.down = 1; IN.px = x; IN.py = y; }
    else if (type == NESS_MOUSE_UP) {
        IN.down = 0; IN.released = 1; IN.rx = x; IN.ry = y;
        if (!ACT) ACT = ness_canvas_new(1, 1, 1);
        frame(ACT, NESS_STATE.w, NESS_STATE.h);
        IN.released = 0;
    }
    ness_redraw();
}
NESS_WEAK void ness_app_mouse_moved(double x, double y) { IN.x = x; IN.y = y; }
NESS_WEAK void ness_app_scroll(double x, double y, double dx, double dy) {}
NESS_WEAK void ness_app_key_command(const char *sel) {}
NESS_WEAK void ness_app_typed(const char *utf8) {}
NESS_WEAK void ness_app_composing(const char *utf8) {}
NESS_WEAK void ness_app_caret(double *x, double *y, double *h) { *x = *y = *h = 0; }
NESS_WEAK int ness_app_cursor(double x, double y) { return ness_click_zone_at(x, y) >= 0 ? NESS_CURSOR_HAND : NESS_CURSOR_ARROW; }
NESS_WEAK void ness_app_menu(int tag) {}
NESS_WEAK int ness_app_menu_checked(int tag) { return 0; }
NESS_WEAK int ness_app_can_quit(void) { return 1; }
NESS_WEAK void ness_app_wakeup(void) { ness_redraw(); }
NESS_WEAK void ness_app_file_dropped(const char *path) {}
NESS_WEAK void ness_app_files_changed(void) { ness_redraw(); }

static int press(NessRect r, int *n) {
    *n = IN.n++;
    int began = ness_rect_contains(r, IN.px, IN.py);
    if (IN.down && began && ness_rect_contains(r, IN.x, IN.y)) { NESS_STATE.pressed = NESS_HK; NESS_STATE.pressed_arg = *n; NESS_STATE.pressed_inside = 1; }
    int clicked = IN.released && began && ness_rect_contains(r, IN.rx, IN.ry);
    if (clicked) IN.released = 0;
    return clicked;
}
int ness_button(NessRect r, const char *label) {
    int n, clicked = press(r, &n);
    ness_small_button(CTX, r, label, NESS_HK, n);
    return clicked;
}
int ness_toggle(NessRect r, const char *label, int *on) {
    int n, clicked = press(r, &n);
    if (clicked) *on = !*on;
    ness_pill(CTX, r.x, r.y, label, *on, NESS_HK, n, r.w);
    return clicked;
}
int ness_slider(NessRect r, double *v) {
    int n, clicked = press(r, &n);
    double old = *v, y = r.y + r.h / 2;
    if (clicked || (IN.down && ness_rect_contains(r, IN.px, IN.py))) *v = NESS_CLAMP(((clicked ? IN.rx : IN.x) - r.x) / r.w, 0.0, 1.0);
    ness_fill_rect(CTX, ness_rect(r.x, y - 2, r.w, 4), 0xc9ced6, 1);
    ness_fill_rect(CTX, ness_rect(r.x, y - 2, r.w * *v, 4), 0x3b74dc, 1);
    ness_fill_color(CTX, 0xffffff, 1);
    ness_stroke_color(CTX, 0x9aa3b0, 1);
    ness_line_width(CTX, 1);
    ness_add_ellipse(CTX, ness_rect(r.x + r.w * *v - 8, y - 8, 16, 16));
    ness_fill_stroke_path(CTX);
    ness_click_zone(r, NESS_HK, n, 1);
    char pct[16];
    snprintf(pct, sizeof pct, "Slider %.0f%%", *v * 100);
    ness_access_name(r.x + r.w / 2, y, NESS_ACCESS_BUTTON, pct);
    return *v != old;
}
static int arrow(NessRect r, const char *glyph) {
    int n, clicked = press(r, &n);
    double gw = ness_text_width(NESS_FONT_UI_BOLD, glyph);
    ness_draw_text(CTX, NESS_FONT_UI_BOLD, glyph, r.x + (r.w - gw) / 2, r.y + r.h / 2 + 5, 0x3b74dc, ness_is_pressed(NESS_HK, n) ? 0.6 : 1);
    ness_click_zone(r, NESS_HK, n, 1);
    return clicked;
}
int ness_arrow_left(NessRect r) { return arrow(r, "◀"); }
int ness_arrow_right(NessRect r) { return arrow(r, "▶"); }
int ness_arrow_up(NessRect r) { return arrow(r, "▲"); }
int ness_arrow_down(NessRect r) { return arrow(r, "▼"); }

void ness_text(double x, double y, int style, const char *fmt, ...) {
    static const int F[] = { NESS_FONT_UI, NESS_FONT_UI_BOLD, NESS_FONT_SMALL, NESS_FONT_TITLE };
    int font = F[style >= 0 && style <= NESS_TITLE ? style : 0];
    char s[2048];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(s, sizeof(s), fmt, ap);
    va_end(ap);
    ness_draw_text(CTX, font, s, x, y + ness_font_ascent(font), 0x1d2330, 1);
}
void ness_fill(NessRect r, unsigned color) { ness_fill_rect(CTX, r, color, 1); }
double ness_width(void) { return NESS_STATE.w; }
double ness_height(void) { return NESS_STATE.h; }
NessCanvas ness_canvas(void) { return CTX; }
