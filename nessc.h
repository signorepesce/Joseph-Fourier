#pragma once
#include "nessc_core.h"

enum { NESSC_TEXT, NESSC_BOLD, NESSC_SMALL, NESSC_TITLE };

void nessc_on_start(void);
void nessc_on_draw(void);

void nessc_text(double x, double y, int style, const char *fmt, ...) __attribute__((format(printf, 4, 5)));
void nessc_fill(NesscRect r, unsigned color);
int nessc_button(NesscRect r, const char *label);
int nessc_toggle(NesscRect r, const char *label, int *on);
int nessc_slider(NesscRect r, double *v);
int nessc_arrow_left(NesscRect r);
int nessc_arrow_right(NesscRect r);
int nessc_arrow_up(NesscRect r);
int nessc_arrow_down(NesscRect r);

double nessc_width(void);
double nessc_height(void);
NesscCanvas nessc_canvas(void);
