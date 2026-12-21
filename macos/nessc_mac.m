#import <Cocoa/Cocoa.h>
#import <Metal/Metal.h>
#include "nessc_app.h"
#include "nessc_cg.h"
#import "nessc_menu.h"
#include <stdatomic.h>
static int mods_of(NSEventModifierFlags f) {
    return ((f & NSEventModifierFlagShift) ? NESSC_KEY_SHIFT : 0) | ((f & NSEventModifierFlagCommand) ? NESSC_KEY_CMD : 0) |
           ((f & NSEventModifierFlagOption) ? NESSC_KEY_ALT : 0) | ((f & NSEventModifierFlagControl) ? NESSC_KEY_CTRL : 0);
}
static int g_std[4];
@interface NesscView : NSView <NSTextInputClient>
@end
@implementation NesscView {
    NSString *_marked;
    NSTrackingArea *_ta;
    NesscCanvas _canvas;
}
- (BOOL)isFlipped { return YES; }
- (BOOL)isOpaque { return YES; }
- (BOOL)acceptsFirstResponder { return YES; }
- (BOOL)acceptsFirstMouse:(NSEvent *)e { return YES; }
- (BOOL)mouseDownCanMoveWindow { return NO; }
- (void)updateTrackingAreas {
    if (_ta) [self removeTrackingArea:_ta];
    _ta = [[NSTrackingArea alloc] initWithRect:self.bounds options:NSTrackingMouseMoved | NSTrackingActiveInKeyWindow | NSTrackingInVisibleRect | NSTrackingCursorUpdate owner:self userInfo:nil];
    [self addTrackingArea:_ta];
    [super updateTrackingAreas];
}
- (NSPoint)at:(NSEvent *)e { return [self convertPoint:e.locationInWindow fromView:nil]; }
- (void)cursorAt:(NSPoint)p {
    int k = nessc_app_cursor(p.x, p.y);
    [(k == NESSC_CURSOR_TEXT ? NSCursor.IBeamCursor : k == NESSC_CURSOR_HAND ? NSCursor.pointingHandCursor : k == NESSC_CURSOR_RESIZE ? NSCursor.resizeLeftRightCursor : NSCursor.arrowCursor) set];
}
- (void)mouseMoved:(NSEvent *)e { NSPoint p = [self at:e]; [self cursorAt:p]; nessc_app_mouse_moved(p.x, p.y); }
- (void)cursorUpdate:(NSEvent *)e { [self cursorAt:[self at:e]]; }
- (void)drawRect:(NSRect)dirty {
    NSSize s = self.bounds.size;
    _canvas = nessc_canvas_resize(_canvas, s.width, s.height, self.window ? self.window.backingScaleFactor : 2);
    nessc_app_draw(_canvas, s.width, s.height);
    nessc_canvas_blit(_canvas, NSGraphicsContext.currentContext.CGContext, s.width, s.height);
    nessc_mac_access_changed(self);
}
- (BOOL)isAccessibilityElement { return YES; }
- (NSAccessibilityRole)accessibilityRole { return NSAccessibilityGroupRole; }
- (id)accessibilityHitTest:(NSPoint)p { return nessc_mac_access_hit(self, p); }
- (NSArray *)accessibilityChildren {
    const NesscAccessItem *it;
    int n = nessc_access_items(&it);
    return nessc_mac_access(self, it, n, ^(double x, double y) {
        nessc_app_mouse(NESSC_MOUSE_DOWN, x, y, 1, 0);
        nessc_app_mouse(NESSC_MOUSE_UP, x, y, 1, 0);
    });
}
- (void)keyDown:(NSEvent *)e {
    if ((e.modifierFlags & NSEventModifierFlagShift) && (e.keyCode == 36 || e.keyCode == 76) && !_marked.length) { nessc_app_key_command("insertNewlineShift:"); return; }
    [self interpretKeyEvents:@[ e ]];
}
- (void)doCommandBySelector:(SEL)sel { nessc_app_key_command(sel_getName(sel)); }
- (void)insertText:(id)s replacementRange:(NSRange)r {
    NSString *str = [s isKindOfClass:NSAttributedString.class] ? [s string] : s;
    _marked = nil;
    nessc_app_typed(str.UTF8String ? str.UTF8String : "");
}
- (void)setMarkedText:(id)s selectedRange:(NSRange)sel replacementRange:(NSRange)r {
    NSString *str = [s isKindOfClass:NSAttributedString.class] ? [s string] : s;
    _marked = str.length ? [str copy] : nil;
    nessc_app_composing(_marked ? _marked.UTF8String : "");
}
- (void)unmarkText { _marked = nil; nessc_app_composing(""); }
- (BOOL)hasMarkedText { return _marked.length > 0; }
- (NSRange)markedRange { return _marked.length ? NSMakeRange(0, _marked.length) : NSMakeRange(NSNotFound, 0); }
- (NSRange)selectedRange { return NSMakeRange(_marked.length, 0); }
- (NSArray<NSAttributedStringKey> *)validAttributesForMarkedText { return @[]; }
- (NSAttributedString *)attributedSubstringForProposedRange:(NSRange)r actualRange:(NSRangePointer)a { return nil; }
- (NSUInteger)characterIndexForPoint:(NSPoint)p { return NSNotFound; }
- (NSRect)firstRectForCharacterRange:(NSRange)r actualRange:(NSRangePointer)a {
    double x, y, h;
    nessc_app_caret(&x, &y, &h);
    return [self.window convertRectToScreen:[self convertRect:NSMakeRect(x, y, 1, h) toView:nil]];
}
- (void)mouse:(NSEvent *)e type:(int)t { NSPoint p = [self at:e]; nessc_app_mouse(t, p.x, p.y, (int)e.clickCount, mods_of(e.modifierFlags)); }
- (void)mouseDown:(NSEvent *)e {
    NSPoint at = [self at:e];
    if (at.y < NESSC_TITLE_BAR_HEIGHT && nessc_click_zone_at(at.x, at.y) < 0) {
        if (e.clickCount == 2) [self.window performZoom:nil];
        else [self.window performWindowDragWithEvent:e];
        return;
    }
    [self mouse:e type:NESSC_MOUSE_DOWN];
}
- (NSDragOperation)draggingEntered:(id<NSDraggingInfo>)s { return NSDragOperationCopy; }
- (BOOL)performDragOperation:(id<NSDraggingInfo>)s {
    NSArray<NSURL *> *urls = [s.draggingPasteboard readObjectsForClasses:@[ NSURL.class ] options:@{ NSPasteboardURLReadingFileURLsOnlyKey : @YES }];
    for (NSURL *u in urls) nessc_app_file_dropped(u.fileSystemRepresentation);
    return urls.count > 0;
}
- (void)mouseDragged:(NSEvent *)e { [self mouse:e type:NESSC_MOUSE_DRAG]; }
- (void)mouseUp:(NSEvent *)e { [self mouse:e type:NESSC_MOUSE_UP]; [self cursorAt:[self at:e]]; }
- (void)rightMouseDown:(NSEvent *)e { [self mouse:e type:NESSC_MOUSE_RIGHT_DOWN]; }
- (void)scrollWheel:(NSEvent *)e {
    NSPoint p = [self at:e];
    double k = e.hasPreciseScrollingDeltas ? 1 : 16;
    nessc_app_scroll(p.x, p.y, e.scrollingDeltaX * k, e.scrollingDeltaY * k);
}
- (void)menuAction:(NSMenuItem *)m { nessc_app_menu((int)m.tag); }
- (void)cut:(id)s { nessc_app_menu(g_std[0]); }
- (void)copy:(id)s { nessc_app_menu(g_std[1]); }
- (void)paste:(id)s { nessc_app_menu(g_std[2]); }
- (void)selectAll:(id)s { nessc_app_menu(g_std[3]); }
- (BOOL)validateMenuItem:(NSMenuItem *)m {
    if (m.action == @selector(menuAction:)) m.state = nessc_app_menu_checked((int)m.tag) ? NSControlStateValueOn : NSControlStateValueOff;
    return YES;
}
@end
static NSWindow *g_win;
static NesscView *g_view;
static void h_redraw(void *w) { [g_view setNeedsDisplay:YES]; }
static void h_redraw_rect(void *w, double x, double y, double ww, double h) { [g_view setNeedsDisplayInRect:NSMakeRect(x, y, ww, h)]; }
static void h_set_title(void *w, const char *t) { NSString *s = @(t); g_win.title = s ? s : @APP_NAME; }
static void h_clipboard_set(void *w, const char *s, size_t n) {
    NSString *str = [[NSString alloc] initWithBytes:s length:n encoding:NSUTF8StringEncoding];
    if (!str) return;
    [NSPasteboard.generalPasteboard clearContents];
    [NSPasteboard.generalPasteboard setString:str forType:NSPasteboardTypeString];
}
static char *h_clipboard_get(void *w, size_t *n) {
    const char *u = [NSPasteboard.generalPasteboard stringForType:NSPasteboardTypeString].UTF8String;
    if (!u) return NULL;
    *n = strlen(u);
    return strdup(u);
}
static char *h_open_panel(void *w) { return g_win ? nessc_path_dialog("Open file or folder:", NULL) : NULL; }
static char *h_save_panel(void *w, const char *name) { return g_win ? nessc_path_dialog("Save as:", name ? name : "untitled") : NULL; }
static int h_alert(void *w, const char *msg, const char *info, const char *b1, const char *b2, const char *b3) { return g_win ? nessc_dialog_run(msg, info, b1, b2, b3, NULL, 0) : 0; }
static int h_menu(void *w, const char *const *items, int n, double x, double y, unsigned char *toggled) { return g_view ? nessc_menu_run(items, n, x, y, toggled) : -1; }
static int h_popup(void *w, double x, double y, NesscPopupView *v) { return g_view ? nessc_mac_popup(g_view, x, y, v) : 0; }
static void files_changed(void *ctx) { nessc_app_files_changed(); }
static void h_watch(void *w, const char *root) {
    static NesscMacWatch *watch;
    watch = nessc_mac_watch(watch, root, files_changed, NULL);
}
static int h_trash(void *w, const char *path) {
    return [NSFileManager.defaultManager trashItemAtURL:[NSURL fileURLWithPath:@(path)] resultingItemURL:nil error:nil] ? 0 : -1;
}
static void h_reveal(void *w, const char *path) {
    if (path && *path) [NSWorkspace.sharedWorkspace activateFileViewerSelectingURLs:@[ [NSURL fileURLWithPath:@(path)] ]];
}
static int h_resource(void *w, const char *name, char *out, size_t cap) {
    NSString *nm = @(name), *p = [NSBundle.mainBundle pathForResource:nm.stringByDeletingPathExtension ofType:nm.pathExtension];
    if (!p) return 0;
    snprintf(out, cap, "%s", p.fileSystemRepresentation);
    return 1;
}
static NSEventModifierFlags ns_mods(int m) {
    return ((m & NESSC_KEY_CMD) ? NSEventModifierFlagCommand : 0) | ((m & NESSC_KEY_SHIFT) ? NSEventModifierFlagShift : 0) |
           ((m & NESSC_KEY_ALT) ? NSEventModifierFlagOption : 0) | ((m & NESSC_KEY_CTRL) ? NSEventModifierFlagControl : 0);
}
static void h_set_key(void *w, int tag, const char *key, int mods) {
    for (NSMenuItem *top in NSApp.mainMenu.itemArray) {
        NSMenuItem *it = [top.submenu itemWithTag:tag];
        if (!it || !tag) continue;
        it.keyEquivalent = @(key ? key : "");
        it.keyEquivalentModifierMask = ns_mods(mods);
    }
}
static void h_new_window(void *w) {
    NSWorkspaceOpenConfiguration *c = [NSWorkspaceOpenConfiguration configuration];
    c.createsNewApplicationInstance = YES;
    [NSWorkspace.sharedWorkspace openApplicationAtURL:NSBundle.mainBundle.bundleURL configuration:c completionHandler:nil];
}
static void h_open_path(void *w, const char *path) { [NSWorkspace.sharedWorkspace openURL:[NSURL fileURLWithPath:@(path)]]; }
static int h_clipboard_image(void *w, const char *png_out) {
    NSPasteboard *pb = NSPasteboard.generalPasteboard;
    if (![pb canReadObjectForClasses:@[ NSImage.class ] options:nil] || [pb availableTypeFromArray:@[ NSPasteboardTypeString ]]) return 0;
    NSImage *img = [[NSImage alloc] initWithPasteboard:pb];
    CGImageRef cg = [img CGImageForProposedRect:NULL context:nil hints:nil];
    if (!cg) return 0;
    NSBitmapImageRep *rep = [[NSBitmapImageRep alloc] initWithCGImage:cg];
    NSData *png = [rep representationUsingType:NSBitmapImageFileTypePNG properties:@{}];
    return [png writeToFile:@(png_out) atomically:YES] ? 1 : 0;
}
static void h_clipboard_set_image(void *w, const char *path) {
    NSImage *img = [[NSImage alloc] initWithContentsOfFile:@(path)];
    if (!img) return;
    [NSPasteboard.generalPasteboard clearContents];
    [NSPasteboard.generalPasteboard writeObjects:@[ img ]];
}
static char *h_prompt(void *w, const char *msg, const char *def) {
    char buf[1024];
    snprintf(buf, sizeof(buf), "%s", def ? def : "");
    return g_win && nessc_dialog_run(msg, NULL, "OK", "Cancel", NULL, buf, sizeof(buf)) == 0 && buf[0] ? strdup(buf) : NULL;
}
static void h_window_close(void *w) { [g_win performClose:nil]; }
static const NesscPlatform HOST = { h_redraw, h_redraw_rect, h_set_title, h_clipboard_set, h_clipboard_get, h_open_panel, h_save_panel, h_alert, h_menu,
                               h_watch, h_trash, h_reveal, h_resource, h_set_key, h_new_window, h_prompt, h_open_path, h_clipboard_image, h_clipboard_set_image,
                               h_window_close, h_popup };
static atomic_int g_wake;
static void wake_cb(void *ctx) { atomic_store(&g_wake, 0); nessc_app_wakeup(); [g_view setNeedsDisplay:YES]; }
double nessc_gpu_memory(void) { id<MTLDevice> d = MTLCreateSystemDefaultDevice(); return d ? (double)d.recommendedMaxWorkingSetSize : 0; }
void nessc_wakeup_from_thread(void) { if (!atomic_exchange(&g_wake, 1)) dispatch_async_f(dispatch_get_main_queue(), NULL, wake_cb); }
static NSMenu *submenu(NSMenu *bar, NSString *title) {
    NSMenuItem *top = [[NSMenuItem alloc] initWithTitle:title action:nil keyEquivalent:@""];
    NSMenu *m = [[NSMenu alloc] initWithTitle:title];
    top.submenu = m;
    [bar addItem:top];
    return m;
}
static void build_menus(void) {
    NSMenu *bar = [NSMenu new], *app = submenu(bar, @APP_NAME), *cur = nil;
    [app addItemWithTitle:@"About " APP_NAME action:@selector(orderFrontStandardAboutPanel:) keyEquivalent:@""];
    [app addItem:NSMenuItem.separatorItem];
    [app addItemWithTitle:@"Hide " APP_NAME action:@selector(hide:) keyEquivalent:@"h"];
    [app addItemWithTitle:@"Quit " APP_NAME action:@selector(terminate:) keyEquivalent:@"q"];
    const char *name = "";
    for (int i = 0; i < NESSC_APP_MENU_COUNT; i++) {
        const NesscMenuItem *it = &NESSC_APP_MENUS[i];
        if (strcmp(it->menu, name)) { cur = submenu(bar, @(it->menu)); name = it->menu; }
        if (!it->tag) { [cur addItem:NSMenuItem.separatorItem]; continue; }
        static const char STD[] = "xcva";
        const char *k = it->key && it->key[0] && !it->key[1] && it->mods == NESSC_KEY_CMD ? strchr(STD, it->key[0]) : NULL;
        SEL SELS[4] = { @selector(cut:), @selector(copy:), @selector(paste:), @selector(selectAll:) };
        if (k) g_std[k - STD] = it->tag;
        NSMenuItem *mi = [[NSMenuItem alloc] initWithTitle:@(it->title) action:k ? SELS[k - STD] : @selector(menuAction:) keyEquivalent:@(it->key ? it->key : "")];
        mi.tag = it->tag;
        mi.keyEquivalentModifierMask = ns_mods(it->mods);
        [cur addItem:mi];
    }
    NSMenu *win = submenu(bar, @"Window");
    [win addItemWithTitle:@"Minimize" action:@selector(performMiniaturize:) keyEquivalent:@"m"];
    [win addItemWithTitle:@"Zoom" action:@selector(performZoom:) keyEquivalent:@""];
    NSApp.mainMenu = bar;
    NSApp.windowsMenu = win;
}
@interface NesscAppDelegate : NSObject <NSApplicationDelegate, NSWindowDelegate>
@end
@implementation NesscAppDelegate
- (void)applicationWillFinishLaunching:(NSNotification *)n { build_menus(); }
- (void)applicationDidFinishLaunching:(NSNotification *)n {
    NSRect frame = NSMakeRect(0, 0, NESSC_APP_SIZE[0], NESSC_APP_SIZE[1]);
    g_win = [[NSWindow alloc] initWithContentRect:frame styleMask:NSWindowStyleMaskTitled | NSWindowStyleMaskClosable | NSWindowStyleMaskMiniaturizable | NSWindowStyleMaskResizable backing:NSBackingStoreBuffered defer:NO];
    g_win.releasedWhenClosed = NO;
    g_win.appearance = [NSAppearance appearanceNamed:NSAppearanceNameAqua];
    g_win.titlebarAppearsTransparent = YES;
    g_win.titleVisibility = NSWindowTitleHidden;
    g_win.styleMask |= NSWindowStyleMaskFullSizeContentView;
    g_win.backgroundColor = [NSColor colorWithSRGBRed:0xeb / 255.0 green:0xeb / 255.0 blue:0xeb / 255.0 alpha:1];
    g_win.minSize = NSMakeSize(NESSC_MIN(720, NESSC_APP_SIZE[0]), NESSC_MIN(460, NESSC_APP_SIZE[1]));
    g_win.title = @APP_NAME;
    g_win.delegate = self;
    g_win.tabbingMode = NSWindowTabbingModeDisallowed;
    [g_win center];
    [g_win setFrameAutosaveName:@APP_NAME " main window"];
    g_view = [[NesscView alloc] initWithFrame:frame];
    g_view.wantsLayer = YES;
    [g_view registerForDraggedTypes:@[ NSPasteboardTypeFileURL ]];
    g_view.layerContentsRedrawPolicy = NSViewLayerContentsRedrawDuringViewResize;
    g_win.contentView = g_view;
    [g_win makeFirstResponder:g_view];
    nessc_app_init();
    [g_win makeKeyAndOrderFront:nil];
    [g_win orderFrontRegardless];
    [NSApp activate];
}
- (NSApplicationTerminateReply)applicationShouldTerminate:(NSApplication *)s { return nessc_app_can_quit() ? NSTerminateNow : NSTerminateCancel; }
- (BOOL)applicationShouldTerminateAfterLastWindowClosed:(NSApplication *)s { return YES; }
@end
int main(int argc, char **argv) {
    @autoreleasepool {
        nessc_platform_bind(&HOST, NULL);
        int h = nessc_app_headless(argc, argv);
        if (h >= 0) return h;
        NSApplication *app = NSApplication.sharedApplication;
        app.activationPolicy = NSApplicationActivationPolicyRegular;
        NesscAppDelegate *d = [NesscAppDelegate new];
        app.delegate = d;
        [app run];
    }
    return 0;
}
