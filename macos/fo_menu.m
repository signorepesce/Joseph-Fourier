#import "fo_menu.h"
@interface FoPopPanel : NSPanel
@end
@implementation FoPopPanel
- (BOOL)canBecomeKeyWindow { return YES; }
@end
@interface FoPopView : NSView <NSTextInputClient> {
  @public
    FoPopupView *pv;
    int done;
    NSString *marked;
}
@end
@implementation FoPopView
- (BOOL)isFlipped { return YES; }
- (BOOL)acceptsFirstResponder { return YES; }
- (BOOL)acceptsFirstMouse:(NSEvent *)e { return YES; }
- (void)drawRect:(NSRect)r {
    int pw, ph;
    size_t stride;
    const uint8_t *px = pv->frame(pv, self.window.backingScaleFactor, &pw, &ph, &stride);
    if (!px) return;
    CGColorSpaceRef cs = CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    CGDataProviderRef dp = CGDataProviderCreateWithData(NULL, px, stride * (size_t)ph, NULL);
    CGImageRef im = CGImageCreate((size_t)pw, (size_t)ph, 8, 32, stride, cs, (CGBitmapInfo)kCGImageAlphaPremultipliedLast, dp, NULL, false, kCGRenderingIntentDefault);
    CGContextRef c = NSGraphicsContext.currentContext.CGContext;
    CGContextSaveGState(c);
    CGContextTranslateCTM(c, 0, self.bounds.size.height);
    CGContextScaleCTM(c, 1, -1);
    CGContextDrawImage(c, CGRectMake(0, 0, self.bounds.size.width, self.bounds.size.height), im);
    CGContextRestoreGState(c);
    CGImageRelease(im);
    CGDataProviderRelease(dp);
    CGColorSpaceRelease(cs);
}
- (void)send:(int)type at:(NSPoint)p {
    done |= pv->event(pv, type, p.x, p.y, NULL);
    [self setNeedsDisplay:YES];
}
- (void)mouseMoved:(NSEvent *)e { [self send:FO_POPUP_MOVE at:[self convertPoint:e.locationInWindow fromView:nil]]; }
- (void)mouseDragged:(NSEvent *)e { [self mouseMoved:e]; }
- (void)rightMouseDragged:(NSEvent *)e { [self mouseMoved:e]; }
- (void)mouseDown:(NSEvent *)e { [self send:FO_POPUP_DOWN at:[self convertPoint:e.locationInWindow fromView:nil]]; }
- (void)mouseUp:(NSEvent *)e { [self send:FO_POPUP_UP at:[self convertPoint:e.locationInWindow fromView:nil]]; }
- (void)rightMouseUp:(NSEvent *)e { [self mouseUp:e]; }
- (void)scrollWheel:(NSEvent *)e {
    done |= pv->event(pv, FO_POPUP_SCROLL, 0, -e.scrollingDeltaY * (e.hasPreciseScrollingDeltas ? 1 : 16), NULL);
    [self setNeedsDisplay:YES];
}
- (void)keyDown:(NSEvent *)e { [self interpretKeyEvents:@[ e ]]; }
- (void)doCommandBySelector:(SEL)s {
    done |= pv->event(pv, FO_POPUP_COMMAND, 0, 0, sel_getName(s));
    [self setNeedsDisplay:YES];
}
- (void)insertText:(id)s replacementRange:(NSRange)r {
    NSString *str = [s isKindOfClass:NSAttributedString.class] ? [s string] : s;
    marked = nil;
    done |= pv->event(pv, FO_POPUP_TEXT, 0, 0, str.UTF8String ? str.UTF8String : "");
    [self setNeedsDisplay:YES];
}
- (void)setMarkedText:(id)s selectedRange:(NSRange)a replacementRange:(NSRange)b {
    NSString *str = [s isKindOfClass:NSAttributedString.class] ? [s string] : s;
    marked = str.length ? [str copy] : nil;
}
- (void)unmarkText { marked = nil; }
- (BOOL)hasMarkedText { return marked.length > 0; }
- (NSRange)markedRange { return marked.length ? NSMakeRange(0, marked.length) : NSMakeRange(NSNotFound, 0); }
- (NSRange)selectedRange { return NSMakeRange(marked.length, 0); }
- (NSArray<NSAttributedStringKey> *)validAttributesForMarkedText { return @[]; }
- (NSAttributedString *)attributedSubstringForProposedRange:(NSRange)r actualRange:(NSRangePointer)a { return nil; }
- (NSUInteger)characterIndexForPoint:(NSPoint)p { return NSNotFound; }
- (NSRect)firstRectForCharacterRange:(NSRange)r actualRange:(NSRangePointer)a { return [self.window convertRectToScreen:[self convertRect:self.bounds toView:nil]]; }
@end
static NSRect place(NSView *owner, double x, double y, double w, double h) {
    NSPoint p = [owner.window convertPointToScreen:[owner convertPoint:NSMakePoint(x, y) toView:nil]];
    NSRect vis = owner.window.screen.visibleFrame, fr = NSMakeRect(p.x, p.y - h, w, h);
    fr.origin.x = fmax(NSMinX(vis), fmin(fr.origin.x, NSMaxX(vis) - w));
    fr.origin.y = fmax(NSMinY(vis), fmin(fr.origin.y, NSMaxY(vis) - h));
    return fr;
}
static void outside(FoPopView *view, NSEvent *e) {
    NSPoint s = e.window ? [e.window convertPointToScreen:e.locationInWindow] : e.locationInWindow;
    NSPoint q = [view convertPoint:[view.window convertPointFromScreen:s] fromView:nil];
    NSEventType t = e.type;
    int type = t == NSEventTypeLeftMouseDown || t == NSEventTypeRightMouseDown ? FO_POPUP_DOWN : t == NSEventTypeLeftMouseUp || t == NSEventTypeRightMouseUp ? FO_POPUP_UP : FO_POPUP_MOVE;
    [view send:type at:q];
}
int fo_mac_popup(NSView *owner, double x, double y, FoPopupView *v) {
    if (!owner.window) return 0;
    FoPopPanel *win = [[FoPopPanel alloc] initWithContentRect:place(owner, x, y, v->w, v->h) styleMask:NSWindowStyleMaskBorderless backing:NSBackingStoreBuffered defer:NO];
    FoPopView *view = [[FoPopView alloc] initWithFrame:NSMakeRect(0, 0, v->w, v->h)];
    NSWindow *prev = owner.window;
    view->pv = v;
    win.level = NSPopUpMenuWindowLevel;
    win.hasShadow = YES;
    win.hidesOnDeactivate = NO;
    win.releasedWhenClosed = NO;
    win.acceptsMouseMovedEvents = YES;
    win.contentView = view;
    [win makeKeyAndOrderFront:nil];
    [win makeFirstResponder:view];
    while (!view->done) {
        @autoreleasepool {
            NSEvent *e = [NSApp nextEventMatchingMask:NSEventMaskAny untilDate:NSDate.distantFuture inMode:NSDefaultRunLoopMode dequeue:YES];
            NSEventType t = e.type;
            BOOL mouse = t == NSEventTypeLeftMouseDown || t == NSEventTypeRightMouseDown || t == NSEventTypeLeftMouseUp || t == NSEventTypeRightMouseUp || t == NSEventTypeMouseMoved || t == NSEventTypeLeftMouseDragged || t == NSEventTypeRightMouseDragged;
            if (mouse && e.window != win) outside(view, e);
            else if (e) [NSApp sendEvent:e];
        }
    }
    [win orderOut:nil];
    [prev makeKeyWindow];
    return 1;
}
