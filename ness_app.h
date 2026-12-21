#pragma once
#include "ness_core.h"
enum { NESS_KEY_SHIFT = 1, NESS_KEY_CMD = 2, NESS_KEY_ALT = 4, NESS_KEY_CTRL = 8 };
enum { NESS_MOUSE_DOWN, NESS_MOUSE_DRAG, NESS_MOUSE_UP, NESS_MOUSE_RIGHT_DOWN };
enum { NESS_CURSOR_ARROW, NESS_CURSOR_TEXT, NESS_CURSOR_RESIZE, NESS_CURSOR_HAND = 4 };
#define NESS_TITLE_BAR_HEIGHT 28.0
typedef struct { const char *menu, *title; int tag; const char *key; int mods; } NessMenuItem;
extern const NessMenuItem NESS_APP_MENUS[];
extern const int NESS_APP_MENU_COUNT;
extern const double NESS_APP_SIZE[2];
int ness_app_headless(int argc, char **argv);
void ness_app_init(void);
void ness_app_draw(NessCanvas c, double w, double h);
void ness_app_mouse(int type, double x, double y, int clicks, int mods);
void ness_app_mouse_moved(double x, double y);
void ness_app_scroll(double x, double y, double dx, double dy);
void ness_app_key_command(const char *sel);
void ness_app_typed(const char *utf8);
void ness_app_composing(const char *utf8);
void ness_app_caret(double *x, double *y, double *h);
int ness_app_cursor(double x, double y);
void ness_app_menu(int tag);
int ness_app_menu_checked(int tag);
int ness_app_can_quit(void);
void ness_app_wakeup(void);
void ness_app_file_dropped(const char *path);
void ness_app_files_changed(void);
void ness_wakeup_from_thread(void);
double ness_gpu_memory(void);
