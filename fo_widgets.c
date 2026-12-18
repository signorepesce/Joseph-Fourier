#include "fo_core.h"
int fo_markdown_code(int i, const char **s, size_t *n);
int fo_click_zone_at(double x, double y) {
    for (int i = FO_STATE.nhot - 1; i >= 0; i--) if (FO_STATE.hot[i].enabled && fo_rect_contains(FO_STATE.hot[i].r, x, y)) return i;
    return -1;
}
void fo_progress_bar(CGContextRef c, FoRect r, double frac) {
    CGPathRef p = fo_rounded_rect(r, r.h / 2);
    fo_fill_color(c, 0xdfe3e8, 1);
    CGContextAddPath(c, p);
    CGContextFillPath(c);
    CGPathRelease(p);
    if (frac <= 0) return;
    FoRect f = fo_rect(r.x, r.y, FO_MAX(r.h, r.w * FO_MIN(frac, 1.0)), r.h);
    CGPathRef q = fo_rounded_rect(f, r.h / 2);
    fo_gradient_path(c, q, f, FO_GRADIENT2(0x6a9cf0, 0x3269d6));
    CGPathRelease(q);
}
void fo_list_row(CGContextRef c, FoRect r, int sel, int kind) {
    if (sel) {
        fo_gradient_rect(c, r, FO_GRADIENT2(0x3f97f3, 0x1366e0));
        if (kind == FO_ROW_SIDEBAR) fo_horizontal_line(c, r.x, r.x + r.w, r.y, 0x2b7de0, 1);
    } else if (kind == FO_ROW_RULED) fo_horizontal_line(c, r.x, r.x + r.w, r.y + r.h - 1, 0xe3e3e3, 1);
}
void fo_list_heading(CGContextRef c, double x, double y, double w, const char *title) { fo_draw_text_cut(c, FO_FONT_SMALL_BOLD, title, x, y + 12, w, 0x8a93a3, 1); }
void fo_list_item(CGContextRef c, FoRect r, const char *title, int sel, int id, int arg) {
    if (sel) { CGPathRef p = fo_rounded_rect(r, 5); fo_fill_color(c, 0xdde6f5, 1); CGContextAddPath(c, p); CGContextFillPath(c); CGPathRelease(p); }
    fo_click_zone(r, id, arg, 1);
    fo_draw_text_cut(c, FO_FONT_SMALL_BOLD, title, r.x + 8, r.y + r.h / 2 + 4, r.w - 16, sel ? 0x1f4e9f : 0x3b4352, 1);
}
void fo_close_button(CGContextRef c, FoRect cr, int show, int id, int arg) {
    int pr = fo_is_pressed(id, arg);
    if (show || pr) {
        fo_fill_color(c, 0x8a8a8a, pr ? 1 : 0.55);
        CGContextFillEllipseInRect(c, CGRectMake(cr.x, cr.y, cr.w, cr.h));
        fo_stroke_color(c, 0xffffff, 1);
        CGContextSetLineWidth(c, 1.5);
        double a = cr.w * 0.32, b = cr.w * 0.68;
        CGContextMoveToPoint(c, cr.x + a, cr.y + a); CGContextAddLineToPoint(c, cr.x + b, cr.y + b);
        CGContextMoveToPoint(c, cr.x + b, cr.y + a); CGContextAddLineToPoint(c, cr.x + a, cr.y + b);
        CGContextStrokePath(c);
    }
    fo_click_zone(cr, id, arg, 1);
}
void fo_tabs(CGContextRef c, FoRect r, FoRect bg, int n, int cur, int other, int keep, FoTabName name, int hot_tab, int hot_close) {
    if (r.h <= 0 || r.w <= 0) return;
    fo_gradient_rect(c, bg, 3, (const uint32_t[]){ 0xebebeb, 0xd3d3d3, 0xb3b3b3 }, (const CGFloat[]){ 0, 0.55, 1 });
    fo_horizontal_line(c, r.x, r.x + r.w, r.y + r.h - 1, 0x585858, 1);
    fo_horizontal_line(c, r.x, r.x + r.w, bg.y, 0xf7f7f7, 1);
    double tw = FO_CLAMP((r.w - 8) / FO_MAX(1, n), 90, 180);
    double x = r.x;
    int vis = FO_MAX(1, (int)((r.w - 8) / tw)), first = cur >= vis ? cur - vis + 1 : 0;
    CGContextSaveGState(c);
    CGContextClipToRect(c, fo_cgrect(r));
    for (int i = first; i < n; i++) {
        if (x > r.x + r.w) break;
        FoRect t = fo_rect(x, r.y + 4, tw, r.h - 4);
        int act = i == cur, oth = i == other && !act;
        if (oth) {
            fo_gradient_rect(c, fo_rect(t.x, t.y, t.w, t.h), FO_GRADIENT2(0xe2e2e2, 0xd0d0d0));
            fo_vertical_line(c, t.x, t.y, t.y + t.h, 0xa6a6a6, 1);
            fo_vertical_line(c, t.x + t.w - 1, t.y, t.y + t.h, 0xa6a6a6, 1);
        } else if (act) {
            CGPathRef tp = fo_rounded_rect(fo_rect(t.x, t.y, t.w, t.h + 6), 5);
            fo_gradient_path(c, tp, t, FO_GRADIENT2(0xfbfbfb, 0xf4f4f4));
            CGContextAddPath(c, tp);
            fo_stroke_color(c, 0x8a8a8a, 1);
            CGContextSetLineWidth(c, 1);
            CGContextStrokePath(c);
            CGPathRelease(tp);
        } else {
            fo_vertical_line(c, t.x + t.w - 1, t.y + 5, t.y + t.h - 5, 0x9d9d9d, 1);
            fo_vertical_line(c, t.x + t.w, t.y + 5, t.y + t.h - 5, 0xe0e0e0, 0.8);
        }
        char buf[300];
        buf[0] = 0;
        const char *nm = name(i, buf, sizeof(buf));
        double lw = FO_MIN(fo_text_width(FO_FONT_SMALL_BOLD, nm), tw - 34);
        double lx = t.x + (t.w - lw) / 2 + 4;
        fo_draw_text_embossed(c, FO_FONT_SMALL_BOLD, nm, lx, t.y + t.h / 2 + 4, tw - 34, act ? 0x2f2f2f : 0x505050, 0xffffff, 0.75, 1);
        FoRect cr = fo_rect(t.x + 7, t.y + (t.h - 14) / 2, 14, 14), th = t;
        if (th.x + th.w > r.x + r.w) th.w = FO_MAX(0.0, r.x + r.w - th.x);
        fo_click_zone(th, hot_tab, i, 1);
        if (i != keep && cr.x + cr.w <= r.x + r.w) fo_close_button(c, cr, act, hot_close, i);
        x += tw;
    }
    CGContextRestoreGState(c);
}
void fo_header_arrow(CGContextRef c, FoRect hdr, int at_right, const char *glyph, int id, int arg) {
    fo_draw_text(c, FO_FONT_UI_BOLD, glyph, at_right ? hdr.x + hdr.w - 20 : hdr.x + 8, hdr.y + hdr.h / 2 + 5, 0x3b74dc, 1);
    fo_click_zone(fo_rect(at_right ? hdr.x + hdr.w - 26 : hdr.x, hdr.y, 26, hdr.h), id, arg, 1);
}
void fo_status_bar(CGContextRef c, FoRect r) {
    fo_gradient_rect(c, r, FO_GRADIENT2(0xe4e4e4, 0xc5c5c5));
    fo_horizontal_line(c, r.x, r.x + r.w, r.y, 0x8c8c8c, 1);
    fo_horizontal_line(c, r.x, r.x + r.w, r.y + 1, 0xf7f7f7, 0.8);
}
void fo_status_arrow(CGContextRef c, FoRect ar, FoRect bar, int open, int right, int id, int arg) {
    CGPathRef ap = fo_rounded_rect(ar, 4);
    if (fo_is_pressed(id, arg)) fo_gradient_path(c, ap, ar, FO_GRADIENT2(0xbdbdbd, 0xa5a5a5));
    else if (open) fo_gradient_path(c, ap, ar, FO_GRADIENT4(0x7aa7ee, 0x4f86e3, 0x3b74dc, 0x2f66d2, 0.5));
    else fo_gradient_path(c, ap, ar, FO_GRADIENT2(0xf7f7f7, 0xd9d9d9));
    CGContextAddPath(c, ap);
    fo_stroke_color(c, open ? 0x2552a8 : 0x8f8f8f, 1);
    CGContextSetLineWidth(c, 1);
    CGContextStrokePath(c);
    CGPathRelease(ap);
    double ax = ar.x + ar.w / 2, ay = ar.y + ar.h / 2;
    fo_fill_color(c, open ? 0xffffff : 0x4a4a4a, 1);
    if (right) { CGContextMoveToPoint(c, ax + 2.5, ay - 4.5); CGContextAddLineToPoint(c, ax + 2.5, ay + 4.5); CGContextAddLineToPoint(c, ax - 3, ay); }
    else { CGContextMoveToPoint(c, ax - 4.5, ay + 2.5); CGContextAddLineToPoint(c, ax + 4.5, ay + 2.5); CGContextAddLineToPoint(c, ax, ay - 3); }
    CGContextClosePath(c);
    CGContextFillPath(c);
    fo_click_zone(fo_rect(ar.x - 4, bar.y + 1, ar.w + 8, bar.h - 1), id, arg, 1);
}
void fo_panel_header(CGContextRef c, FoRect h) {
    fo_gradient_rect(c, h, FO_GRADIENT2(0xdedede, 0xbdbdbd));
    fo_horizontal_line(c, h.x, h.x + h.w, h.y, 0x7b7b7b, 1);
    fo_horizontal_line(c, h.x, h.x + h.w, h.y + 1, 0xf6f6f6, 0.9);
    fo_horizontal_line(c, h.x, h.x + h.w, h.y + h.h - 1, 0x8f8f8f, 1);
}
void fo_panel_fold_button(CGContextRef c, FoRect br, int right, int id, int arg) {
    fo_small_button(c, br, "", id, arg);
    double ax = br.x + br.w / 2, ay = br.y + br.h / 2;
    fo_fill_color(c, 0x4a4a4a, 1);
    if (right) { CGContextMoveToPoint(c, ax - 2.5, ay - 4.5); CGContextAddLineToPoint(c, ax - 2.5, ay + 4.5); CGContextAddLineToPoint(c, ax + 3, ay); }
    else { CGContextMoveToPoint(c, ax - 4.5, ay - 2.5); CGContextAddLineToPoint(c, ax + 4.5, ay - 2.5); CGContextAddLineToPoint(c, ax, ay + 3); }
    CGContextClosePath(c);
    CGContextFillPath(c);
}
void fo_checkbox(CGContextRef c, double x, double y, int on) {
    FoRect b = fo_rect(x, y, 13, 13);
    CGPathRef p = fo_rounded_rect(b, 3);
    if (on) fo_gradient_path(c, p, b, FO_GRADIENT2(0x6c9ff0, 0x2f66d2));
    else fo_gradient_path(c, p, b, FO_GRADIENT2(0xffffff, 0xe6e6e6));
    CGContextAddPath(c, p);
    fo_stroke_color(c, on ? 0x2552a8 : 0x8f8f8f, 1);
    CGContextSetLineWidth(c, 1);
    CGContextStrokePath(c);
    CGPathRelease(p);
    if (!on) return;
    fo_stroke_color(c, 0xffffff, 1);
    CGContextSetLineWidth(c, 1.8);
    CGContextMoveToPoint(c, x + 3, y + 6.5);
    CGContextAddLineToPoint(c, x + 5.5, y + 9.5);
    CGContextAddLineToPoint(c, x + 10, y + 3.5);
    CGContextStrokePath(c);
}
void fo_stat_tile(CGContextRef c, FoRect t, const char *label, const char *val, const char *sub) {
    CGPathRef p = fo_rounded_rect(t, 6);
    CGContextAddPath(c, p);
    fo_fill_color(c, 0xf6f8fb, 1);
    CGContextFillPath(c);
    CGContextAddPath(c, p);
    fo_stroke_color(c, 0xe0e4ea, 1);
    CGContextSetLineWidth(c, 1);
    CGContextStrokePath(c);
    CGPathRelease(p);
    fo_draw_text_cut(c, FO_FONT_SMALL_BOLD, label, t.x + 8, t.y + 14, t.w - 16, 0x8a94a6, 1);
    fo_draw_text_cut(c, FO_FONT_UI_BOLD, val, t.x + 8, t.y + 32, t.w - 16, 0x1d1d1d, 1);
    fo_draw_text_cut(c, FO_FONT_SMALL, sub, t.x + 8, t.y + 47, t.w - 16, 0x6b7280, 1);
}
void fo_line_chart(CGContextRef c, FoRect r, const char *title, const char *val, const char *peak, const float *d, int cap, int n, int head, double maxv, uint32_t col) {
    fo_draw_text(c, FO_FONT_SMALL_BOLD, title, r.x, r.y + 12, 0x5a6478, 1);
    double tw = fo_text_width(FO_FONT_SMALL_BOLD, title);
    fo_draw_text(c, FO_FONT_UI_BOLD, val, r.x + tw + 8, r.y + 13, 0x1d1d1d, 1);
    double pw = fo_text_width(FO_FONT_SMALL, peak);
    fo_draw_text(c, FO_FONT_SMALL, peak, r.x + r.w - pw, r.y + 12, 0x8a94a6, 1);
    FoRect g = fo_rect(r.x, r.y + 20, r.w, r.h - 20);
    fo_fill_rect(c, g, 0xf6f8fb, 1);
    for (int k = 1; k < 4; k++) fo_horizontal_line(c, g.x, g.x + g.w, g.y + g.h * k / 4, 0xe3e7ec, 1);
    int m = FO_MIN(n, (int)g.w);
    if (m < 2 || maxv <= 0) return;
    CGMutablePathRef p = CGPathCreateMutable();
    for (int i = 0; i < m; i++) {
        int idx = (head - m + i + cap) % cap;
        double x = g.x + g.w - (m - 1 - i) * (g.w / FO_MAX(m - 1, 1)) , y = g.y + g.h - FO_MIN(1.0, d[idx] / maxv) * (g.h - 2);
        if (!i) CGPathMoveToPoint(p, NULL, x, g.y + g.h);
        CGPathAddLineToPoint(p, NULL, x, y);
    }
    CGPathAddLineToPoint(p, NULL, g.x + g.w, g.y + g.h);
    CGPathCloseSubpath(p);
    CGContextAddPath(c, p);
    fo_fill_color(c, col, 0.18);
    CGContextFillPath(c);
    CGMutablePathRef q = CGPathCreateMutable();
    for (int i = 0; i < m; i++) {
        int idx = (head - m + i + cap) % cap;
        double x = g.x + g.w - (m - 1 - i) * (g.w / FO_MAX(m - 1, 1)), y = g.y + g.h - FO_MIN(1.0, d[idx] / maxv) * (g.h - 2);
        if (!i) CGPathMoveToPoint(q, NULL, x, y);
        else CGPathAddLineToPoint(q, NULL, x, y);
    }
    CGContextAddPath(c, q);
    fo_stroke_color(c, col, 1);
    CGContextSetLineWidth(c, 1.5);
    CGContextStrokePath(c);
    CGPathRelease(p);
    CGPathRelease(q);
}
double fo_pill(CGContextRef c, double x, double y, const char *label, int on, int id, int arg, double maxw) {
    double w = FO_MIN(fo_text_width(FO_FONT_SMALL_BOLD, label) + 18, FO_MAX(40.0, maxw));
    FoRect r = fo_rect(x, y, w, 20);
    CGPathRef p = fo_rounded_rect(r, 10);
    if (on) fo_gradient_path(c, p, r, FO_GRADIENT4(0x8db2f2, 0x5d8fe7, 0x4479e0, 0x3269d6, 0.5));
    else if (fo_is_pressed(id, arg)) fo_gradient_path(c, p, r, FO_GRADIENT2(0xbdbdbd, 0xa5a5a5));
    else fo_gradient_path(c, p, r, FO_GRADIENT2(0xfdfdfd, 0xe4e7eb));
    fo_stroke_color(c, on ? 0x1f4e9f : 0x9aa3b0, 1);
    CGContextSetLineWidth(c, 1);
    CGContextAddPath(c, p);
    CGContextStrokePath(c);
    CGPathRelease(p);
    fo_draw_text_cut(c, FO_FONT_SMALL_BOLD, label, x + 9, y + 14, w - 16, on ? 0xffffff : 0x3b4352, 1);
    fo_click_zone(r, id, arg, 1);
    return x + w + 6;
}
double fo_badge(CGContextRef c, const char *s, double x, double y, double maxw, uint32_t bg, uint32_t fg, uint32_t bd, int bold) {
    int f = bold ? FO_FONT_SMALL_BOLD : FO_FONT_SMALL;
    double w = FO_MIN(fo_text_width(f, s) + 12, maxw);
    if (w < 24) return 0;
    FoRect p = fo_rect(x, y, w, 15);
    CGPathRef pp = fo_rounded_rect(p, 7.5);
    CGContextAddPath(c, pp);
    fo_fill_color(c, bg, 1);
    CGContextFillPath(c);
    CGContextAddPath(c, pp);
    fo_stroke_color(c, bd, 1);
    CGContextSetLineWidth(c, 1);
    CGContextStrokePath(c);
    CGPathRelease(pp);
    fo_draw_text_cut(c, f, s, x + 6, y + 11, w - 12, fg, 1);
    return w;
}
static double pill_w(const char *s, double w) { return FO_MIN(fo_text_width(FO_FONT_SMALL_BOLD, s) + 18, w); }
int fo_pills_rows(const FoPill *p, int n, double w) {
    int rows = 1;
    double x = 0;
    for (int k = 0; k < n; k++) {
        double pw = pill_w(p[k].s, w);
        if (x > 0 && x + pw > w) { rows++; x = 0; }
        x += pw + 6;
    }
    return rows;
}
double fo_pills(CGContextRef c, const FoPill *p, int n, double x0, double y, double w) {
    double x = x0;
    for (int k = 0; k < n; k++) {
        if (x > x0 && x + pill_w(p[k].s, w) > x0 + w) { x = x0; y += 26; }
        x = fo_pill(c, x, y, p[k].s, p[k].on, p[k].id, p[k].arg, x0 + w - x);
    }
    return y;
}
FoReorder fo_reorder_state;
enum { STRIP_READ = 0x7000 };
void fo_order_reset(int *o, int n) { for (int i = 0; i < n; i++) o[i] = i; }
int fo_order_position(const int *o, int n, int id) {
    for (int i = 0; i < n; i++) if (o[i] == id) return i;
    return -1;
}
void fo_order_move(int *o, int n, int id, int to) {
    int from = fo_order_position(o, n, id);
    if (from < 0 || to < 0 || to >= n || from == to) return;
    if (from < to) for (int i = from; i < to; i++) o[i] = o[i + 1];
    else for (int i = from; i > to; i--) o[i] = o[i - 1];
    o[to] = id;
}
static int item_of(const FoClickZone *h, int *strip, const FoOrder *o) {
    *strip = 0;
    if (h->id == FO_ZONE_TAB) { *strip = STRIP_READ; return h->arg; }
    return o && o->of ? o->of(h, strip) : -1;
}
static int read_move(int from, int to);
int fo_reorder_press(const FoClickZone *h, double x, const FoOrder *o) {
    int k = 0, it = h ? item_of(h, &k, o) : -1;
    fo_reorder_state = (FoReorder){ it >= 0 ? k : 0, it, 0, x, h ? h->r.y + h->r.h / 2 : 0 };
    return it >= 0;
}
int fo_reorder_drag(double x, const FoOrder *o) {
    FoReorder *d = &fo_reorder_state;
    if (!d->strip || (!d->live && fabs(x - d->x0) <= 6)) return 0;
    d->live = 1;
    int hi = FO_STATE.nhot - 1, k = 0, it;
    while (hi >= 0 && !fo_rect_contains(FO_STATE.hot[hi].r, x, d->y)) hi--;
    it = hi >= 0 ? item_of(&FO_STATE.hot[hi], &k, o) : -1;
    if (it < 0 || k != d->strip || it == d->item) return 1;
    int rd = d->strip == STRIP_READ, pt = rd ? it : o->pos(k, it), pd = rd ? d->item : o->pos(k, d->item);
    double cx = FO_STATE.hot[hi].r.x + FO_STATE.hot[hi].r.w / 2;
    if ((pt > pd && x > cx) || (pt < pd && x < cx)) d->item = rd ? read_move(d->item, it) : o->move(k, d->item, it);
    return 1;
}
int fo_reorder_release(void) {
    int was = fo_reorder_state.live;
    fo_reorder_state = (FoReorder){ 0 };
    return was;
}
void fo_reorder_mark(CGContextRef c, const FoOrder *o) {
    if (!fo_reorder_state.live) return;
    for (int i = 0; i < FO_STATE.nhot; i++) {
        int k = 0;
        if (item_of(&FO_STATE.hot[i], &k, o) != fo_reorder_state.item || k != fo_reorder_state.strip) continue;
        CGPathRef p = fo_rounded_rect(FO_STATE.hot[i].r, 4);
        CGContextAddPath(c, p);
        fo_fill_color(c, 0x000000, 0.16);
        CGContextFillPath(c);
        CGPathRelease(p);
    }
}
static double prefix_w(const FoTextEdit *e, size_t k) {
    char b[2048];
    k = FO_MIN(FO_MIN(k, e->n), sizeof(b) - 1);
    if (k) memcpy(b, e->s, k);
    b[k] = 0;
    return fo_text_width(FO_FONT_UI, b);
}
static double field_off(FoRect r, const FoTextEdit *e) {
    double cw = prefix_w(e, e->caret), room = r.w - 18;
    return cw > room ? cw - room : 0;
}
double fo_text_field(CGContextRef c, FoRect r, const FoTextEdit *e, const char *placeholder, int focused, int id) {
    CGPathRef p = fo_rounded_rect(r, 5);
    fo_fill_color(c, 0xffffff, 1);
    CGContextAddPath(c, p);
    CGContextFillPath(c);
    fo_stroke_color(c, focused ? 0x3b74dc : 0x9aa3b0, 1);
    CGContextSetLineWidth(c, focused ? 2 : 1);
    CGContextAddPath(c, p);
    CGContextStrokePath(c);
    CGContextSetLineWidth(c, 1);
    CGPathRelease(p);
    fo_click_zone(r, id, 0, 1);
    double tx = r.x + 8 - field_off(r, e), base = r.y + r.h / 2 + 5;
    CGContextSaveGState(c);
    CGContextClipToRect(c, fo_cgrect(fo_rect(r.x + 3, r.y, r.w - 6, r.h)));
    if (!e->n) fo_draw_text(c, FO_FONT_UI, placeholder, r.x + 8, base, 0x9aa3b0, 1);
    else {
        if (focused && e->anchor != e->caret) {
            double a = tx + prefix_w(e, FO_MIN(e->anchor, e->caret)), b = tx + prefix_w(e, FO_MAX(e->anchor, e->caret));
            fo_fill_rect(c, fo_rect(a, r.y + 4, b - a, r.h - 8), 0xb4d5fe, 1);
        }
        char *t = fo_malloc(e->n + 1);
        memcpy(t, e->s, e->n);
        t[e->n] = 0;
        fo_draw_text(c, FO_FONT_UI, t, tx, base, 0x1d2330, 1);
        free(t);
    }
    double cx = tx + prefix_w(e, e->caret);
    if (focused) fo_fill_rect(c, fo_rect(cx, r.y + 5, 1.5, r.h - 10), 0x1366e0, 1);
    CGContextRestoreGState(c);
    return cx;
}
size_t fo_text_field_index(FoRect r, const FoTextEdit *e, double x) {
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
    size_t n = FO_MIN(b > a ? b - a : 0, sizeof(buf) - 1);
    if (n) memcpy(buf, s + a, n);
    buf[n] = 0;
    return fo_text_width(FO_FONT_UI, buf);
}
static char *area_text(const FoTextEdit *e, const char *marked, size_t *n) {
    size_t ml = marked ? strlen(marked) : 0;
    *n = e->n + ml;
    char *t = fo_malloc(*n + 1);
    if (e->caret) memcpy(t, e->s, e->caret);
    if (ml) memcpy(t + e->caret, marked, ml);
    if (e->n > e->caret) memcpy(t + e->caret + ml, e->s + e->caret, e->n - e->caret);
    t[*n] = 0;
    return t;
}
int fo_text_area_lines(const FoTextEdit *e, const char *marked, double w) {
    size_t n;
    char *t = area_text(e, marked, &n);
    int nl = fo_wrap(FO_FONT_UI, t, n, w - 28);
    free(t);
    return nl;
}
void fo_text_area(CGContextRef c, FoRect r, const FoTextEdit *e, const char *marked, const char *placeholder, int focused, int maxl, int id, double caret[3]) {
    fo_click_zone(r, id, 0, 1);
    size_t ml = marked ? strlen(marked) : 0, n;
    char *t = area_text(e, marked, &n);
    double x = r.x + 14, ty = r.y + 10;
    int nl = fo_wrap(FO_FONT_UI, t, n, r.w - 28), first = nl > maxl ? nl - maxl : 0;
    if (!n) fo_draw_text(c, FO_FONT_UI, placeholder, x, ty + 13, 0x9aa3b0, 1);
    size_t a = FO_MIN(e->anchor, e->caret), b = FO_MAX(e->anchor, e->caret), cpos = e->caret + ml;
    if (b > e->caret) b += ml;
    caret[0] = x; caret[1] = ty + 1; caret[2] = FO_LINE_HEIGHT - 2;
    for (int i = 0; i < nl; i++) {
        double ly = ty + (i - first) * FO_LINE_HEIGHT;
        if (i >= first && focused && a < b && a < fo_line_ends[i] && b > fo_line_starts[i]) {
            size_t s0 = FO_MAX(a, fo_line_starts[i]), s1 = FO_MIN(b, fo_line_ends[i]);
            double x0 = x + span_w(t, fo_line_starts[i], s0), x1 = b > fo_line_ends[i] ? x + span_w(t, fo_line_starts[i], fo_line_ends[i]) + 4 : x + span_w(t, fo_line_starts[i], s1);
            fo_fill_rect(c, fo_rect(x0, ly + 1, x1 - x0, FO_LINE_HEIGHT - 2), 0xb4d5fe, 1);
        }
        if (i >= first) fo_text_line(c, FO_FONT_UI, t, fo_line_starts[i], fo_line_ends[i], x, ly + 13, 0x1d2330);
        int last = i == nl - 1 || fo_line_starts[i + 1] > cpos;
        if (cpos >= fo_line_starts[i] && (cpos < fo_line_ends[i] || last) && (i == nl - 1 || cpos < fo_line_starts[i + 1] || fo_line_starts[i + 1] == fo_line_ends[i])) {
            caret[0] = x + span_w(t, fo_line_starts[i], cpos);
            caret[1] = ly + 1;
            if (ml) fo_horizontal_line(c, caret[0] - fo_text_width(FO_FONT_UI, marked), caret[0], ly + 16, 0x3269d6, 1);
            if (i >= first && focused) fo_fill_rect(c, fo_rect(caret[0], caret[1], 1.5, caret[2]), 0x1366e0, 1);
            cpos = (size_t)-1;
        }
    }
    free(t);
}
size_t fo_text_area_index(FoRect r, const FoTextEdit *e, int maxl, double x, double y) {
    if (!e->n) return 0;
    size_t brk[1024];
    int nb;
    fo_wrap_lines(FO_FONT_UI, e->s, e->n, r.w - 28, brk, 1024, &nb);
    int first = nb > maxl ? nb - maxl : 0, li = FO_CLAMP(first + (int)floor((y - r.y - 10) / FO_LINE_HEIGHT), 0, nb ? nb - 1 : 0);
    size_t s = nb ? brk[li] : 0, end = li + 1 < nb ? brk[li + 1] : e->n, best = s;
    double bd = 1e9;
    for (size_t i = s; i <= end; i++) {
        if (i < e->n && (e->s[i] & 0xC0) == 0x80) continue;
        double d = fabs(r.x + 14 + span_w(e->s, s, i) - x);
        if (d < bd) { bd = d; best = i; }
    }
    return FO_MIN(best, e->n);
}
static FoPane *PP;
static FoRect PR[8];
static int PN, DI = -1;
static double DX0, DW0;
FoRect fo_panes_layout(FoPane *p, int n, FoRect area, double min_center, FoRect *out) {
    double w[8], sum = 0;
    n = FO_MIN(n, 8);
    for (int i = 0; i < n; i++) {
        w[i] = p[i].open ? FO_CLAMP(p[i].w > 0 ? p[i].w : p[i].def, p[i].min, p[i].max) : 0;
        sum += w[i];
    }
    double over = sum - (area.w - min_center);
    for (int i = n - 1; i >= 0 && over > 0; i--) {
        double d = FO_MIN(over, w[i] - FO_MIN(w[i], p[i].min));
        w[i] -= d;
        over -= d;
    }
    double lx = area.x, rx = area.x + area.w;
    for (int i = 0; i < n; i++) {
        if (p[i].right) { out[i] = fo_rect(rx - w[i], area.y, w[i], area.h); rx -= w[i]; }
        else { out[i] = fo_rect(lx, area.y, w[i], area.h); lx += w[i]; }
        PR[i] = out[i];
    }
    PP = p;
    PN = n;
    return fo_rect(lx, area.y, rx - lx, area.h);
}
void fo_panes_draw(CGContextRef c, FoRect hdr) {
    double lx = hdr.x, rx = hdr.x + hdr.w;
    for (int i = 0; i < PN; i++) {
        FoRect r = PR[i];
        if (r.w > 0) {
            double e = PP[i].right ? r.x : r.x + r.w;
            fo_click_zone(fo_rect(e - 3, r.y, 6, r.h), FO_ZONE_PANE_EDGE, i, 1);
            continue;
        }
        if (PP[i].right) { fo_header_arrow(c, fo_rect(rx - 26, hdr.y, 26, hdr.h), 1, "◀", FO_ZONE_PANE_REOPEN, i); rx -= 26; }
        else { fo_header_arrow(c, fo_rect(lx, hdr.y, 26, hdr.h), 0, "▶", FO_ZONE_PANE_REOPEN, i); lx += 26; }
    }
}
double fo_panes_inset(int right) {
    double w = 0;
    for (int i = 0; i < PN; i++) if (PR[i].w <= 0 && !PP[i].right == !right) w += 26;
    return w;
}
void fo_pane_header(CGContextRef c, FoRect hdr, const char *title, int i) {
    int right = PP && i >= 0 && i < PN && PP[i].right;
    char t[200];
    snprintf(t, sizeof(t), "%s%s", right ? "     " : "", title);
    fo_section_header(c, hdr, t);
    fo_header_arrow(c, hdr, !right, right ? "▶" : "◀", FO_ZONE_PANE_FOLD, i);
}
int fo_panes_press(int i, double x, int clicks) {
    if (!PP || i < 0 || i >= PN) return 0;
    if (clicks == 2) { PP[i].w = 0; return 2; }
    DI = i;
    DX0 = x;
    DW0 = PR[i].w;
    FO_STATE.drag = FO_DRAG_PANE_EDGE;
    return 1;
}
void fo_panes_drag(double x) {
    if (FO_STATE.drag != FO_DRAG_PANE_EDGE || !PP || DI < 0) return;
    FoPane *p = &PP[DI];
    double w = DW0 + (p->right ? DX0 - x : x - DX0);
    p->open = w >= p->min * 0.6;
    if (p->open) p->w = FO_CLAMP(w, p->min, p->max);
}
int fo_panes_release(void) {
    int was = FO_STATE.drag == FO_DRAG_PANE_EDGE && DI >= 0;
    DI = -1;
    return was;
}
int fo_panes_cursor(double x, double y) {
    int h = fo_click_zone_at(x, y);
    return FO_STATE.drag == FO_DRAG_PANE_EDGE || (h >= 0 && FO_STATE.hot[h].id == FO_ZONE_PANE_EDGE);
}
FoReader fo_reader;
static FoDocumentText RDOC;
static int tab_of(int doc) {
    for (int i = 0; i < fo_reader.n; i++) if (fo_reader.doc[i] == doc) return i;
    return -1;
}
static int kept(int i) { return fo_reader.keep_on && i >= 0 && i < fo_reader.n && fo_reader.doc[i] == fo_reader.keep; }
void fo_reader_keep(int doc) {
    FoReader *R = &fo_reader;
    R->keep_on = 1;
    R->keep = doc;
    if (tab_of(doc) < 0) {
        if (R->n == (int)FO_COUNT_OF(R->doc)) R->n--;
        memmove(R->doc + 1, R->doc, (size_t)R->n * sizeof(R->doc[0]));
        R->doc[0] = doc;
        if (R->n++) for (int h = 0; h < 2; h++) R->cur[h]++;
    }
    R->open = 1;
}
void fo_reader_show(int doc, int right) {
    FoReader *R = &fo_reader;
    int i = tab_of(doc);
    if (i < 0) {
        if (R->n == (int)FO_COUNT_OF(R->doc)) fo_reader_close_tab(kept(0) ? 1 : 0);
        i = R->n;
        R->doc[R->n++] = doc;
    }
    if (!R->open) { R->split = R->focus = 0; R->cur[0] = R->cur[1] = i; R->sy[0] = R->sy[1] = 0; }
    R->open = 1;
    if (right) { fo_reader_split(i); return; }
    if (R->split && R->cur[!R->focus] == i) R->focus = !R->focus;
    R->cur[R->focus] = i;
    R->sy[R->focus] = 0;
    fo_selection_clear();
}
void fo_reader_close_tab(int i) {
    FoReader *R = &fo_reader;
    if (i < 0) i = R->cur[R->focus];
    if (i < 0 || i >= R->n || kept(i)) return;
    memmove(R->doc + i, R->doc + i + 1, (size_t)(R->n - i - 1) * sizeof(R->doc[0]));
    R->n--;
    for (int h = 0; h < 2; h++) if (R->cur[h] > i || R->cur[h] >= R->n) R->cur[h] = FO_MAX(0, R->cur[h] - 1);
    if (R->n < 2 || R->cur[0] == R->cur[1]) { R->cur[0] = R->cur[R->focus]; R->split = R->focus = 0; }
    if (!R->n) R->open = 0;
    fo_selection_clear();
}
void fo_reader_close_others(int keep_tab, int right_only) {
    FoReader *R = &fo_reader;
    int d = keep_tab >= 0 && keep_tab < R->n ? R->doc[keep_tab] : -1, any = keep_tab >= 0 && keep_tab < R->n;
    for (int j = R->n - 1; j >= 0; j--) {
        int at = any ? tab_of(d) : -1;
        if (j < R->n && j != at && (!right_only || j > at)) fo_reader_close_tab(j);
    }
    if (any) { R->cur[R->focus] = tab_of(d); fo_selection_clear(); }
}
void fo_reader_split(int i) {
    FoReader *R = &fo_reader;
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
    fo_selection_clear();
}
int fo_reader_focus_at(double x, double y) {
    FoReader *R = &fo_reader;
    for (int h = 0; R->open && R->split && h < 2; h++)
        if (h != R->focus && fo_rect_contains(R->half[h], x, y)) { R->focus = h; return 1; }
    return 0;
}
static int read_move(int from, int to) {
    FoReader *R = &fo_reader;
    int d = R->doc[from], c0 = R->doc[R->cur[0]], c1 = R->doc[R->cur[1]];
    if (from < to) memmove(R->doc + from, R->doc + from + 1, (size_t)(to - from) * sizeof(R->doc[0]));
    else memmove(R->doc + to + 1, R->doc + to, (size_t)(from - to) * sizeof(R->doc[0]));
    R->doc[to] = d;
    R->cur[0] = tab_of(c0);
    R->cur[1] = tab_of(c1);
    return to;
}
int fo_reader_menu(int i, double x, double y) {
    FoReader *R = &fo_reader;
    if (i < 0 || i >= R->n) return 0;
    char t[256];
    char *const *o = RDOC ? RDOC(R->doc[i], t, sizeof(t)) : NULL;
    int inright = R->split && R->cur[1] == i;
    const char *m[] = { kept(i) ? "!Close" : "Close", R->n > 1 ? "Close Others" : "!Close Others", i + 1 < R->n ? "Close Tabs to the Right" : "!Close Tabs to the Right",
                        "Close All", "-", o && *o ? "Copy" : "!Copy", "-", R->n > 1 && !inright ? "Open in Split" : "!Open in Split", R->split ? "Close Split" : "!Close Split" };
    switch (fo_popup_menu(m, (int)FO_COUNT_OF(m), x, y)) {
    case 0: fo_reader_close_tab(i); return 1;
    case 1: fo_reader_close_others(i, 0); return 1;
    case 2: fo_reader_close_others(i, 1); return 1;
    case 3: fo_reader_close_others(-1, 0); return 1;
    case 5: fo_clipboard_set(*o, strlen(*o)); return 1;
    case 7: fo_reader_split(i); return 1;
    case 8: fo_reader_split(-1); return 1;
    default: return 0;
    }
}
static void reader_page(CGContextRef c, FoRect page, int half, const char *title, char *const *owner) {
    FoReader *R = &fo_reader;
    CGContextSaveGState(c);
    CGContextClipToRect(c, fo_cgrect(page));
    fo_click_zone(page, FO_ZONE_TEXT, half, 1);
    double w = FO_MIN(page.w - 56, 860.0), x = page.x + (page.w - w) / 2;
    double y = page.y + 18 - R->sy[half], y0 = y;
    if (!R->split) { fo_draw_text_cut(c, FO_FONT_SMALL_BOLD, title, x, y + 12, w, 0x5a6478, 1); y += 22; }
    y = fo_markdown(c, owner && *owner ? *owner : "(empty)", x, y, w, 0x1d2330, page, owner);
    R->h[half] = y - y0 + 30;
    fo_selection_draw(c);
    CGContextRestoreGState(c);
    fo_scrollbar(c, page, R->h[half], &R->sy[half]);
}
static const char *reader_tab_name(int i, char *buf, size_t cap) {
    if (RDOC && i >= 0 && i < fo_reader.n) RDOC(fo_reader.doc[i], buf, cap);
    return buf;
}
void fo_reader_draw(CGContextRef c, FoRect r, FoDocumentText doc, FoPageDraw page) {
    FoReader *R = &fo_reader;
    RDOC = doc;
    if (R->n <= 0) { R->open = 0; return; }
    for (int h = 0; h < 2; h++) R->cur[h] = FO_CLAMP(R->cur[h], 0, R->n - 1);
    char title[256];
    fo_fill_rect(c, r, 0xffffff, 1);
    double il = fo_panes_inset(0), ir = fo_panes_inset(1);
    FoRect bar = fo_rect(r.x, r.y, r.w, 32);
    fo_tabs(c, fo_rect(r.x + il, r.y, FO_MAX(0.0, r.w - il - ir), 32), bar, R->n, R->cur[R->focus], R->split ? R->cur[!R->focus] : -1,
            R->keep_on ? tab_of(R->keep) : -1, reader_tab_name, FO_ZONE_TAB, FO_ZONE_TAB_CLOSE);
    fo_horizontal_line(c, r.x, r.x + r.w, r.y + 31, 0x585858, 1);
    FoRect pg = fo_rect(r.x, r.y + 32, r.w, r.h - 32);
    int halves = R->split ? 2 : 1;
    for (int h = 0; h < halves; h++) {
        double hw = pg.w / halves;
        FoRect hr = fo_rect(pg.x + h * hw, pg.y, hw - (h + 1 < halves), pg.h);
        R->half[h] = hr;
        int d = R->doc[R->cur[h]];
        char *const *owner = doc(d, title, sizeof(title));
        if (R->split) {
            FoRect cap = fo_rect(hr.x, hr.y, hr.w, 22);
            fo_fill_rect(c, cap, h == R->focus ? 0xdde6f5 : 0xeef0f3, 1);
            fo_horizontal_line(c, cap.x, cap.x + cap.w, cap.y + 21.5, 0xd6dbe3, 1);
            fo_close_button(c, fo_rect(cap.x + 6, cap.y + 4, 14, 14), 1, FO_ZONE_HALF_CLOSE, h);
            fo_draw_text_cut(c, FO_FONT_SMALL_BOLD, title, cap.x + 26, cap.y + 15, cap.w - 36, h == R->focus ? 0x1f4e9f : 0x5a6478, 1);
            hr = fo_rect(hr.x, hr.y + 22, hr.w, hr.h - 22);
        }
        if (!page || !page(c, hr, d)) reader_page(c, hr, h, title, owner);
    }
    if (R->split) fo_vertical_line(c, pg.x + pg.w / 2 - 0.5, pg.y, pg.y + pg.h, 0x9aa3b0, 1);
}
int fo_handle_click(int id, int arg) {
    switch (id) {
    case FO_ZONE_CODE_COPY: { const char *s; size_t n; if (fo_markdown_code(arg, &s, &n)) fo_clipboard_set(s, n); return 1; }
    case FO_ZONE_PANE_REOPEN: if (PP && arg >= 0 && arg < PN) PP[arg].open = 1; return 1;
    case FO_ZONE_PANE_FOLD: if (PP && arg >= 0 && arg < PN) PP[arg].open = 0; return 1;
    case FO_ZONE_TAB: if (arg >= 0 && arg < fo_reader.n) fo_reader_show(fo_reader.doc[arg], 0); return 1;
    case FO_ZONE_TAB_CLOSE: fo_reader_close_tab(arg); return 1;
    case FO_ZONE_HALF_CLOSE: fo_reader.focus = !arg; fo_reader_split(-1); return 1;
    case FO_ZONE_PANE_EDGE: case FO_ZONE_TEXT: return 1;
    default: return 0;
    }
}
void fo_hint(CGContextRef c, FoRect r, const char *label) {
    CGPathRef p = fo_rounded_rect(r, 4);
    fo_gradient_path(c, p, r, FO_GRADIENT2(0xf2f4f7, 0xe3e7ed));
    CGContextAddPath(c, p);
    fo_stroke_color(c, 0xcdd3dc, 1);
    CGContextSetLineWidth(c, 1);
    CGContextStrokePath(c);
    CGPathRelease(p);
    double tw = FO_MIN(fo_text_width(FO_FONT_SMALL, label), r.w - 4);
    fo_draw_text_cut(c, FO_FONT_SMALL, label, r.x + (r.w - tw) / 2, r.y + r.h / 2 + 4, r.w - 4, 0x6b7585, 1);
}
void fo_bulb(CGContextRef c, FoRect r) {
    double cx = r.x + r.w / 2, rd = FO_MIN(r.w * 0.45, r.h * 0.3), cy = r.y + rd + 1.5;
    CGRect g = CGRectMake(cx - rd, cy - rd, rd * 2, rd * 2);
    CGContextSaveGState(c);
    CGContextAddEllipseInRect(c, g);
    CGContextClip(c);
    fo_gradient_rect(c, fo_rect(g.origin.x, g.origin.y, g.size.width, g.size.height), FO_GRADIENT2(0xfff3a6, 0xf0b81c));
    CGContextRestoreGState(c);
    fo_stroke_color(c, 0xb07d00, 1);
    CGContextSetLineWidth(c, 1);
    CGContextStrokeEllipseInRect(c, g);
    fo_fill_color(c, 0x8a8f9a, 1);
    CGContextFillRect(c, CGRectMake(cx - rd * 0.55, cy + rd + 0.5, rd * 1.1, 1.6));
    CGContextFillRect(c, CGRectMake(cx - rd * 0.4, cy + rd + 2.6, rd * 0.8, 1.4));
}
double fo_counts(CGContextRef c, double right, double y, int err, int warn, int ok, int id, int arg) {
    char e[24], w[24];
    snprintf(e, sizeof(e), "%d", err);
    snprintf(w, sizeof(w), "%d", warn);
    double we = err ? fo_text_width(FO_FONT_SMALL_BOLD, e) + 16 : 0, ww = warn ? fo_text_width(FO_FONT_SMALL_BOLD, w) + 16 : 0;
    double wd = !err && !warn ? (ok ? 22 : 0) : we + ww + (err && warn ? 4 : 0) + 12;
    if (wd <= 0) return 0;
    FoRect r = fo_rect(right - wd, y, wd, 18);
    CGPathRef p = fo_rounded_rect(r, 9);
    CGContextSaveGState(c);
    CGColorRef sh = CGColorCreateGenericRGB(0, 0, 0, 0.18);
    CGContextSetShadowWithColor(c, CGSizeMake(0, 1), 3, sh);
    CGContextAddPath(c, p);
    fo_fill_color(c, 0xffffff, 0.92);
    CGContextFillPath(c);
    CGContextRestoreGState(c);
    CGColorRelease(sh);
    fo_gradient_path(c, p, r, FO_GRADIENT2(0xfbfbfc, 0xeceef2));
    CGContextAddPath(c, p);
    fo_stroke_color(c, fo_is_pressed(id, arg) ? 0x7f8a9c : 0xc3c9d2, 1);
    CGContextSetLineWidth(c, 1);
    CGContextStrokePath(c);
    CGPathRelease(p);
    double x = r.x + 6;
    if (!err && !warn) fo_draw_text(c, FO_FONT_SMALL_BOLD, "✓", r.x + 6, y + 13, 0x2a8a1f, 1);
    if (err) { fo_draw_text(c, FO_FONT_SMALL_BOLD, "✕", x, y + 13, 0xd0342c, 1); fo_draw_text(c, FO_FONT_SMALL_BOLD, e, x + 12, y + 13, 0x5a2420, 1); x += we + 4; }
    if (warn) { fo_draw_text(c, FO_FONT_SMALL_BOLD, "⚠", x, y + 13, 0xc98a00, 1); fo_draw_text(c, FO_FONT_SMALL_BOLD, w, x + 13, y + 13, 0x5a4410, 1); }
    fo_click_zone(r, id, arg, 1);
    return wd;
}
double fo_ease(double *off, double *t0, double ms) {
    if (*off == 0) return 0;
    double t = (fo_now_ms() - *t0) / ms;
    if (t >= 1) { *off = 0; return 0; }
    double k = 1 - t;
    return *off * k * k * k;
}
