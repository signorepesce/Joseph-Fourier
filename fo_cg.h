#pragma once
#include "fo_core.h"
#include <CoreGraphics/CoreGraphics.h>
#include <CoreText/CoreText.h>
CGContextRef fo_cg(FoCanvas c);
FoCanvas fo_canvas_wrap(CGContextRef cg);
CTFontRef fo_font(int font);
static inline CGRect fo_cgrect(FoRect r) { return CGRectMake(r.x, r.y, r.w, r.h); }
