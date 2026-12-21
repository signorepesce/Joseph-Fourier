#pragma once
#include "nessc_common.h"
typedef enum { NESSC_JSON_NULL, NESSC_JSON_BOOL, NESSC_JSON_NUMBER, NESSC_JSON_STRING, NESSC_JSON_ARRAY, NESSC_JSON_OBJECT } NesscJsonType;
typedef struct NesscJson NesscJson;
struct NesscJson {
    NesscJsonType t;
    int b;
    double num;
    char *str;
    size_t len;
    NesscJson **items;
    char **keys;
};
typedef struct NesscJsonArena { struct NesscJsonBlock *head; } NesscJsonArena;
NesscJson *nessc_json_parse(NesscJsonArena *a, const char *s, size_t n);
void nessc_json_free(NesscJsonArena *a);
NesscJson *nessc_json_get(const NesscJson *o, const char *key);
NesscJson *nessc_json_at(const NesscJson *a, size_t i);
const char *nessc_json_string(const NesscJson *o, const char *key, const char *def);
double nessc_json_number(const NesscJson *o, const char *key, double def);
int nessc_json_bool(const NesscJson *o, const char *key, int def);
static inline size_t nessc_json_length(const NesscJson *v) { return v && (v->t == NESSC_JSON_ARRAY || v->t == NESSC_JSON_OBJECT) ? v->len : 0; }
typedef struct { char *s; size_t n, cap; } NesscBuffer;
void nessc_buffer_add(NesscBuffer *b, const char *s);
void nessc_buffer_add_n(NesscBuffer *b, const char *s, size_t n);
void nessc_buffer_add_json_string(NesscBuffer *b, const char *s);
void nessc_buffer_add_json_string_n(NesscBuffer *b, const char *s, size_t n);
void nessc_buffer_add_number(NesscBuffer *b, double v);
void nessc_buffer_add_int(NesscBuffer *b, long long v);
void nessc_buffer_free(NesscBuffer *b);
int64_t nessc_base64_decode(const char *s, uint8_t *out, int64_t cap);
