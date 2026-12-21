#pragma once
#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <time.h>
#include <sys/stat.h>
#ifndef APP_NAME
#define APP_NAME "Rosetta Stoned"
#endif
#ifdef __APPLE__
#define NESSC_DATA_DIR "Library/Application Support"
#else
#define NESSC_DATA_DIR ".local/share"
#endif
static inline void nessc_app_support_dir(char *out, size_t cap) {
    const char *home = getenv("HOME");
    snprintf(out, cap, "%s/.local", home ? home : "/tmp");
    mkdir(out, 0755);
    snprintf(out, cap, "%s/" NESSC_DATA_DIR, home ? home : "/tmp");
    mkdir(out, 0755);
    snprintf(out, cap, "%s/" NESSC_DATA_DIR "/" APP_NAME, home ? home : "/tmp");
    mkdir(out, 0755);
}
#define NESSC_MIN(a, b) ((a) < (b) ? (a) : (b))
#define NESSC_MAX(a, b) ((a) > (b) ? (a) : (b))
#define NESSC_CLAMP(x, a, b) NESSC_MIN(NESSC_MAX((x), (a)), (b))
#define NESSC_COUNT_OF(a) (sizeof(a) / sizeof((a)[0]))
static inline double nessc_now_ms(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (double)t.tv_sec * 1e3 + (double)t.tv_nsec / 1e6;
}
static inline void *nessc_malloc(size_t n) {
    void *p = malloc(n ? n : 1);
    if (!p) { fprintf(stderr, APP_NAME ": out of memory\n"); abort(); }
    return p;
}
static inline void *nessc_calloc(size_t n, size_t s) {
    void *p = calloc(n ? n : 1, s ? s : 1);
    if (!p) { fprintf(stderr, APP_NAME ": out of memory\n"); abort(); }
    return p;
}
static inline void *nessc_realloc(void *p, size_t n) {
    p = realloc(p, n ? n : 1);
    if (!p) { fprintf(stderr, APP_NAME ": out of memory\n"); abort(); }
    return p;
}
static inline char *nessc_strdup(const char *s) {
    size_t n = strlen(s);
    char *p = nessc_malloc(n + 1);
    memcpy(p, s, n + 1);
    return p;
}
#define NESSC_GROW(ptr, cap, need)                                              \
    do {                                                                      \
        if ((need) > (cap)) {                                                 \
            size_t _nc = (cap) ? (cap) * 2 : 16;                              \
            while (_nc < (size_t)(need)) _nc *= 2;                            \
            (ptr) = nessc_realloc((ptr), _nc * sizeof(*(ptr)));                    \
            (cap) = _nc;                                                      \
        }                                                                     \
    } while (0)
