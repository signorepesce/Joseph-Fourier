#pragma once
#include "ness_common.h"
typedef enum { NESS_JSON_NULL, NESS_JSON_BOOL, NESS_JSON_NUMBER, NESS_JSON_STRING, NESS_JSON_ARRAY, NESS_JSON_OBJECT } NessJsonType;
typedef struct NessJson NessJson;
struct NessJson {
    NessJsonType t;
    int b;
    double num;
    char *str;
    size_t len;
    NessJson **items;
    char **keys;
};
typedef struct NessJsonArena { struct NessJsonBlock *head; } NessJsonArena;
NessJson *ness_json_parse(NessJsonArena *a, const char *s, size_t n);
void ness_json_free(NessJsonArena *a);
NessJson *ness_json_get(const NessJson *o, const char *key);
NessJson *ness_json_at(const NessJson *a, size_t i);
const char *ness_json_string(const NessJson *o, const char *key, const char *def);
double ness_json_number(const NessJson *o, const char *key, double def);
int ness_json_bool(const NessJson *o, const char *key, int def);
static inline size_t ness_json_length(const NessJson *v) { return v && (v->t == NESS_JSON_ARRAY || v->t == NESS_JSON_OBJECT) ? v->len : 0; }
typedef struct { char *s; size_t n, cap; } NessBuffer;
void ness_buffer_add(NessBuffer *b, const char *s);
void ness_buffer_add_n(NessBuffer *b, const char *s, size_t n);
void ness_buffer_add_json_string(NessBuffer *b, const char *s);
void ness_buffer_add_json_string_n(NessBuffer *b, const char *s, size_t n);
void ness_buffer_add_number(NessBuffer *b, double v);
void ness_buffer_add_int(NessBuffer *b, long long v);
void ness_buffer_free(NessBuffer *b);
int64_t ness_base64_decode(const char *s, uint8_t *out, int64_t cap);
