#pragma once
#include "fo_core.h"
enum { FO_KEY_SHIFT = 1, FO_KEY_CMD = 2, FO_KEY_ALT = 4, FO_KEY_CTRL = 8 };
enum { FO_MOUSE_DOWN, FO_MOUSE_DRAG, FO_MOUSE_UP, FO_MOUSE_RIGHT_DOWN };
enum { FO_CURSOR_ARROW, FO_CURSOR_TEXT, FO_CURSOR_RESIZE, FO_CURSOR_HAND = 4 };
#define FO_TITLE_BAR_HEIGHT 28.0
typedef struct { const char *menu, *title; int tag; const char *key; int mods; } FoMenuItem;
extern const FoMenuItem FO_APP_MENUS[];
extern const int FO_APP_MENU_COUNT;
extern const double FO_APP_SIZE[2];
int fo_app_headless(int argc, char **argv);
void fo_app_init(void);
void fo_app_draw(FoCanvas c, double w, double h);
void fo_app_mouse(int type, double x, double y, int clicks, int mods);
void fo_app_mouse_moved(double x, double y);
void fo_app_scroll(double x, double y, double dx, double dy);
void fo_app_key_command(const char *sel);
void fo_app_typed(const char *utf8);
void fo_app_composing(const char *utf8);
void fo_app_caret(double *x, double *y, double *h);
int fo_app_cursor(double x, double y);
void fo_app_menu(int tag);
int fo_app_menu_checked(int tag);
int fo_app_can_quit(void);
void fo_app_wakeup(void);
void fo_app_file_dropped(const char *path);
void fo_app_files_changed(void);
void fo_wakeup_from_thread(void);
double fo_gpu_memory(void);
