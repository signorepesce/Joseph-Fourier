#include "nessc_core.h"
int nessc_markdown_code(int i, const char **s, size_t *n);
int nessc_click_zone_at(double x, double y) {
    for (int i = NESSC_STATE.nhot - 1; i >= 0; i--) if (NESSC_STATE.hot[i].enabled && nessc_rect_contains(NESSC_STATE.hot[i].r, x, y)) return i;
    return -1;
}
void nessc_progress_bar(NesscCanvas c, NesscRect r, double frac) {
    nessc_fill_color(c, 0xdfe3e8, 1);
    nessc_add_rounded_rect(c, r, r.h / 2);
    nessc_fill_path(c);
    if (frac <= 0) return;
    NesscRect f = nessc_rect(r.x, r.y, NESSC_MAX(r.h, r.w * NESSC_MIN(frac, 1.0)), r.h);
    nessc_add_rounded_rect(c, f, r.h / 2); nessc_gradient_fill(c, f, NESSC_GRADIENT2(0x6a9cf0, 0x3269d6));
}
void nessc_list_row(NesscCanvas c, NesscRect r, int sel, int kind) {
    if (sel) {
        nessc_gradient_rect(c, r, NESSC_GRADIENT2(0x3f97f3, 0x1366e0));
        if (kind == NESSC_ROW_SIDEBAR) nessc_horizontal_line(c, r.x, r.x + r.w, r.y, 0x2b7de0, 1);
    } else if (kind == NESSC_ROW_RULED) nessc_horizontal_line(c, r.x, r.x + r.w, r.y + r.h - 1, 0xe3e3e3, 1);
}
void nessc_list_heading(NesscCanvas c, double x, double y, double w, const char *title) { nessc_draw_text_cut(c, NESSC_FONT_SMALL_BOLD, title, x, y + 12, w, 0x8a93a3, 1); }
void nessc_list_item(NesscCanvas c, NesscRect r, const char *title, int sel, int id, int arg) {
    if (sel) { nessc_fill_color(c, 0xdde6f5, 1); nessc_add_rounded_rect(c, r, 5); nessc_fill_path(c); }
    nessc_click_zone(r, id, arg, 1);
    nessc_draw_text_cut(c, NESSC_FONT_SMALL_BOLD, title, r.x + 8, r.y + r.h / 2 + 4, r.w - 16, sel ? 0x1f4e9f : 0x3b4352, 1);
}
void nessc_close_button(NesscCanvas c, NesscRect cr, int show, int id, int arg) {
    int pr = nessc_is_pressed(id, arg);
    if (show || pr) {
        nessc_fill_color(c, 0x8a8a8a, pr ? 1 : 0.55);
        nessc_fill_ellipse(c, nessc_rect(cr.x, cr.y, cr.w, cr.h));
        nessc_stroke_color(c, 0xffffff, 1);
        nessc_line_width(c, 1.5);
        double a = cr.w * 0.32, b = cr.w * 0.68;
        nessc_move_to(c, cr.x + a, cr.y + a); nessc_line_to(c, cr.x + b, cr.y + b);
        nessc_move_to(c, cr.x + b, cr.y + a); nessc_line_to(c, cr.x + a, cr.y + b);
        nessc_stroke_path(c);
    }
    nessc_click_zone(cr, id, arg, 1);
    nessc_access_name(cr.x + cr.w / 2, cr.y + cr.h / 2, NESSC_ACCESS_BUTTON, "Close");
}
void nessc_tabs(NesscCanvas c, NesscRect r, NesscRect bg, int n, int cur, int other, int keep, NesscTabName name, int hot_tab, int hot_close) {
    if (r.h <= 0 || r.w <= 0) return;
    nessc_gradient_rect(c, bg, 3, (const uint32_t[]){ 0xebebeb, 0xd3d3d3, 0xb3b3b3 }, (const double[]){ 0, 0.55, 1 });
    nessc_horizontal_line(c, r.x, r.x + r.w, r.y + r.h - 1, 0x585858, 1);
    nessc_horizontal_line(c, r.x, r.x + r.w, bg.y, 0xf7f7f7, 1);
    double tw = NESSC_CLAMP((r.w - 8) / NESSC_MAX(1, n), 90, 180);
    double x = r.x;
    int vis = NESSC_MAX(1, (int)((r.w - 8) / tw)), first = cur >= vis ? cur - vis + 1 : 0;
    nessc_save(c);
    nessc_clip(c, r);
    for (int i = first; i < n; i++) {
        if (x > r.x + r.w) break;
        NesscRect t = nessc_rect(x, r.y + 4, tw, r.h - 4);
        int act = i == cur, oth = i == other && !act;
        if (oth) {
            nessc_gradient_rect(c, nessc_rect(t.x, t.y, t.w, t.h), NESSC_GRADIENT2(0xe2e2e2, 0xd0d0d0));
            nessc_vertical_line(c, t.x, t.y, t.y + t.h, 0xa6a6a6, 1);
            nessc_vertical_line(c, t.x + t.w - 1, t.y, t.y + t.h, 0xa6a6a6, 1);
        } else if (act) {
            nessc_add_rounded_rect(c, nessc_rect(t.x, t.y, t.w, t.h + 6), 5); nessc_gradient_fill(c, t, NESSC_GRADIENT2(0xfbfbfb, 0xf4f4f4));
            nessc_add_rounded_rect(c, nessc_rect(t.x, t.y, t.w, t.h + 6), 5);
            nessc_stroke_color(c, 0x8a8a8a, 1);
            nessc_line_width(c, 1);
            nessc_stroke_path(c);
        } else {
            nessc_vertical_line(c, t.x + t.w - 1, t.y + 5, t.y + t.h - 5, 0x9d9d9d, 1);
            nessc_vertical_line(c, t.x + t.w, t.y + 5, t.y + t.h - 5, 0xe0e0e0, 0.8);
        }
        char buf[300];
        buf[0] = 0;
        const char *nm = name(i, buf, sizeof(buf));
        double lw = NESSC_MIN(nessc_text_width(NESSC_FONT_SMALL_BOLD, nm), tw - 34);
        double lx = t.x + (t.w - lw) / 2 + 4;
        nessc_draw_text_embossed(c, NESSC_FONT_SMALL_BOLD, nm, lx, t.y + t.h / 2 + 4, tw - 34, act ? 0x2f2f2f : 0x505050, 0xffffff, 0.75, 1);
        NesscRect cr = nessc_rect(t.x + 7, t.y + (t.h - 14) / 2, 14, 14), th = t;
        if (th.x + th.w > r.x + r.w) th.w = NESSC_MAX(0.0, r.x + r.w - th.x);
        nessc_click_zone(th, hot_tab, i, 1);
        if (i != keep && cr.x + cr.w <= r.x + r.w) nessc_close_button(c, cr, act, hot_close, i);
        x += tw;
    }
    nessc_restore(c);
}
void nessc_header_arrow(NesscCanvas c, NesscRect hdr, int at_right, const char *glyph, int id, int arg) {
    nessc_draw_text(c, NESSC_FONT_UI_BOLD, glyph, at_right ? hdr.x + hdr.w - 20 : hdr.x + 8, hdr.y + hdr.h / 2 + 5, 0x3b74dc, 1);
    nessc_click_zone(nessc_rect(at_right ? hdr.x + hdr.w - 26 : hdr.x, hdr.y, 26, hdr.h), id, arg, 1);
}
void nessc_status_bar(NesscCanvas c, NesscRect r) {
    nessc_gradient_rect(c, r, NESSC_GRADIENT2(0xe4e4e4, 0xc5c5c5));
    nessc_horizontal_line(c, r.x, r.x + r.w, r.y, 0x8c8c8c, 1);
    nessc_horizontal_line(c, r.x, r.x + r.w, r.y + 1, 0xf7f7f7, 0.8);
}
void nessc_status_arrow(NesscCanvas c, NesscRect ar, NesscRect bar, int open, int right, int id, int arg) {
    nessc_add_rounded_rect(c, ar, 4);
    if (nessc_is_pressed(id, arg)) nessc_gradient_fill(c, ar, NESSC_GRADIENT2(0xbdbdbd, 0xa5a5a5));
    else if (open) nessc_gradient_fill(c, ar, NESSC_GRADIENT4(0x7aa7ee, 0x4f86e3, 0x3b74dc, 0x2f66d2, 0.5));
    else nessc_gradient_fill(c, ar, NESSC_GRADIENT2(0xf7f7f7, 0xd9d9d9));
    nessc_add_rounded_rect(c, ar, 4);
    nessc_stroke_color(c, open ? 0x2552a8 : 0x8f8f8f, 1);
    nessc_line_width(c, 1);
    nessc_stroke_path(c);
    double ax = ar.x + ar.w / 2, ay = ar.y + ar.h / 2;
    nessc_fill_color(c, open ? 0xffffff : 0x4a4a4a, 1);
    if (right) { nessc_move_to(c, ax + 2.5, ay - 4.5); nessc_line_to(c, ax + 2.5, ay + 4.5); nessc_line_to(c, ax - 3, ay); }
    else { nessc_move_to(c, ax - 4.5, ay + 2.5); nessc_line_to(c, ax + 4.5, ay + 2.5); nessc_line_to(c, ax, ay - 3); }
    nessc_close_path(c);
    nessc_fill_path(c);
    nessc_click_zone(nessc_rect(ar.x - 4, bar.y + 1, ar.w + 8, bar.h - 1), id, arg, 1);
}
void nessc_panel_header(NesscCanvas c, NesscRect h) {
    nessc_gradient_rect(c, h, NESSC_GRADIENT2(0xdedede, 0xbdbdbd));
    nessc_horizontal_line(c, h.x, h.x + h.w, h.y, 0x7b7b7b, 1);
    nessc_horizontal_line(c, h.x, h.x + h.w, h.y + 1, 0xf6f6f6, 0.9);
    nessc_horizontal_line(c, h.x, h.x + h.w, h.y + h.h - 1, 0x8f8f8f, 1);
}
void nessc_panel_fold_button(NesscCanvas c, NesscRect br, int right, int id, int arg) {
    nessc_small_button(c, br, "", id, arg);
    double ax = br.x + br.w / 2, ay = br.y + br.h / 2;
    nessc_fill_color(c, 0x4a4a4a, 1);
    if (right) { nessc_move_to(c, ax - 2.5, ay - 4.5); nessc_line_to(c, ax - 2.5, ay + 4.5); nessc_line_to(c, ax + 3, ay); }
    else { nessc_move_to(c, ax - 4.5, ay - 2.5); nessc_line_to(c, ax + 4.5, ay - 2.5); nessc_line_to(c, ax, ay + 3); }
    nessc_close_path(c);
    nessc_fill_path(c);
}
void nessc_checkbox(NesscCanvas c, double x, double y, int on) {
    NesscRect b = nessc_rect(x, y, 13, 13);
    nessc_access_name(x + 6, y + 6, NESSC_ACCESS_BUTTON, on ? "on" : "off");
    nessc_add_rounded_rect(c, b, 3);
    if (on) nessc_gradient_fill(c, b, NESSC_GRADIENT2(0x6c9ff0, 0x2f66d2));
    else nessc_gradient_fill(c, b, NESSC_GRADIENT2(0xffffff, 0xe6e6e6));
    nessc_add_rounded_rect(c, b, 3);
    nessc_stroke_color(c, on ? 0x2552a8 : 0x8f8f8f, 1);
    nessc_line_width(c, 1);
    nessc_stroke_path(c);
    if (!on) return;
    nessc_stroke_color(c, 0xffffff, 1);
    nessc_line_width(c, 1.8);
    nessc_move_to(c, x + 3, y + 6.5);
    nessc_line_to(c, x + 5.5, y + 9.5);
    nessc_line_to(c, x + 10, y + 3.5);
    nessc_stroke_path(c);
}
void nessc_stat_tile(NesscCanvas c, NesscRect t, const char *label, const char *val, const char *sub) {
    nessc_add_rounded_rect(c, t, 6);
    nessc_fill_color(c, 0xf6f8fb, 1);
    nessc_fill_path(c);
    nessc_add_rounded_rect(c, t, 6);
    nessc_stroke_color(c, 0xe0e4ea, 1);
    nessc_line_width(c, 1);
    nessc_stroke_path(c);
    nessc_draw_text_cut(c, NESSC_FONT_SMALL_BOLD, label, t.x + 8, t.y + 14, t.w - 16, 0x8a94a6, 1);
    nessc_draw_text_cut(c, NESSC_FONT_UI_BOLD, val, t.x + 8, t.y + 32, t.w - 16, 0x1d1d1d, 1);
    nessc_draw_text_cut(c, NESSC_FONT_SMALL, sub, t.x + 8, t.y + 47, t.w - 16, 0x6b7280, 1);
}
void nessc_line_chart(NesscCanvas c, NesscRect r, const char *title, const char *val, const char *peak, const float *d, int cap, int n, int head, double maxv, uint32_t col) {
    nessc_draw_text(c, NESSC_FONT_SMALL_BOLD, title, r.x, r.y + 12, 0x5a6478, 1);
    double tw = nessc_text_width(NESSC_FONT_SMALL_BOLD, title);
    nessc_draw_text(c, NESSC_FONT_UI_BOLD, val, r.x + tw + 8, r.y + 13, 0x1d1d1d, 1);
    double pw = nessc_text_width(NESSC_FONT_SMALL, peak);
    nessc_draw_text(c, NESSC_FONT_SMALL, peak, r.x + r.w - pw, r.y + 12, 0x8a94a6, 1);
    NesscRect g = nessc_rect(r.x, r.y + 20, r.w, r.h - 20);
    nessc_fill_rect(c, g, 0xf6f8fb, 1);
    for (int k = 1; k < 4; k++) nessc_horizontal_line(c, g.x, g.x + g.w, g.y + g.h * k / 4, 0xe3e7ec, 1);
    int m = NESSC_MIN(n, (int)g.w);
    if (m < 2 || maxv <= 0) return;
    for (int pass = 0; pass < 2; pass++) {
        for (int i = 0; i < m; i++) {
            int idx = (head - m + i + cap) % cap;
            double x = g.x + g.w - (m - 1 - i) * (g.w / NESSC_MAX(m - 1, 1)), y = g.y + g.h - NESSC_MIN(1.0, d[idx] / maxv) * (g.h - 2);
            if (!i && !pass) nessc_move_to(c, x, g.y + g.h);
            if (!i && pass) nessc_move_to(c, x, y);
            else nessc_line_to(c, x, y);
        }
        if (pass) break;
        nessc_line_to(c, g.x + g.w, g.y + g.h);
        nessc_close_path(c);
        nessc_fill_color(c, col, 0.18);
        nessc_fill_path(c);
    }
    nessc_stroke_color(c, col, 1);
    nessc_line_width(c, 1.5);
    nessc_stroke_path(c);
}
double nessc_pill(NesscCanvas c, double x, double y, const char *label, int on, int id, int arg, double maxw) {
    double w = NESSC_MIN(nessc_text_width(NESSC_FONT_SMALL_BOLD, label) + 18, NESSC_MAX(40.0, maxw));
    NesscRect r = nessc_rect(x, y, w, 20);
    nessc_add_rounded_rect(c, r, 10);
    if (on) nessc_gradient_fill(c, r, NESSC_GRADIENT4(0x8db2f2, 0x5d8fe7, 0x4479e0, 0x3269d6, 0.5));
    else if (nessc_is_pressed(id, arg)) nessc_gradient_fill(c, r, NESSC_GRADIENT2(0xbdbdbd, 0xa5a5a5));
    else nessc_gradient_fill(c, r, NESSC_GRADIENT2(0xfdfdfd, 0xe4e7eb));
    nessc_stroke_color(c, on ? 0x1f4e9f : 0x9aa3b0, 1);
    nessc_line_width(c, 1);
    nessc_add_rounded_rect(c, r, 10);
    nessc_stroke_path(c);
    nessc_draw_text_cut(c, NESSC_FONT_SMALL_BOLD, label, x + 9, y + 14, w - 16, on ? 0xffffff : 0x3b4352, 1);
    nessc_click_zone(r, id, arg, 1);
    if (on) nessc_access_name(x + w / 2, y + 10, NESSC_ACCESS_BUTTON, "on");
    return x + w + 6;
}
double nessc_badge(NesscCanvas c, const char *s, double x, double y, double maxw, uint32_t bg, uint32_t fg, uint32_t bd, int bold) {
    int f = bold ? NESSC_FONT_SMALL_BOLD : NESSC_FONT_SMALL;
    double w = NESSC_MIN(nessc_text_width(f, s) + 12, maxw);
    if (w < 24) return 0;
    NesscRect p = nessc_rect(x, y, w, 15);
    nessc_add_rounded_rect(c, p, 7.5);
    nessc_fill_color(c, bg, 1);
    nessc_fill_path(c);
    nessc_add_rounded_rect(c, p, 7.5);
    nessc_stroke_color(c, bd, 1);
    nessc_line_width(c, 1);
    nessc_stroke_path(c);
    nessc_draw_text_cut(c, f, s, x + 6, y + 11, w - 12, fg, 1);
    return w;
}
static double pill_w(const char *s, double w) { return NESSC_MIN(nessc_text_width(NESSC_FONT_SMALL_BOLD, s) + 18, w); }
int nessc_pills_rows(const NesscPill *p, int n, double w) {
    int rows = 1;
    double x = 0;
    for (int k = 0; k < n; k++) {
        double pw = pill_w(p[k].s, w);
        if (x > 0 && x + pw > w) { rows++; x = 0; }
        x += pw + 6;
    }
    return rows;
}
double nessc_pills(NesscCanvas c, const NesscPill *p, int n, double x0, double y, double w) {
    double x = x0;
    for (int k = 0; k < n; k++) {
        if (x > x0 && x + pill_w(p[k].s, w) > x0 + w) { x = x0; y += 26; }
        x = nessc_pill(c, x, y, p[k].s, p[k].on, p[k].id, p[k].arg, x0 + w - x);
    }
    return y;
}
NesscReorder nessc_reorder_state;
enum { STRIP_READ = 0x7000 };
void nessc_order_reset(int *o, int n) { for (int i = 0; i < n; i++) o[i] = i; }
int nessc_order_position(const int *o, int n, int id) {
    for (int i = 0; i < n; i++) if (o[i] == id) return i;
    return -1;
}
void nessc_order_move(int *o, int n, int id, int to) {
    int from = nessc_order_position(o, n, id);
    if (from < 0 || to < 0 || to >= n || from == to) return;
    if (from < to) for (int i = from; i < to; i++) o[i] = o[i + 1];
    else for (int i = from; i > to; i--) o[i] = o[i - 1];
    o[to] = id;
}
static int item_of(const NesscClickZone *h, int *strip, const NesscOrder *o) {
    *strip = 0;
    if (h->id == NESSC_ZONE_TAB) { *strip = STRIP_READ; return h->arg; }
    return o && o->of ? o->of(h, strip) : -1;
}
static int read_move(int from, int to);
int nessc_reorder_press(const NesscClickZone *h, double x, const NesscOrder *o) {
    int k = 0, it = h ? item_of(h, &k, o) : -1;
    nessc_reorder_state = (NesscReorder){ it >= 0 ? k : 0, it, 0, x, h ? h->r.y + h->r.h / 2 : 0 };
    return it >= 0;
}
int nessc_reorder_drag(double x, const NesscOrder *o) {
    NesscReorder *d = &nessc_reorder_state;
    if (!d->strip || (!d->live && fabs(x - d->x0) <= 6)) return 0;
    d->live = 1;
    int hi = NESSC_STATE.nhot - 1, k = 0, it;
    while (hi >= 0 && !nessc_rect_contains(NESSC_STATE.hot[hi].r, x, d->y)) hi--;
    it = hi >= 0 ? item_of(&NESSC_STATE.hot[hi], &k, o) : -1;
    if (it < 0 || k != d->strip || it == d->item) return 1;
    int rd = d->strip == STRIP_READ, pt = rd ? it : o->pos(k, it), pd = rd ? d->item : o->pos(k, d->item);
    double cx = NESSC_STATE.hot[hi].r.x + NESSC_STATE.hot[hi].r.w / 2;
    if ((pt > pd && x > cx) || (pt < pd && x < cx)) d->item = rd ? read_move(d->item, it) : o->move(k, d->item, it);
    return 1;
}
int nessc_reorder_release(void) {
    int was = nessc_reorder_state.live;
    nessc_reorder_state = (NesscReorder){ 0 };
    return was;
}
void nessc_reorder_mark(NesscCanvas c, const NesscOrder *o) {
    if (!nessc_reorder_state.live) return;
    for (int i = 0; i < NESSC_STATE.nhot; i++) {
        int k = 0;
        if (item_of(&NESSC_STATE.hot[i], &k, o) != nessc_reorder_state.item || k != nessc_reorder_state.strip) continue;
        nessc_add_rounded_rect(c, NESSC_STATE.hot[i].r, 4);
        nessc_fill_color(c, 0x000000, 0.16);
        nessc_fill_path(c);
    }
}
static double prefix_w(const NesscTextEdit *e, size_t k) {
    char b[2048];
    k = NESSC_MIN(NESSC_MIN(k, e->n), sizeof(b) - 1);
    if (k) memcpy(b, e->s, k);
    b[k] = 0;
    return nessc_text_width(NESSC_FONT_UI, b);
}
static double field_off(NesscRect r, const NesscTextEdit *e) {
    double cw = prefix_w(e, e->caret), room = r.w - 18;
    return cw > room ? cw - room : 0;
}
double nessc_text_field(NesscCanvas c, NesscRect r, const NesscTextEdit *e, const char *placeholder, int focused, int id) {
    nessc_fill_color(c, 0xffffff, 1);
    nessc_add_rounded_rect(c, r, 5);
    nessc_fill_path(c);
    nessc_stroke_color(c, focused ? 0x3b74dc : 0x9aa3b0, 1);
    nessc_line_width(c, focused ? 2 : 1);
    nessc_add_rounded_rect(c, r, 5);
    nessc_stroke_path(c);
    nessc_line_width(c, 1);
    nessc_click_zone(r, id, 0, 1);
    nessc_access_name(r.x + r.w / 2, r.y + r.h / 2, NESSC_ACCESS_FIELD, "");
    double tx = r.x + 8 - field_off(r, e), base = r.y + r.h / 2 + 5;
    nessc_save(c);
    nessc_clip(c, nessc_rect(r.x + 3, r.y, r.w - 6, r.h));
    if (!e->n) nessc_draw_text(c, NESSC_FONT_UI, placeholder, r.x + 8, base, 0x9aa3b0, 1);
    else {
        if (focused && e->anchor != e->caret) {
            double a = tx + prefix_w(e, NESSC_MIN(e->anchor, e->caret)), b = tx + prefix_w(e, NESSC_MAX(e->anchor, e->caret));
            nessc_fill_rect(c, nessc_rect(a, r.y + 4, b - a, r.h - 8), 0xb4d5fe, 1);
        }
        char *t = nessc_malloc(e->n + 1);
        memcpy(t, e->s, e->n);
        t[e->n] = 0;
        nessc_draw_text(c, NESSC_FONT_UI, t, tx, base, 0x1d2330, 1);
        free(t);
    }
    double cx = tx + prefix_w(e, e->caret);
    if (focused) nessc_fill_rect(c, nessc_rect(cx, r.y + 5, 1.5, r.h - 10), 0x1366e0, 1);
    nessc_restore(c);
    return cx;
}
size_t nessc_text_field_index(NesscRect r, const NesscTextEdit *e, double x) {
    double tx = r.x + 8 - field_off(r, e), bd = 1e9;
    size_t best = 0;
    for (size_t i = 0; i <= e->n; i++) {
        if (i < e->n && (e->s[i] & 0xC0) == 0x80) continue;
        double d = fabs(tx + prefix_w(e, i) - x);
        if (d < bd) { bd = d; best = i; }
    }
    return best;
}
static double span_w(const char *s, size_t a, size_t b) {
    char buf[4096];
    size_t n = NESSC_MIN(b > a ? b - a : 0, sizeof(buf) - 1);
    if (n) memcpy(buf, s + a, n);
    buf[n] = 0;
    return nessc_text_width(NESSC_FONT_UI, buf);
}
static char *area_text(const NesscTextEdit *e, const char *marked, size_t *n) {
    size_t ml = marked ? strlen(marked) : 0;
    *n = e->n + ml;
    char *t = nessc_malloc(*n + 1);
    if (e->caret) memcpy(t, e->s, e->caret);
    if (ml) memcpy(t + e->caret, marked, ml);
    if (e->n > e->caret) memcpy(t + e->caret + ml, e->s + e->caret, e->n - e->caret);
    t[*n] = 0;
    return t;
}
int nessc_text_area_lines(const NesscTextEdit *e, const char *marked, double w) {
    size_t n;
    char *t = area_text(e, marked, &n);
    int nl = nessc_wrap(NESSC_FONT_UI, t, n, w - 28);
    free(t);
    return nl;
}
void nessc_text_area(NesscCanvas c, NesscRect r, const NesscTextEdit *e, const char *marked, const char *placeholder, int focused, int maxl, int id, double caret[3]) {
    nessc_click_zone(r, id, 0, 1);
    nessc_access_name(r.x + r.w / 2, r.y + r.h / 2, NESSC_ACCESS_FIELD, "");
    size_t ml = marked ? strlen(marked) : 0, n;
    char *t = area_text(e, marked, &n);
    double x = r.x + 14, ty = r.y + 10;
    int nl = nessc_wrap(NESSC_FONT_UI, t, n, r.w - 28), first = nl > maxl ? nl - maxl : 0;
    if (!n) nessc_draw_text(c, NESSC_FONT_UI, placeholder, x, ty + 13, 0x9aa3b0, 1);
    size_t a = NESSC_MIN(e->anchor, e->caret), b = NESSC_MAX(e->anchor, e->caret), cpos = e->caret + ml;
    if (b > e->caret) b += ml;
    caret[0] = x; caret[1] = ty + 1; caret[2] = NESSC_LINE_HEIGHT - 2;
    for (int i = 0; i < nl; i++) {
        double ly = ty + (i - first) * NESSC_LINE_HEIGHT;
        if (i >= first && focused && a < b && a < nessc_line_ends[i] && b > nessc_line_starts[i]) {
            size_t s0 = NESSC_MAX(a, nessc_line_starts[i]), s1 = NESSC_MIN(b, nessc_line_ends[i]);
            double x0 = x + span_w(t, nessc_line_starts[i], s0), x1 = b > nessc_line_ends[i] ? x + span_w(t, nessc_line_starts[i], nessc_line_ends[i]) + 4 : x + span_w(t, nessc_line_starts[i], s1);
            nessc_fill_rect(c, nessc_rect(x0, ly + 1, x1 - x0, NESSC_LINE_HEIGHT - 2), 0xb4d5fe, 1);
        }
        if (i >= first) nessc_text_line(c, NESSC_FONT_UI, t, nessc_line_starts[i], nessc_line_ends[i], x, ly + 13, 0x1d2330);
        int last = i == nl - 1 || nessc_line_starts[i + 1] > cpos;
        if (cpos >= nessc_line_starts[i] && (cpos < nessc_line_ends[i] || last) && (i == nl - 1 || cpos < nessc_line_starts[i + 1] || nessc_line_starts[i + 1] == nessc_line_ends[i])) {
            caret[0] = x + span_w(t, nessc_line_starts[i], cpos);
            caret[1] = ly + 1;
            if (ml) nessc_horizontal_line(c, caret[0] - nessc_text_width(NESSC_FONT_UI, marked), caret[0], ly + 16, 0x3269d6, 1);
            if (i >= first && focused) nessc_fill_rect(c, nessc_rect(caret[0], caret[1], 1.5, caret[2]), 0x1366e0, 1);
            cpos = (size_t)-1;
        }
    }
    free(t);
}
size_t nessc_text_area_index(NesscRect r, const NesscTextEdit *e, int maxl, double x, double y) {
    if (!e->n) return 0;
    size_t brk[1024];
    int nb;
    nessc_wrap_lines(NESSC_FONT_UI, e->s, e->n, r.w - 28, brk, 1024, &nb);
    int first = nb > maxl ? nb - maxl : 0, li = NESSC_CLAMP(first + (int)floor((y - r.y - 10) / NESSC_LINE_HEIGHT), 0, nb ? nb - 1 : 0);
    size_t s = nb ? brk[li] : 0, end = li + 1 < nb ? brk[li + 1] : e->n, best = s;
    double bd = 1e9;
    for (size_t i = s; i <= end; i++) {
        if (i < e->n && (e->s[i] & 0xC0) == 0x80) continue;
        double d = fabs(r.x + 14 + span_w(e->s, s, i) - x);
        if (d < bd) { bd = d; best = i; }
    }
    return NESSC_MIN(best, e->n);
}
static NesscPane *PP;
static NesscRect PR[8];
static int PN, DI = -1;
static double DX0, DW0;
NesscRect nessc_panes_layout(NesscPane *p, int n, NesscRect area, double min_center, NesscRect *out) {
    double w[8], sum = 0;
    n = NESSC_MIN(n, 8);
    for (int i = 0; i < n; i++) {
        w[i] = p[i].open ? NESSC_CLAMP(p[i].w > 0 ? p[i].w : p[i].def, p[i].min, p[i].max) : 0;
        sum += w[i];
    }
    double over = sum - (area.w - min_center);
    for (int i = n - 1; i >= 0 && over > 0; i--) {
        double d = NESSC_MIN(over, w[i] - NESSC_MIN(w[i], p[i].min));
        w[i] -= d;
        over -= d;
    }
    double lx = area.x, rx = area.x + area.w;
    for (int i = 0; i < n; i++) {
        if (p[i].right) { out[i] = nessc_rect(rx - w[i], area.y, w[i], area.h); rx -= w[i]; }
        else { out[i] = nessc_rect(lx, area.y, w[i], area.h); lx += w[i]; }
        PR[i] = out[i];
    }
    PP = p;
    PN = n;
    return nessc_rect(lx, area.y, rx - lx, area.h);
}
void nessc_panes_draw(NesscCanvas c, NesscRect hdr) {
    double lx = hdr.x, rx = hdr.x + hdr.w;
    for (int i = 0; i < PN; i++) {
        NesscRect r = PR[i];
        if (r.w > 0) {
            double e = PP[i].right ? r.x : r.x + r.w;
            nessc_click_zone(nessc_rect(e - 3, r.y, 6, r.h), NESSC_ZONE_PANE_EDGE, i, 1);
            continue;
        }
        if (PP[i].right) { nessc_header_arrow(c, nessc_rect(rx - 26, hdr.y, 26, hdr.h), 1, "◀", NESSC_ZONE_PANE_REOPEN, i); rx -= 26; }
        else { nessc_header_arrow(c, nessc_rect(lx, hdr.y, 26, hdr.h), 0, "▶", NESSC_ZONE_PANE_REOPEN, i); lx += 26; }
    }
}
double nessc_panes_inset(int right) {
    double w = 0;
    for (int i = 0; i < PN; i++) if (PR[i].w <= 0 && !PP[i].right == !right) w += 26;
    return w;
}
void nessc_pane_header(NesscCanvas c, NesscRect hdr, const char *title, int i) {
    int right = PP && i >= 0 && i < PN && PP[i].right;
    char t[200];
    snprintf(t, sizeof(t), "%s%s", right ? "     " : "", title);
    nessc_section_header(c, hdr, t);
    nessc_header_arrow(c, hdr, !right, right ? "▶" : "◀", NESSC_ZONE_PANE_FOLD, i);
}
int nessc_panes_press(int i, double x, int clicks) {
    if (!PP || i < 0 || i >= PN) return 0;
    if (clicks == 2) { PP[i].w = 0; return 2; }
    DI = i;
    DX0 = x;
    DW0 = PR[i].w;
    NESSC_STATE.drag = NESSC_DRAG_PANE_EDGE;
    return 1;
}
void nessc_panes_drag(double x) {
    if (NESSC_STATE.drag != NESSC_DRAG_PANE_EDGE || !PP || DI < 0) return;
    NesscPane *p = &PP[DI];
    double w = DW0 + (p->right ? DX0 - x : x - DX0);
    p->open = w >= p->min * 0.6;
    if (p->open) p->w = NESSC_CLAMP(w, p->min, p->max);
}
int nessc_panes_release(void) {
    int was = NESSC_STATE.drag == NESSC_DRAG_PANE_EDGE && DI >= 0;
    DI = -1;
    return was;
}
int nessc_panes_cursor(double x, double y) {
    int h = nessc_click_zone_at(x, y);
    return NESSC_STATE.drag == NESSC_DRAG_PANE_EDGE || (h >= 0 && NESSC_STATE.hot[h].id == NESSC_ZONE_PANE_EDGE);
}
NesscReader nessc_reader;
static NesscDocumentText RDOC;
static int tab_of(int doc) {
    for (int i = 0; i < nessc_reader.n; i++) if (nessc_reader.doc[i] == doc) return i;
    return -1;
}
static int kept(int i) { return nessc_reader.keep_on && i >= 0 && i < nessc_reader.n && nessc_reader.doc[i] == nessc_reader.keep; }
void nessc_reader_keep(int doc) {
    NesscReader *R = &nessc_reader;
    R->keep_on = 1;
    R->keep = doc;
    if (tab_of(doc) < 0) {
        if (R->n == (int)NESSC_COUNT_OF(R->doc)) R->n--;
        memmove(R->doc + 1, R->doc, (size_t)R->n * sizeof(R->doc[0]));
        R->doc[0] = doc;
        if (R->n++) for (int h = 0; h < 2; h++) R->cur[h]++;
    }
    R->open = 1;
}
void nessc_reader_show(int doc, int right) {
    NesscReader *R = &nessc_reader;
    int i = tab_of(doc);
    if (i < 0) {
        if (R->n == (int)NESSC_COUNT_OF(R->doc)) nessc_reader_close_tab(kept(0) ? 1 : 0);
        i = R->n;
        R->doc[R->n++] = doc;
    }
    if (!R->open) { R->split = R->focus = 0; R->cur[0] = R->cur[1] = i; R->sy[0] = R->sy[1] = 0; }
    R->open = 1;
    if (right) { nessc_reader_split(i); return; }
    if (R->split && R->cur[!R->focus] == i) R->focus = !R->focus;
    R->cur[R->focus] = i;
    R->sy[R->focus] = 0;
    nessc_selection_clear();
}
void nessc_reader_close_tab(int i) {
    NesscReader *R = &nessc_reader;
    if (i < 0) i = R->cur[R->focus];
    if (i < 0 || i >= R->n || kept(i)) return;
    memmove(R->doc + i, R->doc + i + 1, (size_t)(R->n - i - 1) * sizeof(R->doc[0]));
    R->n--;
    for (int h = 0; h < 2; h++) if (R->cur[h] > i || R->cur[h] >= R->n) R->cur[h] = NESSC_MAX(0, R->cur[h] - 1);
    if (R->n < 2 || R->cur[0] == R->cur[1]) { R->cur[0] = R->cur[R->focus]; R->split = R->focus = 0; }
    if (!R->n) R->open = 0;
    nessc_selection_clear();
}
void nessc_reader_close_others(int keep_tab, int right_only) {
    NesscReader *R = &nessc_reader;
    int d = keep_tab >= 0 && keep_tab < R->n ? R->doc[keep_tab] : -1, any = keep_tab >= 0 && keep_tab < R->n;
    for (int j = R->n - 1; j >= 0; j--) {
        int at = any ? tab_of(d) : -1;
        if (j < R->n && j != at && (!right_only || j > at)) nessc_reader_close_tab(j);
    }
    if (any) { R->cur[R->focus] = tab_of(d); nessc_selection_clear(); }
}
void nessc_reader_split(int i) {
    NesscReader *R = &nessc_reader;
    if (i < 0) {
        if (R->split) { R->cur[0] = R->cur[R->focus]; R->sy[0] = R->sy[R->focus]; R->split = R->focus = 0; }
        return;
    }
    if (i >= R->n || R->n < 2) return;
    if (!R->split) {
        int left = R->cur[R->focus];
        if (left == i) left = R->keep_on && tab_of(R->keep) >= 0 && tab_of(R->keep) != i ? tab_of(R->keep) : (i + 1) % R->n;
        R->sy[0] = left == R->cur[R->focus] ? R->sy[R->focus] : 0;
        R->cur[0] = left;
    } else if (R->cur[0] == i) { R->cur[0] = R->cur[1]; R->sy[0] = R->sy[1]; }
    R->cur[1] = i;
    R->sy[1] = 0;
    R->split = R->focus = 1;
    nessc_selection_clear();
}
int nessc_reader_focus_at(double x, double y) {
    NesscReader *R = &nessc_reader;
    for (int h = 0; R->open && R->split && h < 2; h++)
        if (h != R->focus && nessc_rect_contains(R->half[h], x, y)) { R->focus = h; return 1; }
    return 0;
}
static int read_move(int from, int to) {
    NesscReader *R = &nessc_reader;
    int d = R->doc[from], c0 = R->doc[R->cur[0]], c1 = R->doc[R->cur[1]];
    if (from < to) memmove(R->doc + from, R->doc + from + 1, (size_t)(to - from) * sizeof(R->doc[0]));
    else memmove(R->doc + to + 1, R->doc + to, (size_t)(from - to) * sizeof(R->doc[0]));
    R->doc[to] = d;
    R->cur[0] = tab_of(c0);
    R->cur[1] = tab_of(c1);
    return to;
}
int nessc_reader_menu(int i, double x, double y) {
    NesscReader *R = &nessc_reader;
    if (i < 0 || i >= R->n) return 0;
    char t[256];
    char *const *o = RDOC ? RDOC(R->doc[i], t, sizeof(t)) : NULL;
    int inright = R->split && R->cur[1] == i;
    const char *m[] = { kept(i) ? "!Close" : "Close", R->n > 1 ? "Close Others" : "!Close Others", i + 1 < R->n ? "Close Tabs to the Right" : "!Close Tabs to the Right",
                        "Close All", "-", o && *o ? "Copy" : "!Copy", "-", R->n > 1 && !inright ? "Open in Split" : "!Open in Split", R->split ? "Close Split" : "!Close Split" };
    switch (nessc_popup_menu(m, (int)NESSC_COUNT_OF(m), x, y)) {
    case 0: nessc_reader_close_tab(i); return 1;
    case 1: nessc_reader_close_others(i, 0); return 1;
    case 2: nessc_reader_close_others(i, 1); return 1;
    case 3: nessc_reader_close_others(-1, 0); return 1;
    case 5: nessc_clipboard_set(*o, strlen(*o)); return 1;
    case 7: nessc_reader_split(i); return 1;
    case 8: nessc_reader_split(-1); return 1;
    default: return 0;
    }
}
static void reader_page(NesscCanvas c, NesscRect page, int half, const char *title, char *const *owner) {
    NesscReader *R = &nessc_reader;
    nessc_save(c);
    nessc_clip(c, page);
    nessc_click_zone(page, NESSC_ZONE_TEXT, half, 1);
    double w = NESSC_MIN(page.w - 56, 860.0), x = page.x + (page.w - w) / 2;
    double y = page.y + 18 - R->sy[half], y0 = y;
    if (!R->split) { nessc_draw_text_cut(c, NESSC_FONT_SMALL_BOLD, title, x, y + 12, w, 0x5a6478, 1); y += 22; }
    y = nessc_markdown(c, owner && *owner ? *owner : "(empty)", x, y, w, 0x1d2330, page, owner);
    R->h[half] = y - y0 + 30;
    nessc_selection_draw(c);
    nessc_restore(c);
    nessc_scrollbar(c, page, R->h[half], &R->sy[half]);
}
static const char *reader_tab_name(int i, char *buf, size_t cap) {
    if (RDOC && i >= 0 && i < nessc_reader.n) RDOC(nessc_reader.doc[i], buf, cap);
    return buf;
}
void nessc_reader_draw(NesscCanvas c, NesscRect r, NesscDocumentText doc, NesscPageDraw page) {
    NesscReader *R = &nessc_reader;
    RDOC = doc;
    if (R->n <= 0) { R->open = 0; return; }
    for (int h = 0; h < 2; h++) R->cur[h] = NESSC_CLAMP(R->cur[h], 0, R->n - 1);
    char title[256];
    nessc_fill_rect(c, r, 0xffffff, 1);
    double il = nessc_panes_inset(0), ir = nessc_panes_inset(1);
    NesscRect bar = nessc_rect(r.x, r.y, r.w, 32);
    nessc_tabs(c, nessc_rect(r.x + il, r.y, NESSC_MAX(0.0, r.w - il - ir), 32), bar, R->n, R->cur[R->focus], R->split ? R->cur[!R->focus] : -1,
            R->keep_on ? tab_of(R->keep) : -1, reader_tab_name, NESSC_ZONE_TAB, NESSC_ZONE_TAB_CLOSE);
    nessc_horizontal_line(c, r.x, r.x + r.w, r.y + 31, 0x585858, 1);
    NesscRect pg = nessc_rect(r.x, r.y + 32, r.w, r.h - 32);
    int halves = R->split ? 2 : 1;
    for (int h = 0; h < halves; h++) {
        double hw = pg.w / halves;
        NesscRect hr = nessc_rect(pg.x + h * hw, pg.y, hw - (h + 1 < halves), pg.h);
        R->half[h] = hr;
        int d = R->doc[R->cur[h]];
        char *const *owner = doc(d, title, sizeof(title));
        if (R->split) {
            NesscRect cap = nessc_rect(hr.x, hr.y, hr.w, 22);
            nessc_fill_rect(c, cap, h == R->focus ? 0xdde6f5 : 0xeef0f3, 1);
            nessc_horizontal_line(c, cap.x, cap.x + cap.w, cap.y + 21.5, 0xd6dbe3, 1);
            nessc_close_button(c, nessc_rect(cap.x + 6, cap.y + 4, 14, 14), 1, NESSC_ZONE_HALF_CLOSE, h);
            nessc_draw_text_cut(c, NESSC_FONT_SMALL_BOLD, title, cap.x + 26, cap.y + 15, cap.w - 36, h == R->focus ? 0x1f4e9f : 0x5a6478, 1);
            hr = nessc_rect(hr.x, hr.y + 22, hr.w, hr.h - 22);
        }
        if (!page || !page(c, hr, d)) reader_page(c, hr, h, title, owner);
    }
    if (R->split) nessc_vertical_line(c, pg.x + pg.w / 2 - 0.5, pg.y, pg.y + pg.h, 0x9aa3b0, 1);
}
int nessc_handle_click(int id, int arg) {
    switch (id) {
    case NESSC_ZONE_CODE_COPY: { const char *s; size_t n; if (nessc_markdown_code(arg, &s, &n)) nessc_clipboard_set(s, n); return 1; }
    case NESSC_ZONE_PANE_REOPEN: if (PP && arg >= 0 && arg < PN) PP[arg].open = 1; return 1;
    case NESSC_ZONE_PANE_FOLD: if (PP && arg >= 0 && arg < PN) PP[arg].open = 0; return 1;
    case NESSC_ZONE_TAB: if (arg >= 0 && arg < nessc_reader.n) nessc_reader_show(nessc_reader.doc[arg], 0); return 1;
    case NESSC_ZONE_TAB_CLOSE: nessc_reader_close_tab(arg); return 1;
    case NESSC_ZONE_HALF_CLOSE: nessc_reader.focus = !arg; nessc_reader_split(-1); return 1;
    case NESSC_ZONE_PANE_EDGE: case NESSC_ZONE_TEXT: return 1;
    default: return 0;
    }
}
void nessc_hint(NesscCanvas c, NesscRect r, const char *label) {
    nessc_add_rounded_rect(c, r, 4); nessc_gradient_fill(c, r, NESSC_GRADIENT2(0xf2f4f7, 0xe3e7ed));
    nessc_add_rounded_rect(c, r, 4);
    nessc_stroke_color(c, 0xcdd3dc, 1);
    nessc_line_width(c, 1);
    nessc_stroke_path(c);
    double tw = NESSC_MIN(nessc_text_width(NESSC_FONT_SMALL, label), r.w - 4);
    nessc_draw_text_cut(c, NESSC_FONT_SMALL, label, r.x + (r.w - tw) / 2, r.y + r.h / 2 + 4, r.w - 4, 0x6b7585, 1);
}
void nessc_bulb(NesscCanvas c, NesscRect r) {
    double cx = r.x + r.w / 2, rd = NESSC_MIN(r.w * 0.45, r.h * 0.3), cy = r.y + rd + 1.5;
    NesscRect g = nessc_rect(cx - rd, cy - rd, rd * 2, rd * 2);
    nessc_save(c);
    nessc_add_ellipse(c, g);
    nessc_clip_path(c);
    nessc_gradient_rect(c, g, NESSC_GRADIENT2(0xfff3a6, 0xf0b81c));
    nessc_restore(c);
    nessc_stroke_color(c, 0xb07d00, 1);
    nessc_line_width(c, 1);
    nessc_stroke_ellipse(c, g);
    nessc_fill_color(c, 0x8a8f9a, 1);
    nessc_add_rect(c, nessc_rect(cx - rd * 0.55, cy + rd + 0.5, rd * 1.1, 1.6));
    nessc_add_rect(c, nessc_rect(cx - rd * 0.4, cy + rd + 2.6, rd * 0.8, 1.4));
    nessc_fill_path(c);
}
double nessc_counts(NesscCanvas c, double right, double y, int err, int warn, int ok, int id, int arg) {
    char e[24], w[24];
    snprintf(e, sizeof(e), "%d", err);
    snprintf(w, sizeof(w), "%d", warn);
    double we = err ? nessc_text_width(NESSC_FONT_SMALL_BOLD, e) + 16 : 0, ww = warn ? nessc_text_width(NESSC_FONT_SMALL_BOLD, w) + 16 : 0;
    double wd = !err && !warn ? (ok ? 22 : 0) : we + ww + (err && warn ? 4 : 0) + 12;
    if (wd <= 0) return 0;
    NesscRect r = nessc_rect(right - wd, y, wd, 18);
    nessc_save(c);
    nessc_shadow(c, 0, 1, 3, 0x000000, 0.18);
    nessc_add_rounded_rect(c, r, 9);
    nessc_fill_color(c, 0xffffff, 0.92);
    nessc_fill_path(c);
    nessc_restore(c);
    nessc_add_rounded_rect(c, r, 9); nessc_gradient_fill(c, r, NESSC_GRADIENT2(0xfbfbfc, 0xeceef2));
    nessc_add_rounded_rect(c, r, 9);
    nessc_stroke_color(c, nessc_is_pressed(id, arg) ? 0x7f8a9c : 0xc3c9d2, 1);
    nessc_line_width(c, 1);
    nessc_stroke_path(c);
    double x = r.x + 6;
    if (!err && !warn) nessc_draw_text(c, NESSC_FONT_SMALL_BOLD, "✓", r.x + 6, y + 13, 0x2a8a1f, 1);
    if (err) { nessc_draw_text(c, NESSC_FONT_SMALL_BOLD, "✕", x, y + 13, 0xd0342c, 1); nessc_draw_text(c, NESSC_FONT_SMALL_BOLD, e, x + 12, y + 13, 0x5a2420, 1); x += we + 4; }
    if (warn) { nessc_draw_text(c, NESSC_FONT_SMALL_BOLD, "⚠", x, y + 13, 0xc98a00, 1); nessc_draw_text(c, NESSC_FONT_SMALL_BOLD, w, x + 13, y + 13, 0x5a4410, 1); }
    nessc_click_zone(r, id, arg, 1);
    return wd;
}
double nessc_ease(double *off, double *t0, double ms) {
    if (*off == 0) return 0;
    double t = (nessc_now_ms() - *t0) / ms;
    if (t >= 1) { *off = 0; return 0; }
    double k = 1 - t;
    return *off * k * k * k;
}
