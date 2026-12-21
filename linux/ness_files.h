#pragma once
#include <stddef.h>
void ness_linux_run(const char *cmd, const char *arg);
int ness_linux_trash(const char *path);
int ness_linux_resource(const char *name, char *out, size_t cap);
int ness_linux_watch(const char *root);
int ness_linux_watch_read(void);
