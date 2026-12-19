#include "fo_core.h"
#include <unistd.h>
enum { MI_ACT, MI_OFF, MI_SEP, MI_OPT, MI_HEAD };
typedef struct { const char *s; int idx, kind, on, depth; double y, h; } Mi;
typedef struct { Mi m[256]; int n, hi, pick; double w; unsigned char *tog; double t0; } Menu;
typedef struct { const char *msg, *info, *btn[3]; int nb, pick; char *field; size_t cap; double w, h, fy, by, bx[3], bw[3]; } Dlg;
static const uint8_t *frame(FoPopupView *v, double scale, int *pw, int *ph, size_t *stride) {
    v->canvas = fo_canvas_resize(v->canvas, v->w, v->h, scale);
    if (!v->canvas) return NULL;
    v->paint(v);
    return fo_canvas_pixels(v->canvas, stride, pw, ph);
}
static int run(FoPopupView *v, double x, double y) {
    v->frame = frame;
    int shown = fo_popup_show(x, y, v);
    fo_canvas_free(v->canvas);
    v->canvas = NULL;
    return shown;
}
static double menu_height(const Menu *u) { return u->n ? u->m[u->n - 1].y + u->m[u->n - 1].h + 5 : 10; }
static void menu_build(Menu *u, const char *const *items, int n) {
    double y = 5;
    int depth = 0;
    u->n = 0; u->w = 120; u->hi = -1; u->pick = -1;
    for (int i = 0; i < n && u->n < 256; i++) {
        const char *s = items[i];
        if (!strcmp(s, "<")) { depth = FO_MAX(0, depth - 1); continue; }
        Mi *m = &u->m[u->n++];
        *m = (Mi){ s, i, MI_ACT, 0, depth, y, 22 };
        if (!strcmp(s, "-")) { m->kind = MI_SEP; m->h = 9; }
        else if (s[0] == '>') { m->kind = MI_HEAD; m->s = s + 1; depth++; }
        else if (s[0] == '!') { m->kind = MI_OFF; m->s = s + 1; }
        else if (s[0] == '~') { m->kind = MI_OPT; m->s = s + 1; if (!strncmp(m->s, "✓ ", strlen("✓ "))) { m->on = 1; m->s += strlen("✓ "); } }
        if (m->kind != MI_SEP) u->w = FO_MAX(u->w, fo_text_width(m->kind == MI_HEAD ? FO_FONT_UI_BOLD : FO_FONT_UI, m->s) + 44 + 14 * m->depth);
        y += m->h;
    }
}
static void menu_paint(FoPopupView *v) {
    const Menu *u = v->ctx;
    FoCanvas c = v->canvas;
    fo_fill_rect(c, fo_rect(0, 0, v->w, v->h), 0xf6f6f6, 1);
    fo_stroke_color(c, 0xb9bec7, 1);
    fo_line_width(c, 1);
    fo_stroke_rect(c, fo_rect(0.5, 0.5, v->w - 1, v->h - 1));
    for (int i = 0; i < u->n; i++) {
        const Mi *m = &u->m[i];
        if (m->kind == MI_SEP) { fo_horizontal_line(c, 8, u->w - 8, m->y + 4, 0xd6d9de, 1); continue; }
        int lit = i == u->hi && (m->kind == MI_ACT || m->kind == MI_OPT);
        if (lit) { fo_add_rounded_rect(c, fo_rect(5, m->y, u->w - 10, m->h), 4); fo_fill_color(c, 0x3b74dc, 1); fo_fill_path(c); }
        uint32_t col = lit ? 0xffffff : m->kind == MI_OFF || m->kind == MI_HEAD ? 0x9aa0aa : 0x1d2330;
        double x = 24 + 14 * m->depth;
        if (m->on) fo_draw_text(c, FO_FONT_UI, "✓", x - 15, m->y + 15, col, 1);
        fo_draw_text(c, m->kind == MI_HEAD ? FO_FONT_UI_BOLD : FO_FONT_UI, m->s, x, m->y + 15, col, 1);
    }
}
static int menu_at(const Menu *u, double x, double y) {
    for (int i = 0; x >= 0 && x < u->w && i < u->n; i++) if (y >= u->m[i].y && y < u->m[i].y + u->m[i].h) return i;
    return -1;
}
static int activate(Menu *u, int i) {
    if (i < 0) return 0;
    Mi *m = &u->m[i];
    if (m->kind == MI_OPT) { m->on = !m->on; if (u->tog) u->tog[m->idx]++; return 0; }
    if (m->kind != MI_ACT) return 0;
    u->pick = m->idx;
    return 1;
}
static int menu_key(Menu *u, const char *cmd) {
    if (!strcmp(cmd, "cancelOperation:")) return 1;
    if (!strcmp(cmd, "insertNewline:")) return activate(u, u->hi);
    int d = !strcmp(cmd, "moveDown:") ? 1 : !strcmp(cmd, "moveUp:") ? -1 : 0, i = u->hi < 0 ? (d > 0 ? -1 : u->n) : u->hi;
    for (int s = 0; d && s < u->n; s++) {
        i = (i + d + u->n) % u->n;
        if (u->m[i].kind == MI_ACT || u->m[i].kind == MI_OPT) { u->hi = i; break; }
    }
    return 0;
}
static int menu_event(FoPopupView *v, int type, double x, double y, const char *text) {
    Menu *u = v->ctx;
    if (type == FO_POPUP_MOVE) { u->hi = menu_at(u, x, y); return 0; }
    if (type == FO_POPUP_DOWN) return menu_at(u, x, y) < 0;
    if (type == FO_POPUP_UP) return fo_now_ms() - u->t0 > 300 && activate(u, menu_at(u, x, y));
    return type == FO_POPUP_COMMAND && menu_key(u, text);
}
int fo_menu_run(const char *const *items, int n, double x, double y, unsigned char *toggled) {
    static Menu u;
    menu_build(&u, items, n);
    u.tog = toggled;
    u.t0 = fo_now_ms();
    FoPopupView v = { u.w, menu_height(&u), NULL, menu_event, menu_paint, &u, NULL };
    return run(&v, x, y) ? u.pick : -1;
}
static void dlg_layout(Dlg *d) {
    d->w = 420;
    double y = fo_draw_text_wrapped(NULL, FO_FONT_UI_BOLD, d->msg, 20, 30, d->w - 40, 17, 0);
    if (d->info && *d->info) y = fo_draw_text_wrapped(NULL, FO_FONT_SMALL, d->info, 20, y + 4, d->w - 40, 15, 0);
    d->fy = y;
    if (d->field) y += 36;
    d->by = y + 6;
    d->h = d->by + 40;
    double x = d->w - 20;
    for (int i = 0; i < d->nb; i++) { d->bw[i] = FO_MAX(80.0, fo_text_width(FO_FONT_UI, d->btn[i]) + 28); x -= d->bw[i]; d->bx[i] = x; x -= 10; }
}
static void dlg_paint(FoPopupView *v) {
    const Dlg *d = v->ctx;
    FoCanvas c = v->canvas;
    fo_fill_rect(c, fo_rect(0, 0, d->w, d->h), 0xf2f2f2, 1);
    fo_stroke_color(c, 0xb0b5bd, 1);
    fo_line_width(c, 1);
    fo_stroke_rect(c, fo_rect(0.5, 0.5, d->w - 1, d->h - 1));
    double y = fo_draw_text_wrapped(c, FO_FONT_UI_BOLD, d->msg, 20, 30, d->w - 40, 17, 0x1d2330);
    if (d->info && *d->info) fo_draw_text_wrapped(c, FO_FONT_SMALL, d->info, 20, y + 4, d->w - 40, 15, 0x4a5262);
    if (d->field) {
        FoRect f = fo_rect(20, d->fy + 4, d->w - 40, 24);
        fo_fill_rect(c, f, 0xffffff, 1);
        fo_stroke_rect(c, fo_rect(f.x + 0.5, f.y + 0.5, f.w - 1, f.h - 1));
        double tw = fo_draw_text_cut(c, FO_FONT_UI, d->field, f.x + 6, f.y + 16, f.w - 14, 0x1d2330, 1);
        fo_vertical_line(c, f.x + 7 + tw, f.y + 5, f.y + f.h - 5, 0x3b74dc, 1);
    }
    for (int i = 0; i < d->nb; i++) {
        FoRect b = fo_rect(d->bx[i], d->by, d->bw[i], 24);
        fo_add_rounded_rect(c, b, 5);
        fo_fill_color(c, i == 0 ? 0x3b74dc : 0xffffff, 1);
        fo_fill_path(c);
        fo_add_rounded_rect(c, fo_rect(b.x + 0.5, b.y + 0.5, b.w - 1, b.h - 1), 5);
        fo_stroke_color(c, i == 0 ? 0x2c5fbf : 0xb0b5bd, 1);
        fo_stroke_path(c);
        fo_draw_text(c, FO_FONT_UI, d->btn[i], b.x + (b.w - fo_text_width(FO_FONT_UI, d->btn[i])) / 2, b.y + 16, i == 0 ? 0xffffff : 0x1d2330, 1);
    }
}
static int dlg_event(FoPopupView *v, int type, double x, double y, const char *text) {
    Dlg *d = v->ctx;
    size_t n = d->field ? strlen(d->field) : 0;
    if (type == FO_POPUP_UP)
        for (int i = 0; i < d->nb; i++) if (x >= d->bx[i] && x < d->bx[i] + d->bw[i] && y >= d->by && y < d->by + 24) { d->pick = i; return 1; }
    if (type == FO_POPUP_TEXT && d->field && n + strlen(text) < d->cap) strcat(d->field, text);
    if (type != FO_POPUP_COMMAND) return 0;
    if (!strcmp(text, "insertNewline:")) { d->pick = 0; return 1; }
    if (!strcmp(text, "cancelOperation:")) {
        d->pick = d->nb - 1;
        for (int i = 0; i < d->nb; i++) if (!strcmp(d->btn[i], "Cancel")) d->pick = i;
        return 1;
    }
    if (d->field && !strcmp(text, "deleteBackward:") && n) {
        while (n > 1 && (d->field[n - 1] & 0xC0) == 0x80) n--;
        d->field[n - 1] = 0;
    }
    return 0;
}
int fo_dialog_run(const char *msg, const char *info, const char *b1, const char *b2, const char *b3, char *field, size_t cap) {
    Dlg d = { msg ? msg : "", info, { b1 ? b1 : "OK", b2, b3 }, b1 && b2 ? (b3 ? 3 : 2) : 1, 0, field, cap, 0, 0, 0, 0, { 0 }, { 0 } };
    dlg_layout(&d);
    FoPopupView v = { d.w, d.h, NULL, dlg_event, dlg_paint, &d, NULL };
    if (!run(&v, (FO_STATE.w - d.w) / 2, (FO_STATE.h - d.h) / 3)) { fprintf(stderr, "%s %s\n", d.msg, info ? info : ""); return 0; }
    return d.pick;
}
char *fo_path_dialog(const char *msg, const char *name) {
    char buf[1024];
    const char *home = getenv("HOME");
    snprintf(buf, sizeof(buf), "%s/%s", home ? home : "", name ? name : "");
    return fo_dialog_run(msg, NULL, "OK", "Cancel", NULL, buf, sizeof(buf)) == 0 && buf[0] ? fo_strdup(buf) : NULL;
}
