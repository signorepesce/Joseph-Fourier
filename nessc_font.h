#pragma once
#include "nessc_core.h"
typedef struct NesscFace NesscFace;
NesscFace *nessc_face_open(const char *path, const char *ps);
int nessc_face_glyph(const NesscFace *f, uint32_t cp);
double nessc_face_advance(const NesscFace *f, int g);
double nessc_face_kern(const NesscFace *f, int l, int r);
double nessc_face_ascent(const NesscFace *f);
double nessc_face_descent(const NesscFace *f);
int nessc_utf8_decode(const unsigned char *s, int n, uint32_t *cp);
double nessc_glyph_advance(int font, uint32_t cp);
void nessc_face_draw(NesscCanvas c, const NesscFace *f, int g, double size_px, double x, double y, uint32_t hex, double a);
