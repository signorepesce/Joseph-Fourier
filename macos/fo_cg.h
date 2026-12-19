#pragma once
#include "fo_core.h"
#include <CoreGraphics/CoreGraphics.h>
void fo_canvas_blit(FoCanvas c, CGContextRef dst, double w, double h);
static inline CGRect fo_cgrect(FoRect r) { return CGRectMake(r.x, r.y, r.w, r.h); }
