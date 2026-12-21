#include "fourier.h"
#include "fo_app.h"
#include <stdarg.h>
#define FO_WEAK __attribute__((weak))
enum { FO_HK = FO_ZONE + 0x100 };
static FoState STATE;
FO_WEAK FoState *const fo_state = &STATE;
FO_WEAK const FoMenuItem FO_APP_MENUS[1] = { { 0 } };
FO_WEAK const int FO_APP_MENU_COUNT = 0;
FO_WEAK const double FO_APP_SIZE[2] = { 1280, 820 };
static FoCanvas CTX, ACT;
static struct { double x, y, px, py, rx, ry; int down, released, n; } IN;
FO_WEAK void fo_on_start(void) {}
FO_WEAK void fo_on_draw(void) {}

FO_WEAK int fo_app_headless(int argc, char **argv) { return -1; }
FO_WEAK void fo_app_init(void) {
    FO_STATE.ui_zoom = 1;
    fo_fonts_init(13);
    fo_on_start();
}
static void frame(FoCanvas c, double w, double h) {
    CTX = c;
    FO_STATE.w = w;
    FO_STATE.h = h;
    FO_STATE.nhot = 0;
    FO_STATE.pressed = 0;
    IN.n = 0;
    fo_cut_text_keep((const int[]){ 1 });
    fo_fill_rect(c, fo_rect(0, 0, w, h), 0xf2f4f7, 1);
    fo_on_draw();
}
FO_WEAK void fo_app_draw(FoCanvas c, double w, double h) { frame(c, w, h); }
FO_WEAK void fo_app_mouse(int type, double x, double y, int clicks, int mods) {
    IN.x = x;
    IN.y = y;
    if (type == FO_MOUSE_DOWN) { IN.down = 1; IN.px = x; IN.py = y; }
    else if (type == FO_MOUSE_UP) {
        IN.down = 0; IN.released = 1; IN.rx = x; IN.ry = y;
        if (!ACT) ACT = fo_canvas_new(1, 1, 1);
        frame(ACT, FO_STATE.w, FO_STATE.h);
        IN.released = 0;
    }
    fo_redraw();
}
FO_WEAK void fo_app_mouse_moved(double x, double y) { IN.x = x; IN.y = y; }
FO_WEAK void fo_app_scroll(double x, double y, double dx, double dy) {}
FO_WEAK void fo_app_key_command(const char *sel) {}
FO_WEAK void fo_app_typed(const char *utf8) {}
FO_WEAK void fo_app_composing(const char *utf8) {}
FO_WEAK void fo_app_caret(double *x, double *y, double *h) { *x = *y = *h = 0; }
FO_WEAK int fo_app_cursor(double x, double y) { return fo_click_zone_at(x, y) >= 0 ? FO_CURSOR_HAND : FO_CURSOR_ARROW; }
FO_WEAK void fo_app_menu(int tag) {}
FO_WEAK int fo_app_menu_checked(int tag) { return 0; }
FO_WEAK int fo_app_can_quit(void) { return 1; }
FO_WEAK void fo_app_wakeup(void) { fo_redraw(); }
FO_WEAK void fo_app_file_dropped(const char *path) {}
FO_WEAK void fo_app_files_changed(void) { fo_redraw(); }

static int press(FoRect r, int *n) {
    *n = IN.n++;
    int began = fo_rect_contains(r, IN.px, IN.py);
    if (IN.down && began && fo_rect_contains(r, IN.x, IN.y)) { FO_STATE.pressed = FO_HK; FO_STATE.pressed_arg = *n; FO_STATE.pressed_inside = 1; }
    int clicked = IN.released && began && fo_rect_contains(r, IN.rx, IN.ry);
    if (clicked) IN.released = 0;
    return clicked;
}
int fo_button(FoRect r, const char *label) {
    int n, clicked = press(r, &n);
    fo_small_button(CTX, r, label, FO_HK, n);
    return clicked;
}
int fo_toggle(FoRect r, const char *label, int *on) {
    int n, clicked = press(r, &n);
    if (clicked) *on = !*on;
    fo_pill(CTX, r.x, r.y, label, *on, FO_HK, n, r.w);
    return clicked;
}
int fo_slider(FoRect r, double *v) {
    int n, clicked = press(r, &n);
    double old = *v, y = r.y + r.h / 2;
    if (clicked || (IN.down && fo_rect_contains(r, IN.px, IN.py))) *v = FO_CLAMP(((clicked ? IN.rx : IN.x) - r.x) / r.w, 0.0, 1.0);
    fo_fill_rect(CTX, fo_rect(r.x, y - 2, r.w, 4), 0xc9ced6, 1);
    fo_fill_rect(CTX, fo_rect(r.x, y - 2, r.w * *v, 4), 0x3b74dc, 1);
    fo_fill_color(CTX, 0xffffff, 1);
    fo_stroke_color(CTX, 0x9aa3b0, 1);
    fo_line_width(CTX, 1);
    fo_add_ellipse(CTX, fo_rect(r.x + r.w * *v - 8, y - 8, 16, 16));
    fo_fill_stroke_path(CTX);
    fo_click_zone(r, FO_HK, n, 1);
    char pct[16];
    snprintf(pct, sizeof pct, "Slider %.0f%%", *v * 100);
    fo_access_name(r.x + r.w / 2, y, FO_ACCESS_BUTTON, pct);
    return *v != old;
}
static int arrow(FoRect r, const char *glyph) {
    int n, clicked = press(r, &n);
    double gw = fo_text_width(FO_FONT_UI_BOLD, glyph);
    fo_draw_text(CTX, FO_FONT_UI_BOLD, glyph, r.x + (r.w - gw) / 2, r.y + r.h / 2 + 5, 0x3b74dc, fo_is_pressed(FO_HK, n) ? 0.6 : 1);
    fo_click_zone(r, FO_HK, n, 1);
    return clicked;
}
int fo_arrow_left(FoRect r) { return arrow(r, "◀"); }
int fo_arrow_right(FoRect r) { return arrow(r, "▶"); }
int fo_arrow_up(FoRect r) { return arrow(r, "▲"); }
int fo_arrow_down(FoRect r) { return arrow(r, "▼"); }

void fo_text(double x, double y, int style, const char *fmt, ...) {
    static const int F[] = { FO_FONT_UI, FO_FONT_UI_BOLD, FO_FONT_SMALL, FO_FONT_TITLE };
    int font = F[style >= 0 && style <= FO_TITLE ? style : 0];
    char s[2048];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(s, sizeof(s), fmt, ap);
    va_end(ap);
    fo_draw_text(CTX, font, s, x, y + fo_font_ascent(font), 0x1d2330, 1);
}
void fo_fill(FoRect r, unsigned color) { fo_fill_rect(CTX, r, color, 1); }
double fo_width(void) { return FO_STATE.w; }
double fo_height(void) { return FO_STATE.h; }
FoCanvas fo_canvas(void) { return CTX; }
