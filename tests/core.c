#include "fourier.h"
#include "fo_app.h"
#include "fo_canvas_impl.h"
#include <unistd.h>
static int checks, failures, clicks, alerts, script;
static double level = 0.25;
static char out[1024];
#define CHECK(x) do { checks++; if (!(x)) { failures++; printf("%s:%d: %s\n", __FILE__, __LINE__, #x); } } while (0)
static const char *path(const char *name) { static char p[1100]; snprintf(p, sizeof p, "%s/%s", out, name); return p; }
static int has(const char *label, int kind) {
    const FoAccessItem *it;
    int n = fo_access_items(&it), k = 0;
    for (int i = 0; i < n; i++) k += it[i].kind == kind && !strcmp(it[i].label, label);
    return k;
}
static int press(FoPopupView *v, const char *label) {
    const FoAccessItem *it;
    int n = v->access(&it);
    for (int i = 0; i < n; i++)
        if (it[i].kind == FO_ACCESS_BUTTON && !strcmp(it[i].label, label)) {
            double x = it[i].r.x + it[i].r.w / 2, y = it[i].r.y + it[i].r.h / 2;
            return v->event(v, FO_POPUP_DOWN, x, y, NULL) || v->event(v, FO_POPUP_UP, x, y, NULL);
        }
    printf("no button %s\n", label);
    return -1;
}
static void paint(FoPopupView *v) { int w, h; size_t s; v->frame(v, 1, &w, &h, &s); }
static int popup(void *w, double x, double y, FoPopupView *v) {
    paint(v);
    if (script == 1) CHECK(press(v, "Second") == 1);
    if (script == 2) { CHECK(press(v, "Tick") == 0); paint(v); CHECK(v->event(v, FO_POPUP_COMMAND, 0, 0, "cancelOperation:") == 1); }
    if (script == 3) { CHECK(has("Count", FO_ACCESS_BUTTON) == 0); CHECK(press(v, "Cancel") == 1); }
    if (script == 4) { v->event(v, FO_POPUP_TEXT, 0, 0, "é"); v->event(v, FO_POPUP_TEXT, 0, 0, "x"); v->event(v, FO_POPUP_COMMAND, 0, 0, "deleteBackward:"); CHECK(v->event(v, FO_POPUP_COMMAND, 0, 0, "insertNewline:") == 1); }
    if (script == 5) { CHECK(press(v, "folder/") == 0); paint(v); CHECK(press(v, "folder/") == 0); paint(v); CHECK(press(v, "Up One Folder") == 0); paint(v); CHECK(press(v, "folder/") == 0); CHECK(press(v, "folder/") == 0); paint(v); CHECK(press(v, "film.mp4") == 0); CHECK(press(v, "Open") == 1); }
    return 1;
}
static void nop(void *w) {}
void fo_on_draw(void) {
    static int on;
    fo_text(10, 10, FO_TITLE, "Title %d", clicks);
    clicks += fo_button(fo_rect(10, 40, 80, 24), "Count");
    if (fo_button(fo_rect(100, 40, 80, 24), "Ask")) { script = 3; alerts += fo_dialog_run("Really?", NULL, "Yes", "Cancel", NULL, NULL, 0) == 1; }
    fo_toggle(fo_rect(200, 40, 80, 20), "Loud", &on);
    fo_slider(fo_rect(10, 80, 100, 20), &level);
    fo_icon(fo_canvas(), FO_ICON_PLAY, 150, 90, 16, 0, 1);
    fo_click_zone(fo_rect(140, 80, 20, 20), 1, 0, 1);
}
static void click(double x, double y) { fo_app_mouse(FO_MOUSE_DOWN, x, y, 1, 0); fo_app_mouse(FO_MOUSE_UP, x, y, 1, 0); }
static void test_pictures(void) {
    FoCanvas c = fo_canvas_new(64, 48, 2);
    fo_gradient_rect(c, fo_rect(0, 0, 64, 48), FO_GRADIENT2(0xff8800, 0x0044ff));
    fo_fill_color(c, 0xffffff, 0.5);
    fo_fill_ellipse(c, fo_rect(8.3, 6.7, 30, 30));
    FoImage a = fo_canvas_image(c);
    CHECK(fo_image_save_png(a, path("a.png")));
    FoImage b = fo_image_load(path("a.png"), 0);
    CHECK(b && b->w == 128 && b->h == 96 && !memcmp(a->px, b->px, 128 * 96 * 4));
    static const struct { const char *name; int w, h; } J[] = { { "tests/progressive.jpg", 640, 361 }, { "tests/rotated.jpg", 64, 96 }, { "tests/grey.jpg", 101, 77 } };
    for (int i = 0; i < 3; i++) {
        FILE *f = fopen(J[i].name, "rb");
        uint8_t d[70000];
        size_t n = f ? fread(d, 1, sizeof d, f) : 0;
        if (f) fclose(f);
        FoImage im = fo_jpeg_decode(d, n), half = fo_jpeg_decode(d, n / 2), sys = fo_image_decode_platform(J[i].name, 0);
        CHECK(im && im->w == J[i].w && im->h == J[i].h && half && !fo_jpeg_decode(d, 20));
        double e = 0;
        for (int k = 0; im && sys && k < im->w * im->h * 4; k++) { double q = im->px[k] - sys->px[k]; e += q * q; }
        CHECK(!im || !sys || (im->w == sys->w && e / (im->w * im->h * 3) < 20));
        fo_image_free(im); fo_image_free(half); fo_image_free(sys);
    }
    fo_image_free(a); fo_image_free(b);
    fo_canvas_free(c);
}
static void test_clip(void) {
    FoCanvas c = fo_canvas_new(300, 120, 2), d = fo_canvas_new(300, 120, 2);
    fo_app_draw(c, 300, 120);
    fo_app_draw(d, 300, 120);
    d = fo_canvas_resize(d, 300, 120, 2);
    fo_clip(d, fo_rect(33, 21, 140, 60));
    fo_app_draw(d, 300, 120);
    CHECK(!memcmp(c->px, d->px, c->stride * (size_t)c->ph));
    fo_canvas_free(c);
    fo_canvas_free(d);
}
static void test_clicks(void) {
    FoCanvas c = fo_canvas_new(300, 120, 1);
    fo_app_draw(c, 300, 120);
    click(20, 50);
    fo_app_draw(c, 300, 120);
    fo_app_draw(c, 300, 120);
    CHECK(clicks == 1);
    click(290, 110);
    CHECK(clicks == 1);
    click(110, 50);
    CHECK(alerts == 1);
    fo_app_mouse(FO_MOUSE_DOWN, 40, 90, 1, 0);
    fo_app_mouse(FO_MOUSE_DRAG, 60, 95, 1, 0);
    fo_app_draw(c, 300, 120);
    fo_app_mouse(FO_MOUSE_UP, 400, 95, 1, 0);
    CHECK(fabs(level - 0.5) < 1e-9);
    click(210, 50);
    fo_app_draw(c, 300, 120);
    CHECK(has("Title 1", FO_ACCESS_TEXT) == 1 && has("Count", FO_ACCESS_BUTTON) == 1 && has("Loud on", FO_ACCESS_BUTTON) == 1);
    CHECK(has("Slider 50%", FO_ACCESS_BUTTON) == 1 && has("Play", FO_ACCESS_BUTTON) == 1);
    fo_canvas_free(c);
}
static void test_popups(void) {
    const char *const items[] = { "First", "-", ">More", "Second", "!Off", "<", "~Tick" };
    unsigned char ticked[7] = { 0 };
    script = 1;
    CHECK(fo_menu_run(items, 7, 0, 0, ticked) == 3);
    script = 2;
    CHECK(fo_menu_run(items, 7, 0, 0, ticked) == -1 && ticked[6] == 1);
    char name[32] = "caf";
    script = 4;
    CHECK(fo_dialog_run("Name", NULL, "OK", "Cancel", NULL, name, sizeof name) == 0 && !strcmp(name, "café"));
    mkdir(path("folder"), 0755);
    FILE *f = fopen(path("folder/film.mp4"), "w");
    if (f) fclose(f);
    setenv("HOME", out, 1);
    script = 5;
    char *p = fo_path_dialog("Open", NULL);
    CHECK(p && !strcmp(p, path("folder/film.mp4")));
    free(p);
}
static void test_text(void) {
    CHECK(fo_text_width(FO_FONT_UI, "Αβγ") > 10 && fo_text_width(FO_FONT_UI, "") == 0);
    CHECK(fo_text_width(FO_FONT_MONO, "iiii") == fo_text_width(FO_FONT_MONO, "WWWW"));
    CHECK(fo_wrap(FO_FONT_UI, "one two three four", 18, 60) > 1);
    CHECK(fo_lang_count() >= 14 && fo_lang_from_name("a.c") == fo_lang_by_id("c") && fo_lang_from_name("a.go") == fo_lang_by_id("go"));
}
int main(int argc, char **argv) {
    static FoPlatform host;
    host.redraw = nop;
    host.popup = popup;
    snprintf(out, sizeof out, "%s", argc > 1 ? argv[1] : "/tmp");
    fo_app_init();
    fo_platform_bind(&host, NULL);
    test_text();
    test_pictures();
    test_clip();
    test_clicks();
    test_popups();
    printf("core: %d checks, %d failed\n", checks, failures);
    return failures != 0;
}
