#pragma once
#include <stddef.h>
void fo_linux_run(const char *cmd, const char *arg);
int fo_linux_trash(const char *path);
int fo_linux_resource(const char *name, char *out, size_t cap);
int fo_linux_watch(const char *root);
int fo_linux_watch_read(void);
