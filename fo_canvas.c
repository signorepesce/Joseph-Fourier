#include "fo_cg.h"
#include <ImageIO/ImageIO.h>
struct FoCanvasData { CGContextRef cg; int own, pw, ph; };
struct FoImageData { CGImageRef im; };
static CGColorSpaceRef space(void) {
    static CGColorSpaceRef cs;
    if (!cs) cs = CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    return cs;
}
static void text_setup(CGContextRef cg) {
    CGContextSetTextMatrix(cg, CGAffineTransformMakeScale(1, -1));
    CGContextSetShouldSmoothFonts(cg, true);
}
CGContextRef fo_cg(FoCanvas c) { return c ? c->cg : NULL; }
FoCanvas fo_canvas_wrap(CGContextRef cg) {
    static struct FoCanvasData screen;
    screen.cg = cg;
    if (cg) text_setup(cg);
    return &screen;
}
FoCanvas fo_canvas_new(double w, double h, double scale) {
    int pw = (int)lround(w * scale), ph = (int)lround(h * scale);
    CGContextRef cg = pw > 0 && ph > 0 ? CGBitmapContextCreate(NULL, (size_t)pw, (size_t)ph, 8, 0, space(), kCGImageAlphaPremultipliedLast) : NULL;
    if (!cg) return NULL;
    CGContextTranslateCTM(cg, 0, ph);
    CGContextScaleCTM(cg, scale, -scale);
    text_setup(cg);
    FoCanvas c = fo_malloc(sizeof(*c));
    *c = (struct FoCanvasData){ cg, 1, pw, ph };
    return c;
}
void fo_canvas_free(FoCanvas c) {
    if (!c || !c->own) return;
    CGContextRelease(c->cg);
    free(c);
}
uint8_t *fo_canvas_pixels(FoCanvas c, size_t *stride, int *pw, int *ph) {
    if (!c || !c->own) return NULL;
    if (stride) *stride = CGBitmapContextGetBytesPerRow(c->cg);
    if (pw) *pw = c->pw;
    if (ph) *ph = c->ph;
    return CGBitmapContextGetData(c->cg);
}
static FoImage image_of(CGImageRef im) {
    if (!im) return NULL;
    FoImage i = fo_malloc(sizeof(*i));
    i->im = im;
    return i;
}
FoImage fo_canvas_image(FoCanvas c) { return c && c->own ? image_of(CGBitmapContextCreateImage(c->cg)) : NULL; }
void fo_save(FoCanvas c) { CGContextSaveGState(c->cg); }
void fo_restore(FoCanvas c) { CGContextRestoreGState(c->cg); }
void fo_clip(FoCanvas c, FoRect r) { CGContextClipToRect(c->cg, fo_cgrect(r)); }
void fo_clip_path(FoCanvas c) { CGContextClip(c->cg); }
FoRect fo_clip_bounds(FoCanvas c) {
    CGRect b = CGContextGetClipBoundingBox(c->cg);
    return fo_rect(b.origin.x, b.origin.y, b.size.width, b.size.height);
}
void fo_translate(FoCanvas c, double dx, double dy) { CGContextTranslateCTM(c->cg, dx, dy); }
void fo_scale(FoCanvas c, double sx, double sy) { CGContextScaleCTM(c->cg, sx, sy); }
void fo_alpha(FoCanvas c, double a) { CGContextSetAlpha(c->cg, a); }
void fo_fill_color(FoCanvas c, uint32_t hex, double a) {
    CGContextSetRGBFillColor(c->cg, ((hex >> 16) & 255) / 255.0, ((hex >> 8) & 255) / 255.0, (hex & 255) / 255.0, a);
}
void fo_stroke_color(FoCanvas c, uint32_t hex, double a) {
    CGContextSetRGBStrokeColor(c->cg, ((hex >> 16) & 255) / 255.0, ((hex >> 8) & 255) / 255.0, (hex & 255) / 255.0, a);
}
void fo_line_width(FoCanvas c, double w) { CGContextSetLineWidth(c->cg, w); }
void fo_round_caps(FoCanvas c) { CGContextSetLineCap(c->cg, kCGLineCapRound); }
void fo_round_joins(FoCanvas c) { CGContextSetLineJoin(c->cg, kCGLineJoinRound); }
void fo_line_dash(FoCanvas c, double phase, const double *len, int n) { CGContextSetLineDash(c->cg, phase, len, (size_t)FO_MAX(n, 0)); }
void fo_shadow(FoCanvas c, double dx, double dy, double blur, uint32_t hex, double a) {
    if (a <= 0) { CGContextSetShadowWithColor(c->cg, CGSizeMake(0, 0), 0, NULL); return; }
    CGColorRef col = CGColorCreateGenericRGB(((hex >> 16) & 255) / 255.0, ((hex >> 8) & 255) / 255.0, (hex & 255) / 255.0, a);
    CGContextSetShadowWithColor(c->cg, CGSizeMake(dx, dy), blur, col);
    CGColorRelease(col);
}
void fo_move_to(FoCanvas c, double x, double y) { CGContextMoveToPoint(c->cg, x, y); }
void fo_line_to(FoCanvas c, double x, double y) { CGContextAddLineToPoint(c->cg, x, y); }
void fo_curve_to(FoCanvas c, double x1, double y1, double x2, double y2, double x, double y) { CGContextAddCurveToPoint(c->cg, x1, y1, x2, y2, x, y); }
void fo_arc(FoCanvas c, double cx, double cy, double r, double a0, double a1, int clockwise) { CGContextAddArc(c->cg, cx, cy, r, a0, a1, clockwise); }
void fo_arc_to(FoCanvas c, double x1, double y1, double x2, double y2, double r) { CGContextAddArcToPoint(c->cg, x1, y1, x2, y2, r); }
void fo_close_path(FoCanvas c) { CGContextClosePath(c->cg); }
void fo_add_rect(FoCanvas c, FoRect r) { CGContextAddRect(c->cg, fo_cgrect(r)); }
void fo_add_ellipse(FoCanvas c, FoRect r) { CGContextAddEllipseInRect(c->cg, fo_cgrect(r)); }
void fo_add_rounded_rect(FoCanvas c, FoRect r, double rad) {
    rad = FO_MAX(0.0, FO_MIN(rad, FO_MIN(r.w, r.h) / 2));
    if (r.w <= 0 || r.h <= 0) return;
    CGPathRef p = CGPathCreateWithRoundedRect(fo_cgrect(r), rad, rad, NULL);
    CGContextAddPath(c->cg, p);
    CGPathRelease(p);
}
void fo_fill_path(FoCanvas c) { CGContextFillPath(c->cg); }
void fo_stroke_path(FoCanvas c) { CGContextStrokePath(c->cg); }
void fo_fill_stroke_path(FoCanvas c) { CGContextDrawPath(c->cg, kCGPathFillStroke); }
void fo_fill_ellipse(FoCanvas c, FoRect r) { CGContextFillEllipseInRect(c->cg, fo_cgrect(r)); }
void fo_stroke_ellipse(FoCanvas c, FoRect r) { CGContextStrokeEllipseInRect(c->cg, fo_cgrect(r)); }
void fo_stroke_rect(FoCanvas c, FoRect r) { CGContextStrokeRect(c->cg, fo_cgrect(r)); }
static struct { uint32_t cols[5]; double locs[5]; int n; CGGradientRef g; } GCACHE[96];
static int NGC;
static CGGradientRef gradient(int n, const uint32_t *cols, const double *locs) {
    double L[5];
    n = FO_CLAMP(n, 1, 5);
    for (int i = 0; i < n; i++) L[i] = locs ? locs[i] : (n > 1 ? (double)i / (n - 1) : 0);
    for (int i = 0; i < NGC; i++)
        if (GCACHE[i].n == n && !memcmp(GCACHE[i].cols, cols, (size_t)n * sizeof(uint32_t)) && !memcmp(GCACHE[i].locs, L, (size_t)n * sizeof(double))) return GCACHE[i].g;
    CGFloat comps[20], cl[5];
    for (int i = 0; i < n; i++) {
        comps[i * 4 + 0] = ((cols[i] >> 16) & 255) / 255.0; comps[i * 4 + 1] = ((cols[i] >> 8) & 255) / 255.0;
        comps[i * 4 + 2] = (cols[i] & 255) / 255.0; comps[i * 4 + 3] = 1.0; cl[i] = L[i];
    }
    int k;
    if (NGC < (int)FO_COUNT_OF(GCACHE)) k = NGC++;
    else { k = (int)((unsigned)rand() % FO_COUNT_OF(GCACHE)); CGGradientRelease(GCACHE[k].g); }
    GCACHE[k].n = n;
    memcpy(GCACHE[k].cols, cols, (size_t)n * sizeof(uint32_t));
    memcpy(GCACHE[k].locs, L, (size_t)n * sizeof(double));
    GCACHE[k].g = CGGradientCreateWithColorComponents(space(), comps, cl, (size_t)n);
    return GCACHE[k].g;
}
void fo_gradient_rect(FoCanvas c, FoRect r, int n, const uint32_t *cols, const double *locs) {
    if (r.w <= 0 || r.h <= 0) return;
    CGContextSaveGState(c->cg);
    CGContextClipToRect(c->cg, fo_cgrect(r));
    CGContextDrawLinearGradient(c->cg, gradient(n, cols, locs), CGPointMake(0, r.y), CGPointMake(0, r.y + r.h), 0);
    CGContextRestoreGState(c->cg);
}
void fo_gradient_fill(FoCanvas c, FoRect r, int n, const uint32_t *cols, const double *locs) {
    CGContextSaveGState(c->cg);
    CGContextClip(c->cg);
    CGContextDrawLinearGradient(c->cg, gradient(n, cols, locs), CGPointMake(0, r.y), CGPointMake(0, r.y + r.h), 0);
    CGContextRestoreGState(c->cg);
}
static CGImageRef largest(CGImageSourceRef src) {
    size_t best = 0, bw = 0, n = CGImageSourceGetCount(src);
    for (size_t i = 0; i < n; i++) {
        CFDictionaryRef pr = CGImageSourceCopyPropertiesAtIndex(src, i, NULL);
        CFNumberRef nw = pr ? CFDictionaryGetValue(pr, kCGImagePropertyPixelWidth) : NULL;
        int w = 0;
        if (nw) CFNumberGetValue(nw, kCFNumberIntType, &w);
        if ((size_t)w > bw) { bw = (size_t)w; best = i; }
        if (pr) CFRelease(pr);
    }
    return n ? CGImageSourceCreateImageAtIndex(src, best, NULL) : NULL;
}
FoImage fo_image_load(const char *path, int max_px) {
    CFURLRef u = CFURLCreateFromFileSystemRepresentation(NULL, (const UInt8 *)path, (CFIndex)strlen(path), false);
    CGImageSourceRef src = u ? CGImageSourceCreateWithURL(u, NULL) : NULL;
    if (u) CFRelease(u);
    if (!src) return NULL;
    CGImageRef im = NULL;
    if (max_px > 0 && CGImageSourceGetCount(src) > 0) {
        CFNumberRef mx = CFNumberCreate(NULL, kCFNumberIntType, &max_px);
        const void *k[] = { kCGImageSourceCreateThumbnailFromImageAlways, kCGImageSourceCreateThumbnailWithTransform, kCGImageSourceThumbnailMaxPixelSize };
        const void *v[] = { kCFBooleanTrue, kCFBooleanTrue, mx };
        CFDictionaryRef o = CFDictionaryCreate(NULL, k, v, 3, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
        im = CGImageSourceCreateThumbnailAtIndex(src, 0, o);
        CFRelease(o);
        CFRelease(mx);
    } else im = largest(src);
    CFRelease(src);
    return image_of(im);
}
int fo_image_width(FoImage im) { return im ? (int)CGImageGetWidth(im->im) : 0; }
int fo_image_height(FoImage im) { return im ? (int)CGImageGetHeight(im->im) : 0; }
FoImage fo_image_crop(FoImage im, FoRect px) { return im ? image_of(CGImageCreateWithImageInRect(im->im, fo_cgrect(px))) : NULL; }
int fo_image_save_png(FoImage im, const char *path) {
    if (!im) return 0;
    CFURLRef u = CFURLCreateFromFileSystemRepresentation(NULL, (const UInt8 *)path, (CFIndex)strlen(path), false);
    CGImageDestinationRef d = u ? CGImageDestinationCreateWithURL(u, CFSTR("public.png"), 1, NULL) : NULL;
    int ok = 0;
    if (d) { CGImageDestinationAddImage(d, im->im, NULL); ok = CGImageDestinationFinalize(d); CFRelease(d); }
    if (u) CFRelease(u);
    return ok;
}
void fo_image_free(FoImage im) {
    if (!im) return;
    CGImageRelease(im->im);
    free(im);
}
void fo_draw_image(FoCanvas c, FoImage im, FoRect r) {
    if (!im || r.w <= 0 || r.h <= 0) return;
    CGContextSaveGState(c->cg);
    CGContextSetInterpolationQuality(c->cg, kCGInterpolationHigh);
    CGContextTranslateCTM(c->cg, r.x, r.y + r.h);
    CGContextScaleCTM(c->cg, 1, -1);
    CGContextDrawImage(c->cg, CGRectMake(0, 0, r.w, r.h), im->im);
    CGContextRestoreGState(c->cg);
}
