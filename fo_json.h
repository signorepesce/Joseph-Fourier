#pragma once
#include "fo_common.h"
typedef enum { FO_JSON_NULL, FO_JSON_BOOL, FO_JSON_NUMBER, FO_JSON_STRING, FO_JSON_ARRAY, FO_JSON_OBJECT } FoJsonType;
typedef struct FoJson FoJson;
struct FoJson {
    FoJsonType t;
    int b;
    double num;
    char *str;
    size_t len;
    FoJson **items;
    char **keys;
};
typedef struct FoJsonArena { struct FoJsonBlock *head; } FoJsonArena;
FoJson *fo_json_parse(FoJsonArena *a, const char *s, size_t n);
void fo_json_free(FoJsonArena *a);
FoJson *fo_json_get(const FoJson *o, const char *key);
FoJson *fo_json_at(const FoJson *a, size_t i);
const char *fo_json_string(const FoJson *o, const char *key, const char *def);
double fo_json_number(const FoJson *o, const char *key, double def);
int fo_json_bool(const FoJson *o, const char *key, int def);
static inline size_t fo_json_length(const FoJson *v) { return v && (v->t == FO_JSON_ARRAY || v->t == FO_JSON_OBJECT) ? v->len : 0; }
typedef struct { char *s; size_t n, cap; } FoBuffer;
void fo_buffer_add(FoBuffer *b, const char *s);
void fo_buffer_add_n(FoBuffer *b, const char *s, size_t n);
void fo_buffer_add_json_string(FoBuffer *b, const char *s);
void fo_buffer_add_json_string_n(FoBuffer *b, const char *s, size_t n);
void fo_buffer_add_number(FoBuffer *b, double v);
void fo_buffer_add_int(FoBuffer *b, long long v);
void fo_buffer_free(FoBuffer *b);
int64_t fo_base64_decode(const char *s, uint8_t *out, int64_t cap);
