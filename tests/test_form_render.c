/* toi_form_render for a single text field: layout, escaping, clipping and the buffer rules.
 * (Several fields: test_form_layout.c. Error rows: test_error_layouts.c.) */
#include <toi/toi.h>

#include "toi_test.h"
#include "screen.h"

#include <stdio.h>
#include <stdlib.h>

#define ELLIPSIS "\xE2\x80\xA6" /* U+2026 */

static CfRun g_run;

static void plain_update(void *model, const ChakaiMsg *msg, ChakaiCmd *out)
{
    toi_form_update((ToiForm *)model, msg, out);
}

static void feed(ToiForm *f, const char *script)
{
    ChakaiProgram p = {f, NULL, plain_update, NULL, NULL};

    cf_start(&g_run, &p, 80, 24, IRODORI_COLOR_NONE);
    TT_CHECK(cf_script(&g_run, script) >= 0);
}

static void make(ToiForm *f, char *buf, size_t cap, const char *label, const char *placeholder)
{
    ToiTextSpec spec = {NULL, NULL, NULL, 0, 0, NULL};

    spec.label = label;
    spec.placeholder = placeholder;
    spec.buf = buf;
    spec.cap = cap;
    TT_CHECK_EQ(toi_form_init_text(f, &spec), TOI_OK);
}

TEST(golden_empty_field_with_placeholder)
{
    ToiForm f;
    char buf[32];
    int n;

    make(&f, buf, sizeof buf, "Name", "ab");
    n = scr_draw(&f, 40, 6, IRODORI_COLOR_NONE);
    TT_CHECK(n > 0);
    TT_ROWS(g_scr, "Name", "> ab", "", "Enter submit  Esc cancel");
    TT_CHECK(g_scr.cur_r == 1 && g_scr.cur_c == 2); /* the caret sits on the first placeholder cell */
}

TEST(golden_typed_text_with_the_caret_at_the_end)
{
    ToiForm f;
    char buf[32];

    make(&f, buf, sizeof buf, "Name", "ab");
    feed(&f, "type:abc");
    scr_draw(&f, 40, 6, IRODORI_COLOR_NONE);
    TT_ROWS(g_scr, "Name", "> abc", "", "Enter submit  Esc cancel");
    TT_CHECK(g_scr.cur_r == 1 && g_scr.cur_c == 5);
}

TEST(the_frame_is_absolute_moves_text_and_styles_only)
{
    ToiForm f;
    char buf[32];
    static char out[4096];

    make(&f, buf, sizeof buf, "Name", "ab");
    scr_draw(&f, 40, 6, IRODORI_COLOR_TRUE);
    TT_CHECK_EQ(g_scr.unknown, 0); /* no erase / clear sequence, no control character */
    TT_CHECK_EQ(g_scr.overflow, 0);
    TT_CHECK(g_scr.moves >= 4 && g_scr.styles > 0);
    toi_form_render(&f, 40, 6, IRODORI_COLOR_NONE, out, sizeof out);
    /* the label row is addressed absolutely and padded to the full width (36 blanks after "Name") */
    TT_CHECK(strstr(out, ESC "[1;1HName                                    ") != NULL);
    TT_CHECK(strstr(out, ESC "[K") == NULL && strstr(out, ESC "[J") == NULL);
}

TEST(color_levels_style_label_prompt_and_hint)
{
    ToiForm f;
    char buf[32];
    static char out[4096];

    make(&f, buf, sizeof buf, "Name", NULL);
    toi_form_render(&f, 40, 6, IRODORI_COLOR_16, out, sizeof out);
    TT_CHECK(strstr(out, ESC "[1mName ") != NULL);                                  /* bold label (padded) */
    TT_CHECK(strstr(out, ESC "[2mEnter submit  Esc cancel ") != NULL);                /* dim hint (padded) */
    TT_CHECK(strstr(out, ESC "[36m> " ESC "[0m") != NULL);                      /* cyan prompt */
    toi_form_render(&f, 40, 6, IRODORI_COLOR_NONE, out, sizeof out);
    TT_CHECK(strstr(out, ESC "[1m") == NULL && strstr(out, ESC "[2m") == NULL); /* no SGR at all at NONE */
    TT_CHECK(strstr(out, ESC "[0m") == NULL && strstr(out, ESC "[36m") == NULL);
}

TEST(label_controls_never_reach_the_output)
{
    ToiForm f;
    char buf[32];
    static char out[4096];

    make(&f, buf, sizeof buf, "A\x1b[31mB\x07", NULL);
    toi_form_render(&f, 40, 6, IRODORI_COLOR_NONE, out, sizeof out);
    scr_draw(&f, 40, 6, IRODORI_COLOR_NONE);
    TT_ROWS(g_scr, "A[31mB", ">", "", "Enter submit  Esc cancel"); /* the ESC is gone, the text is inert */
    TT_CHECK(strstr(out, ESC "[31m") == NULL);
    TT_CHECK(strchr(out, '\x07') == NULL);
    TT_CHECK_EQ(g_scr.unknown, 0);
}

TEST(long_label_and_hint_are_cut_with_an_ellipsis)
{
    ToiForm f;
    char buf[32];
    char row[64];

    make(&f, buf, sizeof buf, "0123456789ABC", NULL);
    scr_draw(&f, 10, 6, IRODORI_COLOR_NONE);
    scr_row(&g_scr, 0, row, sizeof row);
    TT_CHECK_STR(row, "012345678" ELLIPSIS); /* exactly 10 columns */
    scr_row(&g_scr, 3, row, sizeof row);
    TT_CHECK_STR(row, "Enter sub" ELLIPSIS);
    TT_CHECK_EQ(g_scr.overflow, 0);
}

TEST(small_terminals_drop_the_hint_then_the_label)
{
    ToiForm f;
    char buf[32];

    make(&f, buf, sizeof buf, "Name", NULL);
    scr_draw(&f, 40, 5, IRODORI_COLOR_NONE);
    TT_ROWS(g_scr, "Name", ">", "", "Enter submit  Esc cancel");
    scr_draw(&f, 40, 4, IRODORI_COLOR_NONE);
    TT_ROWS(g_scr, "Name", ">", "", "Enter submit  Esc cancel");
    scr_draw(&f, 40, 3, IRODORI_COLOR_NONE);
    TT_ROWS(g_scr, "Name", ">"); /* no room for the hint */
    scr_draw(&f, 40, 2, IRODORI_COLOR_NONE);
    TT_ROWS(g_scr, "Name", ">");
    scr_draw(&f, 40, 1, IRODORI_COLOR_NONE);
    TT_ROWS(g_scr, ">"); /* one row: only the field, on the first row */
    TT_CHECK(g_scr.cur_r == 0 && g_scr.cur_c == 2);
}

TEST(a_very_narrow_terminal_has_no_prompt)
{
    ToiForm f;
    char buf[32];
    char row[64];

    make(&f, buf, sizeof buf, "Name", NULL);
    feed(&f, "type:ab");
    scr_draw(&f, 2, 6, IRODORI_COLOR_NONE);
    scr_row(&g_scr, 1, row, sizeof row);
    TT_CHECK_STR(row, "b"); /* the field starts in the first column: the caret cell and one character */
    scr_draw(&f, 3, 6, IRODORI_COLOR_NONE);
    scr_row(&g_scr, 1, row, sizeof row);
    TT_CHECK(row[0] == '>'); /* three columns: prompt plus a one-cell field */
    TT_CHECK_EQ(g_scr.overflow, 0);
}

TEST(zero_sized_terminal_renders_nothing)
{
    ToiForm f;
    char buf[32];
    char out[64] = "junk";

    make(&f, buf, sizeof buf, "Name", NULL);
    TT_CHECK_EQ(toi_form_render(&f, 0, 24, IRODORI_COLOR_NONE, out, sizeof out), 0);
    TT_CHECK_STR(out, "");
    strcpy(out, "junk");
    TT_CHECK_EQ(toi_form_render(&f, 80, 0, IRODORI_COLOR_NONE, out, sizeof out), 0);
    TT_CHECK_STR(out, "");
}

TEST(size_query_and_small_buffers)
{
    ToiForm f;
    char buf[32];
    static char out[4096];
    char tiny[16];
    int need;
    int n;

    make(&f, buf, sizeof buf, "Name", NULL);
    need = toi_form_render(&f, 40, 6, IRODORI_COLOR_16, NULL, 0);
    n = toi_form_render(&f, 40, 6, IRODORI_COLOR_16, out, sizeof out);
    TT_CHECK(need > 0);
    TT_CHECK_EQ(need, n);
    TT_CHECK_EQ(n, (int)strlen(out));
    TT_CHECK_EQ(toi_form_render(&f, 40, 6, IRODORI_COLOR_16, out, (size_t)need + 1), need); /* exact fit */
    memset(out, 'x', sizeof out);
    TT_CHECK_EQ(toi_form_render(&f, 40, 6, IRODORI_COLOR_16, out, (size_t)need), TOI_ERR_BUFFER); /* NUL missing */
    TT_CHECK_EQ(out[0], '\0'); /* all-or-nothing: no partial frame is left behind */
    TT_CHECK_EQ(toi_form_render(&f, 40, 6, IRODORI_COLOR_16, tiny, sizeof tiny), TOI_ERR_BUFFER);
    TT_CHECK_EQ(tiny[0], '\0');
}

TEST(invalid_arguments_are_rejected)
{
    ToiForm f;
    char buf[32];
    char out[256];

    make(&f, buf, sizeof buf, "Name", NULL);
    TT_CHECK_EQ(toi_form_render(NULL, 40, 6, IRODORI_COLOR_NONE, out, sizeof out), TOI_ERR_ARG);
    TT_CHECK_EQ(toi_form_render(&f, -1, 6, IRODORI_COLOR_NONE, out, sizeof out), TOI_ERR_ARG);
    TT_CHECK_EQ(toi_form_render(&f, 40, -1, IRODORI_COLOR_NONE, out, sizeof out), TOI_ERR_ARG);
    TT_CHECK_EQ(toi_form_render(&f, TOI_MAX_VIEW_WIDTH + 1, 6, IRODORI_COLOR_NONE, out, sizeof out), TOI_ERR_ARG);
    TT_CHECK_EQ(toi_form_render(&f, 40, TOI_MAX_VIEW_HEIGHT + 1, IRODORI_COLOR_NONE, out, sizeof out), TOI_ERR_ARG);
    TT_CHECK_EQ(toi_form_render(&f, 40, 6, IRODORI_COLOR_NONE, NULL, 8), TOI_ERR_ARG);
}

TEST(uninitialized_form_is_a_state_error)
{
    ToiForm zero;
    ToiForm empty;
    char out[256];

    memset(&zero, 0, sizeof zero);
    TT_CHECK_EQ(toi_form_render(&zero, 40, 6, IRODORI_COLOR_NONE, out, sizeof out), TOI_ERR_STATE);
    TT_CHECK_EQ(toi_form_render(&zero, 40, 6, IRODORI_COLOR_NONE, NULL, 0), TOI_ERR_STATE);
    TT_CHECK_EQ(toi_form_set_size(&zero, 40, 6), TOI_ERR_STATE);
    TT_CHECK_EQ(toi_form_set_size(NULL, 40, 6), TOI_ERR_ARG);
    TT_CHECK_EQ(toi_form_init(&empty), TOI_OK); /* a form needs a field before it can be drawn */
    TT_CHECK_EQ(toi_form_render(&empty, 40, 6, IRODORI_COLOR_NONE, out, sizeof out), TOI_ERR_STATE);
}

TEST(a_finished_form_shows_no_caret)
{
    ToiForm f;
    char buf[32];
    static char out[4096];
    size_t n;

    make(&f, buf, sizeof buf, "Name", NULL);
    feed(&f, "type:abc");
    toi_form_render(&f, 40, 6, IRODORI_COLOR_NONE, out, sizeof out);
    n = strlen(out);
    TT_CHECK(out[n - 1] == 'H'); /* focused: the frame ends with the cursor move onto the caret */
    feed(&f, "enter");
    toi_form_render(&f, 40, 6, IRODORI_COLOR_NONE, out, sizeof out);
    n = strlen(out);
    TT_CHECK(out[n - 1] == ' '); /* finished: just the padded text, the cursor is not moved */
    TT_CHECK(strstr(out, "abc") != NULL);
}

TEST(a_long_text_keeps_the_caret_in_view_once_the_size_is_known)
{
    ToiForm f;
    char buf[64];
    char row[64];

    make(&f, buf, sizeof buf, "Name", NULL);
    feed(&f, "resize:12x6 type:abcdefghijklmno"); /* 15 characters in a 10 column field */
    scr_draw(&f, 12, 6, IRODORI_COLOR_NONE);
    scr_row(&g_scr, 1, row, sizeof row);
    TT_CHECK_STR(row, "> ghijklmno"); /* the caret cell is the 10th column */
    TT_CHECK(g_scr.cur_r == 1 && g_scr.cur_c == 11);
    feed(&f, "home");
    scr_draw(&f, 12, 6, IRODORI_COLOR_NONE);
    scr_row(&g_scr, 1, row, sizeof row);
    TT_CHECK_STR(row, "> abcdefghij");
    TT_CHECK(g_scr.cur_r == 1 && g_scr.cur_c == 2);
}

TEST(wide_characters_are_clipped_by_columns)
{
    ToiForm f;
    char buf[64];
    char row[64];

    make(&f, buf, sizeof buf, "\xE6\x97\xA5\xE6\x9C\xAC\xE8\xAA\x9E", NULL); /* three wide characters: 6 columns */
    scr_draw(&f, 5, 6, IRODORI_COLOR_NONE);
    scr_row(&g_scr, 0, row, sizeof row);
    TT_CHECK_STR(row, "\xE6\x97\xA5\xE6\x9C\xAC" ELLIPSIS); /* 5 columns: two wide characters and the ellipsis */
    scr_draw(&f, 6, 6, IRODORI_COLOR_NONE);
    scr_row(&g_scr, 0, row, sizeof row);
    TT_CHECK_STR(row, "\xE6\x97\xA5\xE6\x9C\xAC\xE8\xAA\x9E"); /* exactly 6 columns fit */
    TT_CHECK_EQ(g_scr.overflow, 0);
}

TEST(the_biggest_terminal_still_fits_the_view_scratch)
{
    static ToiForm f;
    static char buf[TOI_TEXT_MAX_CAP];
    static char label[TOI_TEXT_MAX_LABEL + 1];
    static char out[16384];
    ToiTextSpec spec = {NULL, NULL, buf, sizeof buf, 0, NULL};
    int i;
    int n;

    for (i = 0; i < 4096 / 3 - 1; i++) {
        memcpy(buf + i * 3, "\xE6\x97\xA5", 3); /* wide characters: 2 columns, 3 bytes each */
    }
    buf[i * 3] = '\0';
    memset(label, 'L', TOI_TEXT_MAX_LABEL);
    label[TOI_TEXT_MAX_LABEL] = '\0';
    spec.label = label;
    spec.placeholder = label;
    spec.initial = buf;
    TT_CHECK_EQ(toi_form_init_text(&f, &spec), TOI_OK);
    n = toi_form_render(&f, TOI_MAX_VIEW_WIDTH, TOI_MAX_VIEW_HEIGHT, IRODORI_COLOR_TRUE, out, sizeof out);
    TT_CHECK(n > 0 && n < (int)sizeof out);
}

int main(int argc, char **argv)
{
    static const tt_case cases[] = {
        TT_CASE(golden_empty_field_with_placeholder),
        TT_CASE(golden_typed_text_with_the_caret_at_the_end),
        TT_CASE(the_frame_is_absolute_moves_text_and_styles_only),
        TT_CASE(color_levels_style_label_prompt_and_hint),
        TT_CASE(label_controls_never_reach_the_output),
        TT_CASE(long_label_and_hint_are_cut_with_an_ellipsis),
        TT_CASE(small_terminals_drop_the_hint_then_the_label),
        TT_CASE(a_very_narrow_terminal_has_no_prompt),
        TT_CASE(zero_sized_terminal_renders_nothing),
        TT_CASE(size_query_and_small_buffers),
        TT_CASE(invalid_arguments_are_rejected),
        TT_CASE(uninitialized_form_is_a_state_error),
        TT_CASE(a_finished_form_shows_no_caret),
        TT_CASE(a_long_text_keeps_the_caret_in_view_once_the_size_is_known),
        TT_CASE(wide_characters_are_clipped_by_columns),
        TT_CASE(the_biggest_terminal_still_fits_the_view_scratch),
    };
    return tt_main("test_form_render", cases, sizeof cases / sizeof cases[0], argc, argv);
}
