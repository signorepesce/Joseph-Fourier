#include "nessc_core.h"
static const NesscPlatform *PH;
static void *PW;
void nessc_platform_bind(const NesscPlatform *h, void *w) { PH = h; PW = w; }
void nessc_redraw(void) { PH->redraw(PW); }
void nessc_redraw_rect(double x, double y, double w, double h) { PH->redraw_rect(PW, x * NESSC_ZOOM, y * NESSC_ZOOM, w * NESSC_ZOOM, h * NESSC_ZOOM); }
void nessc_window_title(const char *t) { PH->set_title(PW, t); }
void nessc_clipboard_set(const char *s, size_t n) { PH->clipboard_set(PW, s, n); }
char *nessc_clipboard_get(size_t *n) { return PH->clipboard_get(PW, n); }
char *nessc_open_panel(void) { return PH->open_panel(PW); }
char *nessc_save_panel(const char *name) { return PH->save_panel(PW, name); }
int nessc_alert(const char *msg, const char *info, const char *b1, const char *b2, const char *b3) { return PH->alert(PW, msg, info, b1, b2, b3); }
static unsigned char TOGGLED[4096];
static int NMENU;
int nessc_popup_menu(const char *const *items, int n, double x, double y) {
    NMENU = NESSC_CLAMP(n, 0, (int)sizeof(TOGGLED));
    memset(TOGGLED, 0, sizeof(TOGGLED));
    return PH->menu(PW, items, NMENU, x * NESSC_ZOOM, y * NESSC_ZOOM, TOGGLED);
}
int nessc_menu_toggled(int i) { return i >= 0 && i < NMENU && TOGGLED[i] & 1; }
void nessc_watch_folder(const char *root) { PH->watch(PW, root); }
int nessc_move_to_trash(const char *path) { return PH->trash(PW, path); }
void nessc_reveal_in_finder(const char *path) { PH->reveal(PW, path); }
int nessc_resource(const char *name, char *out, size_t cap) { return PH ? PH->resource(PW, name, out, cap) : 0; }
void nessc_set_shortcut(int tag, const char *key, int mods) { PH->set_key(PW, tag, key, mods); }
void nessc_window_new(void) { PH->new_window(PW); }
char *nessc_prompt(const char *msg, const char *def) { return PH->prompt ? PH->prompt(PW, msg, def) : NULL; }
void nessc_open_file(const char *path) { if (PH->open_path) PH->open_path(PW, path); }
int nessc_clipboard_image(const char *png_out) { return PH->clipboard_image ? PH->clipboard_image(PW, png_out) : 0; }
void nessc_clipboard_set_image(const char *path) { if (PH->clipboard_set_image) PH->clipboard_set_image(PW, path); }
void nessc_window_close(void) { if (PH->window_close) PH->window_close(PW); }
int nessc_popup_show(double x, double y, NesscPopupView *v) { return PH && PH->popup ? PH->popup(PW, x, y, v) : 0; }
