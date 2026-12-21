#include "nessc.h"
#include "nessc_app.h"
#include <stdarg.h>
#include <unistd.h>
enum { M_NEW = 1, M_PLAIN, M_DELETE, M_COPY, M_PASTE, M_PICTURE, M_TAKE, M_SAVE, M_KEY, M_WINDOW, M_CLOSE };
const NesscMenuItem NESSC_APP_MENUS[] = {
    { "File", "New", M_NEW, "n", NESSC_KEY_CMD }, { "File", "No Shortcut", M_PLAIN, "", 0 }, { "File", "", 0, NULL, 0 }, { "File", "Delete", M_DELETE, "\b", NESSC_KEY_CMD }, { "File", "Close", M_CLOSE, "w", NESSC_KEY_CMD },
    { "Edit", "Copy", M_COPY, "c", NESSC_KEY_CMD }, { "Edit", "Paste", M_PASTE, "v", NESSC_KEY_CMD }, { "Edit", "Copy Picture", M_PICTURE, "p", NESSC_KEY_CMD }, { "Edit", "Paste Picture", M_TAKE, "t", NESSC_KEY_CMD },
    { "Test", "Save Canvas", M_SAVE, "s", NESSC_KEY_CMD }, { "Test", "Rebound", M_KEY, "k", NESSC_KEY_CMD }, { "Test", "New Window", M_WINDOW, "e", NESSC_KEY_CMD } };
const int NESSC_APP_MENU_COUNT = NESSC_COUNT_OF(NESSC_APP_MENUS);
const double NESSC_APP_SIZE[2] = { 480, 300 };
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
    NesscImage im = nessc_image_load(png, 0);
    NesscCanvas c = im ? nessc_canvas_new(nessc_image_width(im), nessc_image_height(im), 1) : NULL;
    if (!c) return 1;
    nessc_draw_image(c, im, nessc_rect(0, 0, nessc_image_width(im), nessc_image_height(im)));
    size_t st;
    const uint8_t *px = nessc_canvas_pixels(c, &st, NULL, NULL);
    for (int y = 0; y < nessc_image_height(im); y++)
        for (int x = 0; x < nessc_image_width(im); x++) {
            uint8_t s[4];
            const uint8_t *p = px + (size_t)y * st + (size_t)x * 4;
            if (fseek(f, start + (y0 + y) * stride + (x0 + x) * 4, SEEK_SET) || fread(s, 1, 4, f) != 4) return 1;
            bad += s[2] != p[0] || s[1] != p[1] || s[0] != p[2];
        }
    fclose(f);
    printf("screen differs in %ld of %d pixels\n", bad, nessc_image_width(im) * nessc_image_height(im));
    return bad != 0;
}
int nessc_app_headless(int argc, char **argv) { return argc == 6 ? screen(argv[2], argv[3], atoi(argv[4]), atoi(argv[5])) : -1; }
void nessc_on_start(void) {
    char p[1024];
    FILE *f = fopen(home("old file é.txt"), "w");
    if (f) fclose(f);
    say("trash %d", nessc_move_to_trash(home("old file é.txt")));
    say("trash again %d", nessc_move_to_trash(home("old file é.txt")));
    say("resource %d", nessc_resource("hello.txt", p, sizeof p));
    NesscImage im = nessc_image_load("tests/progressive.jpg", 0);
    say("jpeg %dx%d", im ? nessc_image_width(im) : 0, im ? nessc_image_height(im) : 0);
    nessc_image_free(im);
    nessc_set_shortcut(M_KEY, "j", NESSC_KEY_CMD | NESSC_KEY_SHIFT);
    nessc_watch_folder(home("watched"));
    say("ready");
}
void nessc_app_typed(const char *s) { strncat(typed, s, sizeof typed - strlen(typed) - 1); say("typed %s", typed); nessc_redraw(); }
void nessc_app_key_command(const char *sel) { say("key %s", sel); }
void nessc_app_files_changed(void) { say("files changed"); }
void nessc_app_menu(int tag) {
    size_t n = 0;
    if (tag == M_COPY) { static char big[400001]; memset(big, 'x', 400000); nessc_clipboard_set(typed[0] ? typed : big, typed[0] ? strlen(typed) : 400000); }
    else if (tag == M_PASTE) { char *s = nessc_clipboard_get(&n); say("pasted %zu %.20s", n, s ? s : "nothing"); free(s); }
    else if (tag == M_PICTURE) nessc_clipboard_set_image("tests/progressive.jpg");
    else if (tag == M_TAKE) { int ok = nessc_clipboard_image(home("clip.png")); NesscImage im = ok ? nessc_image_load(home("clip.png"), 0) : NULL; say("picture %dx%d", im ? nessc_image_width(im) : 0, im ? nessc_image_height(im) : 0); nessc_image_free(im); }
    else if (tag == M_SAVE) { dump = 1; nessc_redraw(); }
    else if (tag == M_WINDOW) nessc_window_new();
    else if (tag == M_CLOSE) nessc_window_close();
    else say("menu %d", tag);
}
void nessc_on_draw(void) {
    nessc_text(16, 12, NESSC_TITLE, "Clicked %d times", count);
    if (nessc_button(nessc_rect(16, 44, 90, 24), "Count")) say("count %d", ++count);
    if (nessc_button(nessc_rect(116, 44, 90, 24), "Ask")) say("alert %d", nessc_alert("Really?", "It cannot be undone.", "Yes", "Cancel", NULL));
    if (nessc_button(nessc_rect(216, 44, 90, 24), "Open")) { char *p = nessc_open_panel(); say("open %s", p ? strrchr(p, '/') + 1 : "nothing"); free(p); }
    if (nessc_slider(nessc_rect(16, 90, 200, 20), &level)) say("level %.2f", level);
    nessc_text(16, 130, NESSC_TEXT, "%s", typed);
    if (!dump) return;
    dump = 0;
    NesscImage im = nessc_canvas_image(nessc_canvas());
    nessc_image_save_png(im, home("canvas.png"));
    nessc_image_free(im);
    say("saved");
}
