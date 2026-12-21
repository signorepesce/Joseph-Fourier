#include "nessc.h"
#include "nessc_app.h"
#include <stdarg.h>
#define NESSC_WEAK __attribute__((weak))
enum { NESSC_HK = NESSC_ZONE + 0x100 };
static NesscState STATE;
NESSC_WEAK NesscState *const nessc_state = &STATE;
NESSC_WEAK const NesscMenuItem NESSC_APP_MENUS[1] = { { 0 } };
NESSC_WEAK const int NESSC_APP_MENU_COUNT = 0;
NESSC_WEAK const double NESSC_APP_SIZE[2] = { 1280, 820 };
static NesscCanvas CTX, ACT;
static struct { double x, y, px, py, rx, ry; int down, released, n; } IN;
NESSC_WEAK void nessc_on_start(void) {}
NESSC_WEAK void nessc_on_draw(void) {}

NESSC_WEAK int nessc_app_headless(int argc, char **argv) { return -1; }
NESSC_WEAK void nessc_app_init(void) {
    NESSC_STATE.ui_zoom = 1;
    nessc_fonts_init(13);
    nessc_on_start();
}
static void frame(NesscCanvas c, double w, double h) {
    CTX = c;
    NESSC_STATE.w = w;
    NESSC_STATE.h = h;
    NESSC_STATE.nhot = 0;
    NESSC_STATE.pressed = 0;
    IN.n = 0;
    nessc_cut_text_keep((const int[]){ 1 });
    nessc_fill_rect(c, nessc_rect(0, 0, w, h), 0xf2f4f7, 1);
    nessc_on_draw();
}
NESSC_WEAK void nessc_app_draw(NesscCanvas c, double w, double h) { frame(c, w, h); }
NESSC_WEAK void nessc_app_mouse(int type, double x, double y, int clicks, int mods) {
    IN.x = x;
    IN.y = y;
    if (type == NESSC_MOUSE_DOWN) { IN.down = 1; IN.px = x; IN.py = y; }
    else if (type == NESSC_MOUSE_UP) {
        IN.down = 0; IN.released = 1; IN.rx = x; IN.ry = y;
        if (!ACT) ACT = nessc_canvas_new(1, 1, 1);
        frame(ACT, NESSC_STATE.w, NESSC_STATE.h);
        IN.released = 0;
    }
    nessc_redraw();
}
NESSC_WEAK void nessc_app_mouse_moved(double x, double y) { IN.x = x; IN.y = y; }
NESSC_WEAK void nessc_app_scroll(double x, double y, double dx, double dy) {}
NESSC_WEAK void nessc_app_key_command(const char *sel) {}
NESSC_WEAK void nessc_app_typed(const char *utf8) {}
NESSC_WEAK void nessc_app_composing(const char *utf8) {}
NESSC_WEAK void nessc_app_caret(double *x, double *y, double *h) { *x = *y = *h = 0; }
NESSC_WEAK int nessc_app_cursor(double x, double y) { return nessc_click_zone_at(x, y) >= 0 ? NESSC_CURSOR_HAND : NESSC_CURSOR_ARROW; }
NESSC_WEAK void nessc_app_menu(int tag) {}
NESSC_WEAK int nessc_app_menu_checked(int tag) { return 0; }
NESSC_WEAK int nessc_app_can_quit(void) { return 1; }
NESSC_WEAK void nessc_app_wakeup(void) { nessc_redraw(); }
NESSC_WEAK void nessc_app_file_dropped(const char *path) {}
NESSC_WEAK void nessc_app_files_changed(void) { nessc_redraw(); }

static int press(NesscRect r, int *n) {
    *n = IN.n++;
    int began = nessc_rect_contains(r, IN.px, IN.py);
    if (IN.down && began && nessc_rect_contains(r, IN.x, IN.y)) { NESSC_STATE.pressed = NESSC_HK; NESSC_STATE.pressed_arg = *n; NESSC_STATE.pressed_inside = 1; }
    int clicked = IN.released && began && nessc_rect_contains(r, IN.rx, IN.ry);
    if (clicked) IN.released = 0;
    return clicked;
}
int nessc_button(NesscRect r, const char *label) {
    int n, clicked = press(r, &n);
    nessc_small_button(CTX, r, label, NESSC_HK, n);
    return clicked;
}
int nessc_toggle(NesscRect r, const char *label, int *on) {
    int n, clicked = press(r, &n);
    if (clicked) *on = !*on;
    nessc_pill(CTX, r.x, r.y, label, *on, NESSC_HK, n, r.w);
    return clicked;
}
int nessc_slider(NesscRect r, double *v) {
    int n, clicked = press(r, &n);
    double old = *v, y = r.y + r.h / 2;
    if (clicked || (IN.down && nessc_rect_contains(r, IN.px, IN.py))) *v = NESSC_CLAMP(((clicked ? IN.rx : IN.x) - r.x) / r.w, 0.0, 1.0);
    nessc_fill_rect(CTX, nessc_rect(r.x, y - 2, r.w, 4), 0xc9ced6, 1);
    nessc_fill_rect(CTX, nessc_rect(r.x, y - 2, r.w * *v, 4), 0x3b74dc, 1);
    nessc_fill_color(CTX, 0xffffff, 1);
    nessc_stroke_color(CTX, 0x9aa3b0, 1);
    nessc_line_width(CTX, 1);
    nessc_add_ellipse(CTX, nessc_rect(r.x + r.w * *v - 8, y - 8, 16, 16));
    nessc_fill_stroke_path(CTX);
    nessc_click_zone(r, NESSC_HK, n, 1);
    char pct[16];
    snprintf(pct, sizeof pct, "Slider %.0f%%", *v * 100);
    nessc_access_name(r.x + r.w / 2, y, NESSC_ACCESS_BUTTON, pct);
    return *v != old;
}
static int arrow(NesscRect r, const char *glyph) {
    int n, clicked = press(r, &n);
    double gw = nessc_text_width(NESSC_FONT_UI_BOLD, glyph);
    nessc_draw_text(CTX, NESSC_FONT_UI_BOLD, glyph, r.x + (r.w - gw) / 2, r.y + r.h / 2 + 5, 0x3b74dc, nessc_is_pressed(NESSC_HK, n) ? 0.6 : 1);
    nessc_click_zone(r, NESSC_HK, n, 1);
    return clicked;
}
int nessc_arrow_left(NesscRect r) { return arrow(r, "◀"); }
int nessc_arrow_right(NesscRect r) { return arrow(r, "▶"); }
int nessc_arrow_up(NesscRect r) { return arrow(r, "▲"); }
int nessc_arrow_down(NesscRect r) { return arrow(r, "▼"); }

void nessc_text(double x, double y, int style, const char *fmt, ...) {
    static const int F[] = { NESSC_FONT_UI, NESSC_FONT_UI_BOLD, NESSC_FONT_SMALL, NESSC_FONT_TITLE };
    int font = F[style >= 0 && style <= NESSC_TITLE ? style : 0];
    char s[2048];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(s, sizeof(s), fmt, ap);
    va_end(ap);
    nessc_draw_text(CTX, font, s, x, y + nessc_font_ascent(font), 0x1d2330, 1);
}
void nessc_fill(NesscRect r, unsigned color) { nessc_fill_rect(CTX, r, color, 1); }
double nessc_width(void) { return NESSC_STATE.w; }
double nessc_height(void) { return NESSC_STATE.h; }
NesscCanvas nessc_canvas(void) { return CTX; }
