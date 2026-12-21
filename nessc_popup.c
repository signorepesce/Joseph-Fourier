#include "nessc_core.h"
#include <dirent.h>
#include <strings.h>
#include <sys/stat.h>
#include <unistd.h>
enum { MI_ACT, MI_OFF, MI_SEP, MI_OPT, MI_HEAD };
typedef struct { const char *s; int idx, kind, on, depth; double y, h; } Mi;
typedef struct { Mi m[256]; int n, hi, pick; double w; unsigned char *tog; double t0; } Menu;
typedef struct { const char *msg, *info, *btn[3]; int nb, pick; char *field; size_t cap; double w, h, fy, by, bx[3], bw[3]; } Dlg;
static const uint8_t *frame(NesscPopupView *v, double scale, int *pw, int *ph, size_t *stride) {
    v->canvas = nessc_canvas_resize(v->canvas, v->w, v->h, scale);
    if (!v->canvas) return NULL;
    nessc_access_popup(1);
    v->paint(v);
    return nessc_canvas_pixels(v->canvas, stride, pw, ph);
}
static int run(NesscPopupView *v, double x, double y) {
    v->frame = frame;
    v->access = nessc_access_popup_items;
    int shown = nessc_popup_show(x, y, v);
    nessc_access_popup(0);
    nessc_canvas_free(v->canvas);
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
        if (!strcmp(s, "<")) { depth = NESSC_MAX(0, depth - 1); continue; }
        Mi *m = &u->m[u->n++];
        *m = (Mi){ s, i, MI_ACT, 0, depth, y, 22 };
        if (!strcmp(s, "-")) { m->kind = MI_SEP; m->h = 9; }
        else if (s[0] == '>') { m->kind = MI_HEAD; m->s = s + 1; depth++; }
        else if (s[0] == '!') { m->kind = MI_OFF; m->s = s + 1; }
        else if (s[0] == '~') { m->kind = MI_OPT; m->s = s + 1; if (!strncmp(m->s, "✓ ", strlen("✓ "))) { m->on = 1; m->s += strlen("✓ "); } }
        if (m->kind != MI_SEP) u->w = NESSC_MAX(u->w, nessc_text_width(m->kind == MI_HEAD ? NESSC_FONT_UI_BOLD : NESSC_FONT_UI, m->s) + 44 + 14 * m->depth);
        y += m->h;
    }
}
static void menu_paint(NesscPopupView *v) {
    const Menu *u = v->ctx;
    NesscCanvas c = v->canvas;
    nessc_fill_rect(c, nessc_rect(0, 0, v->w, v->h), 0xf6f6f6, 1);
    nessc_stroke_color(c, 0xb9bec7, 1);
    nessc_line_width(c, 1);
    nessc_stroke_rect(c, nessc_rect(0.5, 0.5, v->w - 1, v->h - 1));
    for (int i = 0; i < u->n; i++) {
        const Mi *m = &u->m[i];
        if (m->kind == MI_SEP) { nessc_horizontal_line(c, 8, u->w - 8, m->y + 4, 0xd6d9de, 1); continue; }
        int lit = i == u->hi && (m->kind == MI_ACT || m->kind == MI_OPT);
        if (lit) { nessc_add_rounded_rect(c, nessc_rect(5, m->y, u->w - 10, m->h), 4); nessc_fill_color(c, 0x3b74dc, 1); nessc_fill_path(c); }
        uint32_t col = lit ? 0xffffff : m->kind == MI_OFF || m->kind == MI_HEAD ? 0x9aa0aa : 0x1d2330;
        double x = 24 + 14 * m->depth;
        if (m->kind == MI_ACT || m->kind == MI_OPT) nessc_access_name(x + 4, m->y + 10, NESSC_ACCESS_BUTTON, "");
        if (m->on) nessc_draw_text(c, NESSC_FONT_UI, "✓", x - 15, m->y + 15, col, 1);
        nessc_draw_text(c, m->kind == MI_HEAD ? NESSC_FONT_UI_BOLD : NESSC_FONT_UI, m->s, x, m->y + 15, col, 1);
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
static int menu_event(NesscPopupView *v, int type, double x, double y, const char *text) {
    Menu *u = v->ctx;
    if (type == NESSC_POPUP_MOVE) { u->hi = menu_at(u, x, y); return 0; }
    if (type == NESSC_POPUP_DOWN) { u->t0 = 0; return menu_at(u, x, y) < 0; }
    if (type == NESSC_POPUP_UP) return nessc_now_ms() - u->t0 > 300 && activate(u, menu_at(u, x, y));
    return type == NESSC_POPUP_COMMAND && menu_key(u, text);
}
int nessc_menu_run(const char *const *items, int n, double x, double y, unsigned char *toggled) {
    static Menu u;
    menu_build(&u, items, n);
    u.tog = toggled;
    u.t0 = nessc_now_ms();
    NesscPopupView v = { .w = u.w, .h = menu_height(&u), .event = menu_event, .paint = menu_paint, .ctx = &u };
    return run(&v, x, y) ? u.pick : -1;
}
static void dlg_layout(Dlg *d) {
    d->w = 420;
    double y = nessc_draw_text_wrapped(NULL, NESSC_FONT_UI_BOLD, d->msg, 20, 30, d->w - 40, 17, 0);
    if (d->info && *d->info) y = nessc_draw_text_wrapped(NULL, NESSC_FONT_SMALL, d->info, 20, y + 4, d->w - 40, 15, 0);
    d->fy = y;
    if (d->field) y += 36;
    d->by = y + 6;
    d->h = d->by + 40;
    double x = d->w - 20;
    for (int i = 0; i < d->nb; i++) { d->bw[i] = NESSC_MAX(80.0, nessc_text_width(NESSC_FONT_UI, d->btn[i]) + 28); x -= d->bw[i]; d->bx[i] = x; x -= 10; }
}
static void dlg_paint(NesscPopupView *v) {
    const Dlg *d = v->ctx;
    NesscCanvas c = v->canvas;
    nessc_fill_rect(c, nessc_rect(0, 0, d->w, d->h), 0xf2f2f2, 1);
    nessc_stroke_color(c, 0xb0b5bd, 1);
    nessc_line_width(c, 1);
    nessc_stroke_rect(c, nessc_rect(0.5, 0.5, d->w - 1, d->h - 1));
    double y = nessc_draw_text_wrapped(c, NESSC_FONT_UI_BOLD, d->msg, 20, 30, d->w - 40, 17, 0x1d2330);
    if (d->info && *d->info) nessc_draw_text_wrapped(c, NESSC_FONT_SMALL, d->info, 20, y + 4, d->w - 40, 15, 0x4a5262);
    if (d->field) {
        NesscRect f = nessc_rect(20, d->fy + 4, d->w - 40, 24);
        nessc_fill_rect(c, f, 0xffffff, 1);
        nessc_stroke_rect(c, nessc_rect(f.x + 0.5, f.y + 0.5, f.w - 1, f.h - 1));
        double tw = nessc_draw_text_cut(c, NESSC_FONT_UI, d->field, f.x + 6, f.y + 16, f.w - 14, 0x1d2330, 1);
        nessc_vertical_line(c, f.x + 7 + tw, f.y + 5, f.y + f.h - 5, 0x3b74dc, 1);
    }
    for (int i = 0; i < d->nb; i++) {
        NesscRect b = nessc_rect(d->bx[i], d->by, d->bw[i], 24);
        nessc_add_rounded_rect(c, b, 5);
        nessc_fill_color(c, i == 0 ? 0x3b74dc : 0xffffff, 1);
        nessc_fill_path(c);
        nessc_add_rounded_rect(c, nessc_rect(b.x + 0.5, b.y + 0.5, b.w - 1, b.h - 1), 5);
        nessc_stroke_color(c, i == 0 ? 0x2c5fbf : 0xb0b5bd, 1);
        nessc_stroke_path(c);
        nessc_access_name(b.x + b.w / 2, b.y + 12, NESSC_ACCESS_BUTTON, "");
        nessc_draw_text(c, NESSC_FONT_UI, d->btn[i], b.x + (b.w - nessc_text_width(NESSC_FONT_UI, d->btn[i])) / 2, b.y + 16, i == 0 ? 0xffffff : 0x1d2330, 1);
    }
}
static int dlg_event(NesscPopupView *v, int type, double x, double y, const char *text) {
    Dlg *d = v->ctx;
    size_t n = d->field ? strlen(d->field) : 0;
    if (type == NESSC_POPUP_UP)
        for (int i = 0; i < d->nb; i++) if (x >= d->bx[i] && x < d->bx[i] + d->bw[i] && y >= d->by && y < d->by + 24) { d->pick = i; return 1; }
    if (type == NESSC_POPUP_TEXT && d->field && n + strlen(text) < d->cap) strcat(d->field, text);
    if (type != NESSC_POPUP_COMMAND) return 0;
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
int nessc_dialog_run(const char *msg, const char *info, const char *b1, const char *b2, const char *b3, char *field, size_t cap) {
    Dlg d = { msg ? msg : "", info, { b1 ? b1 : "OK", b2, b3 }, b1 && b2 ? (b3 ? 3 : 2) : 1, 0, field, cap, 0, 0, 0, 0, { 0 }, { 0 } };
    dlg_layout(&d);
    NesscPopupView v = { .w = d.w, .h = d.h, .event = dlg_event, .paint = dlg_paint, .ctx = &d };
    if (!run(&v, (NESSC_STATE.w - d.w) / 2, (NESSC_STATE.h - d.h) / 3)) { fprintf(stderr, "%s %s\n", d.msg, info ? info : ""); return 0; }
    return d.pick;
}
typedef struct { char *name; int dir; } Ent;
typedef struct {
    const char *msg;
    char dir[1024], name[256], out[1280], place[9][1024];
    const char *label[9];
    Ent *e;
    size_t n, cap;
    int save, np, sel, pick;
    double off, t, px[9], pw[9];
} Br;
enum { BR_W = 560, BR_H = 440, BR_ROW = 22 };
static char LAST[1024];
static NesscRect br_list(void) { return nessc_rect(20, 100, BR_W - 40, BR_H - 156); }
static NesscRect br_button(int i) { return nessc_rect(BR_W - 110 - 100 * i, BR_H - 44, 90, 24); }
static double br_max(const Br *b) { return NESSC_MAX(0.0, (double)b->n * BR_ROW - br_list().h); }
static int ent_cmp(const void *a, const void *b) {
    const Ent *x = a, *y = b;
    return x->dir != y->dir ? y->dir - x->dir : strcasecmp(x->name, y->name);
}
static void br_go(Br *b, const char *dir) {
    snprintf(b->dir, sizeof b->dir, "%s", dir[0] ? dir : "/");
    for (size_t i = 0; i < b->n; i++) free(b->e[i].name);
    b->n = 0;
    b->sel = -1;
    b->off = 0;
    DIR *d = opendir(b->dir);
    for (struct dirent *de; d && (de = readdir(d));) {
        if (de->d_name[0] == '.') continue;
        char p[1280];
        struct stat st;
        snprintf(p, sizeof p, "%s/%s", strcmp(b->dir, "/") ? b->dir : "", de->d_name);
        int folder = de->d_type == DT_DIR || ((de->d_type == DT_LNK || de->d_type == DT_UNKNOWN) && !stat(p, &st) && S_ISDIR(st.st_mode));
        NESSC_GROW(b->e, b->cap, b->n + 1);
        b->e[b->n++] = (Ent){ nessc_strdup(de->d_name), folder };
    }
    if (d) closedir(d);
    qsort(b->e, b->n, sizeof *b->e, ent_cmp);
}
static void br_up(Br *b) {
    char dir[1024];
    snprintf(dir, sizeof dir, "%s", b->dir);
    char *s = strrchr(dir, '/');
    if (s) *s = 0;
    br_go(b, dir);
}
static void br_places(Br *b) {
    static const char *const NAMES[] = { "Desktop", "Documents", "Downloads", "Movies", "Videos", "Pictures", "Music" };
    const char *home = getenv("HOME");
    struct stat st;
    double x = 20;
    b->np = 0;
    for (int i = -1; i <= (int)NESSC_COUNT_OF(NAMES); i++) {
        int k = b->np;
        if (i < 0) snprintf(b->place[k], sizeof b->place[k], "%s", home ? home : "/");
        else if (i < (int)NESSC_COUNT_OF(NAMES)) snprintf(b->place[k], sizeof b->place[k], "%s/%s", home ? home : "", NAMES[i]);
        else snprintf(b->place[k], sizeof b->place[k], "/");
        if (stat(b->place[k], &st) || !S_ISDIR(st.st_mode)) continue;
        b->label[k] = i < 0 ? "Home" : i < (int)NESSC_COUNT_OF(NAMES) ? NAMES[i] : "/";
        b->pw[k] = nessc_text_width(NESSC_FONT_SMALL_BOLD, b->label[k]) + 18;
        b->px[k] = x;
        x += b->pw[k] + 6;
        b->np++;
    }
}
static void br_paint_list(const Br *b, NesscCanvas c) {
    NesscRect l = br_list();
    nessc_fill_rect(c, l, 0xffffff, 1);
    nessc_stroke_color(c, 0xb0b5bd, 1);
    nessc_stroke_rect(c, nessc_rect(l.x + 0.5, l.y + 0.5, l.w - 1, l.h - 1));
    nessc_save(c);
    nessc_clip(c, nessc_rect(l.x + 1, l.y + 1, l.w - 2, l.h - 2));
    for (size_t i = (size_t)(b->off / BR_ROW); i < b->n; i++) {
        double y = l.y + (double)i * BR_ROW - b->off;
        if (y > l.y + l.h) break;
        int lit = (int)i == b->sel;
        if (lit) nessc_fill_rect(c, nessc_rect(l.x + 1, y, l.w - 2, BR_ROW), 0x3b74dc, 1);
        char s[300];
        snprintf(s, sizeof s, "%s%s", b->e[i].name, b->e[i].dir ? "/" : "");
        nessc_access_name(l.x + 13, y + 11, NESSC_ACCESS_BUTTON, "");
        nessc_draw_text_cut(c, b->e[i].dir ? NESSC_FONT_UI_BOLD : NESSC_FONT_UI, s, l.x + 10, y + 15, l.w - 20, lit ? 0xffffff : 0x1d2330, 1);
    }
    if (!b->n) nessc_draw_text(c, NESSC_FONT_SMALL, "Empty folder", l.x + 10, l.y + 18, 0x8a909a, 1);
    nessc_restore(c);
}
static void br_chip(NesscCanvas c, NesscRect r, const char *s, int on) {
    nessc_add_rounded_rect(c, r, r.h / 2);
    nessc_fill_color(c, on ? 0x3b74dc : 0xffffff, 1);
    nessc_fill_path(c);
    nessc_add_rounded_rect(c, nessc_rect(r.x + 0.5, r.y + 0.5, r.w - 1, r.h - 1), r.h / 2);
    nessc_stroke_color(c, on ? 0x2c5fbf : 0xb0b5bd, 1);
    nessc_stroke_path(c);
    nessc_access_name(r.x + r.w / 2, r.y + r.h / 2, NESSC_ACCESS_BUTTON, "");
    nessc_draw_text(c, NESSC_FONT_SMALL_BOLD, s, r.x + (r.w - nessc_text_width(NESSC_FONT_SMALL_BOLD, s)) / 2, r.y + r.h / 2 + 4, on ? 0xffffff : 0x1d2330, 1);
}
static void br_paint(NesscPopupView *v) {
    const Br *b = v->ctx;
    NesscCanvas c = v->canvas;
    nessc_fill_rect(c, nessc_rect(0, 0, BR_W, BR_H), 0xf2f2f2, 1);
    nessc_stroke_color(c, 0xb0b5bd, 1);
    nessc_line_width(c, 1);
    nessc_stroke_rect(c, nessc_rect(0.5, 0.5, BR_W - 1, BR_H - 1));
    nessc_draw_text(c, NESSC_FONT_UI_BOLD, b->msg, 20, 26, 0x1d2330, 1);
    for (int i = 0; i < b->np; i++) br_chip(c, nessc_rect(b->px[i], 40, b->pw[i], 20), b->label[i], !strcmp(b->dir, b->place[i]));
    br_chip(c, nessc_rect(20, 70, 26, 22), "\u25c0", 0);
    nessc_access_name(33, 81, NESSC_ACCESS_BUTTON, "Up One Folder");
    nessc_draw_text_cut(c, NESSC_FONT_UI, b->dir, 54, 86, BR_W - 74, 0x4a5262, 1);
    br_paint_list(b, c);
    if (b->save) {
        NesscRect f = nessc_rect(20, BR_H - 44, 240, 24);
        nessc_fill_rect(c, f, 0xffffff, 1);
        nessc_stroke_rect(c, nessc_rect(f.x + 0.5, f.y + 0.5, f.w - 1, f.h - 1));
        double tw = nessc_draw_text_cut(c, NESSC_FONT_UI, b->name, f.x + 6, f.y + 16, f.w - 14, 0x1d2330, 1);
        nessc_vertical_line(c, f.x + 7 + tw, f.y + 5, f.y + f.h - 5, 0x3b74dc, 1);
    }
    br_chip(c, br_button(0), b->save ? "Save" : "Open", 1);
    br_chip(c, br_button(1), "Cancel", 0);
}
static int br_accept(Br *b, int i) {
    const char *dir = strcmp(b->dir, "/") ? b->dir : "";
    if (b->save && !b->name[0]) return 0;
    if (b->save) snprintf(b->out, sizeof b->out, "%s/%s", dir, b->name);
    else if (i >= 0) snprintf(b->out, sizeof b->out, "%s/%s", dir, b->e[i].name);
    else snprintf(b->out, sizeof b->out, "%s", b->dir);
    b->pick = 1;
    return 1;
}
static int br_open(Br *b, int i) {
    if (i < 0 || !b->e[i].dir) return br_accept(b, i);
    char dir[1280];
    snprintf(dir, sizeof dir, "%s/%s", strcmp(b->dir, "/") ? b->dir : "", b->e[i].name);
    br_go(b, dir);
    return 0;
}
static int br_click(Br *b, double x, double y) {
    for (int i = 0; i < b->np; i++) if (nessc_rect_contains(nessc_rect(b->px[i], 40, b->pw[i], 20), x, y)) { br_go(b, b->place[i]); return 0; }
    if (nessc_rect_contains(nessc_rect(20, 70, 26, 22), x, y)) { br_up(b); return 0; }
    if (nessc_rect_contains(br_button(0), x, y)) return br_accept(b, b->sel);
    if (nessc_rect_contains(br_button(1), x, y)) return 1;
    NesscRect l = br_list();
    if (!nessc_rect_contains(l, x, y)) return 0;
    int i = (int)((y - l.y + b->off) / BR_ROW);
    if (i >= (int)b->n) { b->sel = -1; return 0; }
    double now = nessc_now_ms();
    if (i == b->sel && now - b->t < 400) return br_open(b, i);
    b->sel = i;
    b->t = now;
    if (b->save && !b->e[i].dir) snprintf(b->name, sizeof b->name, "%s", b->e[i].name);
    return 0;
}
static int br_key(Br *b, const char *cmd) {
    size_t n = strlen(b->name);
    if (!strcmp(cmd, "cancelOperation:")) return 1;
    if (!strcmp(cmd, "insertNewline:")) return b->sel >= 0 && !b->save ? br_open(b, b->sel) : br_accept(b, b->sel);
    if (!strcmp(cmd, "deleteBackward:") && b->save && n) {
        while (n > 1 && (b->name[n - 1] & 0xC0) == 0x80) n--;
        b->name[n - 1] = 0;
    } else if (!strcmp(cmd, "deleteBackward:")) {
        br_up(b);
    }
    int d = !strcmp(cmd, "moveDown:") ? 1 : !strcmp(cmd, "moveUp:") ? -1 : 0;
    if (d && b->n) {
        b->sel = NESSC_CLAMP(b->sel + d, 0, (int)b->n - 1);
        double y = b->sel * BR_ROW, h = br_list().h;
        b->off = NESSC_CLAMP(b->off, y + BR_ROW - h, y);
    }
    return 0;
}
static int br_event(NesscPopupView *v, int type, double x, double y, const char *text) {
    Br *b = v->ctx;
    if (type == NESSC_POPUP_SCROLL) b->off = NESSC_CLAMP(b->off + y, 0.0, br_max(b));
    if (type == NESSC_POPUP_TEXT && b->save && strlen(b->name) + strlen(text) < sizeof b->name) strcat(b->name, text);
    if (type == NESSC_POPUP_COMMAND) return br_key(b, text);
    return type == NESSC_POPUP_UP && br_click(b, x, y);
}
char *nessc_path_dialog(const char *msg, const char *name) {
    static Br b;
    const char *home = getenv("HOME");
    b.msg = msg ? msg : "";
    b.save = name != NULL;
    b.pick = 0;
    snprintf(b.name, sizeof b.name, "%s", name ? name : "");
    br_places(&b);
    br_go(&b, LAST[0] ? LAST : home ? home : "/");
    NesscPopupView v = { .w = BR_W, .h = BR_H, .event = br_event, .paint = br_paint, .ctx = &b };
    char *r = run(&v, (NESSC_STATE.w - BR_W) / 2, (NESSC_STATE.h - BR_H) / 3) && b.pick ? nessc_strdup(b.out) : NULL;
    if (r) snprintf(LAST, sizeof LAST, "%s", b.dir);
    return r;
}
