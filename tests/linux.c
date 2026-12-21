#include "nessc.h"
#include "ness_app.h"
#include <stdarg.h>
#include <unistd.h>
enum { M_NEW = 1, M_PLAIN, M_DELETE, M_COPY, M_PASTE, M_PICTURE, M_TAKE, M_SAVE, M_KEY, M_WINDOW, M_CLOSE };
const NessMenuItem NESS_APP_MENUS[] = {
    { "File", "New", M_NEW, "n", NESS_KEY_CMD }, { "File", "No Shortcut", M_PLAIN, "", 0 }, { "File", "", 0, NULL, 0 }, { "File", "Delete", M_DELETE, "\b", NESS_KEY_CMD }, { "File", "Close", M_CLOSE, "w", NESS_KEY_CMD },
    { "Edit", "Copy", M_COPY, "c", NESS_KEY_CMD }, { "Edit", "Paste", M_PASTE, "v", NESS_KEY_CMD }, { "Edit", "Copy Picture", M_PICTURE, "p", NESS_KEY_CMD }, { "Edit", "Paste Picture", M_TAKE, "t", NESS_KEY_CMD },
    { "Test", "Save Canvas", M_SAVE, "s", NESS_KEY_CMD }, { "Test", "Rebound", M_KEY, "k", NESS_KEY_CMD }, { "Test", "New Window", M_WINDOW, "e", NESS_KEY_CMD } };
const int NESS_APP_MENU_COUNT = NESS_COUNT_OF(NESS_APP_MENUS);
const double NESS_APP_SIZE[2] = { 480, 300 };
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
    NessImage im = ness_image_load(png, 0);
    NessCanvas c = im ? ness_canvas_new(ness_image_width(im), ness_image_height(im), 1) : NULL;
    if (!c) return 1;
    ness_draw_image(c, im, ness_rect(0, 0, ness_image_width(im), ness_image_height(im)));
    size_t st;
    const uint8_t *px = ness_canvas_pixels(c, &st, NULL, NULL);
    for (int y = 0; y < ness_image_height(im); y++)
        for (int x = 0; x < ness_image_width(im); x++) {
            uint8_t s[4];
            const uint8_t *p = px + (size_t)y * st + (size_t)x * 4;
            if (fseek(f, start + (y0 + y) * stride + (x0 + x) * 4, SEEK_SET) || fread(s, 1, 4, f) != 4) return 1;
            bad += s[2] != p[0] || s[1] != p[1] || s[0] != p[2];
        }
    fclose(f);
    printf("screen differs in %ld of %d pixels\n", bad, ness_image_width(im) * ness_image_height(im));
    return bad != 0;
}
int ness_app_headless(int argc, char **argv) { return argc == 6 ? screen(argv[2], argv[3], atoi(argv[4]), atoi(argv[5])) : -1; }
void ness_on_start(void) {
    char p[1024];
    FILE *f = fopen(home("old file é.txt"), "w");
    if (f) fclose(f);
    say("trash %d", ness_move_to_trash(home("old file é.txt")));
    say("trash again %d", ness_move_to_trash(home("old file é.txt")));
    say("resource %d", ness_resource("hello.txt", p, sizeof p));
    NessImage im = ness_image_load("tests/progressive.jpg", 0);
    say("jpeg %dx%d", im ? ness_image_width(im) : 0, im ? ness_image_height(im) : 0);
    ness_image_free(im);
    ness_set_shortcut(M_KEY, "j", NESS_KEY_CMD | NESS_KEY_SHIFT);
    ness_watch_folder(home("watched"));
    say("ready");
}
void ness_app_typed(const char *s) { strncat(typed, s, sizeof typed - strlen(typed) - 1); say("typed %s", typed); ness_redraw(); }
void ness_app_key_command(const char *sel) { say("key %s", sel); }
void ness_app_files_changed(void) { say("files changed"); }
void ness_app_menu(int tag) {
    size_t n = 0;
    if (tag == M_COPY) { static char big[400001]; memset(big, 'x', 400000); ness_clipboard_set(typed[0] ? typed : big, typed[0] ? strlen(typed) : 400000); }
    else if (tag == M_PASTE) { char *s = ness_clipboard_get(&n); say("pasted %zu %.20s", n, s ? s : "nothing"); free(s); }
    else if (tag == M_PICTURE) ness_clipboard_set_image("tests/progressive.jpg");
    else if (tag == M_TAKE) { int ok = ness_clipboard_image(home("clip.png")); NessImage im = ok ? ness_image_load(home("clip.png"), 0) : NULL; say("picture %dx%d", im ? ness_image_width(im) : 0, im ? ness_image_height(im) : 0); ness_image_free(im); }
    else if (tag == M_SAVE) { dump = 1; ness_redraw(); }
    else if (tag == M_WINDOW) ness_window_new();
    else if (tag == M_CLOSE) ness_window_close();
    else say("menu %d", tag);
}
void ness_on_draw(void) {
    ness_text(16, 12, NESS_TITLE, "Clicked %d times", count);
    if (ness_button(ness_rect(16, 44, 90, 24), "Count")) say("count %d", ++count);
    if (ness_button(ness_rect(116, 44, 90, 24), "Ask")) say("alert %d", ness_alert("Really?", "It cannot be undone.", "Yes", "Cancel", NULL));
    if (ness_button(ness_rect(216, 44, 90, 24), "Open")) { char *p = ness_open_panel(); say("open %s", p ? strrchr(p, '/') + 1 : "nothing"); free(p); }
    if (ness_slider(ness_rect(16, 90, 200, 20), &level)) say("level %.2f", level);
    ness_text(16, 130, NESS_TEXT, "%s", typed);
    if (!dump) return;
    dump = 0;
    NessImage im = ness_canvas_image(ness_canvas());
    ness_image_save_png(im, home("canvas.png"));
    ness_image_free(im);
    say("saved");
}
