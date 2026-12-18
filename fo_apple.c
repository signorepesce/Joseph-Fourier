#include "fo_cg.h"
#include "fo_canvas_impl.h"
#include <ImageIO/ImageIO.h>
static CGColorSpaceRef space(void) {
    static CGColorSpaceRef cs;
    if (!cs) cs = CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    return cs;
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
static CGImageRef decode(const char *path, int max_px) {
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
    return im;
}
FoImage fo_image_load(const char *path, int max_px) {
    CGImageRef cg = decode(path, max_px);
    FoImage im = cg ? fo_image_new((int)CGImageGetWidth(cg), (int)CGImageGetHeight(cg)) : NULL;
    CGContextRef bc = im ? CGBitmapContextCreate(im->px, (size_t)im->w, (size_t)im->h, 8, (size_t)im->w * 4, space(), kCGImageAlphaPremultipliedLast) : NULL;
    if (bc) {
        CGContextDrawImage(bc, CGRectMake(0, 0, im->w, im->h), cg);
        CGContextRelease(bc);
    }
    if (cg) CGImageRelease(cg);
    return im;
}
static CGImageRef wrap(const uint8_t *px, int w, int h, size_t stride) {
    CGDataProviderRef dp = CGDataProviderCreateWithData(NULL, px, stride * (size_t)h, NULL);
    CGImageRef im = CGImageCreate((size_t)w, (size_t)h, 8, 32, stride, space(), kCGImageAlphaPremultipliedLast, dp, NULL, false, kCGRenderingIntentDefault);
    CGDataProviderRelease(dp);
    return im;
}
int fo_image_save_png(FoImage im, const char *path) {
    if (!im) return 0;
    CGImageRef cg = wrap(im->px, im->w, im->h, (size_t)im->w * 4);
    CFURLRef u = CFURLCreateFromFileSystemRepresentation(NULL, (const UInt8 *)path, (CFIndex)strlen(path), false);
    CGImageDestinationRef d = u && cg ? CGImageDestinationCreateWithURL(u, CFSTR("public.png"), 1, NULL) : NULL;
    int ok = 0;
    if (d) { CGImageDestinationAddImage(d, cg, NULL); ok = CGImageDestinationFinalize(d); CFRelease(d); }
    if (u) CFRelease(u);
    if (cg) CGImageRelease(cg);
    return ok;
}
void fo_canvas_blit(FoCanvas c, CGContextRef dst, double w, double h) {
    if (!c || !dst) return;
    CGImageRef im = wrap(c->px, c->pw, c->ph, c->stride);
    CGContextSaveGState(dst);
    CGContextSetInterpolationQuality(dst, kCGInterpolationNone);
    CGContextSetBlendMode(dst, kCGBlendModeCopy);
    CGContextTranslateCTM(dst, 0, h);
    CGContextScaleCTM(dst, 1, -1);
    CGContextDrawImage(dst, CGRectMake(0, 0, w, h), im);
    CGContextRestoreGState(dst);
    CGImageRelease(im);
}
