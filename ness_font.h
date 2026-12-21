#pragma once
#include "ness_core.h"
typedef struct NessFace NessFace;
NessFace *ness_face_open(const char *path, const char *ps);
int ness_face_glyph(const NessFace *f, uint32_t cp);
double ness_face_advance(const NessFace *f, int g);
double ness_face_kern(const NessFace *f, int l, int r);
double ness_face_ascent(const NessFace *f);
double ness_face_descent(const NessFace *f);
int ness_utf8_decode(const unsigned char *s, int n, uint32_t *cp);
double ness_glyph_advance(int font, uint32_t cp);
void ness_face_draw(NessCanvas c, const NessFace *f, int g, double size_px, double x, double y, uint32_t hex, double a);
