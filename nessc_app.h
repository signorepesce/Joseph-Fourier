#pragma once
#include "nessc_core.h"
enum { NESSC_KEY_SHIFT = 1, NESSC_KEY_CMD = 2, NESSC_KEY_ALT = 4, NESSC_KEY_CTRL = 8 };
enum { NESSC_MOUSE_DOWN, NESSC_MOUSE_DRAG, NESSC_MOUSE_UP, NESSC_MOUSE_RIGHT_DOWN };
enum { NESSC_CURSOR_ARROW, NESSC_CURSOR_TEXT, NESSC_CURSOR_RESIZE, NESSC_CURSOR_HAND = 4 };
#define NESSC_TITLE_BAR_HEIGHT 28.0
typedef struct { const char *menu, *title; int tag; const char *key; int mods; } NesscMenuItem;
extern const NesscMenuItem NESSC_APP_MENUS[];
extern const int NESSC_APP_MENU_COUNT;
extern const double NESSC_APP_SIZE[2];
int nessc_app_headless(int argc, char **argv);
void nessc_app_init(void);
void nessc_app_draw(NesscCanvas c, double w, double h);
void nessc_app_mouse(int type, double x, double y, int clicks, int mods);
void nessc_app_mouse_moved(double x, double y);
void nessc_app_scroll(double x, double y, double dx, double dy);
void nessc_app_key_command(const char *sel);
void nessc_app_typed(const char *utf8);
void nessc_app_composing(const char *utf8);
void nessc_app_caret(double *x, double *y, double *h);
int nessc_app_cursor(double x, double y);
void nessc_app_menu(int tag);
int nessc_app_menu_checked(int tag);
int nessc_app_can_quit(void);
void nessc_app_wakeup(void);
void nessc_app_file_dropped(const char *path);
void nessc_app_files_changed(void);
void nessc_wakeup_from_thread(void);
double nessc_gpu_memory(void);
