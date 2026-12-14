/* toi_form_render: golden frames, layout at small sizes, escaping, buffer rules. */
#include <toi/toi.h>

#include "toi_test.h"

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

/* n spaces, as a string (a field row is padded to its width). */
static const char *spaces(int n)
{
    static char s[8][1100];
    static int next;
    char *p = s[next++ % 8];

    memset(p, ' ', (size_t)n);
    p[n] = '\0';
    return p;
}

TEST(golden_empty_field_with_placeholder)
{
    ToiForm f;
    char buf[32];
    char out[2048];
    char want[2048];
    int n;

    make(&f, buf, sizeof buf, "Name", "ab");
    n = toi_form_render(&f, 40, 6, IRODORI_COLOR_NONE, out, sizeof out);
    snprintf(want, sizeof want,
             ESC "[1;1HName" ESC "[K"
             ESC "[3;1H" ESC "[K"
             ESC "[4;1HEnter submit  Esc cancel" ESC "[K"
             ESC "[5;1H" ESC "[J"
             ESC "[2;1H> "
             ESC "[2;3Hab%s" ESC "[2;3H",
             spaces(36)); /* the field is 38 wide; the caret sits on the first placeholder cell */
    TT_CHECK_STR(out, want);
    TT_CHECK_EQ(n, (int)strlen(out));
}

TEST(golden_typed_text_with_the_caret_at_the_end)
{
    ToiForm f;
    char buf[32];
    char out[2048];
    char want[2048];

    make(&f, buf, sizeof buf, "Name", "ab");
    feed(&f, "type:abc");
    toi_form_render(&f, 40, 6, IRODORI_COLOR_NONE, out, sizeof out);
    snprintf(want, sizeof want,
             ESC "[1;1HName" ESC "[K"
             ESC "[3;1H" ESC "[K"
             ESC "[4;1HEnter submit  Esc cancel" ESC "[K"
             ESC "[5;1H" ESC "[J"
             ESC "[2;1H> "
             ESC "[2;3Habc%s" ESC "[2;6H",
             spaces(35));
    TT_CHECK_STR(out, want);
}

TEST(color_levels_style_label_prompt_and_hint)
{
    ToiForm f;
    char buf[32];
    char out[2048];

    make(&f, buf, sizeof buf, "Name", NULL);
    toi_form_render(&f, 40, 6, IRODORI_COLOR_16, out, sizeof out);
    TT_CHECK(strstr(out, ESC "[1;1H" ESC "[1mName" ESC "[0m" ESC "[K") != NULL);          /* bold label */
    TT_CHECK(strstr(out, ESC "[4;1H" ESC "[2mEnter submit  Esc cancel" ESC "[0m") != NULL); /* dim hint */
    TT_CHECK(strstr(out, ESC "[2;1H" ESC "[36m> " ESC "[0m") != NULL);                    /* cyan prompt */
    toi_form_render(&f, 40, 6, IRODORI_COLOR_NONE, out, sizeof out);
    TT_CHECK(strstr(out, ESC "[1m") == NULL && strstr(out, ESC "[2m") == NULL); /* no SGR at all at NONE */
    TT_CHECK(strstr(out, ESC "[0m") == NULL && strstr(out, ESC "[36m") == NULL);
}

TEST(label_controls_never_reach_the_output)
{
    ToiForm f;
    char buf[32];
    char out[2048];

    make(&f, buf, sizeof buf, "A\x1b[31mB\x07", NULL);
    toi_form_render(&f, 40, 6, IRODORI_COLOR_NONE, out, sizeof out);
    TT_CHECK(strstr(out, ESC "[1;1HA[31mB" ESC "[K") != NULL); /* the ESC is gone, the text is inert */
    TT_CHECK(strstr(out, ESC "[31m") == NULL);
    TT_CHECK(strchr(out, '\x07') == NULL);
}

TEST(long_label_and_hint_are_cut_with_an_ellipsis)
{
    ToiForm f;
    char buf[32];
    char out[2048];

    make(&f, buf, sizeof buf, "0123456789ABC", NULL);
    toi_form_render(&f, 10, 6, IRODORI_COLOR_NONE, out, sizeof out);
    TT_CHECK(strstr(out, ESC "[1;1H012345678" ELLIPSIS ESC "[K") != NULL); /* exactly 10 columns */
    TT_CHECK(strstr(out, ESC "[4;1HEnter sub" ELLIPSIS ESC "[K") != NULL); /* 9 characters + ellipsis */
}

TEST(small_terminals_drop_the_hint_then_the_label)
{
    ToiForm f;
    char buf[32];
    char out[2048];

    make(&f, buf, sizeof buf, "Name", NULL);
    toi_form_render(&f, 40, 5, IRODORI_COLOR_NONE, out, sizeof out);
    TT_CHECK(strstr(out, "Enter submit") != NULL && strstr(out, ESC "[5;1H" ESC "[J") != NULL);
    toi_form_render(&f, 40, 4, IRODORI_COLOR_NONE, out, sizeof out);
    TT_CHECK(strstr(out, "Enter submit") != NULL && strstr(out, ESC "[J") == NULL); /* nothing below */
    toi_form_render(&f, 40, 3, IRODORI_COLOR_NONE, out, sizeof out);
    TT_CHECK(strstr(out, "Enter submit") == NULL && strstr(out, "Name") != NULL);
    TT_CHECK(strstr(out, ESC "[3;1H" ESC "[K") != NULL);
    toi_form_render(&f, 40, 2, IRODORI_COLOR_NONE, out, sizeof out);
    TT_CHECK(strstr(out, ESC "[3;") == NULL && strstr(out, ESC "[2;1H> ") != NULL);
    toi_form_render(&f, 40, 1, IRODORI_COLOR_NONE, out, sizeof out);
    TT_CHECK(strstr(out, "Name") == NULL); /* one row: only the field, on the first row */
    TT_CHECK(strstr(out, ESC "[1;1H> ") != NULL && strstr(out, ESC "[2;") == NULL);
}

TEST(a_very_narrow_terminal_has_no_prompt)
{
    ToiForm f;
    char buf[32];
    char out[2048];

    make(&f, buf, sizeof buf, "Name", NULL);
    feed(&f, "type:ab");
    toi_form_render(&f, 2, 6, IRODORI_COLOR_NONE, out, sizeof out);
    TT_CHECK(strstr(out, "> ") == NULL);
    TT_CHECK(strstr(out, ESC "[2;1H") != NULL); /* the field starts in the first column */
    toi_form_render(&f, 3, 6, IRODORI_COLOR_NONE, out, sizeof out);
    TT_CHECK(strstr(out, ESC "[2;1H> ") != NULL); /* three columns: prompt plus a one-cell field */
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
    char out[2048];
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
    char out[256];

    memset(&zero, 0, sizeof zero);
    TT_CHECK_EQ(toi_form_render(&zero, 40, 6, IRODORI_COLOR_NONE, out, sizeof out), TOI_ERR_STATE);
    TT_CHECK_EQ(toi_form_render(&zero, 40, 6, IRODORI_COLOR_NONE, NULL, 0), TOI_ERR_STATE);
    TT_CHECK_EQ(toi_form_set_size(&zero, 40, 6), TOI_ERR_STATE);
    TT_CHECK_EQ(toi_form_set_size(NULL, 40, 6), TOI_ERR_ARG);
}

TEST(a_finished_form_shows_no_caret)
{
    ToiForm f;
    char buf[32];
    char out[2048];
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
    char out[2048];

    make(&f, buf, sizeof buf, "Name", NULL);
    feed(&f, "resize:12x6 type:abcdefghijklmno"); /* 15 characters in a 10 column field */
    toi_form_render(&f, 12, 6, IRODORI_COLOR_NONE, out, sizeof out);
    TT_CHECK(strstr(out, ESC "[2;3Hghijklmno " ESC "[2;12H") != NULL); /* caret cell is the 10th column */
    feed(&f, "home");
    toi_form_render(&f, 12, 6, IRODORI_COLOR_NONE, out, sizeof out);
    TT_CHECK(strstr(out, ESC "[2;3Habcdefghij" ESC "[2;3H") != NULL);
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
        TT_CASE(the_biggest_terminal_still_fits_the_view_scratch),
    };
    return tt_main("test_form_render", cases, sizeof cases / sizeof cases[0], argc, argv);
}
