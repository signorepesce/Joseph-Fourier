#include "fourier.h"
#include "fo_app.h"
#include <stdarg.h>
#include <unistd.h>
enum { M_NEW = 1, M_PLAIN, M_DELETE, M_COPY, M_PASTE, M_PICTURE, M_TAKE, M_SAVE, M_KEY, M_WINDOW, M_CLOSE };
const FoMenuItem FO_APP_MENUS[] = {
    { "File", "New", M_NEW, "n", FO_KEY_CMD }, { "File", "No Shortcut", M_PLAIN, "", 0 }, { "File", "", 0, NULL, 0 }, { "File", "Delete", M_DELETE, "\b", FO_KEY_CMD }, { "File", "Close", M_CLOSE, "w", FO_KEY_CMD },
    { "Edit", "Copy", M_COPY, "c", FO_KEY_CMD }, { "Edit", "Paste", M_PASTE, "v", FO_KEY_CMD }, { "Edit", "Copy Picture", M_PICTURE, "p", FO_KEY_CMD }, { "Edit", "Paste Picture", M_TAKE, "t", FO_KEY_CMD },
    { "Test", "Save Canvas", M_SAVE, "s", FO_KEY_CMD }, { "Test", "Rebound", M_KEY, "k", FO_KEY_CMD }, { "Test", "New Window", M_WINDOW, "e", FO_KEY_CMD } };
const int FO_APP_MENU_COUNT = FO_COUNT_OF(FO_APP_MENUS);
const double FO_APP_SIZE[2] = { 480, 300 };
static int count, dump;
static double level = 0.25;
static char typed[256];
static void say(const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    vprintf(fmt, ap);
    va_end(ap);
    putchar('\n');
    fflush(stdout);
}
static const char *home(const char *name) {
    static char p[1024];
    snprintf(p, sizeof p, "%s/%s", getenv("HOME"), name);
    return p;
}
static int screen(const char *xwd, const char *png, int x0, int y0) {
    FILE *f = fopen(xwd, "rb");
    uint8_t h[100];
    if (!f || fread(h, 1, 100, f) != 100) return 1;
#define BE(i) ((long)h[4 * (i)] << 24 | h[4 * (i) + 1] << 16 | h[4 * (i) + 2] << 8 | h[4 * (i) + 3])
    long start = BE(0) + 12 * BE(19), stride = BE(12), bad = 0;
    FoImage im = fo_image_load(png, 0);
    FoCanvas c = im ? fo_canvas_new(fo_image_width(im), fo_image_height(im), 1) : NULL;
    if (!c) return 1;
    fo_draw_image(c, im, fo_rect(0, 0, fo_image_width(im), fo_image_height(im)));
    size_t st;
    const uint8_t *px = fo_canvas_pixels(c, &st, NULL, NULL);
    for (int y = 0; y < fo_image_height(im); y++)
        for (int x = 0; x < fo_image_width(im); x++) {
            uint8_t s[4];
            const uint8_t *p = px + (size_t)y * st + (size_t)x * 4;
            if (fseek(f, start + (y0 + y) * stride + (x0 + x) * 4, SEEK_SET) || fread(s, 1, 4, f) != 4) return 1;
            bad += s[2] != p[0] || s[1] != p[1] || s[0] != p[2];
        }
    fclose(f);
    printf("screen differs in %ld of %d pixels\n", bad, fo_image_width(im) * fo_image_height(im));
    return bad != 0;
}
int fo_app_headless(int argc, char **argv) { return argc == 6 ? screen(argv[2], argv[3], atoi(argv[4]), atoi(argv[5])) : -1; }
void fo_on_start(void) {
    char p[1024];
    FILE *f = fopen(home("old file é.txt"), "w");
    if (f) fclose(f);
    say("trash %d", fo_move_to_trash(home("old file é.txt")));
    say("trash again %d", fo_move_to_trash(home("old file é.txt")));
    say("resource %d", fo_resource("hello.txt", p, sizeof p));
    FoImage im = fo_image_load("tests/progressive.jpg", 0);
    say("jpeg %dx%d", im ? fo_image_width(im) : 0, im ? fo_image_height(im) : 0);
    fo_image_free(im);
    fo_set_shortcut(M_KEY, "j", FO_KEY_CMD | FO_KEY_SHIFT);
    fo_watch_folder(home("watched"));
    say("ready");
}
void fo_app_typed(const char *s) { strncat(typed, s, sizeof typed - strlen(typed) - 1); say("typed %s", typed); fo_redraw(); }
void fo_app_key_command(const char *sel) { say("key %s", sel); }
void fo_app_files_changed(void) { say("files changed"); }
void fo_app_menu(int tag) {
    size_t n = 0;
    if (tag == M_COPY) { static char big[400001]; memset(big, 'x', 400000); fo_clipboard_set(typed[0] ? typed : big, typed[0] ? strlen(typed) : 400000); }
    else if (tag == M_PASTE) { char *s = fo_clipboard_get(&n); say("pasted %zu %.20s", n, s ? s : "nothing"); free(s); }
    else if (tag == M_PICTURE) fo_clipboard_set_image("tests/progressive.jpg");
    else if (tag == M_TAKE) { int ok = fo_clipboard_image(home("clip.png")); FoImage im = ok ? fo_image_load(home("clip.png"), 0) : NULL; say("picture %dx%d", im ? fo_image_width(im) : 0, im ? fo_image_height(im) : 0); fo_image_free(im); }
    else if (tag == M_SAVE) { dump = 1; fo_redraw(); }
    else if (tag == M_WINDOW) fo_window_new();
    else if (tag == M_CLOSE) fo_window_close();
    else say("menu %d", tag);
}
void fo_on_draw(void) {
    fo_text(16, 12, FO_TITLE, "Clicked %d times", count);
    if (fo_button(fo_rect(16, 44, 90, 24), "Count")) say("count %d", ++count);
    if (fo_button(fo_rect(116, 44, 90, 24), "Ask")) say("alert %d", fo_alert("Really?", "It cannot be undone.", "Yes", "Cancel", NULL));
    if (fo_button(fo_rect(216, 44, 90, 24), "Open")) { char *p = fo_open_panel(); say("open %s", p ? strrchr(p, '/') + 1 : "nothing"); free(p); }
    if (fo_slider(fo_rect(16, 90, 200, 20), &level)) say("level %.2f", level);
    fo_text(16, 130, FO_TEXT, "%s", typed);
    if (!dump) return;
    dump = 0;
    FoImage im = fo_canvas_image(fo_canvas());
    fo_image_save_png(im, home("canvas.png"));
    fo_image_free(im);
    say("saved");
}
