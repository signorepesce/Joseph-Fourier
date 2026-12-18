#pragma once
#include "fo_core.h"
typedef struct FoFace FoFace;
FoFace *fo_face_open(const char *path, const char *ps);
int fo_face_glyph(const FoFace *f, uint32_t cp);
double fo_face_advance(const FoFace *f, int g);
double fo_face_kern(const FoFace *f, int l, int r);
double fo_face_ascent(const FoFace *f);
double fo_face_descent(const FoFace *f);
int fo_utf8_decode(const unsigned char *s, int n, uint32_t *cp);
double fo_glyph_advance(int font, uint32_t cp);
void fo_face_draw(FoCanvas c, const FoFace *f, int g, double size_px, double x, double y, uint32_t hex, double a);
