#pragma once
#import <Cocoa/Cocoa.h>
#include "fo_core.h"
typedef struct FoMacWatch FoMacWatch;
int fo_mac_popup(NSView *owner, double x, double y, FoPopupView *v);
FoMacWatch *fo_mac_watch(FoMacWatch *old, const char *root, void (*changed)(void *ctx), void *ctx);
NSArray *fo_mac_access(NSView *v, const FoAccessItem *it, int n, void (^press)(double x, double y));
id fo_mac_access_hit(NSView *v, NSPoint p);
void fo_mac_access_changed(NSView *v);
