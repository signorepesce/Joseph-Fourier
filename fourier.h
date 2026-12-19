#pragma once
#include "fo_core.h"

enum { FO_TEXT, FO_BOLD, FO_SMALL, FO_TITLE };

void fo_on_start(void);
void fo_on_draw(void);

void fo_text(double x, double y, int style, const char *fmt, ...) __attribute__((format(printf, 4, 5)));
void fo_fill(FoRect r, unsigned color);
int fo_button(FoRect r, const char *label);
int fo_toggle(FoRect r, const char *label, int *on);
int fo_slider(FoRect r, double *v);
int fo_arrow_left(FoRect r);
int fo_arrow_right(FoRect r);
int fo_arrow_up(FoRect r);
int fo_arrow_down(FoRect r);

double fo_width(void);
double fo_height(void);
FoCanvas fo_canvas(void);
