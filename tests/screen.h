/*
 * A tiny screen model for the snapshot tests.
 *
 * It "plays" a frame (what toi_form_render / the Chakai view produced) onto a grid of cells and
 * lets a test compare the visible rows with plain text: absolute cursor moves place the text, wide
 * characters take two cells, color / style sequences are dropped. A snapshot then reads like the
 * screen does:
 *
 *     TT_ROWS(scr, "> Name", "  alice", "  ! Too short.");
 *
 * Anything the model does not understand (clearing sequences, other controls, text running past the
 * right edge) is counted in `unknown` / `overflow`, so a snapshot test can also assert that the
 * frame is made of absolute moves, text and styles only.
 *
 * Include after toi_test.h. Header-only (static inline), one translation unit per test program.
 */
#ifndef TOI_TEST_SCREEN_H
#define TOI_TEST_SCREEN_H

#include <toi/toi.h>

#include "toi_test.h"

#include <stdio.h>
#include <string.h>

#define SCR_MAX_COLS 1100
#define SCR_MAX_ROWS 128
#define SCR_CELL_BYTES 12 /* a wide character and its combining marks */

typedef struct {
    int  cols;
    int  rows;
    int  cur_r;     /* where the terminal cursor is after the frame (0-based) */
    int  cur_c;
    int  unknown;   /* escape sequences / controls the model does not understand */
    int  overflow;  /* characters that did not fit on their row */
    int  moves;     /* absolute cursor moves seen */
    int  styles;    /* style (SGR) sequences seen */
    char cell[SCR_MAX_ROWS][SCR_MAX_COLS][SCR_CELL_BYTES]; /* "" = the right half of a wide character */
} Screen;

static Screen g_scr;

static inline void scr_reset(Screen *s, int cols, int rows)
{
    int r;
    int c;

    s->cols = cols > SCR_MAX_COLS ? SCR_MAX_COLS : cols;
    s->rows = rows > SCR_MAX_ROWS ? SCR_MAX_ROWS : rows;
    s->cur_r = 0;
    s->cur_c = 0;
    s->unknown = 0;
    s->overflow = 0;
    s->moves = 0;
    s->styles = 0;
    for (r = 0; r < s->rows; r++) {
        for (c = 0; c < s->cols; c++) {
            memcpy(s->cell[r][c], " ", 2);
        }
    }
}

static inline int scr_utf8_len(unsigned char b)
{
    if (b < 0x80) {
        return 1;
    }
    if ((b & 0xE0) == 0xC0) {
        return 2;
    }
    if ((b & 0xF0) == 0xE0) {
        return 3;
    }
    if ((b & 0xF8) == 0xF0) {
        return 4;
    }
    return 1;
}

/* Play `frame` onto the screen. */
static inline void scr_feed(Screen *s, const char *frame)
{
    const char *p = frame;

    while (*p != '\0') {
        unsigned char b = (unsigned char)*p;

        if (b == 0x1b) {
            int params[4] = {0, 0, 0, 0};
            int np = 0;
            int have = 0;

            if (p[1] != '[') {
                s->unknown++;
                p++;
                continue;
            }
            p += 2;
            while ((*p >= '0' && *p <= '9') || *p == ';' || *p == '?') {
                if (*p == ';') {
                    if (np < 3) {
                        np++;
                    }
                } else if (*p >= '0' && *p <= '9') {
                    params[np] = params[np] * 10 + (*p - '0');
                    have = 1;
                }
                p++;
            }
            (void)have;
            if (*p == 'H') {
                int r = params[0] > 0 ? params[0] : 1;
                int c = params[1] > 0 ? params[1] : 1;

                s->cur_r = r - 1;
                s->cur_c = c - 1;
                s->moves++;
            } else if (*p == 'm') {
                s->styles++;
            } else {
                s->unknown++;
            }
            if (*p != '\0') {
                p++;
            }
            continue;
        }
        if (b < 0x20 || b == 0x7f) {
            s->unknown++;
            p++;
            continue;
        }
        {
            int len = scr_utf8_len(b);
            int w = irodori_width(p, (size_t)len);

            if (w <= 0) { /* a combining mark: part of the cell before it */
                if (s->cur_c > 0 && s->cur_r < s->rows && s->cur_c - 1 < s->cols) {
                    size_t used = strlen(s->cell[s->cur_r][s->cur_c - 1]);

                    if (used + (size_t)len < SCR_CELL_BYTES) {
                        memcpy(s->cell[s->cur_r][s->cur_c - 1] + used, p, (size_t)len);
                        s->cell[s->cur_r][s->cur_c - 1][used + (size_t)len] = '\0';
                    }
                }
            } else if (s->cur_r < 0 || s->cur_r >= s->rows || s->cur_c < 0 || s->cur_c + w > s->cols) {
                s->overflow++;
                s->cur_c += w;
            } else {
                memcpy(s->cell[s->cur_r][s->cur_c], p, (size_t)len);
                s->cell[s->cur_r][s->cur_c][len] = '\0';
                if (w == 2) {
                    s->cell[s->cur_r][s->cur_c + 1][0] = '\0';
                }
                s->cur_c += w;
            }
            p += len;
        }
    }
}

/* Row `r` as text, trailing blanks removed. */
static inline void scr_row(const Screen *s, int r, char *out, size_t cap)
{
    size_t n = 0;
    size_t keep = 0;
    int c;

    out[0] = '\0';
    if (r < 0 || r >= s->rows) {
        return;
    }
    for (c = 0; c < s->cols; c++) {
        size_t k = strlen(s->cell[r][c]);

        if (n + k + 1 > cap) {
            break;
        }
        memcpy(out + n, s->cell[r][c], k);
        n += k;
        if (k > 0 && s->cell[r][c][0] != ' ') {
            keep = n;
        }
    }
    out[keep] = '\0';
}

/* Compare the first `n` rows with `expected` (rows below must be blank); print a readable diff on mismatch. */
static inline void scr_expect(const Screen *s, const char *const *expected, int n, const char *file, int line)
{
    int bad = 0;
    int r;
    char got[SCR_MAX_COLS * 4];

    for (r = 0; r < s->rows; r++) {
        const char *want = r < n ? expected[r] : "";

        scr_row(s, r, got, sizeof got);
        if (strcmp(got, want) != 0) {
            bad = 1;
        }
    }
    if (!bad) {
        return;
    }
    tt_failures++;
    fprintf(stderr, "%s:%d: SNAPSHOT MISMATCH (%d x %d)\n", file, line, s->cols, s->rows);
    for (r = 0; r < s->rows && (r < n || r < 12); r++) {
        const char *want = r < n ? expected[r] : "";

        scr_row(s, r, got, sizeof got);
        fprintf(stderr, "  %2d %s |%s|\n      want |%s|\n", r, strcmp(got, want) == 0 ? "  " : "!!", got, want);
    }
}

#define TT_ROWS(scr, ...) \
    do { \
        static const char *const tt_expected[] = { __VA_ARGS__ }; \
        scr_expect(&(scr), tt_expected, (int)(sizeof tt_expected / sizeof tt_expected[0]), __FILE__, __LINE__); \
    } while (0)

/* Render `f` for cols x rows at `level` onto g_scr and check the frame itself is well formed. */
static inline int scr_draw(const ToiForm *f, int cols, int rows, irodori_color_level level)
{
    static char frame[262144];
    int n = toi_form_render(f, cols, rows, level, frame, sizeof frame);

    scr_reset(&g_scr, cols, rows);
    if (n < 0) {
        return n;
    }
    scr_feed(&g_scr, frame);
    return n;
}

#endif /* TOI_TEST_SCREEN_H */
