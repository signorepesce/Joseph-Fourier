#include "ness_core.h"
static int cont(unsigned char c) { return (c & 0xC0) == 0x80; }
static size_t prev_char(const NessTextEdit *e, size_t i) { while (i > 0 && cont((unsigned char)e->s[--i])) {} return i; }
static size_t next_char(const NessTextEdit *e, size_t i) { if (i < e->n) i++; while (i < e->n && cont((unsigned char)e->s[i])) i++; return i; }
static int wordc(const NessTextEdit *e, size_t i) { unsigned char c = (unsigned char)e->s[i]; return isalnum(c) || c == '_' || c >= 0x80; }
static size_t prev_word(const NessTextEdit *e, size_t i) {
    while (i > 0 && !wordc(e, i - 1)) i--;
    while (i > 0 && wordc(e, i - 1)) i--;
    return i;
}
static size_t next_word(const NessTextEdit *e, size_t i) {
    while (i < e->n && !wordc(e, i)) i++;
    while (i < e->n && wordc(e, i)) i++;
    return i;
}
static size_t line_start(const NessTextEdit *e, size_t i) { while (i > 0 && e->s[i - 1] != '\n') i--; return i; }
static size_t line_end(const NessTextEdit *e, size_t i) { while (i < e->n && e->s[i] != '\n') i++; return i; }
void ness_edit_set(NessTextEdit *e, size_t a, size_t b, const char *s, size_t n) {
    a = NESS_MIN(a, e->n);
    b = NESS_CLAMP(b, a, e->n);
    NESS_GROW(e->s, e->cap, e->n - (b - a) + n + 1);
    memmove(e->s + a + n, e->s + b, e->n - b);
    memcpy(e->s + a, s, n);
    e->n = e->n - (b - a) + n;
    e->s[e->n] = 0;
    e->caret = e->anchor = a + n;
}
void ness_edit_insert(NessTextEdit *e, const char *s) { ness_edit_set(e, NESS_MIN(e->caret, e->anchor), NESS_MAX(e->caret, e->anchor), s, strlen(s)); }
const char *ness_edit_selected(const NessTextEdit *e, size_t *n) {
    size_t a = NESS_MIN(e->caret, e->anchor), b = NESS_MAX(e->caret, e->anchor);
    *n = b - a;
    return e->s ? e->s + a : "";
}
enum { CH_L, CH_R, WD_L, WD_R, LN_S, LN_E, DOC_S, DOC_E };
static size_t target(const NessTextEdit *e, int k, size_t i) {
    switch (k) {
    case CH_L: return prev_char(e, i);
    case CH_R: return next_char(e, i);
    case WD_L: return prev_word(e, i);
    case WD_R: return next_word(e, i);
    case LN_S: return line_start(e, i);
    case LN_E: return line_end(e, i);
    case DOC_S: return 0;
    default: return e->n;
    }
}
int ness_edit_command(NessTextEdit *e, const char *sel) {
    static const struct { const char *s; int k; } MOVE[] = {
        { "moveLeft:", CH_L }, { "moveBackward:", CH_L }, { "moveRight:", CH_R }, { "moveForward:", CH_R },
        { "moveWordLeft:", WD_L }, { "moveWordBackward:", WD_L }, { "moveWordRight:", WD_R }, { "moveWordForward:", WD_R },
        { "moveToBeginningOfLine:", LN_S }, { "moveToLeftEndOfLine:", LN_S }, { "moveToBeginningOfParagraph:", LN_S }, { "moveParagraphBackward:", LN_S },
        { "moveToEndOfLine:", LN_E }, { "moveToRightEndOfLine:", LN_E }, { "moveToEndOfParagraph:", LN_E }, { "moveParagraphForward:", LN_E },
        { "moveUp:", DOC_S }, { "moveToBeginningOfDocument:", DOC_S }, { "pageUp:", DOC_S }, { "scrollToBeginningOfDocument:", DOC_S },
        { "moveDown:", DOC_E }, { "moveToEndOfDocument:", DOC_E }, { "pageDown:", DOC_E }, { "scrollToEndOfDocument:", DOC_E },
    };
    static const struct { const char *s; int k; } DEL[] = {
        { "deleteBackward:", CH_L }, { "deleteBackwardByDecomposingPreviousCharacter:", CH_L }, { "deleteForward:", CH_R },
        { "deleteWordBackward:", WD_L }, { "deleteWordForward:", WD_R }, { "deleteToBeginningOfLine:", LN_S },
        { "deleteToBeginningOfParagraph:", LN_S }, { "deleteToEndOfLine:", LN_E }, { "deleteToEndOfParagraph:", LN_E },
    };
    if (!strcmp(sel, "selectAll:")) { e->anchor = 0; e->caret = e->n; return 1; }
    for (size_t i = 0; i < NESS_COUNT_OF(DEL); i++)
        if (!strcmp(sel, DEL[i].s)) {
            if (e->caret != e->anchor) ness_edit_insert(e, "");
            else ness_edit_set(e, NESS_MIN(e->caret, target(e, DEL[i].k, e->caret)), NESS_MAX(e->caret, target(e, DEL[i].k, e->caret)), "", 0);
            return 1;
        }
    char base[80];
    const char *ext = strstr(sel, "AndModifySelection:");
    snprintf(base, sizeof(base), "%.*s:", ext ? (int)(ext - sel) : (int)strlen(sel) - 1, sel);
    for (size_t i = 0; i < NESS_COUNT_OF(MOVE); i++) {
        if (strcmp(base, MOVE[i].s)) continue;
        int k = MOVE[i].k;
        if (ext) e->caret = target(e, k, e->caret);
        else if (e->caret != e->anchor && (k == CH_L || k == CH_R)) e->caret = e->anchor = k == CH_L ? NESS_MIN(e->caret, e->anchor) : NESS_MAX(e->caret, e->anchor);
        else e->caret = e->anchor = target(e, k, e->caret);
        return 1;
    }
    return 0;
}
void ness_edit_click(NessTextEdit *e, size_t at, int clicks, int shift) {
    at = NESS_MIN(at, e->n);
    if (clicks >= 3) { e->anchor = line_start(e, at); e->caret = line_end(e, at); }
    else if (clicks == 2) {
        size_t a = at, b = at;
        while (a > 0 && wordc(e, a - 1)) a--;
        while (b < e->n && wordc(e, b)) b++;
        e->anchor = a;
        e->caret = b;
    } else if (shift) e->caret = at;
    else e->caret = e->anchor = at;
}
void ness_edit_drag(NessTextEdit *e, size_t at) { e->caret = NESS_MIN(at, e->n); }
