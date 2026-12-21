#include "ness_core.h"
NessColumnState ness_columns_state = { .m_tb = -1 };
void ness_columns_layout(NessColumns *k, int tb, double x0, double x1, const double *def, int n, int nmov) {
    int ok = ness_columns_state.ordn[tb] == nmov && nmov > 1, seen[NESS_MAX_COLUMNS] = { 0 };
    for (int s = 0; s < nmov && ok; s++) ok = ness_columns_state.ord[tb][s] >= 0 && ness_columns_state.ord[tb][s] < nmov && !seen[ness_columns_state.ord[tb][s]]++;
    k->tb = tb;
    k->n = n;
    k->nmov = nmov;
    k->id = 1;
    double rest = x1 - x0;
    for (int s = 0; s < n; s++) {
        k->ord[s] = ok && s < nmov ? ness_columns_state.ord[tb][s] : s;
        k->id &= k->ord[s] == s;
        if (def[s] > 0) rest -= def[s];
    }
    k->b[0] = x0;
    for (int s = 0; s < n - 1; s++) {
        int i = k->ord[s];
        double d = def[i] > 0 ? def[i] : NESS_MAX(80.0, rest), lim = x1 - 40.0 * (n - 1 - s);
        double w = NESS_MAX(ness_columns_state.w[tb][i] > 0 ? ness_columns_state.w[tb][i] : d, 24.0);
        k->b[s + 1] = NESS_MAX(NESS_MIN(k->b[s] + w, lim), k->b[s] + 24);
    }
    k->b[n] = NESS_MAX(x1, k->b[n - 1] + 24);
    ness_columns_state.n[tb] = nmov;
    for (int s = 0; s <= n; s++) ness_columns_state.b[tb][s] = k->b[s];
    for (int s = 0; s < n; s++) {
        int i = k->ord[s];
        k->l[i] = k->b[s];
        k->r[i] = k->b[s + 1];
        ness_columns_state.show[tb][s] = i;
    }
    for (int i = 0; i < n; i++) { ness_columns_state.cur[tb][i] = k->r[i] - k->l[i]; ness_columns_state.fit[tb][i] = 0; }
}
double ness_column_width(const NessColumns *k, int i) { return k->r[i] - k->l[i]; }
void ness_column_fit(const NessColumns *k, int i, double right) { ness_columns_state.fit[k->tb][i] = NESS_MAX(ness_columns_state.fit[k->tb][i], right - k->l[i] + 12); }
static double cols_mark(const NessColumns *k) {
    int cs = 0, t = ness_columns_state.m_to;
    for (int s = 0; s < k->n; s++) if (k->ord[s] == ness_columns_state.m_i) cs = s;
    return t <= cs ? k->b[t] : k->b[NESS_MIN(t + 1, k->n)];
}
void ness_columns_edges(NessCanvas c, const NessColumns *k, double y0, double y1, int line) {
    for (int s = 1; s < k->n; s++) {
        int i = k->ord[s - 1];
        double x = k->b[s] - 5;
        if (line) ness_vertical_line(c, x, y0, y1, NESS_STATE.drag == NESS_DRAG_COLUMN_EDGE && ness_columns_state.w_tb == k->tb && ness_columns_state.w_k == i ? 0x3a73e6 : 0xe1e5ea, 1);
        ness_click_zone(ness_rect(x - 3, y0, 7, y1 - y0), NESS_ZONE_COLUMN_EDGE, k->tb * 8 + i, 1);
    }
    if (NESS_STATE.drag == NESS_DRAG_COLUMN_MOVE && ness_columns_state.m_tb == k->tb && ness_columns_state.m_to >= 0) ness_fill_rect(c, ness_rect(cols_mark(k) - 6, y0, 2, y1 - y0), 0x3a73e6, 1);
}
void ness_columns_header(NessCanvas c, const NessColumns *k, NessRect bar, const char *const *lab, double PK) {
    double bh = 20 * PK;
    ness_gradient_rect(c, ness_rect(bar.x, bar.y, bar.w, bh), NESS_GRADIENT2(0xf2f4f7, 0xe3e7ec));
    ness_horizontal_line(c, bar.x, bar.x + bar.w, bar.y + bh - 1, 0xc9ced6, 1);
    for (int s = 0; s < k->n; s++) {
        int i = k->ord[s];
        if (!lab[i]) continue;
        double hx = s ? k->b[s] - 4 : bar.x, x0 = s ? k->b[s] : bar.x + 10, x1 = s == k->n - 1 ? bar.x + bar.w : k->b[s + 1] - 4;
        if (NESS_STATE.drag == NESS_DRAG_COLUMN_MOVE && ness_columns_state.m_tb == k->tb && ness_columns_state.m_i == i) ness_fill_rect(c, ness_rect(hx, bar.y, x1 - hx, bh - 1), 0x3a73e6, 0.16);
        if (s) ness_vertical_line(c, k->b[s] - 5, bar.y + 4 * PK, bar.y + bh - 4 * PK, 0xbfc6d0, 1);
        ness_draw_text_embossed(c, PK != 1 ? NESS_FONT_ZSMALL_BOLD : NESS_FONT_SMALL_BOLD, lab[i], x0, bar.y + 14 * PK, x1 - x0 - 6, 0x5a6478, 0xffffff, 0.9, 1);
        if (s < k->nmov && k->nmov > 1) ness_click_zone(ness_rect(hx, bar.y, x1 - hx, bh), NESS_ZONE_COLUMN_TITLE, k->tb * 8 + i, 1);
    }
    for (int s = 0; s < k->n; s++) {
        int i = k->ord[s];
        if (NESS_STATE.drag != NESS_DRAG_COLUMN_MOVE || ness_columns_state.m_tb != k->tb || ness_columns_state.m_i != i || !lab[i] || fabs(ness_columns_state.m_x - ness_columns_state.m_x0) <= 4) continue;
        double hx = s ? k->b[s] - 4 : bar.x, x1 = s == k->n - 1 ? bar.x + bar.w : k->b[s + 1] - 4, dx = ness_columns_state.m_x - ness_columns_state.m_x0;
        NessRect gh = ness_rect(hx + dx, bar.y, x1 - hx, bh - 1);
        ness_fill_rect(c, gh, 0xdfe8f8, 0.92);
        ness_horizontal_line(c, gh.x, gh.x + gh.w, gh.y + gh.h, 0x3a73e6, 1);
        ness_draw_text_cut(c, PK != 1 ? NESS_FONT_ZSMALL_BOLD : NESS_FONT_SMALL_BOLD, lab[i], gh.x + 10, bar.y + 14 * PK, gh.w - 16, 0x1c3f80, 1);
    }
}
void ness_split_edge(int tb, double x, double y0, double y1) { ness_click_zone(ness_rect(x - 3, y0, 7, y1 - y0), NESS_ZONE_COLUMN_EDGE, tb * 8, 1); }
int ness_columns_press(const NessClickZone *h, double x, int clicks) {
    if (!h || (h->id != NESS_ZONE_COLUMN_EDGE && h->id != NESS_ZONE_COLUMN_TITLE)) return 0;
    int tb = h->arg / 8, i = h->arg % 8;
    if (tb < 0 || tb >= NESS_MAX_TABLES) return 0;
    if (h->id == NESS_ZONE_COLUMN_EDGE) {
        if (clicks >= 2) { ness_columns_state.w[tb][i] = ness_columns_state.fit[tb][i] > 0 ? NESS_MAX(ness_columns_state.fit[tb][i], 40.0) : 0; return 2; }
        NESS_STATE.drag = NESS_DRAG_COLUMN_EDGE;
        ness_columns_state.w_tb = tb; ness_columns_state.w_k = i; ness_columns_state.w_x0 = x; ness_columns_state.w_w0 = ness_columns_state.cur[tb][i];
        return 1;
    }
    int cs = 0;
    for (int s = 0; s < ness_columns_state.n[tb]; s++) if (ness_columns_state.show[tb][s] == i) cs = s;
    NESS_STATE.drag = NESS_DRAG_COLUMN_MOVE;
    ness_columns_state.m_tb = tb; ness_columns_state.m_i = i; ness_columns_state.m_x0 = ness_columns_state.m_x = x; ness_columns_state.m_off = ness_columns_state.b[tb][cs] - (h->r.x + 4); ness_columns_state.m_to = -1;
    return 1;
}
int ness_columns_target(double x) {
    int t = 0, tb = ness_columns_state.m_tb;
    x += ness_columns_state.m_off;
    for (int s = 0; tb >= 0 && s < ness_columns_state.n[tb]; s++) if (ness_columns_state.show[tb][s] != ness_columns_state.m_i && (ness_columns_state.b[tb][s] + ness_columns_state.b[tb][s + 1]) / 2 < x) t++;
    return t;
}
void ness_columns_drag(double x) {
    if (NESS_STATE.drag == NESS_DRAG_COLUMN_EDGE) ness_columns_state.w[ness_columns_state.w_tb][ness_columns_state.w_k] = NESS_CLAMP(ness_columns_state.w_w0 + x - ness_columns_state.w_x0, 24.0, 3000.0);
    else if (NESS_STATE.drag == NESS_DRAG_COLUMN_MOVE && ness_columns_state.m_tb >= 0) { ness_columns_state.m_x = x; if (ness_columns_state.m_to >= 0 || fabs(x - ness_columns_state.m_x0) > 4) ness_columns_state.m_to = ness_columns_target(x); }
}
int ness_columns_order(const int *show, int n, int *ord) {
    int to = ness_columns_state.m_to, i = ness_columns_state.m_i, m = 0;
    if (n < 2 || n > 8 || to < 0 || to >= n) return 0;
    for (int s = 0; s < n; s++) if (show[s] != i) ord[m++] = show[s];
    memmove(ord + to + 1, ord + to, (size_t)(m - to) * sizeof(int));
    ord[to] = i;
    return 1;
}
int ness_columns_move(void) {
    int tb = ness_columns_state.m_tb, ord[NESS_MAX_COLUMNS + 2];
    if (tb < 0 || !ness_columns_order(ness_columns_state.show[tb], ness_columns_state.n[tb], ord)) return 0;
    memcpy(ness_columns_state.ord[tb], ord, (size_t)ness_columns_state.n[tb] * sizeof(int));
    ness_columns_state.ordn[tb] = ness_columns_state.n[tb];
    return 1;
}
void ness_columns_reset(int tb) {
    if (tb < 0 || tb >= NESS_MAX_TABLES) return;
    ness_columns_state.ordn[tb] = 0;
    for (int k = 0; k < NESS_MAX_COLUMNS; k++) ness_columns_state.w[tb][k] = 0;
}
