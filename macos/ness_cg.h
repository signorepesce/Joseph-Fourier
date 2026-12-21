#pragma once
#include "ness_core.h"
#include <CoreGraphics/CoreGraphics.h>
void ness_canvas_blit(NessCanvas c, CGContextRef dst, double w, double h);
static inline CGRect ness_cgrect(NessRect r) { return CGRectMake(r.x, r.y, r.w, r.h); }
