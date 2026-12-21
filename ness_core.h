#pragma once
#include "ness_common.h"
#include "ness_lang.h"
#include "ness_json.h"
#include "ness_canvas.h"
#include <math.h>
#include <ctype.h>
typedef struct { NessRect r; int id, arg, enabled, owner; } NessClickZone;
typedef struct { NessRect r; int owner, off, len; } NessCutText;
typedef struct { NessRect view, tr; double *v, vmax, frac; int inv, hz, owner; } NessScrollbar;
enum { NESS_FONT_MONO, NESS_FONT_UI, NESS_FONT_UI_BOLD, NESS_FONT_TITLE, NESS_FONT_SMALL, NESS_FONT_SMALL_BOLD, NESS_FONT_BIG, NESS_FONT_GUTTER, NESS_FONT_MONO_BOLD, NESS_FONT_MONO_ITALIC, NESS_FONT_ZUI, NESS_FONT_ZUI_BOLD, NESS_FONT_ZTITLE, NESS_FONT_ZSMALL, NESS_FONT_ZSMALL_BOLD, NESS_FONT_COUNT };
enum { NESS_ICON_NONE, NESS_ICON_PLAY, NESS_ICON_PAUSE, NESS_ICON_STOP, NESS_ICON_BUG, NESS_ICON_SIDEBAR, NESS_ICON_CONSOLE,
       NESS_ICON_STEP_OVER, NESS_ICON_STEP_INTO, NESS_ICON_STEP_OUT, NESS_ICON_SEARCH, NESS_ICON_MAP };
enum { NESS_BUTTON_NORMAL, NESS_BUTTON_BLUE, NESS_BUTTON_RED };
enum { NESS_PART_EDIT = 1, NESS_PART_EDIT2, NESS_PART_TABS, NESS_PART_SIDE, NESS_PART_PANEL, NESS_PART_TOOL, NESS_PART_STATUS, NESS_PART_FLOAT };
enum { NESS_DRAG_SCROLLBAR = 64, NESS_DRAG_PANE_EDGE, NESS_DRAG_REORDER, NESS_DRAG_COLUMN_EDGE, NESS_DRAG_COLUMN_MOVE, NESS_DRAG_DOCK };
enum { NESS_ZONE = 0x7000, NESS_ZONE_CODE_COPY, NESS_ZONE_TEXT, NESS_ZONE_PANE_EDGE, NESS_ZONE_PANE_REOPEN, NESS_ZONE_TAB, NESS_ZONE_TAB_CLOSE, NESS_ZONE_HALF_CLOSE, NESS_ZONE_PANE_FOLD, NESS_ZONE_COLUMN_EDGE, NESS_ZONE_COLUMN_TITLE, NESS_ZONE_SECTION, NESS_ZONE_DOCK_COLUMN_EDGE, NESS_ZONE_DOCK_ROW_EDGE };
#define NESS_MAX_GLYPHS 4096
#define NESS_TAB_WIDTH 4
#define NESS_STATE_FIELDS                                                    \
    double w, h;                                                     \
    double ui_zoom, cw, lh, asc, desc;                               \
    NessClickZone hot[1024];                                                   \
    int nhot, hot_owner;                                             \
    int pressed, pressed_arg, pressed_inside;                        \
    int drag;                                                        \
    double drag_off;                                                 \
    NessScrollbar sb[32], sbd;                                                \
    int nsb;                                                         \
    NessCutText trunc[512];                                                \
    int ntrunc;                                                      \
    char tip_text[1200];                                             \
    NessRect hover_r;                                                   \
    double hover_x, hover_y;                                         \
    int hover_visible;                                               \
    int side_right;                                                  \
    int (*float_at)(double x, double y);
typedef struct { NESS_STATE_FIELDS } NessState;
extern NessState *const ness_state;
#define NESS_STATE (*ness_state)
#define NESS_ZOOM (NESS_STATE.ui_zoom > 0 ? NESS_STATE.ui_zoom : 1.0)
void ness_fonts_init(double size);
double ness_font_ascent(int font);
void ness_fill_rect(NessCanvas c, NessRect r, uint32_t hex, double a);
void ness_horizontal_line(NessCanvas c, double x0, double x1, double y, uint32_t hex, double a);
void ness_vertical_line(NessCanvas c, double x, double y0, double y1, uint32_t hex, double a);
double ness_text_width(int font, const char *s);
enum { NESS_ACCESS_TEXT, NESS_ACCESS_BUTTON, NESS_ACCESS_FIELD };
typedef struct { NessRect r; const char *label; int kind; } NessAccessItem;
void ness_access_name(double x, double y, int kind, const char *name);
int ness_access_items(const NessAccessItem **out);
int ness_access_popup_items(const NessAccessItem **out);
void ness_access_popup(int open);
void ness_cut_text_mute(int on);
void ness_cut_text_keep(const int *redo);
const char *ness_cut_text_full(int i);
double ness_draw_text_cut(NessCanvas c, int font, const char *s, double x, double base, double maxw, uint32_t col, double a);
double ness_draw_text(NessCanvas c, int font, const char *s, double x, double base, uint32_t col, double a);
double ness_draw_text_embossed(NessCanvas c, int font, const char *s, double x, double base, double maxw,
                uint32_t col, uint32_t sh, double sha, double dy);
void ness_draw_mono(NessCanvas c, int font, double x0, double base, const char *s, int n,
               const uint8_t *cls, uint32_t solid, int64_t col0, int64_t ncols, double cw);
void ness_draw_mono_gaps(NessCanvas c, int font, double x0, double base, const char *s, int n, const uint8_t *cls, uint32_t solid,
                   int64_t col0, int64_t ncols, double cw, const int *gb, const int *gw, int ng);
void ness_hint(NessCanvas c, NessRect r, const char *label);
void ness_bulb(NessCanvas c, NessRect r);
double ness_counts(NessCanvas c, double right, double y, int err, int warn, int ok, int id, int arg);
double ness_ease(double *off, double *t0, double ms);
double ness_draw_mono_cut(NessCanvas c, double x, double base, const char *s, uint32_t col, double maxw);
double ness_draw_text_wrapped(NessCanvas c, int font, const char *s, double x, double y, double w, double lh, uint32_t col);
int ness_selection_hit(double x, double y);
int ness_selection_active(void);
void ness_selection_clear(void);
void ness_selection_begin(double x, double y);
void ness_selection_move(double x, double y);
int ness_selection_contains(double x, double y);
char *ness_selection_text(void);
void ness_selection_draw(NessCanvas c);
int ness_selection_find(const char *s, NessRect *r);
void ness_click_zone(NessRect r, int id, int arg, int enabled);
int ness_is_pressed(int id, int arg);
void ness_scrollbar_thumb(NessCanvas c, NessRect th, int on);
void ness_scrollbar_at(NessCanvas c, NessRect view, NessRect tr, double frac, double *v, double vmax, int inv, int hz);
void ness_scrollbar(NessCanvas c, NessRect view, double content, double *sy);
int ness_scrollbar_hit(double x, double y);
int ness_scrollbar_press(double x, double y);
int ness_scrollbar_wheel(double x, double y, double dx, double dy);
void ness_scrollbar_drag(double x, double y);
void ness_icon(NessCanvas c, int ic, double cx, double cy, double s, uint32_t col, double a);
double ness_push_button_width(int ic, const char *label);
double ness_push_button(NessCanvas c, double x, double y, double h, int ic, const char *label, int style,
              int enabled, int id, int arg);
void ness_marker(NessCanvas c, NessRect r, uint32_t top, uint32_t bot, uint32_t brd);
double ness_segmented_tabs(NessCanvas c, double x, double y, double h, const char **labels, const int *ids, int n, int sel, int hot_id, double maxw);
void ness_small_button(NessCanvas c, NessRect br, const char *label, int id, int arg);
void ness_section_header(NessCanvas c, NessRect r, const char *t);
void ness_segmented_buttons(NessCanvas c, double *x, double y, const char *const *labels, const int *args, int n, int sel, int hot);
void ness_severity_icon(NessCanvas c, int sev, double x, double y);
void ness_disclosure_triangle(NessCanvas c, double x, double y, int open);
void ness_format_bytes(char *o, size_t cap, double b);
void ness_tooltip(NessCanvas c);
int ness_click_zone_at(double x, double y);
enum { NESS_ROW_PLAIN, NESS_ROW_SIDEBAR, NESS_ROW_RULED };
void ness_list_row(NessCanvas c, NessRect r, int sel, int kind);
void ness_list_heading(NessCanvas c, double x, double y, double w, const char *title);
void ness_list_item(NessCanvas c, NessRect r, const char *title, int sel, int id, int arg);
void ness_progress_bar(NessCanvas c, NessRect r, double frac);
typedef struct { char *s; size_t n, cap, caret, anchor; } NessTextEdit;
void ness_close_button(NessCanvas c, NessRect cr, int show, int id, int arg);
typedef const char *(*NessTabName)(int i, char *buf, size_t cap);
void ness_tabs(NessCanvas c, NessRect r, NessRect bg, int n, int cur, int other, int keep, NessTabName name, int hot_tab, int hot_close);
typedef struct {
    int (*of)(const NessClickZone *h, int *strip);
    int (*pos)(int strip, int item);
    int (*move)(int strip, int item, int to);
} NessOrder;
typedef struct { int strip, item, live; double x0, y; } NessReorder;
extern NessReorder ness_reorder_state;
void ness_order_reset(int *o, int n);
int ness_order_position(const int *o, int n, int id);
void ness_order_move(int *o, int n, int id, int to);
int ness_reorder_press(const NessClickZone *h, double x, const NessOrder *o);
int ness_reorder_drag(double x, const NessOrder *o);
int ness_reorder_release(void);
void ness_reorder_mark(NessCanvas c, const NessOrder *o);
#define NESS_MAX_COLUMNS 6
#define NESS_MAX_TABLES 32
typedef struct { int tb, n, nmov, id, ord[NESS_MAX_COLUMNS]; double b[NESS_MAX_COLUMNS + 1], l[NESS_MAX_COLUMNS], r[NESS_MAX_COLUMNS]; } NessColumns;
typedef struct {
    double w[NESS_MAX_TABLES][NESS_MAX_COLUMNS], b[NESS_MAX_TABLES][NESS_MAX_COLUMNS + 1], cur[NESS_MAX_TABLES][NESS_MAX_COLUMNS], fit[NESS_MAX_TABLES][NESS_MAX_COLUMNS];
    int ord[NESS_MAX_TABLES][NESS_MAX_COLUMNS], ordn[NESS_MAX_TABLES], show[NESS_MAX_TABLES][NESS_MAX_COLUMNS], n[NESS_MAX_TABLES];
    int w_tb, w_k, m_tb, m_i, m_to;
    double w_x0, w_w0, m_x0, m_x, m_off;
} NessColumnState;
extern NessColumnState ness_columns_state;
void ness_columns_layout(NessColumns *k, int tb, double x0, double x1, const double *def, int n, int nmov);
double ness_column_width(const NessColumns *k, int i);
void ness_column_fit(const NessColumns *k, int i, double right);
void ness_columns_edges(NessCanvas c, const NessColumns *k, double y0, double y1, int line);
void ness_columns_header(NessCanvas c, const NessColumns *k, NessRect bar, const char *const *lab, double zoom);
void ness_split_edge(int tb, double x, double y0, double y1);
int ness_columns_press(const NessClickZone *h, double x, int clicks);
void ness_columns_drag(double x);
int ness_columns_target(double x);
int ness_columns_order(const int *show, int n, int *ord);
int ness_columns_move(void);
void ness_columns_reset(int tb);
enum { NESS_DOCK_MAX_ROWS = 4, NESS_DOCK_MAX_CELLS = 4, NESS_MAX_DOCKS = 8 };
typedef struct { int nr, nc[NESS_DOCK_MAX_ROWS]; signed char id[NESS_DOCK_MAX_ROWS][NESS_DOCK_MAX_CELLS]; double rh[NESS_DOCK_MAX_ROWS], cw[NESS_DOCK_MAX_ROWS][NESS_DOCK_MAX_CELLS]; } NessDock;
typedef struct { char title[64]; void (*draw)(NessCanvas c, NessRect r, const void *ctx); const char *btn; int bhot, barg; } NessSection;
void ness_dock_define(int k, int n, const NessDock *def, const NessDock *narrow, double narrow_w);
void ness_dock_draw(NessCanvas c, NessRect r, int k, const NessSection *s, const void *ctx);
const NessDock *ness_dock_get(int k);
void ness_dock_press(int hot, int arg, double x, double y);
void ness_dock_drag(double x, double y);
int ness_dock_release(void);
void ness_dock_reset(int k);
void ness_dock_save(NessBuffer *b);
void ness_dock_load(const NessJson *v);
double ness_text_field(NessCanvas c, NessRect r, const NessTextEdit *e, const char *placeholder, int focused, int id);
size_t ness_text_field_index(NessRect r, const NessTextEdit *e, double x);
int ness_text_area_lines(const NessTextEdit *e, const char *marked, double w);
void ness_text_area(NessCanvas c, NessRect r, const NessTextEdit *e, const char *marked, const char *placeholder, int focused, int maxl, int id, double caret[3]);
size_t ness_text_area_index(NessRect r, const NessTextEdit *e, int maxl, double x, double y);
void ness_header_arrow(NessCanvas c, NessRect hdr, int at_right, const char *glyph, int id, int arg);
int ness_handle_click(int id, int arg);
#define NESS_MAX_LINES 4096
#define NESS_LINE_HEIGHT 18.0
extern size_t ness_line_starts[NESS_MAX_LINES], ness_line_ends[NESS_MAX_LINES];
int ness_wrap(int font, const char *s, size_t n, double w);
double ness_wrap_lines(int font, const char *s, size_t n, double w, size_t *brk, int maxb, int *nb);
void ness_text_line(NessCanvas c, int font, const char *s, size_t a, size_t b, double x, double base, uint32_t col);
double ness_paragraph(NessCanvas c, int font, const char *s, double x, double y, double w, uint32_t col, NessRect clip);
double ness_markdown(NessCanvas c, const char *s, double x, double y, double w, uint32_t col, NessRect clip, char *const *owner);
void ness_frame_begin(void);
size_t ness_markdown_plain(const char *s, char *out, size_t cap);
void ness_edit_set(NessTextEdit *e, size_t a, size_t b, const char *s, size_t n);
void ness_edit_insert(NessTextEdit *e, const char *s);
int ness_edit_command(NessTextEdit *e, const char *sel);
void ness_edit_click(NessTextEdit *e, size_t at, int clicks, int shift);
void ness_edit_drag(NessTextEdit *e, size_t at);
const char *ness_edit_selected(const NessTextEdit *e, size_t *n);
void ness_status_bar(NessCanvas c, NessRect r);
void ness_status_arrow(NessCanvas c, NessRect ar, NessRect bar, int open, int right, int id, int arg);
void ness_panel_header(NessCanvas c, NessRect hdr);
void ness_panel_fold_button(NessCanvas c, NessRect br, int right, int id, int arg);
typedef struct { char s[160]; int on, id, arg; } NessPill;
double ness_pill(NessCanvas c, double x, double y, const char *label, int on, int id, int arg, double maxw);
void ness_checkbox(NessCanvas c, double x, double y, int on);
void ness_stat_tile(NessCanvas c, NessRect t, const char *label, const char *val, const char *sub);
void ness_line_chart(NessCanvas c, NessRect r, const char *title, const char *val, const char *peak, const float *d, int cap, int n, int head, double maxv, uint32_t col);
double ness_badge(NessCanvas c, const char *s, double x, double y, double maxw, uint32_t bg, uint32_t fg, uint32_t bd, int bold);
int ness_pills_rows(const NessPill *p, int n, double w);
double ness_pills(NessCanvas c, const NessPill *p, int n, double x, double y, double w);
typedef struct { double w, def, min, max; int open, right; } NessPane;
NessRect ness_panes_layout(NessPane *p, int n, NessRect area, double min_center, NessRect *out);
void ness_panes_draw(NessCanvas c, NessRect hdr);
double ness_panes_inset(int right);
void ness_pane_header(NessCanvas c, NessRect hdr, const char *title, int i);
int ness_panes_press(int i, double x, int clicks);
void ness_panes_drag(double x);
int ness_panes_release(void);
int ness_panes_cursor(double x, double y);
typedef char *const *(*NessDocumentText)(int id, char *title, size_t cap);
typedef int (*NessPageDraw)(NessCanvas c, NessRect r, int doc);
typedef struct { int open, n, doc[32], cur[2], split, focus, keep_on, keep; double sy[2], h[2]; NessRect half[2]; } NessReader;
extern NessReader ness_reader;
void ness_reader_keep(int doc);
void ness_reader_show(int doc, int right);
void ness_reader_close_tab(int i);
void ness_reader_close_others(int keep_tab, int right_only);
void ness_reader_split(int i);
int ness_reader_focus_at(double x, double y);
int ness_reader_menu(int i, double x, double y);
void ness_reader_draw(NessCanvas c, NessRect r, NessDocumentText doc, NessPageDraw page);
enum { NESS_POPUP_MOVE = 1, NESS_POPUP_DOWN, NESS_POPUP_UP, NESS_POPUP_TEXT, NESS_POPUP_COMMAND, NESS_POPUP_SCROLL };
typedef struct NessPopupView NessPopupView;
struct NessPopupView {
    double w, h;
    const uint8_t *(*frame)(NessPopupView *v, double scale, int *pw, int *ph, size_t *stride);
    int (*event)(NessPopupView *v, int type, double x, double y, const char *text);
    void (*paint)(NessPopupView *v);
    int (*access)(const NessAccessItem **out);
    void *ctx;
    NessCanvas canvas;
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
    int (*popup)(void *w, double x, double y, NessPopupView *v);
} NessPlatform;
void ness_platform_bind(const NessPlatform *h, void *w);
void ness_redraw(void);
void ness_window_new(void);
void ness_redraw_rect(double x, double y, double w, double h);
void ness_window_title(const char *t);
void ness_clipboard_set(const char *s, size_t n);
char *ness_clipboard_get(size_t *n);
char *ness_open_panel(void);
char *ness_save_panel(const char *name);
int ness_alert(const char *msg, const char *info, const char *b1, const char *b2, const char *b3);
int ness_popup_menu(const char *const *items, int n, double x, double y);
int ness_menu_toggled(int i);
void ness_reveal_in_finder(const char *path);
int ness_move_to_trash(const char *path);
void ness_watch_folder(const char *root);
int ness_resource(const char *name, char *out, size_t cap);
void ness_set_shortcut(int tag, const char *key, int mods);
char *ness_prompt(const char *msg, const char *def);
void ness_open_file(const char *path);
int ness_clipboard_image(const char *png_out);
void ness_clipboard_set_image(const char *path);
void ness_window_close(void);
int ness_popup_show(double x, double y, NessPopupView *v);
int ness_menu_run(const char *const *items, int n, double x, double y, unsigned char *toggled);
int ness_dialog_run(const char *msg, const char *info, const char *b1, const char *b2, const char *b3, char *field, size_t cap);
char *ness_path_dialog(const char *msg, const char *name);
