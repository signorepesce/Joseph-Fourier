#import "ness_menu.h"
#import <CoreServices/CoreServices.h>
#import <objc/runtime.h>
struct NessMacWatch { FSEventStreamRef st; void (*changed)(void *); void *ctx; };
static void fs_event(ConstFSEventStreamRef st, void *info, size_t n, void *paths, const FSEventStreamEventFlags *fl, const FSEventStreamEventId *ids) {
    const NessMacWatch *w = info;
    char **p = paths;
    int hit = 0;
    for (size_t i = 0; i < n; i++)
        hit |= (fl[i] & (kFSEventStreamEventFlagItemCreated | kFSEventStreamEventFlagItemRemoved | kFSEventStreamEventFlagItemRenamed | kFSEventStreamEventFlagMustScanSubDirs)) && !strstr(p[i], "/.git/");
    if (hit) w->changed(w->ctx);
}
NessMacWatch *ness_mac_watch(NessMacWatch *old, const char *root, void (*changed)(void *ctx), void *ctx) {
    if (old) { FSEventStreamStop(old->st); FSEventStreamInvalidate(old->st); FSEventStreamRelease(old->st); free(old); }
    NSString *r = root ? @(root) : nil;
    if (!r) return NULL;
    NessMacWatch *w = ness_malloc(sizeof *w);
    FSEventStreamContext cx = { 0, w, NULL, NULL, NULL };
    *w = (NessMacWatch){ FSEventStreamCreate(NULL, fs_event, &cx, (__bridge CFArrayRef)@[ r ], kFSEventStreamEventIdSinceNow, 0.3, kFSEventStreamCreateFlagFileEvents | kFSEventStreamCreateFlagNoDefer), changed, ctx };
    if (!w->st) { free(w); return NULL; }
    FSEventStreamSetDispatchQueue(w->st, dispatch_get_main_queue());
    FSEventStreamStart(w->st);
    return w;
}
@interface NessAccessElement : NSAccessibilityElement
@property(copy) void (^press)(void);
@end
@implementation NessAccessElement
- (BOOL)accessibilityPerformPress {
    if (!self.press) return NO;
    CFRunLoopPerformBlock(CFRunLoopGetMain(), kCFRunLoopCommonModes, self.press);
    CFRunLoopWakeUp(CFRunLoopGetMain());
    return YES;
}
- (NSUInteger)hash { return self.accessibilityLabel.hash; }
- (BOOL)isEqual:(id)o {
    return [o isKindOfClass:NessAccessElement.class] && [self.accessibilityLabel isEqual:[o accessibilityLabel]] && [self.accessibilityRole isEqual:[o accessibilityRole]] &&
           NSEqualRects(self.accessibilityFrameInParentSpace, [o accessibilityFrameInParentSpace]);
}
@end
NSArray *ness_mac_access(NSView *v, const NessAccessItem *it, int n, void (^press)(double x, double y)) {
    static const char KEPT;
    NSSet *old = objc_getAssociatedObject(v, &KEPT);
    NSMutableArray *a = [NSMutableArray arrayWithCapacity:(NSUInteger)n];
    for (int i = 0; i < n; i++) {
        NessRect r = it[i].r;
        NSString *s = @(it[i].label);
        NSRect at = NSMakeRect(r.x, r.y, r.w, r.h);
        NessAccessElement *e = [NessAccessElement new];
        e.accessibilityRole = it[i].kind == NESS_ACCESS_BUTTON ? NSAccessibilityButtonRole : it[i].kind == NESS_ACCESS_FIELD ? NSAccessibilityTextFieldRole : NSAccessibilityStaticTextRole;
        e.accessibilityLabel = s ? s : @"";
        if (it[i].kind != NESS_ACCESS_BUTTON) e.accessibilityValue = e.accessibilityLabel;
        e.accessibilityParent = v;
        e.accessibilityFrameInParentSpace = at;
        e.accessibilityFrame = [v.window convertRectToScreen:[v convertRect:at toView:nil]];
        if (it[i].kind != NESS_ACCESS_TEXT) e.press = ^{ press(r.x + r.w / 2, r.y + r.h / 2); };
        NessAccessElement *same = [old member:e];
        if (same) { same.press = e.press; same.accessibilityFrame = e.accessibilityFrame; }
        [a addObject:same ? same : e];
    }
    objc_setAssociatedObject(v, &KEPT, [NSSet setWithArray:a], OBJC_ASSOCIATION_RETAIN_NONATOMIC);
    return a;
}
id ness_mac_access_hit(NSView *v, NSPoint p) {
    for (NessAccessElement *e in v.accessibilityChildren.reverseObjectEnumerator) if (NSPointInRect(p, e.accessibilityFrame)) return e;
    return v;
}
void ness_mac_access_changed(NSView *v) {
    if (NSWorkspace.sharedWorkspace.voiceOverEnabled) NSAccessibilityPostNotification(v, NSAccessibilityLayoutChangedNotification);
}
@interface NessPopPanel : NSPanel
@end
@implementation NessPopPanel
- (BOOL)canBecomeKeyWindow { return YES; }
@end
@interface NessPopView : NSView <NSTextInputClient> {
  @public
    NessPopupView *pv;
    int done;
    NSString *marked;
}
@end
@implementation NessPopView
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
- (void)mouseMoved:(NSEvent *)e { [self send:NESS_POPUP_MOVE at:[self convertPoint:e.locationInWindow fromView:nil]]; }
- (void)mouseDragged:(NSEvent *)e { [self mouseMoved:e]; }
- (void)rightMouseDragged:(NSEvent *)e { [self mouseMoved:e]; }
- (void)mouseDown:(NSEvent *)e { [self send:NESS_POPUP_DOWN at:[self convertPoint:e.locationInWindow fromView:nil]]; }
- (void)mouseUp:(NSEvent *)e { [self send:NESS_POPUP_UP at:[self convertPoint:e.locationInWindow fromView:nil]]; }
- (void)rightMouseUp:(NSEvent *)e { [self mouseUp:e]; }
- (void)scrollWheel:(NSEvent *)e {
    done |= pv->event(pv, NESS_POPUP_SCROLL, 0, -e.scrollingDeltaY * (e.hasPreciseScrollingDeltas ? 1 : 16), NULL);
    [self setNeedsDisplay:YES];
}
- (void)keyDown:(NSEvent *)e { [self interpretKeyEvents:@[ e ]]; }
- (void)doCommandBySelector:(SEL)s {
    done |= pv->event(pv, NESS_POPUP_COMMAND, 0, 0, sel_getName(s));
    [self setNeedsDisplay:YES];
}
- (void)insertText:(id)s replacementRange:(NSRange)r {
    NSString *str = [s isKindOfClass:NSAttributedString.class] ? [s string] : s;
    marked = nil;
    done |= pv->event(pv, NESS_POPUP_TEXT, 0, 0, str.UTF8String ? str.UTF8String : "");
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
- (BOOL)isAccessibilityElement { return YES; }
- (NSAccessibilityRole)accessibilityRole { return NSAccessibilityGroupRole; }
- (id)accessibilityHitTest:(NSPoint)p { return ness_mac_access_hit(self, p); }
- (NSArray *)accessibilityChildren {
    const NessAccessItem *it;
    int n = done ? 0 : pv->access(&it);
    return ness_mac_access(self, it, n, ^(double x, double y) {
        if (self->done) return;
        [self send:NESS_POPUP_DOWN at:NSMakePoint(x, y)];
        if (!self->done) [self send:NESS_POPUP_UP at:NSMakePoint(x, y)];
        [NSApp postEvent:[NSEvent otherEventWithType:NSEventTypeApplicationDefined location:NSZeroPoint modifierFlags:0 timestamp:0 windowNumber:0 context:nil subtype:0 data1:0 data2:0] atStart:NO];
    });
}
@end
static NSRect place(NSView *owner, double x, double y, double w, double h) {
    NSPoint p = [owner.window convertPointToScreen:[owner convertPoint:NSMakePoint(x, y) toView:nil]];
    NSRect vis = owner.window.screen.visibleFrame, fr = NSMakeRect(p.x, p.y - h, w, h);
    fr.origin.x = fmax(NSMinX(vis), fmin(fr.origin.x, NSMaxX(vis) - w));
    fr.origin.y = fmax(NSMinY(vis), fmin(fr.origin.y, NSMaxY(vis) - h));
    return fr;
}
static void outside(NessPopView *view, NSEvent *e) {
    NSPoint s = e.window ? [e.window convertPointToScreen:e.locationInWindow] : e.locationInWindow;
    NSPoint q = [view convertPoint:[view.window convertPointFromScreen:s] fromView:nil];
    NSEventType t = e.type;
    int type = t == NSEventTypeLeftMouseDown || t == NSEventTypeRightMouseDown ? NESS_POPUP_DOWN : t == NSEventTypeLeftMouseUp || t == NSEventTypeRightMouseUp ? NESS_POPUP_UP : NESS_POPUP_MOVE;
    [view send:type at:q];
}
int ness_mac_popup(NSView *owner, double x, double y, NessPopupView *v) {
    if (!owner.window) return 0;
    NessPopPanel *win = [[NessPopPanel alloc] initWithContentRect:place(owner, x, y, v->w, v->h) styleMask:NSWindowStyleMaskBorderless backing:NSBackingStoreBuffered defer:NO];
    NessPopView *view = [[NessPopView alloc] initWithFrame:NSMakeRect(0, 0, v->w, v->h)];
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
