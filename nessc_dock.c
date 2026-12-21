#include "nessc_core.h"
#include "nessc_json.h"
static int DN[NESSC_MAX_DOCKS], NDOCK;
static NesscDock DEF[NESSC_MAX_DOCKS], NARROW[NESSC_MAX_DOCKS];
static double NARROW_W[NESSC_MAX_DOCKS];
void nessc_dock_define(int k, int n, const NesscDock *def, const NesscDock *narrow, double narrow_w) {
    if (k < 0 || k >= NESSC_MAX_DOCKS) return;
    DN[k] = n;
    DEF[k] = *def;
    if (narrow) { NARROW[k] = *narrow; NARROW_W[k] = narrow_w; }
    NDOCK = NESSC_MAX(NDOCK, k + 1);
}
static NesscDock D[NESSC_MAX_DOCKS];
static int CUSTOM[NESSC_MAX_DOCKS];
static NesscRect CELL[NESSC_MAX_DOCKS][NESSC_DOCK_MAX_ROWS][NESSC_DOCK_MAX_CELLS], AREA[NESSC_MAX_DOCKS];
static struct { int mode, k, id, i, j, ti, tj, side; double x0, y0, a0, b0; } DR = { 0, 0, -1, 0, 0, -1, -1, 0, 0, 0, 0, 0 };
static int dock_ok(const NesscDock *d, int n) {
    int seen[NESSC_DOCK_MAX_ROWS * NESSC_DOCK_MAX_CELLS] = { 0 }, cnt = 0;
    if (d->nr < 1 || d->nr > NESSC_DOCK_MAX_ROWS) return 0;
    for (int i = 0; i < d->nr; i++) {
        if (d->nc[i] < 1 || d->nc[i] > NESSC_DOCK_MAX_CELLS || d->rh[i] <= 0) return 0;
        for (int j = 0; j < d->nc[i]; j++) {
            int id = d->id[i][j];
            if (id < 0 || id >= n || seen[id]++ || d->cw[i][j] <= 0) return 0;
            cnt++;
        }
    }
    return cnt == n;
}
static NesscDock *dock_of(int k, double w) {
    if (!CUSTOM[k] || !dock_ok(&D[k], DN[k])) D[k] = NARROW_W[k] > 0 && w < NARROW_W[k] ? NARROW[k] : DEF[k];
    return &D[k];
}
const NesscDock *nessc_dock_get(int k) { return k >= 0 && k < NESSC_MAX_DOCKS ? &D[k] : NULL; }
static void grip(NesscCanvas c, double x, double y) {
    nessc_fill_color(c, 0x9aa3b2, 1);
    for (int a = 0; a < 2; a++)
        for (int b = 0; b < 3; b++) nessc_fill_ellipse(c, nessc_rect(x + a * 4, y + b * 4, 2, 2));
}
void nessc_dock_draw(NesscCanvas c, NesscRect r, int k, const NesscSection *s, const void *ctx) {
    if (k < 0 || k >= NDOCK) return;
    NesscDock *d = dock_of(k, r.w);
    AREA[k] = r;
    double y = r.y;
    for (int i = 0; i < d->nr; i++) {
        double h = i == d->nr - 1 ? r.y + r.h - y : floor(r.h * d->rh[i]), x = r.x;
        for (int j = 0; j < d->nc[i]; j++) {
            double w = j == d->nc[i] - 1 ? r.x + r.w - x : floor(r.w * d->cw[i][j]);
            NesscRect cell = nessc_rect(x, y, w - (j < d->nc[i] - 1), h - (i < d->nr - 1));
            const NesscSection *t = &s[d->id[i][j]];
            CELL[k][i][j] = cell;
            nessc_section_header(c, nessc_rect(cell.x, cell.y, cell.w, 20), t->title);
            nessc_click_zone(nessc_rect(cell.x, cell.y, cell.w, 20), NESSC_ZONE_SECTION, k * 16 + d->id[i][j], 1);
            if (t->btn) {
                nessc_header_arrow(c, nessc_rect(cell.x, cell.y, cell.w, 20), 1, t->btn, t->bhot, t->barg);
            } else grip(c, cell.x + cell.w - 16, cell.y + 5);
            nessc_save(c);
            nessc_clip(c, nessc_rect(cell.x, cell.y + 20, cell.w, cell.h - 20));
            t->draw(c, nessc_rect(cell.x, cell.y + 20, cell.w, cell.h - 20), ctx);
            nessc_restore(c);
            if (j < d->nc[i] - 1) {
                nessc_vertical_line(c, x + w - 1, y, y + h, 0xb5bcc6, 1);
                nessc_click_zone(nessc_rect(x + w - 4, y, 7, h), NESSC_ZONE_DOCK_COLUMN_EDGE, k * 100 + i * 10 + j, 1);
            }
            x += w;
        }
        if (i < d->nr - 1) {
            nessc_horizontal_line(c, r.x, r.x + r.w, y + h - 1, 0xb5bcc6, 1);
            nessc_click_zone(nessc_rect(r.x, y + h - 4, r.w, 7), NESSC_ZONE_DOCK_ROW_EDGE, k * 100 + i, 1);
        }
        y += h;
    }
    if (DR.mode != 1 || DR.k != k || DR.ti < 0) return;
    NesscRect t = CELL[k][DR.ti][DR.tj];
    NesscRect m = DR.side == 0 ? nessc_rect(t.x, t.y, t.w / 2, t.h) : DR.side == 1 ? nessc_rect(t.x + t.w / 2, t.y, t.w / 2, t.h) : DR.side == 2 ? nessc_rect(t.x, t.y, t.w, t.h / 2) : nessc_rect(t.x, t.y + t.h / 2, t.w, t.h / 2);
    nessc_fill_rect(c, m, 0x3a73e6, 0.18);
    nessc_add_rect(c, nessc_rect(m.x + 1, m.y + 1, m.w - 2, m.h - 2));
    nessc_stroke_color(c, 0x3a73e6, 0.9);
    nessc_line_width(c, 2);
    nessc_stroke_path(c);
}
static void find(const NesscDock *d, int id, int *ri, int *rj) {
    *ri = *rj = -1;
    for (int i = 0; i < d->nr; i++)
        for (int j = 0; j < d->nc[i]; j++)
            if (d->id[i][j] == id) { *ri = i; *rj = j; }
}
void nessc_dock_press(int hot, int arg, double x, double y) {
    DR.x0 = x;
    DR.y0 = y;
    DR.ti = -1;
    if (hot == NESSC_ZONE_SECTION) { DR.mode = 1; DR.k = arg / 16; DR.id = arg % 16; return; }
    DR.k = arg / 100;
    DR.i = arg % 100 / 10;
    DR.j = arg % 10;
    NesscDock *d = &D[DR.k];
    DR.mode = hot == NESSC_ZONE_DOCK_COLUMN_EDGE ? 2 : 3;
    DR.a0 = DR.mode == 2 ? d->cw[DR.i][DR.j] : d->rh[DR.i];
    DR.b0 = DR.mode == 2 ? d->cw[DR.i][DR.j + 1] : d->rh[DR.i + 1];
}
void nessc_dock_drag(double x, double y) {
    NesscDock *d = &D[DR.k];
    NesscRect a = AREA[DR.k];
    if (DR.mode == 2 || DR.mode == 3) {
        double span = DR.mode == 2 ? a.w : a.h, dv = (DR.mode == 2 ? x - DR.x0 : y - DR.y0) / NESSC_MAX(span, 1.0), lo = 60.0 / NESSC_MAX(span, 1.0);
        dv = NESSC_CLAMP(dv, lo - DR.a0, DR.b0 - lo);
        if (DR.a0 + dv < lo || DR.b0 - dv < lo) return;
        if (DR.mode == 2) { d->cw[DR.i][DR.j] = DR.a0 + dv; d->cw[DR.i][DR.j + 1] = DR.b0 - dv; }
        else { d->rh[DR.i] = DR.a0 + dv; d->rh[DR.i + 1] = DR.b0 - dv; }
        CUSTOM[DR.k] = 1;
        return;
    }
    DR.ti = -1;
    if (DR.mode != 1 || hypot(x - DR.x0, y - DR.y0) < 6) return;
    for (int i = 0; i < d->nr; i++)
        for (int j = 0; j < d->nc[i]; j++) {
            NesscRect t = CELL[DR.k][i][j];
            if (!nessc_rect_contains(t, x, y) || d->id[i][j] == DR.id) continue;
            double e[4] = { (x - t.x) / t.w, (t.x + t.w - x) / t.w, (y - t.y) / t.h, (t.y + t.h - y) / t.h };
            int s = 0;
            for (int q = 1; q < 4; q++) if (e[q] < e[s]) s = q;
            DR.ti = i;
            DR.tj = j;
            DR.side = s;
        }
}
static void drop_cell(NesscDock *d, int i, int j) {
    double w = d->cw[i][j];
    for (int q = j; q < d->nc[i] - 1; q++) { d->id[i][q] = d->id[i][q + 1]; d->cw[i][q] = d->cw[i][q + 1]; }
    d->nc[i]--;
    if (d->nc[i]) {
        for (int q = 0; q < d->nc[i]; q++) d->cw[i][q] /= 1 - w;
        return;
    }
    double h = d->rh[i];
    for (int q = i; q < d->nr - 1; q++) {
        d->nc[q] = d->nc[q + 1];
        d->rh[q] = d->rh[q + 1];
        memcpy(d->id[q], d->id[q + 1], sizeof(d->id[q]));
        memcpy(d->cw[q], d->cw[q + 1], sizeof(d->cw[q]));
    }
    d->nr--;
    for (int q = 0; q < d->nr; q++) d->rh[q] /= 1 - h;
}
static int dock_move(NesscDock *d, int id, int target, int side) {
    int si, sj, ti, tj;
    find(d, id, &si, &sj);
    if (si < 0 || id == target) return 0;
    drop_cell(d, si, sj);
    find(d, target, &ti, &tj);
    if (ti < 0) return 0;
    if (side < 2) {
        if (d->nc[ti] >= NESSC_DOCK_MAX_CELLS) return 0;
        int at = tj + (side == 1);
        double w = d->cw[ti][tj] / 2;
        d->cw[ti][tj] = w;
        for (int q = d->nc[ti]; q > at; q--) { d->id[ti][q] = d->id[ti][q - 1]; d->cw[ti][q] = d->cw[ti][q - 1]; }
        d->id[ti][at] = (signed char)id;
        d->cw[ti][at] = w;
        d->nc[ti]++;
        return 1;
    }
    if (d->nr >= NESSC_DOCK_MAX_ROWS) return 0;
    int at = ti + (side == 3);
    double h = d->rh[ti] / 2;
    d->rh[ti] = h;
    for (int q = d->nr; q > at; q--) {
        d->nc[q] = d->nc[q - 1];
        d->rh[q] = d->rh[q - 1];
        memcpy(d->id[q], d->id[q - 1], sizeof(d->id[q]));
        memcpy(d->cw[q], d->cw[q - 1], sizeof(d->cw[q]));
    }
    d->nc[at] = 1;
    d->id[at][0] = (signed char)id;
    d->cw[at][0] = 1;
    d->rh[at] = h;
    d->nr++;
    return 1;
}
int nessc_dock_release(void) {
    int moved = 0;
    if (DR.mode == 1 && DR.ti >= 0) {
        NesscDock t = D[DR.k];
        moved = dock_move(&t, DR.id, D[DR.k].id[DR.ti][DR.tj], DR.side) && dock_ok(&t, DN[DR.k]);
        if (moved) { D[DR.k] = t; CUSTOM[DR.k] = 1; }
    }
    int any = moved || DR.mode == 2 || DR.mode == 3;
    DR.mode = 0;
    DR.ti = -1;
    return any;
}
void nessc_dock_reset(int k) {
    if (k < 0 || k >= NESSC_MAX_DOCKS) return;
    CUSTOM[k] = 0;
}
void nessc_dock_save(NesscBuffer *b) {
    nessc_buffer_add(b, ",\"dock\":[");
    for (int k = 0; k < NDOCK; k++) {
        const NesscDock *d = &D[k];
        nessc_buffer_add(b, k ? ",[" : "[");
        nessc_buffer_add_int(b, CUSTOM[k] && dock_ok(d, DN[k]) ? d->nr : 0);
        for (int i = 0; i < NESSC_DOCK_MAX_ROWS; i++) { nessc_buffer_add(b, ","); nessc_buffer_add_int(b, d->nc[i]); nessc_buffer_add(b, ","); nessc_buffer_add_number(b, d->rh[i]); }
        for (int i = 0; i < NESSC_DOCK_MAX_ROWS; i++)
            for (int j = 0; j < NESSC_DOCK_MAX_CELLS; j++) { nessc_buffer_add(b, ","); nessc_buffer_add_int(b, d->id[i][j]); nessc_buffer_add(b, ","); nessc_buffer_add_number(b, d->cw[i][j]); }
        nessc_buffer_add(b, "]");
    }
    nessc_buffer_add(b, "]");
}
void nessc_dock_load(const NesscJson *v) {
    for (int k = 0; k < NDOCK && k < (int)nessc_json_length(v); k++) {
        const NesscJson *a = nessc_json_at(v, (size_t)k);
        NesscDock d = { 0 };
        size_t p = 0;
        double f[1 + NESSC_DOCK_MAX_ROWS * 2 + NESSC_DOCK_MAX_ROWS * NESSC_DOCK_MAX_CELLS * 2];
        for (; p < NESSC_COUNT_OF(f); p++) { const NesscJson *e = nessc_json_at(a, p); f[p] = e && e->t == NESSC_JSON_NUMBER ? e->num : -1; }
        d.nr = (int)f[0];
        for (int i = 0; i < NESSC_DOCK_MAX_ROWS; i++) { d.nc[i] = (int)f[1 + i * 2]; d.rh[i] = f[2 + i * 2]; }
        for (int i = 0; i < NESSC_DOCK_MAX_ROWS; i++)
            for (int j = 0; j < NESSC_DOCK_MAX_CELLS; j++) { d.id[i][j] = (signed char)f[9 + (i * NESSC_DOCK_MAX_CELLS + j) * 2]; d.cw[i][j] = f[10 + (i * NESSC_DOCK_MAX_CELLS + j) * 2]; }
        CUSTOM[k] = d.nr > 0 && dock_ok(&d, DN[k]);
        if (CUSTOM[k]) D[k] = d;
    }
}
