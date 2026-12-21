#pragma once
#include "ness_core.h"

enum { NESS_TEXT, NESS_BOLD, NESS_SMALL, NESS_TITLE };

void ness_on_start(void);
void ness_on_draw(void);

void ness_text(double x, double y, int style, const char *fmt, ...) __attribute__((format(printf, 4, 5)));
void ness_fill(NessRect r, unsigned color);
int ness_button(NessRect r, const char *label);
int ness_toggle(NessRect r, const char *label, int *on);
int ness_slider(NessRect r, double *v);
int ness_arrow_left(NessRect r);
int ness_arrow_right(NessRect r);
int ness_arrow_up(NessRect r);
int ness_arrow_down(NessRect r);

double ness_width(void);
double ness_height(void);
NessCanvas ness_canvas(void);
