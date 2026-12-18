#pragma once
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
static inline void fo_app_support_dir(char *out, size_t cap) {
    const char *home = getenv("HOME");
    snprintf(out, cap, "%s/Library/Application Support/" APP_NAME, home ? home : "/tmp");
    mkdir(out, 0755);
}
#define FO_MIN(a, b) ((a) < (b) ? (a) : (b))
#define FO_MAX(a, b) ((a) > (b) ? (a) : (b))
#define FO_CLAMP(x, a, b) FO_MIN(FO_MAX((x), (a)), (b))
#define FO_COUNT_OF(a) (sizeof(a) / sizeof((a)[0]))
static inline double fo_now_ms(void) {
    return (double)clock_gettime_nsec_np(CLOCK_UPTIME_RAW) / 1e6;
}
static inline void *fo_malloc(size_t n) {
    void *p = malloc(n ? n : 1);
    if (!p) { fprintf(stderr, APP_NAME ": out of memory\n"); abort(); }
    return p;
}
static inline void *fo_calloc(size_t n, size_t s) {
    void *p = calloc(n ? n : 1, s ? s : 1);
    if (!p) { fprintf(stderr, APP_NAME ": out of memory\n"); abort(); }
    return p;
}
static inline void *fo_realloc(void *p, size_t n) {
    p = realloc(p, n ? n : 1);
    if (!p) { fprintf(stderr, APP_NAME ": out of memory\n"); abort(); }
    return p;
}
static inline char *fo_strdup(const char *s) {
    size_t n = strlen(s);
    char *p = fo_malloc(n + 1);
    memcpy(p, s, n + 1);
    return p;
}
#define FO_GROW(ptr, cap, need)                                              \
    do {                                                                      \
        if ((need) > (cap)) {                                                 \
            size_t _nc = (cap) ? (cap) * 2 : 16;                              \
            while (_nc < (size_t)(need)) _nc *= 2;                            \
            (ptr) = fo_realloc((ptr), _nc * sizeof(*(ptr)));                    \
            (cap) = _nc;                                                      \
        }                                                                     \
    } while (0)
