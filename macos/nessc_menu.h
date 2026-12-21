#pragma once
#import <Cocoa/Cocoa.h>
#include "nessc_core.h"
typedef struct NesscMacWatch NesscMacWatch;
int nessc_mac_popup(NSView *owner, double x, double y, NesscPopupView *v);
NesscMacWatch *nessc_mac_watch(NesscMacWatch *old, const char *root, void (*changed)(void *ctx), void *ctx);
NSArray *nessc_mac_access(NSView *v, const NesscAccessItem *it, int n, void (^press)(double x, double y));
id nessc_mac_access_hit(NSView *v, NSPoint p);
void nessc_mac_access_changed(NSView *v);
