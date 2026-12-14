/* Drawing the form as an ANSI string, and sanitizing the texts Toi copies. Pure functions. */
#include "internal.h"

#include <stdio.h>
#include <string.h>

#define PROMPT      "> "
#define PROMPT_COLS 2
#define HINT        "Enter submit  Esc cancel"
#define ELLIPSIS    "\xE2\x80\xA6" /* U+2026 */

/* ---- sanitizing ------------------------------------------------------------------------------ */

/* Length (1..4) of the valid UTF-8 sequence at s, or 0 if it is invalid (overlong, surrogate,
 * above U+10FFFF, truncated). Stops at the NUL, which is never a continuation byte. */
static int utf8_seq_len(const unsigned char *s, unsigned long *cp_out)
{
    unsigned long cp;
    int len;
    int i;

    if (s[0] < 0x80) {
        *cp_out = s[0];
        return 1;
    }
    if (s[0] >= 0xC2 && s[0] <= 0xDF) {
        len = 2;
        cp = s[0] & 0x1FUL;
    } else if (s[0] >= 0xE0 && s[0] <= 0xEF) {
        len = 3;
        cp = s[0] & 0x0FUL;
    } else if (s[0] >= 0xF0 && s[0] <= 0xF4) {
        len = 4;
        cp = s[0] & 0x07UL;
    } else {
        return 0;
    }
    for (i = 1; i < len; i++) {
        if ((s[i] & 0xC0) != 0x80) {
            return 0;
        }
        cp = (cp << 6) | (s[i] & 0x3FUL);
    }
    if ((len == 3 && cp < 0x800UL) || (len == 4 && cp < 0x10000UL) || cp > 0x10FFFFUL ||
        (cp >= 0xD800UL && cp <= 0xDFFFUL)) {
        return 0;
    }
    *cp_out = cp;
    return len;
}

size_t toi_sanitize(char *dst, size_t cap, const char *src)
{
    size_t n = 0;
    const unsigned char *s = (const unsigned char *)src;

    if (cap == 0) {
        return 0;
    }
    while (s != NULL && *s != '\0') {
        const unsigned char *piece = s;
        unsigned char space = ' ';
        unsigned char question = '?';
        unsigned long cp = 0;
        int k;

        if (*s < 0x80) {
            if (*s == '\t' || *s == '\n' || *s == '\r') {
                piece = &space;
            } else if (*s < 0x20 || *s == 0x7F) {
                s++;
                continue;
            }
            k = 1;
            s += 1;
        } else {
            k = utf8_seq_len(s, &cp);
            if (k == 0) {
                piece = &question;
                k = 1;
                s += 1;
            } else if (cp >= 0x80UL && cp <= 0x9FUL) { /* C1 controls */
                s += k;
                continue;
            } else {
                s += k;
            }
        }
        if (n + (size_t)k + 1 > cap) {
            break;
        }
        memcpy(dst + n, piece, (size_t)k);
        n += (size_t)k;
    }
    dst[n] = '\0';
    return n;
}

/* ---- output sink: a bounded writer that also counts, so one code path serves size queries ------ */

typedef struct {
    char  *dst;  /* NULL for a size query */
    size_t cap;
    size_t len;  /* bytes that would be written, even past cap */
} Sink;

static void sink_put(Sink *s, const char *p, size_t n)
{
    if (s->dst != NULL && s->len + n < s->cap) { /* < keeps room for the NUL */
        memcpy(s->dst + s->len, p, n);
    }
    s->len += n;
}

static void sink_puts(Sink *s, const char *p)
{
    sink_put(s, p, strlen(p));
}

static void sink_move(Sink *s, int row)
{
    char seq[24];
    int n = snprintf(seq, sizeof seq, "\x1b[%d;1H", row + 1);

    if (n > 0 && (size_t)n < sizeof seq) {
        sink_put(s, seq, (size_t)n);
    }
}

/* `text` cut to `cols` columns (with an ellipsis), styled, and written. Nothing if cols <= 0 or
 * the text is empty. */
static int sink_styled(Sink *s, const char *text, int cols, IrodoriStyle style, irodori_color_level level)
{
    char cut[TOI_TEXT_MAX_LABEL + 16];
    char styled[TOI_TEXT_MAX_LABEL + 16 + 64];
    int n;

    if (cols <= 0 || text[0] == '\0') {
        return 0;
    }
    n = irodori_truncate(cut, sizeof cut, text, IRODORI_NPOS, cols, ELLIPSIS);
    if (n < 0) {
        return TOI_ERR_BUFFER;
    }
    n = irodori_render(styled, sizeof styled, cut, style, level);
    if (n < 0) {
        return TOI_ERR_BUFFER;
    }
    sink_put(s, styled, (size_t)n);
    return 0;
}

static int map_ishidatami(int rc)
{
    switch (rc) {
    case ISHIDATAMI_ERR_BUFFER: return TOI_ERR_BUFFER;
    case ISHIDATAMI_ERR_STATE:  return TOI_ERR_STATE;
    default:                    return TOI_ERR_ARG;
    }
}

static int sink_input(Sink *s, const IshidatamiInput *in, int x, int y, int w, irodori_color_level level)
{
    int need = ishidatami_input_view(in, x, y, w, 1, level, NULL, 0);

    if (need < 0) {
        return map_ishidatami(need);
    }
    if (s->dst != NULL && s->len + (size_t)need < s->cap) {
        int got = ishidatami_input_view(in, x, y, w, 1, level, s->dst + s->len, s->cap - s->len);

        if (got != need) {
            return got < 0 ? map_ishidatami(got) : TOI_ERR_STATE;
        }
    }
    s->len += (size_t)need;
    return 0;
}

int toi_form_render(const ToiForm *f, int cols, int rows, irodori_color_level level, char *dst, size_t dst_sz)
{
    Sink s;
    IshidatamiInput in;
    int input_row;
    int rc;

    if (f == NULL || cols < 0 || rows < 0 || cols > TOI_MAX_VIEW_WIDTH || rows > TOI_MAX_VIEW_HEIGHT ||
        (dst == NULL && dst_sz != 0)) {
        return TOI_ERR_ARG;
    }
    if (dst != NULL && dst_sz > 0) {
        dst[0] = '\0';
    }
    if (!toi_form_valid(f)) {
        return TOI_ERR_STATE;
    }
    if (cols == 0 || rows == 0) {
        return 0;
    }
    s.dst = dst;
    s.cap = dst_sz;
    s.len = 0;
    input_row = rows >= 2 ? 1 : 0;

    if (rows >= 2) { /* label row; always repainted so a shorter label leaves nothing behind */
        sink_move(&s, 0);
        rc = sink_styled(&s, f->label, cols, f->label_style, level);
        if (rc != 0) {
            return rc;
        }
        sink_puts(&s, "\x1b[K");
    }
    if (rows >= 3) {
        sink_move(&s, 2);
        sink_puts(&s, "\x1b[K");
    }
    if (rows >= 4) {
        sink_move(&s, 3);
        rc = sink_styled(&s, HINT, cols, f->hint_style, level);
        if (rc != 0) {
            return rc;
        }
        sink_puts(&s, "\x1b[K");
    }
    if (rows >= 5) {
        sink_move(&s, 4);
        sink_puts(&s, "\x1b[J");
    }

    /* The field row goes last: the field view parks the terminal cursor on the caret. */
    in = f->input;
    in.placeholder = f->placeholder[0] != '\0' ? f->placeholder : NULL;
    if (cols >= PROMPT_COLS + 1) {
        sink_move(&s, input_row);
        rc = sink_styled(&s, PROMPT, PROMPT_COLS, f->prompt_style, level);
        if (rc != 0) {
            return rc;
        }
        rc = sink_input(&s, &in, PROMPT_COLS, input_row, cols - PROMPT_COLS, level);
    } else {
        rc = sink_input(&s, &in, 0, input_row, cols, level);
    }
    if (rc != 0) {
        return rc;
    }

    if (dst != NULL && s.len < dst_sz) {
        dst[s.len] = '\0';
        return (int)s.len;
    }
    if (dst == NULL) {
        return (int)s.len;
    }
    if (dst_sz > 0) {
        dst[0] = '\0';
    }
    return TOI_ERR_BUFFER;
}
