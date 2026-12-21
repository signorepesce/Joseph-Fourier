#pragma once
#include "nessc_core.h"
#include <CoreGraphics/CoreGraphics.h>
void nessc_canvas_blit(NesscCanvas c, CGContextRef dst, double w, double h);
static inline CGRect nessc_cgrect(NesscRect r) { return CGRectMake(r.x, r.y, r.w, r.h); }
