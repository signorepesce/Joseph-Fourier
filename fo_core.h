#pragma once
#include "fo_common.h"
#include "fo_lang.h"
#include "fo_json.h"
#include "fo_canvas.h"
#include <math.h>
#include <ctype.h>
typedef struct { FoRect r; int id, arg, enabled, owner; } FoClickZone;
typedef struct { FoRect r; int owner, off, len; } FoCutText;
typedef struct { FoRect view, tr; double *v, vmax, frac; int inv, hz, owner; } FoScrollbar;
enum { FO_FONT_MONO, FO_FONT_UI, FO_FONT_UI_BOLD, FO_FONT_TITLE, FO_FONT_SMALL, FO_FONT_SMALL_BOLD, FO_FONT_BIG, FO_FONT_GUTTER, FO_FONT_MONO_BOLD, FO_FONT_MONO_ITALIC, FO_FONT_ZUI, FO_FONT_ZUI_BOLD, FO_FONT_ZTITLE, FO_FONT_ZSMALL, FO_FONT_ZSMALL_BOLD, FO_FONT_COUNT };
enum { FO_ICON_NONE, FO_ICON_PLAY, FO_ICON_PAUSE, FO_ICON_STOP, FO_ICON_BUG, FO_ICON_SIDEBAR, FO_ICON_CONSOLE,
       FO_ICON_STEP_OVER, FO_ICON_STEP_INTO, FO_ICON_STEP_OUT, FO_ICON_SEARCH, FO_ICON_MAP };
enum { FO_BUTTON_NORMAL, FO_BUTTON_BLUE, FO_BUTTON_RED };
enum { FO_PART_EDIT = 1, FO_PART_EDIT2, FO_PART_TABS, FO_PART_SIDE, FO_PART_PANEL, FO_PART_TOOL, FO_PART_STATUS, FO_PART_FLOAT };
enum { FO_DRAG_SCROLLBAR = 64, FO_DRAG_PANE_EDGE, FO_DRAG_REORDER, FO_DRAG_COLUMN_EDGE, FO_DRAG_COLUMN_MOVE, FO_DRAG_DOCK };
enum { FO_ZONE = 0x7000, FO_ZONE_CODE_COPY, FO_ZONE_TEXT, FO_ZONE_PANE_EDGE, FO_ZONE_PANE_REOPEN, FO_ZONE_TAB, FO_ZONE_TAB_CLOSE, FO_ZONE_HALF_CLOSE, FO_ZONE_PANE_FOLD, FO_ZONE_COLUMN_EDGE, FO_ZONE_COLUMN_TITLE, FO_ZONE_SECTION, FO_ZONE_DOCK_COLUMN_EDGE, FO_ZONE_DOCK_ROW_EDGE };
#define FO_MAX_GLYPHS 4096
#define FO_TAB_WIDTH 4
#define FO_STATE_FIELDS                                                    \
    double w, h;                                                     \
    double ui_zoom, cw, lh, asc, desc;                               \
    FoClickZone hot[1024];                                                   \
    int nhot, hot_owner;                                             \
    int pressed, pressed_arg, pressed_inside;                        \
    int drag;                                                        \
    double drag_off;                                                 \
    FoScrollbar sb[32], sbd;                                                \
    int nsb;                                                         \
    FoCutText trunc[512];                                                \
    int ntrunc;                                                      \
    char tip_text[1200];                                             \
    FoRect hover_r;                                                   \
    double hover_x, hover_y;                                         \
    int hover_visible;                                               \
    int side_right;                                                  \
    int (*float_at)(double x, double y);
typedef struct { FO_STATE_FIELDS } FoState;
extern FoState *const fo_state;
#define FO_STATE (*fo_state)
#define FO_ZOOM (FO_STATE.ui_zoom > 0 ? FO_STATE.ui_zoom : 1.0)
void fo_fonts_init(double size);
double fo_font_ascent(int font);
void fo_fill_rect(FoCanvas c, FoRect r, uint32_t hex, double a);
void fo_horizontal_line(FoCanvas c, double x0, double x1, double y, uint32_t hex, double a);
void fo_vertical_line(FoCanvas c, double x, double y0, double y1, uint32_t hex, double a);
double fo_text_width(int font, const char *s);
enum { FO_ACCESS_TEXT, FO_ACCESS_BUTTON, FO_ACCESS_FIELD };
typedef struct { FoRect r; const char *label; int kind; } FoAccessItem;
void fo_access_name(double x, double y, int kind, const char *name);
int fo_access_items(const FoAccessItem **out);
int fo_access_popup_items(const FoAccessItem **out);
void fo_access_popup(int open);
void fo_cut_text_mute(int on);
void fo_cut_text_keep(const int *redo);
const char *fo_cut_text_full(int i);
double fo_draw_text_cut(FoCanvas c, int font, const char *s, double x, double base, double maxw, uint32_t col, double a);
double fo_draw_text(FoCanvas c, int font, const char *s, double x, double base, uint32_t col, double a);
double fo_draw_text_embossed(FoCanvas c, int font, const char *s, double x, double base, double maxw,
                uint32_t col, uint32_t sh, double sha, double dy);
void fo_draw_mono(FoCanvas c, int font, double x0, double base, const char *s, int n,
               const uint8_t *cls, uint32_t solid, int64_t col0, int64_t ncols, double cw);
void fo_draw_mono_gaps(FoCanvas c, int font, double x0, double base, const char *s, int n, const uint8_t *cls, uint32_t solid,
                   int64_t col0, int64_t ncols, double cw, const int *gb, const int *gw, int ng);
void fo_hint(FoCanvas c, FoRect r, const char *label);
void fo_bulb(FoCanvas c, FoRect r);
double fo_counts(FoCanvas c, double right, double y, int err, int warn, int ok, int id, int arg);
double fo_ease(double *off, double *t0, double ms);
double fo_draw_mono_cut(FoCanvas c, double x, double base, const char *s, uint32_t col, double maxw);
double fo_draw_text_wrapped(FoCanvas c, int font, const char *s, double x, double y, double w, double lh, uint32_t col);
int fo_selection_hit(double x, double y);
int fo_selection_active(void);
void fo_selection_clear(void);
void fo_selection_begin(double x, double y);
void fo_selection_move(double x, double y);
int fo_selection_contains(double x, double y);
char *fo_selection_text(void);
void fo_selection_draw(FoCanvas c);
int fo_selection_find(const char *s, FoRect *r);
void fo_click_zone(FoRect r, int id, int arg, int enabled);
int fo_is_pressed(int id, int arg);
void fo_scrollbar_thumb(FoCanvas c, FoRect th, int on);
void fo_scrollbar_at(FoCanvas c, FoRect view, FoRect tr, double frac, double *v, double vmax, int inv, int hz);
void fo_scrollbar(FoCanvas c, FoRect view, double content, double *sy);
int fo_scrollbar_hit(double x, double y);
int fo_scrollbar_press(double x, double y);
int fo_scrollbar_wheel(double x, double y, double dx, double dy);
void fo_scrollbar_drag(double x, double y);
void fo_icon(FoCanvas c, int ic, double cx, double cy, double s, uint32_t col, double a);
double fo_push_button_width(int ic, const char *label);
double fo_push_button(FoCanvas c, double x, double y, double h, int ic, const char *label, int style,
              int enabled, int id, int arg);
void fo_marker(FoCanvas c, FoRect r, uint32_t top, uint32_t bot, uint32_t brd);
double fo_segmented_tabs(FoCanvas c, double x, double y, double h, const char **labels, const int *ids, int n, int sel, int hot_id, double maxw);
void fo_small_button(FoCanvas c, FoRect br, const char *label, int id, int arg);
void fo_section_header(FoCanvas c, FoRect r, const char *t);
void fo_segmented_buttons(FoCanvas c, double *x, double y, const char *const *labels, const int *args, int n, int sel, int hot);
void fo_severity_icon(FoCanvas c, int sev, double x, double y);
void fo_disclosure_triangle(FoCanvas c, double x, double y, int open);
void fo_format_bytes(char *o, size_t cap, double b);
void fo_tooltip(FoCanvas c);
int fo_click_zone_at(double x, double y);
enum { FO_ROW_PLAIN, FO_ROW_SIDEBAR, FO_ROW_RULED };
void fo_list_row(FoCanvas c, FoRect r, int sel, int kind);
void fo_list_heading(FoCanvas c, double x, double y, double w, const char *title);
void fo_list_item(FoCanvas c, FoRect r, const char *title, int sel, int id, int arg);
void fo_progress_bar(FoCanvas c, FoRect r, double frac);
typedef struct { char *s; size_t n, cap, caret, anchor; } FoTextEdit;
void fo_close_button(FoCanvas c, FoRect cr, int show, int id, int arg);
typedef const char *(*FoTabName)(int i, char *buf, size_t cap);
void fo_tabs(FoCanvas c, FoRect r, FoRect bg, int n, int cur, int other, int keep, FoTabName name, int hot_tab, int hot_close);
typedef struct {
    int (*of)(const FoClickZone *h, int *strip);
    int (*pos)(int strip, int item);
    int (*move)(int strip, int item, int to);
} FoOrder;
typedef struct { int strip, item, live; double x0, y; } FoReorder;
extern FoReorder fo_reorder_state;
void fo_order_reset(int *o, int n);
int fo_order_position(const int *o, int n, int id);
void fo_order_move(int *o, int n, int id, int to);
int fo_reorder_press(const FoClickZone *h, double x, const FoOrder *o);
int fo_reorder_drag(double x, const FoOrder *o);
int fo_reorder_release(void);
void fo_reorder_mark(FoCanvas c, const FoOrder *o);
#define FO_MAX_COLUMNS 6
#define FO_MAX_TABLES 32
typedef struct { int tb, n, nmov, id, ord[FO_MAX_COLUMNS]; double b[FO_MAX_COLUMNS + 1], l[FO_MAX_COLUMNS], r[FO_MAX_COLUMNS]; } FoColumns;
typedef struct {
    double w[FO_MAX_TABLES][FO_MAX_COLUMNS], b[FO_MAX_TABLES][FO_MAX_COLUMNS + 1], cur[FO_MAX_TABLES][FO_MAX_COLUMNS], fit[FO_MAX_TABLES][FO_MAX_COLUMNS];
    int ord[FO_MAX_TABLES][FO_MAX_COLUMNS], ordn[FO_MAX_TABLES], show[FO_MAX_TABLES][FO_MAX_COLUMNS], n[FO_MAX_TABLES];
    int w_tb, w_k, m_tb, m_i, m_to;
    double w_x0, w_w0, m_x0, m_x, m_off;
} FoColumnState;
extern FoColumnState fo_columns_state;
void fo_columns_layout(FoColumns *k, int tb, double x0, double x1, const double *def, int n, int nmov);
double fo_column_width(const FoColumns *k, int i);
void fo_column_fit(const FoColumns *k, int i, double right);
void fo_columns_edges(FoCanvas c, const FoColumns *k, double y0, double y1, int line);
void fo_columns_header(FoCanvas c, const FoColumns *k, FoRect bar, const char *const *lab, double zoom);
void fo_split_edge(int tb, double x, double y0, double y1);
int fo_columns_press(const FoClickZone *h, double x, int clicks);
void fo_columns_drag(double x);
int fo_columns_target(double x);
int fo_columns_order(const int *show, int n, int *ord);
int fo_columns_move(void);
void fo_columns_reset(int tb);
enum { FO_DOCK_MAX_ROWS = 4, FO_DOCK_MAX_CELLS = 4, FO_MAX_DOCKS = 8 };
typedef struct { int nr, nc[FO_DOCK_MAX_ROWS]; signed char id[FO_DOCK_MAX_ROWS][FO_DOCK_MAX_CELLS]; double rh[FO_DOCK_MAX_ROWS], cw[FO_DOCK_MAX_ROWS][FO_DOCK_MAX_CELLS]; } FoDock;
typedef struct { char title[64]; void (*draw)(FoCanvas c, FoRect r, const void *ctx); const char *btn; int bhot, barg; } FoSection;
void fo_dock_define(int k, int n, const FoDock *def, const FoDock *narrow, double narrow_w);
void fo_dock_draw(FoCanvas c, FoRect r, int k, const FoSection *s, const void *ctx);
const FoDock *fo_dock_get(int k);
void fo_dock_press(int hot, int arg, double x, double y);
void fo_dock_drag(double x, double y);
int fo_dock_release(void);
void fo_dock_reset(int k);
void fo_dock_save(FoBuffer *b);
void fo_dock_load(const FoJson *v);
double fo_text_field(FoCanvas c, FoRect r, const FoTextEdit *e, const char *placeholder, int focused, int id);
size_t fo_text_field_index(FoRect r, const FoTextEdit *e, double x);
int fo_text_area_lines(const FoTextEdit *e, const char *marked, double w);
void fo_text_area(FoCanvas c, FoRect r, const FoTextEdit *e, const char *marked, const char *placeholder, int focused, int maxl, int id, double caret[3]);
size_t fo_text_area_index(FoRect r, const FoTextEdit *e, int maxl, double x, double y);
void fo_header_arrow(FoCanvas c, FoRect hdr, int at_right, const char *glyph, int id, int arg);
int fo_handle_click(int id, int arg);
#define FO_MAX_LINES 4096
#define FO_LINE_HEIGHT 18.0
extern size_t fo_line_starts[FO_MAX_LINES], fo_line_ends[FO_MAX_LINES];
int fo_wrap(int font, const char *s, size_t n, double w);
double fo_wrap_lines(int font, const char *s, size_t n, double w, size_t *brk, int maxb, int *nb);
void fo_text_line(FoCanvas c, int font, const char *s, size_t a, size_t b, double x, double base, uint32_t col);
double fo_paragraph(FoCanvas c, int font, const char *s, double x, double y, double w, uint32_t col, FoRect clip);
double fo_markdown(FoCanvas c, const char *s, double x, double y, double w, uint32_t col, FoRect clip, char *const *owner);
void fo_frame_begin(void);
size_t fo_markdown_plain(const char *s, char *out, size_t cap);
void fo_edit_set(FoTextEdit *e, size_t a, size_t b, const char *s, size_t n);
void fo_edit_insert(FoTextEdit *e, const char *s);
int fo_edit_command(FoTextEdit *e, const char *sel);
void fo_edit_click(FoTextEdit *e, size_t at, int clicks, int shift);
void fo_edit_drag(FoTextEdit *e, size_t at);
const char *fo_edit_selected(const FoTextEdit *e, size_t *n);
void fo_status_bar(FoCanvas c, FoRect r);
void fo_status_arrow(FoCanvas c, FoRect ar, FoRect bar, int open, int right, int id, int arg);
void fo_panel_header(FoCanvas c, FoRect hdr);
void fo_panel_fold_button(FoCanvas c, FoRect br, int right, int id, int arg);
typedef struct { char s[160]; int on, id, arg; } FoPill;
double fo_pill(FoCanvas c, double x, double y, const char *label, int on, int id, int arg, double maxw);
void fo_checkbox(FoCanvas c, double x, double y, int on);
void fo_stat_tile(FoCanvas c, FoRect t, const char *label, const char *val, const char *sub);
void fo_line_chart(FoCanvas c, FoRect r, const char *title, const char *val, const char *peak, const float *d, int cap, int n, int head, double maxv, uint32_t col);
double fo_badge(FoCanvas c, const char *s, double x, double y, double maxw, uint32_t bg, uint32_t fg, uint32_t bd, int bold);
int fo_pills_rows(const FoPill *p, int n, double w);
double fo_pills(FoCanvas c, const FoPill *p, int n, double x, double y, double w);
typedef struct { double w, def, min, max; int open, right; } FoPane;
FoRect fo_panes_layout(FoPane *p, int n, FoRect area, double min_center, FoRect *out);
void fo_panes_draw(FoCanvas c, FoRect hdr);
double fo_panes_inset(int right);
void fo_pane_header(FoCanvas c, FoRect hdr, const char *title, int i);
int fo_panes_press(int i, double x, int clicks);
void fo_panes_drag(double x);
int fo_panes_release(void);
int fo_panes_cursor(double x, double y);
typedef char *const *(*FoDocumentText)(int id, char *title, size_t cap);
typedef int (*FoPageDraw)(FoCanvas c, FoRect r, int doc);
typedef struct { int open, n, doc[32], cur[2], split, focus, keep_on, keep; double sy[2], h[2]; FoRect half[2]; } FoReader;
extern FoReader fo_reader;
void fo_reader_keep(int doc);
void fo_reader_show(int doc, int right);
void fo_reader_close_tab(int i);
void fo_reader_close_others(int keep_tab, int right_only);
void fo_reader_split(int i);
int fo_reader_focus_at(double x, double y);
int fo_reader_menu(int i, double x, double y);
void fo_reader_draw(FoCanvas c, FoRect r, FoDocumentText doc, FoPageDraw page);
enum { FO_POPUP_MOVE = 1, FO_POPUP_DOWN, FO_POPUP_UP, FO_POPUP_TEXT, FO_POPUP_COMMAND, FO_POPUP_SCROLL };
typedef struct FoPopupView FoPopupView;
struct FoPopupView {
    double w, h;
    const uint8_t *(*frame)(FoPopupView *v, double scale, int *pw, int *ph, size_t *stride);
    int (*event)(FoPopupView *v, int type, double x, double y, const char *text);
    void (*paint)(FoPopupView *v);
    int (*access)(const FoAccessItem **out);
    void *ctx;
    FoCanvas canvas;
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
    int (*popup)(void *w, double x, double y, FoPopupView *v);
} FoPlatform;
void fo_platform_bind(const FoPlatform *h, void *w);
void fo_redraw(void);
void fo_window_new(void);
void fo_redraw_rect(double x, double y, double w, double h);
void fo_window_title(const char *t);
void fo_clipboard_set(const char *s, size_t n);
char *fo_clipboard_get(size_t *n);
char *fo_open_panel(void);
char *fo_save_panel(const char *name);
int fo_alert(const char *msg, const char *info, const char *b1, const char *b2, const char *b3);
int fo_popup_menu(const char *const *items, int n, double x, double y);
int fo_menu_toggled(int i);
void fo_reveal_in_finder(const char *path);
int fo_move_to_trash(const char *path);
void fo_watch_folder(const char *root);
int fo_resource(const char *name, char *out, size_t cap);
void fo_set_shortcut(int tag, const char *key, int mods);
char *fo_prompt(const char *msg, const char *def);
void fo_open_file(const char *path);
int fo_clipboard_image(const char *png_out);
void fo_clipboard_set_image(const char *path);
void fo_window_close(void);
int fo_popup_show(double x, double y, FoPopupView *v);
int fo_menu_run(const char *const *items, int n, double x, double y, unsigned char *toggled);
int fo_dialog_run(const char *msg, const char *info, const char *b1, const char *b2, const char *b3, char *field, size_t cap);
char *fo_path_dialog(const char *msg, const char *name);
