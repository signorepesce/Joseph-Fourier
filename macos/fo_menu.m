#import "fo_menu.h"
@interface FoMenuPick : NSObject {
  @public
    int pick;
}
- (void)picked:(NSMenuItem *)it;
@end
@implementation FoMenuPick
- (void)picked:(NSMenuItem *)it { pick = (int)it.tag - 1000; }
@end

@interface FoOptionView : NSView {
  @public
    NSString *title;
    NSFont *font;
    unsigned char *toggled;
    int index, on;
}
@end
@implementation FoOptionView
- (BOOL)isFlipped { return YES; }
- (void)drawRect:(NSRect)r {
    BOOL hi = self.enclosingMenuItem.highlighted;
    if (hi) {
        [NSColor.selectedContentBackgroundColor setFill];
        [[NSBezierPath bezierPathWithRoundedRect:NSInsetRect(self.bounds, 5, 0) xRadius:4 yRadius:4] fill];
    }
    NSDictionary *a = @{ NSFontAttributeName: font, NSForegroundColorAttributeName: hi ? NSColor.selectedMenuItemTextColor : NSColor.labelColor };
    CGFloat y = (self.bounds.size.height - ceil(font.ascender - font.descender)) / 2;
    if (on) [@"✓" drawAtPoint:NSMakePoint(10, y) withAttributes:a];
    [title drawAtPoint:NSMakePoint(24, y) withAttributes:a];
}
- (void)flip {
    on = !on;
    toggled[index]++;
    [self setNeedsDisplay:YES];
    NSAccessibilityPostNotification(self, NSAccessibilityValueChangedNotification);
}
- (void)mouseUp:(NSEvent *)e { [self flip]; }
- (void)press:(id)sender { if (NSApp.currentEvent.type == NSEventTypeKeyDown) [self flip]; }
- (BOOL)isAccessibilityElement { return YES; }
- (NSAccessibilityRole)accessibilityRole { return NSAccessibilityCheckBoxRole; }
- (NSString *)accessibilityLabel { return title; }
- (id)accessibilityValue { return @(on); }
- (BOOL)accessibilityPerformPress { [self flip]; return YES; }
@end

static NSString *title_of(const char *s) {
    NSString *t = [NSString stringWithUTF8String:s];
    return t ? t : @"";
}
static NSMenuItem *option(NSString *title, int on, int i, NSFont *font, unsigned char *toggled) {
    FoOptionView *v = [FoOptionView new];
    v->title = title;
    v->font = font;
    v->toggled = toggled;
    v->index = i;
    v->on = on;
    CGFloat h = fmax(22, ceil(font.ascender - font.descender) + 6), w = [title sizeWithAttributes:@{ NSFontAttributeName: font }].width + 44;
    v.frame = NSMakeRect(0, 0, w, h);
    v.autoresizingMask = NSViewWidthSizable;
    NSMenuItem *it = [[NSMenuItem alloc] initWithTitle:title action:@selector(press:) keyEquivalent:@""];
    it.target = v;
    it.view = v;
    return it;
}
int fo_mac_menu(NSView *v, const char *const *items, int n, double x, double y, NSFont *font, unsigned char *toggled) {
    FoMenuPick *t = [FoMenuPick new];
    NSMenu *m = [[NSMenu alloc] initWithTitle:@""], *cur = m, *stack[8];
    NSFont *of = font ? font : [NSFont menuFontOfSize:0];
    int sp = 0;
    m.autoenablesItems = NO;
    if (font) m.font = font;
    for (int i = 0; i < n; i++) {
        const char *s = items[i];
        if (!strcmp(s, "<")) { if (sp) cur = stack[--sp]; continue; }
        if (s[0] == '>' && sp < 8) {
            NSMenuItem *head = [cur addItemWithTitle:title_of(s + 1) action:nil keyEquivalent:@""];
            NSMenu *sub = [[NSMenu alloc] initWithTitle:title_of(s + 1)];
            sub.autoenablesItems = NO;
            if (font) sub.font = font;
            [cur setSubmenu:sub forItem:head];
            stack[sp++] = cur;
            cur = sub;
            continue;
        }
        if (!strcmp(s, "-")) { [cur addItem:NSMenuItem.separatorItem]; continue; }
        if (s[0] == '~') {
            int on = !strncmp(s + 1, "✓ ", strlen("✓ "));
            [cur addItem:option(title_of(s + 1 + (on ? strlen("✓ ") : 0)), on, i, of, toggled)];
            continue;
        }
        int off = s[0] == '!';
        NSMenuItem *it = [cur addItemWithTitle:title_of(s + off) action:@selector(picked:) keyEquivalent:@""];
        it.enabled = !off;
        it.tag = 1000 + i;
        it.target = t;
    }
    t->pick = -1;
    [m popUpMenuPositioningItem:nil atLocation:NSMakePoint(x, y) inView:v];
    return t->pick >= 0 && t->pick < n ? t->pick : -1;
}
