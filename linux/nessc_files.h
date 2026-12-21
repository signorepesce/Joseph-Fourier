#pragma once
#include <stddef.h>
void nessc_linux_run(const char *cmd, const char *arg);
int nessc_linux_trash(const char *path);
int nessc_linux_resource(const char *name, char *out, size_t cap);
int nessc_linux_watch(const char *root);
int nessc_linux_watch_read(void);
