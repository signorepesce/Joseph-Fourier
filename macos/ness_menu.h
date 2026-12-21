#pragma once
#import <Cocoa/Cocoa.h>
#include "ness_core.h"
typedef struct NessMacWatch NessMacWatch;
int ness_mac_popup(NSView *owner, double x, double y, NessPopupView *v);
NessMacWatch *ness_mac_watch(NessMacWatch *old, const char *root, void (*changed)(void *ctx), void *ctx);
NSArray *ness_mac_access(NSView *v, const NessAccessItem *it, int n, void (^press)(double x, double y));
id ness_mac_access_hit(NSView *v, NSPoint p);
void ness_mac_access_changed(NSView *v);
