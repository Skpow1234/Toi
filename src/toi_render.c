/*
 * Drawing the form as an ANSI string, and sanitizing the texts Toi copies. Pure functions.
 *
 * Toi writes no terminal control strings itself: every row is drawn by an Ishidatami widget
 * (a one-row viewport for static texts, input, list, confirm), which addresses its own cells
 * and pads them to the full width, and Irodori styles the text. That keeps this file free of
 * raw escape sequences (checked by tests/check_no_raw_vt.cmake) and routes every text, validation
 * messages included, through the widgets' own clipping and control-character filtering.
 */
#include "internal.h"

#include <ishidatami/viewport.h>

#include <stdio.h>
#include <string.h>

#define PROMPT       "> "
#define GUTTER       "  "
#define GUTTER_COLS  2
#define ERROR_PREFIX "! "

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

static int map_ishidatami(int rc)
{
    switch (rc) {
    case ISHIDATAMI_ERR_BUFFER: return TOI_ERR_BUFFER;
    case ISHIDATAMI_ERR_STATE:  return TOI_ERR_STATE;
    default:                    return TOI_ERR_ARG;
    }
}

/* One function per widget: ask how many bytes the view needs, then write it if it still fits. */
#define DEFINE_SINK_VIEW(NAME, TYPE, FN) \
    static int NAME(Sink *s, const TYPE *w, int x, int y, int cw, int ch, irodori_color_level level) \
    { \
        int need = FN(w, x, y, cw, ch, level, NULL, 0); \
        \
        if (need < 0) { \
            return map_ishidatami(need); \
        } \
        if (s->dst != NULL && s->len + (size_t)need < s->cap) { \
            int got = FN(w, x, y, cw, ch, level, s->dst + s->len, s->cap - s->len); \
            \
            if (got != need) { \
                return got < 0 ? map_ishidatami(got) : TOI_ERR_STATE; \
            } \
        } \
        s->len += (size_t)need; \
        return 0; \
    }

DEFINE_SINK_VIEW(sink_viewport, IshidatamiViewport, ishidatami_viewport_view)
DEFINE_SINK_VIEW(sink_input, IshidatamiInput, ishidatami_input_view)
DEFINE_SINK_VIEW(sink_list, IshidatamiList, ishidatami_list_view)
DEFINE_SINK_VIEW(sink_confirm, IshidatamiConfirm, ishidatami_confirm_view)

/* ---- drawing ----------------------------------------------------------------------------------- */

typedef struct {
    Sink               *sink;
    const ToiForm      *form;
    int                 cols;
    int                 rows;
    irodori_color_level level;
    bool                multi;   /* more than one field: a gutter marks the focused one */
    bool                compact; /* single field, one row: the control only */
    int                 cx;      /* first column of the field contents */
} Ctx;

/* `text` cut to `w` columns (with an ellipsis), styled, in the one-row region (x, y, w); the rest of the
 * row is padded with blanks. An empty text just blanks the region. Nothing if the row is off screen. */
static int paint(const Ctx *c, int x, int y, int w, const char *text, IrodoriStyle style)
{
    char cut[TOI_TEXT_MAX_LABEL + 16];
    IshidatamiViewport v;

    if (w <= 0 || y < 0 || y >= c->rows) {
        return 0;
    }
    cut[0] = '\0';
    if (text[0] != '\0' && irodori_truncate(cut, sizeof cut, text, IRODORI_NPOS, w, TOI_ELLIPSIS) < 0) {
        return TOI_ERR_BUFFER;
    }
    if (ishidatami_viewport_init(&v, cut) != ISHIDATAMI_OK) {
        return TOI_ERR_STATE;
    }
    v.text_style = style;
    return sink_viewport(c->sink, &v, x, y, w, 1, c->level);
}

/* A password field's input for drawing: the same state over a buffer of one '*' per character. */
static int paint_password(const Ctx *c, const ToiField *fld, int x, int y, int w)
{
    char mask[TOI_TEXT_MAX_CAP];
    IshidatamiInput in = fld->input;
    size_t total = 0;
    size_t before = 0;
    size_t i;

    for (i = 0; i < fld->input.cap && fld->input.buf[i] != '\0'; i++) {
        if (((unsigned char)fld->input.buf[i] & 0xC0u) != 0x80u) {
            if (i < fld->input.cursor) {
                before++;
            }
            total++;
        }
    }
    memset(mask, TOI_MASK_CHAR, total);
    mask[total] = '\0';
    in.buf = mask;
    in.cap = sizeof mask;
    in.len = total;
    in.cursor = before;
    in.scroll = 0;
    in.max_chars = 0;
    in.placeholder = fld->placeholder[0] != '\0' ? fld->placeholder : NULL;
    return sink_input(c->sink, &in, x, y, w, 1, c->level);
}

static int paint_text_control(const Ctx *c, const ToiField *fld, int y)
{
    int x = c->cx;
    int rc;

    if (y < 0 || y >= c->rows) {
        return 0;
    }
    if (!c->multi && c->cols >= GUTTER_COLS + 1) { /* single field: the "> " prompt */
        rc = paint(c, 0, y, GUTTER_COLS, PROMPT, c->form->prompt_style);
        if (rc != 0) {
            return rc;
        }
        x = GUTTER_COLS;
    }
    if (fld->kind == TOI_FIELD_PASSWORD) {
        return paint_password(c, fld, x, y, c->cols - x);
    }
    {
        IshidatamiInput in = fld->input;

        in.placeholder = fld->placeholder[0] != '\0' ? fld->placeholder : NULL;
        return sink_input(c->sink, &in, x, y, c->cols - x, 1, c->level);
    }
}

static int paint_select_control(const Ctx *c, const ToiField *fld, int y)
{
    IshidatamiList l = fld->list;
    int h = fld->visible_rows;

    if (y < 0 || y >= c->rows) {
        return 0;
    }
    if (h > c->rows - y) {
        h = c->rows - y; /* the terminal is shorter than the list: keep the highlight inside */
    }
    l.height = h;
    if (l.cursor < l.offset) {
        l.offset = l.cursor;
    } else if (l.cursor >= l.offset + h) {
        l.offset = l.cursor - h + 1;
    }
    return sink_list(c->sink, &l, c->cx, y, c->cols - c->cx, h, c->level);
}

static int block_height(const ToiField *fld)
{
    return fld->kind == TOI_FIELD_SELECT ? 2 + fld->visible_rows : 3;
}

/* The error row: always painted, blank when there is no error, so a corrected field leaves nothing behind. */
static int paint_error(const Ctx *c, const ToiField *fld, int row)
{
    char line[TOI_TEXT_MAX_ERROR + 8];

    line[0] = '\0';
    if (fld->error[0] != '\0') {
        (void)snprintf(line, sizeof line, "%s%s", ERROR_PREFIX, fld->error);
    }
    return paint(c, c->cx, row, c->cols - c->cx, line, c->form->error_style);
}

/* One field block: label, error row, then the control LAST, so the caret of a text field ends the frame. */
static int paint_field(const Ctx *c, int idx, int top)
{
    const ToiForm *f = c->form;
    const ToiField *fld = &f->fields[idx];
    const bool focused = f->status == TOI_STATUS_RUNNING && idx == f->focus;
    const int w = c->cols - c->cx;
    int rc;

    if (c->compact) { /* one row: only the control */
        switch (fld->kind) {
        case TOI_FIELD_SELECT:
            return paint_select_control(c, fld, top);
        case TOI_FIELD_CONFIRM: {
            IshidatamiConfirm cf = fld->confirm;

            cf.prompt = fld->label;
            return sink_confirm(c->sink, &cf, 0, top, c->cols, 1, c->level);
        }
        default:
            return paint_text_control(c, fld, top);
        }
    }

    if (c->multi && c->cx > 0) { /* the gutter marks the focused field in a form with several */
        rc = paint(c, 0, top, GUTTER_COLS, focused ? PROMPT : GUTTER, focused ? f->prompt_style : irodori_style_plain());
        if (rc != 0) {
            return rc;
        }
    }
    rc = paint_error(c, fld, top + block_height(fld) - 1);
    if (rc != 0) {
        return rc;
    }
    if (fld->kind == TOI_FIELD_CONFIRM) {
        IshidatamiConfirm cf = fld->confirm;
        int h = c->rows - top < 2 ? c->rows - top : 2;

        cf.prompt = fld->label; /* the question is the label row */
        return h > 0 && w > 0 ? sink_confirm(c->sink, &cf, c->cx, top, w, h, c->level) : 0;
    }
    rc = paint(c, c->cx, top, w, fld->label, f->label_style);
    if (rc != 0) {
        return rc;
    }
    return fld->kind == TOI_FIELD_SELECT ? paint_select_control(c, fld, top + 1)
                                         : paint_text_control(c, fld, top + 1);
}
static void hint_text(const ToiForm *f, char *dst, size_t cap)
{
    const ToiField *fld = &f->fields[f->focus];
    const char *lead = "";
    const bool last = f->focus == f->count - 1;

    if (fld->kind == TOI_FIELD_SELECT) {
        lead = "Up/Down choose  ";
    } else if (fld->kind == TOI_FIELD_CONFIRM) {
        lead = "y/n choose  ";
    }
    (void)snprintf(dst, cap, "%s%s%s", lead, f->count > 1 ? "Tab/Shift+Tab move  " : "",
                   last ? "Enter submit  Esc cancel" : "Enter next  Esc cancel");
}

int toi_form_render(const ToiForm *f, int cols, int rows, irodori_color_level level, char *dst, size_t dst_sz)
{
    Sink s;
    Ctx c;
    char hint[128];
    int tops[TOI_MAX_FIELDS];
    int y = 0;
    int i;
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
    c.sink = &s;
    c.form = f;
    c.cols = cols;
    c.rows = rows;
    c.level = level;
    c.multi = f->count > 1;
    c.compact = f->count == 1 && rows < 2;
    c.cx = c.multi && cols >= GUTTER_COLS + 1 ? GUTTER_COLS : 0;

    for (i = 0; i < f->count; i++) {
        tops[i] = y;
        y += block_height(&f->fields[i]);
    }
    /* y is now the hint row. The focused field is drawn last so a text field's caret ends the frame. */
    for (i = 0; i < f->count; i++) {
        if (i != f->focus) {
            rc = paint_field(&c, i, c.compact ? 0 : tops[i]);
            if (rc != 0) {
                return rc;
            }
        }
    }
    if (!c.compact) {
        hint_text(f, hint, sizeof hint);
        rc = paint(&c, 0, y, cols, hint, f->hint_style);
        if (rc != 0) {
            return rc;
        }
    }
    rc = paint_field(&c, f->focus, c.compact ? 0 : tops[f->focus]);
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
