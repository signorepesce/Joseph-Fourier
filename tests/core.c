#include "nessc.h"
#include "ness_app.h"
#include "ness_canvas_impl.h"
#include <unistd.h>
static int checks, failures, clicks, alerts, script;
static double level = 0.25;
static char out[1024];
#define CHECK(x) do { checks++; if (!(x)) { failures++; printf("%s:%d: %s\n", __FILE__, __LINE__, #x); } } while (0)
static const char *path(const char *name) { static char p[1100]; snprintf(p, sizeof p, "%s/%s", out, name); return p; }
static int has(const char *label, int kind) {
    const NessAccessItem *it;
    int n = ness_access_items(&it), k = 0;
    for (int i = 0; i < n; i++) k += it[i].kind == kind && !strcmp(it[i].label, label);
    return k;
}
static int press(NessPopupView *v, const char *label) {
    const NessAccessItem *it;
    int n = v->access(&it);
    for (int i = 0; i < n; i++)
        if (it[i].kind == NESS_ACCESS_BUTTON && !strcmp(it[i].label, label)) {
            double x = it[i].r.x + it[i].r.w / 2, y = it[i].r.y + it[i].r.h / 2;
            return v->event(v, NESS_POPUP_DOWN, x, y, NULL) || v->event(v, NESS_POPUP_UP, x, y, NULL);
        }
    printf("no button %s\n", label);
    return -1;
}
static void paint(NessPopupView *v) { int w, h; size_t s; v->frame(v, 1, &w, &h, &s); }
static int popup(void *w, double x, double y, NessPopupView *v) {
    paint(v);
    if (script == 1) CHECK(press(v, "Second") == 1);
    if (script == 2) { CHECK(press(v, "Tick") == 0); paint(v); CHECK(v->event(v, NESS_POPUP_COMMAND, 0, 0, "cancelOperation:") == 1); }
    if (script == 3) { CHECK(has("Count", NESS_ACCESS_BUTTON) == 0); CHECK(press(v, "Cancel") == 1); }
    if (script == 4) { v->event(v, NESS_POPUP_TEXT, 0, 0, "é"); v->event(v, NESS_POPUP_TEXT, 0, 0, "x"); v->event(v, NESS_POPUP_COMMAND, 0, 0, "deleteBackward:"); CHECK(v->event(v, NESS_POPUP_COMMAND, 0, 0, "insertNewline:") == 1); }
    if (script == 5) { CHECK(press(v, "folder/") == 0); paint(v); CHECK(press(v, "folder/") == 0); paint(v); CHECK(press(v, "Up One Folder") == 0); paint(v); CHECK(press(v, "folder/") == 0); CHECK(press(v, "folder/") == 0); paint(v); CHECK(press(v, "film.mp4") == 0); CHECK(press(v, "Open") == 1); }
    return 1;
}
static void nop(void *w) {}
void ness_on_draw(void) {
    static int on;
    ness_text(10, 10, NESS_TITLE, "Title %d", clicks);
    clicks += ness_button(ness_rect(10, 40, 80, 24), "Count");
    if (ness_button(ness_rect(100, 40, 80, 24), "Ask")) { script = 3; alerts += ness_dialog_run("Really?", NULL, "Yes", "Cancel", NULL, NULL, 0) == 1; }
    ness_toggle(ness_rect(200, 40, 80, 20), "Loud", &on);
    ness_slider(ness_rect(10, 80, 100, 20), &level);
    ness_icon(ness_canvas(), NESS_ICON_PLAY, 150, 90, 16, 0, 1);
    ness_click_zone(ness_rect(140, 80, 20, 20), 1, 0, 1);
}
static void click(double x, double y) { ness_app_mouse(NESS_MOUSE_DOWN, x, y, 1, 0); ness_app_mouse(NESS_MOUSE_UP, x, y, 1, 0); }
static void test_pictures(void) {
    NessCanvas c = ness_canvas_new(64, 48, 2);
    ness_gradient_rect(c, ness_rect(0, 0, 64, 48), NESS_GRADIENT2(0xff8800, 0x0044ff));
    ness_fill_color(c, 0xffffff, 0.5);
    ness_fill_ellipse(c, ness_rect(8.3, 6.7, 30, 30));
    NessImage a = ness_canvas_image(c);
    CHECK(ness_image_save_png(a, path("a.png")));
    NessImage b = ness_image_load(path("a.png"), 0);
    CHECK(b && b->w == 128 && b->h == 96 && !memcmp(a->px, b->px, 128 * 96 * 4));
    static const struct { const char *name; int w, h; } J[] = { { "tests/progressive.jpg", 640, 361 }, { "tests/rotated.jpg", 64, 96 }, { "tests/grey.jpg", 101, 77 } };
    for (int i = 0; i < 3; i++) {
        FILE *f = fopen(J[i].name, "rb");
        uint8_t d[70000];
        size_t n = f ? fread(d, 1, sizeof d, f) : 0;
        if (f) fclose(f);
        NessImage im = ness_jpeg_decode(d, n), half = ness_jpeg_decode(d, n / 2), sys = ness_image_decode_platform(J[i].name, 0);
        CHECK(im && im->w == J[i].w && im->h == J[i].h && half && !ness_jpeg_decode(d, 20));
        double e = 0;
        for (int k = 0; im && sys && k < im->w * im->h * 4; k++) { double q = im->px[k] - sys->px[k]; e += q * q; }
        CHECK(!im || !sys || (im->w == sys->w && e / (im->w * im->h * 3) < 20));
        ness_image_free(im); ness_image_free(half); ness_image_free(sys);
    }
    ness_image_free(a); ness_image_free(b);
    ness_canvas_free(c);
}
static void test_clip(void) {
    NessCanvas c = ness_canvas_new(300, 120, 2), d = ness_canvas_new(300, 120, 2);
    ness_app_draw(c, 300, 120);
    ness_app_draw(d, 300, 120);
    d = ness_canvas_resize(d, 300, 120, 2);
    ness_clip(d, ness_rect(33, 21, 140, 60));
    ness_app_draw(d, 300, 120);
    CHECK(!memcmp(c->px, d->px, c->stride * (size_t)c->ph));
    ness_canvas_free(c);
    ness_canvas_free(d);
}
static void test_clicks(void) {
    NessCanvas c = ness_canvas_new(300, 120, 1);
    ness_app_draw(c, 300, 120);
    click(20, 50);
    ness_app_draw(c, 300, 120);
    ness_app_draw(c, 300, 120);
    CHECK(clicks == 1);
    click(290, 110);
    CHECK(clicks == 1);
    click(110, 50);
    CHECK(alerts == 1);
    ness_app_mouse(NESS_MOUSE_DOWN, 40, 90, 1, 0);
    ness_app_mouse(NESS_MOUSE_DRAG, 60, 95, 1, 0);
    ness_app_draw(c, 300, 120);
    ness_app_mouse(NESS_MOUSE_UP, 400, 95, 1, 0);
    CHECK(fabs(level - 0.5) < 1e-9);
    click(210, 50);
    ness_app_draw(c, 300, 120);
    CHECK(has("Title 1", NESS_ACCESS_TEXT) == 1 && has("Count", NESS_ACCESS_BUTTON) == 1 && has("Loud on", NESS_ACCESS_BUTTON) == 1);
    CHECK(has("Slider 50%", NESS_ACCESS_BUTTON) == 1 && has("Play", NESS_ACCESS_BUTTON) == 1);
    ness_canvas_free(c);
}
static void test_popups(void) {
    const char *const items[] = { "First", "-", ">More", "Second", "!Off", "<", "~Tick" };
    unsigned char ticked[7] = { 0 };
    script = 1;
    CHECK(ness_menu_run(items, 7, 0, 0, ticked) == 3);
    script = 2;
    CHECK(ness_menu_run(items, 7, 0, 0, ticked) == -1 && ticked[6] == 1);
    char name[32] = "caf";
    script = 4;
    CHECK(ness_dialog_run("Name", NULL, "OK", "Cancel", NULL, name, sizeof name) == 0 && !strcmp(name, "café"));
    mkdir(path("folder"), 0755);
    FILE *f = fopen(path("folder/film.mp4"), "w");
    if (f) fclose(f);
    setenv("HOME", out, 1);
    script = 5;
    char *p = ness_path_dialog("Open", NULL);
    CHECK(p && !strcmp(p, path("folder/film.mp4")));
    free(p);
}
static void test_text(void) {
    CHECK(ness_text_width(NESS_FONT_UI, "Αβγ") > 10 && ness_text_width(NESS_FONT_UI, "") == 0);
    CHECK(ness_text_width(NESS_FONT_MONO, "iiii") == ness_text_width(NESS_FONT_MONO, "WWWW"));
    CHECK(ness_wrap(NESS_FONT_UI, "one two three four", 18, 60) > 1);
    CHECK(ness_lang_count() >= 14 && ness_lang_from_name("a.c") == ness_lang_by_id("c") && ness_lang_from_name("a.go") == ness_lang_by_id("go"));
}
int main(int argc, char **argv) {
    static NessPlatform host;
    host.redraw = nop;
    host.popup = popup;
    snprintf(out, sizeof out, "%s", argc > 1 ? argv[1] : "/tmp");
    ness_app_init();
    ness_platform_bind(&host, NULL);
    test_text();
    test_pictures();
    test_clip();
    test_clicks();
    test_popups();
    printf("core: %d checks, %d failed\n", checks, failures);
    return failures != 0;
}
