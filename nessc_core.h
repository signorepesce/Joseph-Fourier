#pragma once
#include "nessc_common.h"
#include "nessc_lang.h"
#include "nessc_json.h"
#include "nessc_canvas.h"
#include <math.h>
#include <ctype.h>
typedef struct { NesscRect r; int id, arg, enabled, owner; } NesscClickZone;
typedef struct { NesscRect r; int owner, off, len; } NesscCutText;
typedef struct { NesscRect view, tr; double *v, vmax, frac; int inv, hz, owner; } NesscScrollbar;
enum { NESSC_FONT_MONO, NESSC_FONT_UI, NESSC_FONT_UI_BOLD, NESSC_FONT_TITLE, NESSC_FONT_SMALL, NESSC_FONT_SMALL_BOLD, NESSC_FONT_BIG, NESSC_FONT_GUTTER, NESSC_FONT_MONO_BOLD, NESSC_FONT_MONO_ITALIC, NESSC_FONT_ZUI, NESSC_FONT_ZUI_BOLD, NESSC_FONT_ZTITLE, NESSC_FONT_ZSMALL, NESSC_FONT_ZSMALL_BOLD, NESSC_FONT_COUNT };
enum { NESSC_ICON_NONE, NESSC_ICON_PLAY, NESSC_ICON_PAUSE, NESSC_ICON_STOP, NESSC_ICON_BUG, NESSC_ICON_SIDEBAR, NESSC_ICON_CONSOLE,
       NESSC_ICON_STEP_OVER, NESSC_ICON_STEP_INTO, NESSC_ICON_STEP_OUT, NESSC_ICON_SEARCH, NESSC_ICON_MAP };
enum { NESSC_BUTTON_NORMAL, NESSC_BUTTON_BLUE, NESSC_BUTTON_RED };
enum { NESSC_PART_EDIT = 1, NESSC_PART_EDIT2, NESSC_PART_TABS, NESSC_PART_SIDE, NESSC_PART_PANEL, NESSC_PART_TOOL, NESSC_PART_STATUS, NESSC_PART_FLOAT };
enum { NESSC_DRAG_SCROLLBAR = 64, NESSC_DRAG_PANE_EDGE, NESSC_DRAG_REORDER, NESSC_DRAG_COLUMN_EDGE, NESSC_DRAG_COLUMN_MOVE, NESSC_DRAG_DOCK };
enum { NESSC_ZONE = 0x7000, NESSC_ZONE_CODE_COPY, NESSC_ZONE_TEXT, NESSC_ZONE_PANE_EDGE, NESSC_ZONE_PANE_REOPEN, NESSC_ZONE_TAB, NESSC_ZONE_TAB_CLOSE, NESSC_ZONE_HALF_CLOSE, NESSC_ZONE_PANE_FOLD, NESSC_ZONE_COLUMN_EDGE, NESSC_ZONE_COLUMN_TITLE, NESSC_ZONE_SECTION, NESSC_ZONE_DOCK_COLUMN_EDGE, NESSC_ZONE_DOCK_ROW_EDGE };
#define NESSC_MAX_GLYPHS 4096
#define NESSC_TAB_WIDTH 4
#define NESSC_STATE_FIELDS                                                    \
    double w, h;                                                     \
    double ui_zoom, cw, lh, asc, desc;                               \
    NesscClickZone hot[1024];                                                   \
    int nhot, hot_owner;                                             \
    int pressed, pressed_arg, pressed_inside;                        \
    int drag;                                                        \
    double drag_off;                                                 \
    NesscScrollbar sb[32], sbd;                                                \
    int nsb;                                                         \
    NesscCutText trunc[512];                                                \
    int ntrunc;                                                      \
    char tip_text[1200];                                             \
    NesscRect hover_r;                                                   \
    double hover_x, hover_y;                                         \
    int hover_visible;                                               \
    int side_right;                                                  \
    int (*float_at)(double x, double y);
typedef struct { NESSC_STATE_FIELDS } NesscState;
extern NesscState *const nessc_state;
#define NESSC_STATE (*nessc_state)
#define NESSC_ZOOM (NESSC_STATE.ui_zoom > 0 ? NESSC_STATE.ui_zoom : 1.0)
void nessc_fonts_init(double size);
double nessc_font_ascent(int font);
void nessc_fill_rect(NesscCanvas c, NesscRect r, uint32_t hex, double a);
void nessc_horizontal_line(NesscCanvas c, double x0, double x1, double y, uint32_t hex, double a);
void nessc_vertical_line(NesscCanvas c, double x, double y0, double y1, uint32_t hex, double a);
double nessc_text_width(int font, const char *s);
enum { NESSC_ACCESS_TEXT, NESSC_ACCESS_BUTTON, NESSC_ACCESS_FIELD };
typedef struct { NesscRect r; const char *label; int kind; } NesscAccessItem;
void nessc_access_name(double x, double y, int kind, const char *name);
int nessc_access_items(const NesscAccessItem **out);
int nessc_access_popup_items(const NesscAccessItem **out);
void nessc_access_popup(int open);
void nessc_cut_text_mute(int on);
void nessc_cut_text_keep(const int *redo);
const char *nessc_cut_text_full(int i);
double nessc_draw_text_cut(NesscCanvas c, int font, const char *s, double x, double base, double maxw, uint32_t col, double a);
double nessc_draw_text(NesscCanvas c, int font, const char *s, double x, double base, uint32_t col, double a);
double nessc_draw_text_embossed(NesscCanvas c, int font, const char *s, double x, double base, double maxw,
                uint32_t col, uint32_t sh, double sha, double dy);
void nessc_draw_mono(NesscCanvas c, int font, double x0, double base, const char *s, int n,
               const uint8_t *cls, uint32_t solid, int64_t col0, int64_t ncols, double cw);
void nessc_draw_mono_gaps(NesscCanvas c, int font, double x0, double base, const char *s, int n, const uint8_t *cls, uint32_t solid,
                   int64_t col0, int64_t ncols, double cw, const int *gb, const int *gw, int ng);
void nessc_hint(NesscCanvas c, NesscRect r, const char *label);
void nessc_bulb(NesscCanvas c, NesscRect r);
double nessc_counts(NesscCanvas c, double right, double y, int err, int warn, int ok, int id, int arg);
double nessc_ease(double *off, double *t0, double ms);
double nessc_draw_mono_cut(NesscCanvas c, double x, double base, const char *s, uint32_t col, double maxw);
double nessc_draw_text_wrapped(NesscCanvas c, int font, const char *s, double x, double y, double w, double lh, uint32_t col);
int nessc_selection_hit(double x, double y);
int nessc_selection_active(void);
void nessc_selection_clear(void);
void nessc_selection_begin(double x, double y);
void nessc_selection_move(double x, double y);
int nessc_selection_contains(double x, double y);
char *nessc_selection_text(void);
void nessc_selection_draw(NesscCanvas c);
int nessc_selection_find(const char *s, NesscRect *r);
void nessc_click_zone(NesscRect r, int id, int arg, int enabled);
int nessc_is_pressed(int id, int arg);
void nessc_scrollbar_thumb(NesscCanvas c, NesscRect th, int on);
void nessc_scrollbar_at(NesscCanvas c, NesscRect view, NesscRect tr, double frac, double *v, double vmax, int inv, int hz);
void nessc_scrollbar(NesscCanvas c, NesscRect view, double content, double *sy);
int nessc_scrollbar_hit(double x, double y);
int nessc_scrollbar_press(double x, double y);
int nessc_scrollbar_wheel(double x, double y, double dx, double dy);
void nessc_scrollbar_drag(double x, double y);
void nessc_icon(NesscCanvas c, int ic, double cx, double cy, double s, uint32_t col, double a);
double nessc_push_button_width(int ic, const char *label);
double nessc_push_button(NesscCanvas c, double x, double y, double h, int ic, const char *label, int style,
              int enabled, int id, int arg);
void nessc_marker(NesscCanvas c, NesscRect r, uint32_t top, uint32_t bot, uint32_t brd);
double nessc_segmented_tabs(NesscCanvas c, double x, double y, double h, const char **labels, const int *ids, int n, int sel, int hot_id, double maxw);
void nessc_small_button(NesscCanvas c, NesscRect br, const char *label, int id, int arg);
void nessc_section_header(NesscCanvas c, NesscRect r, const char *t);
void nessc_segmented_buttons(NesscCanvas c, double *x, double y, const char *const *labels, const int *args, int n, int sel, int hot);
void nessc_severity_icon(NesscCanvas c, int sev, double x, double y);
void nessc_disclosure_triangle(NesscCanvas c, double x, double y, int open);
void nessc_format_bytes(char *o, size_t cap, double b);
void nessc_tooltip(NesscCanvas c);
int nessc_click_zone_at(double x, double y);
enum { NESSC_ROW_PLAIN, NESSC_ROW_SIDEBAR, NESSC_ROW_RULED };
void nessc_list_row(NesscCanvas c, NesscRect r, int sel, int kind);
void nessc_list_heading(NesscCanvas c, double x, double y, double w, const char *title);
void nessc_list_item(NesscCanvas c, NesscRect r, const char *title, int sel, int id, int arg);
void nessc_progress_bar(NesscCanvas c, NesscRect r, double frac);
typedef struct { char *s; size_t n, cap, caret, anchor; } NesscTextEdit;
void nessc_close_button(NesscCanvas c, NesscRect cr, int show, int id, int arg);
typedef const char *(*NesscTabName)(int i, char *buf, size_t cap);
void nessc_tabs(NesscCanvas c, NesscRect r, NesscRect bg, int n, int cur, int other, int keep, NesscTabName name, int hot_tab, int hot_close);
typedef struct {
    int (*of)(const NesscClickZone *h, int *strip);
    int (*pos)(int strip, int item);
    int (*move)(int strip, int item, int to);
} NesscOrder;
typedef struct { int strip, item, live; double x0, y; } NesscReorder;
extern NesscReorder nessc_reorder_state;
void nessc_order_reset(int *o, int n);
int nessc_order_position(const int *o, int n, int id);
void nessc_order_move(int *o, int n, int id, int to);
int nessc_reorder_press(const NesscClickZone *h, double x, const NesscOrder *o);
int nessc_reorder_drag(double x, const NesscOrder *o);
int nessc_reorder_release(void);
void nessc_reorder_mark(NesscCanvas c, const NesscOrder *o);
#define NESSC_MAX_COLUMNS 6
#define NESSC_MAX_TABLES 32
typedef struct { int tb, n, nmov, id, ord[NESSC_MAX_COLUMNS]; double b[NESSC_MAX_COLUMNS + 1], l[NESSC_MAX_COLUMNS], r[NESSC_MAX_COLUMNS]; } NesscColumns;
typedef struct {
    double w[NESSC_MAX_TABLES][NESSC_MAX_COLUMNS], b[NESSC_MAX_TABLES][NESSC_MAX_COLUMNS + 1], cur[NESSC_MAX_TABLES][NESSC_MAX_COLUMNS], fit[NESSC_MAX_TABLES][NESSC_MAX_COLUMNS];
    int ord[NESSC_MAX_TABLES][NESSC_MAX_COLUMNS], ordn[NESSC_MAX_TABLES], show[NESSC_MAX_TABLES][NESSC_MAX_COLUMNS], n[NESSC_MAX_TABLES];
    int w_tb, w_k, m_tb, m_i, m_to;
    double w_x0, w_w0, m_x0, m_x, m_off;
} NesscColumnState;
extern NesscColumnState nessc_columns_state;
void nessc_columns_layout(NesscColumns *k, int tb, double x0, double x1, const double *def, int n, int nmov);
double nessc_column_width(const NesscColumns *k, int i);
void nessc_column_fit(const NesscColumns *k, int i, double right);
void nessc_columns_edges(NesscCanvas c, const NesscColumns *k, double y0, double y1, int line);
void nessc_columns_header(NesscCanvas c, const NesscColumns *k, NesscRect bar, const char *const *lab, double zoom);
void nessc_split_edge(int tb, double x, double y0, double y1);
int nessc_columns_press(const NesscClickZone *h, double x, int clicks);
void nessc_columns_drag(double x);
int nessc_columns_target(double x);
int nessc_columns_order(const int *show, int n, int *ord);
int nessc_columns_move(void);
void nessc_columns_reset(int tb);
enum { NESSC_DOCK_MAX_ROWS = 4, NESSC_DOCK_MAX_CELLS = 4, NESSC_MAX_DOCKS = 8 };
typedef struct { int nr, nc[NESSC_DOCK_MAX_ROWS]; signed char id[NESSC_DOCK_MAX_ROWS][NESSC_DOCK_MAX_CELLS]; double rh[NESSC_DOCK_MAX_ROWS], cw[NESSC_DOCK_MAX_ROWS][NESSC_DOCK_MAX_CELLS]; } NesscDock;
typedef struct { char title[64]; void (*draw)(NesscCanvas c, NesscRect r, const void *ctx); const char *btn; int bhot, barg; } NesscSection;
void nessc_dock_define(int k, int n, const NesscDock *def, const NesscDock *narrow, double narrow_w);
void nessc_dock_draw(NesscCanvas c, NesscRect r, int k, const NesscSection *s, const void *ctx);
const NesscDock *nessc_dock_get(int k);
void nessc_dock_press(int hot, int arg, double x, double y);
void nessc_dock_drag(double x, double y);
int nessc_dock_release(void);
void nessc_dock_reset(int k);
void nessc_dock_save(NesscBuffer *b);
void nessc_dock_load(const NesscJson *v);
double nessc_text_field(NesscCanvas c, NesscRect r, const NesscTextEdit *e, const char *placeholder, int focused, int id);
size_t nessc_text_field_index(NesscRect r, const NesscTextEdit *e, double x);
int nessc_text_area_lines(const NesscTextEdit *e, const char *marked, double w);
void nessc_text_area(NesscCanvas c, NesscRect r, const NesscTextEdit *e, const char *marked, const char *placeholder, int focused, int maxl, int id, double caret[3]);
size_t nessc_text_area_index(NesscRect r, const NesscTextEdit *e, int maxl, double x, double y);
void nessc_header_arrow(NesscCanvas c, NesscRect hdr, int at_right, const char *glyph, int id, int arg);
int nessc_handle_click(int id, int arg);
#define NESSC_MAX_LINES 4096
#define NESSC_LINE_HEIGHT 18.0
extern size_t nessc_line_starts[NESSC_MAX_LINES], nessc_line_ends[NESSC_MAX_LINES];
int nessc_wrap(int font, const char *s, size_t n, double w);
double nessc_wrap_lines(int font, const char *s, size_t n, double w, size_t *brk, int maxb, int *nb);
void nessc_text_line(NesscCanvas c, int font, const char *s, size_t a, size_t b, double x, double base, uint32_t col);
double nessc_paragraph(NesscCanvas c, int font, const char *s, double x, double y, double w, uint32_t col, NesscRect clip);
double nessc_markdown(NesscCanvas c, const char *s, double x, double y, double w, uint32_t col, NesscRect clip, char *const *owner);
void nessc_frame_begin(void);
size_t nessc_markdown_plain(const char *s, char *out, size_t cap);
void nessc_edit_set(NesscTextEdit *e, size_t a, size_t b, const char *s, size_t n);
void nessc_edit_insert(NesscTextEdit *e, const char *s);
int nessc_edit_command(NesscTextEdit *e, const char *sel);
void nessc_edit_click(NesscTextEdit *e, size_t at, int clicks, int shift);
void nessc_edit_drag(NesscTextEdit *e, size_t at);
const char *nessc_edit_selected(const NesscTextEdit *e, size_t *n);
void nessc_status_bar(NesscCanvas c, NesscRect r);
void nessc_status_arrow(NesscCanvas c, NesscRect ar, NesscRect bar, int open, int right, int id, int arg);
void nessc_panel_header(NesscCanvas c, NesscRect hdr);
void nessc_panel_fold_button(NesscCanvas c, NesscRect br, int right, int id, int arg);
typedef struct { char s[160]; int on, id, arg; } NesscPill;
double nessc_pill(NesscCanvas c, double x, double y, const char *label, int on, int id, int arg, double maxw);
void nessc_checkbox(NesscCanvas c, double x, double y, int on);
void nessc_stat_tile(NesscCanvas c, NesscRect t, const char *label, const char *val, const char *sub);
void nessc_line_chart(NesscCanvas c, NesscRect r, const char *title, const char *val, const char *peak, const float *d, int cap, int n, int head, double maxv, uint32_t col);
double nessc_badge(NesscCanvas c, const char *s, double x, double y, double maxw, uint32_t bg, uint32_t fg, uint32_t bd, int bold);
int nessc_pills_rows(const NesscPill *p, int n, double w);
double nessc_pills(NesscCanvas c, const NesscPill *p, int n, double x, double y, double w);
typedef struct { double w, def, min, max; int open, right; } NesscPane;
NesscRect nessc_panes_layout(NesscPane *p, int n, NesscRect area, double min_center, NesscRect *out);
void nessc_panes_draw(NesscCanvas c, NesscRect hdr);
double nessc_panes_inset(int right);
void nessc_pane_header(NesscCanvas c, NesscRect hdr, const char *title, int i);
int nessc_panes_press(int i, double x, int clicks);
void nessc_panes_drag(double x);
int nessc_panes_release(void);
int nessc_panes_cursor(double x, double y);
typedef char *const *(*NesscDocumentText)(int id, char *title, size_t cap);
typedef int (*NesscPageDraw)(NesscCanvas c, NesscRect r, int doc);
typedef struct { int open, n, doc[32], cur[2], split, focus, keep_on, keep; double sy[2], h[2]; NesscRect half[2]; } NesscReader;
extern NesscReader nessc_reader;
void nessc_reader_keep(int doc);
void nessc_reader_show(int doc, int right);
void nessc_reader_close_tab(int i);
void nessc_reader_close_others(int keep_tab, int right_only);
void nessc_reader_split(int i);
int nessc_reader_focus_at(double x, double y);
int nessc_reader_menu(int i, double x, double y);
void nessc_reader_draw(NesscCanvas c, NesscRect r, NesscDocumentText doc, NesscPageDraw page);
enum { NESSC_POPUP_MOVE = 1, NESSC_POPUP_DOWN, NESSC_POPUP_UP, NESSC_POPUP_TEXT, NESSC_POPUP_COMMAND, NESSC_POPUP_SCROLL };
typedef struct NesscPopupView NesscPopupView;
struct NesscPopupView {
    double w, h;
    const uint8_t *(*frame)(NesscPopupView *v, double scale, int *pw, int *ph, size_t *stride);
    int (*event)(NesscPopupView *v, int type, double x, double y, const char *text);
    void (*paint)(NesscPopupView *v);
    int (*access)(const NesscAccessItem **out);
    void *ctx;
    NesscCanvas canvas;
};
typedef struct {
    void (*redraw)(void *w);
    void (*redraw_rect)(void *w, double x, double y, double ww, double h);
    void (*set_title)(void *w, const char *t);
    void (*clipboard_set)(void *w, const char *s, size_t n);
    char *(*clipboard_get)(void *w, size_t *n);
    char *(*open_panel)(void *w);
    char *(*save_panel)(void *w, const char *name);
    int (*alert)(void *w, const char *msg, const char *info, const char *b1, const char *b2, const char *b3);
    int (*menu)(void *w, const char *const *items, int n, double x, double y, unsigned char *toggled);
    void (*watch)(void *w, const char *root);
    int (*trash)(void *w, const char *path);
    void (*reveal)(void *w, const char *path);
    int (*resource)(void *w, const char *name, char *out, size_t cap);
    void (*set_key)(void *w, int tag, const char *key, int mods);
    void (*new_window)(void *w);
    char *(*prompt)(void *w, const char *msg, const char *def);
    void (*open_path)(void *w, const char *path);
    int (*clipboard_image)(void *w, const char *png_out);
    void (*clipboard_set_image)(void *w, const char *path);
    void (*window_close)(void *w);
    int (*popup)(void *w, double x, double y, NesscPopupView *v);
} NesscPlatform;
void nessc_platform_bind(const NesscPlatform *h, void *w);
void nessc_redraw(void);
void nessc_window_new(void);
void nessc_redraw_rect(double x, double y, double w, double h);
void nessc_window_title(const char *t);
void nessc_clipboard_set(const char *s, size_t n);
char *nessc_clipboard_get(size_t *n);
char *nessc_open_panel(void);
char *nessc_save_panel(const char *name);
int nessc_alert(const char *msg, const char *info, const char *b1, const char *b2, const char *b3);
int nessc_popup_menu(const char *const *items, int n, double x, double y);
int nessc_menu_toggled(int i);
void nessc_reveal_in_finder(const char *path);
int nessc_move_to_trash(const char *path);
void nessc_watch_folder(const char *root);
int nessc_resource(const char *name, char *out, size_t cap);
void nessc_set_shortcut(int tag, const char *key, int mods);
char *nessc_prompt(const char *msg, const char *def);
void nessc_open_file(const char *path);
int nessc_clipboard_image(const char *png_out);
void nessc_clipboard_set_image(const char *path);
void nessc_window_close(void);
int nessc_popup_show(double x, double y, NesscPopupView *v);
int nessc_menu_run(const char *const *items, int n, double x, double y, unsigned char *toggled);
int nessc_dialog_run(const char *msg, const char *info, const char *b1, const char *b2, const char *b3, char *field, size_t cap);
char *nessc_path_dialog(const char *msg, const char *name);
