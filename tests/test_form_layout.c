/* Multi-field layout: gutter, blocks, hint row, clipping on small terminals and a sweep of sizes. (M1-M3) */
#include <toi/toi.h>

#include "toi_test.h"
#include "form_helpers.h"
#include "screen.h"

static const char *const k_opts[] = {"Red", "Green", "Blue"};

static char g_a[16];
static char g_b[16];
static int g_sel;
static bool g_yes;

static void mixed(ToiForm *f)
{
    new_form(f);
    add_text(f, g_a, sizeof g_a, "Name");
    add_password(f, g_b, sizeof g_b, "Secret");
    add_select(f, "Color", k_opts, 3, 1, 3, &g_sel);
    add_confirm(f, "Sure?", true, &g_yes);
}

TEST(golden_a_mixed_form_with_the_first_field_focused)
{
    ToiForm f;

    mixed(&f);
    keys(&f, "type:ann tab type:xy");
    keys(&f, "shift+tab");
    scr_draw(&f, 60, 20, IRODORI_COLOR_NONE);
    TT_ROWS(g_scr, "> Name", "  ann", "", "  Secret", "  **", "", "  Color", "    Red", "  > Green", "    Blue", "", "  Sure?",
            "  [Yes]   No", "", "Tab/Shift+Tab move  Enter next  Esc cancel");
    TT_CHECK(g_scr.cur_r == 1 && g_scr.cur_c == 5);
}

TEST(the_hint_names_the_keys_of_the_focused_field)
{
    ToiForm f;
    char row[96];

    mixed(&f);
    scr_draw(&f, 80, 20, IRODORI_COLOR_NONE);
    scr_row(&g_scr, 14, row, sizeof row);
    TT_CHECK(strstr(row, "Tab/Shift+Tab move") != NULL && strstr(row, "Enter next") != NULL);
    toi_form_focus(&f, 2);
    scr_draw(&f, 80, 20, IRODORI_COLOR_NONE);
    scr_row(&g_scr, 14, row, sizeof row);
    TT_CHECK(strstr(row, "Up/Down choose") != NULL);
    toi_form_focus(&f, 3);
    scr_draw(&f, 80, 20, IRODORI_COLOR_NONE);
    scr_row(&g_scr, 14, row, sizeof row);
    TT_CHECK(strstr(row, "y/n choose") != NULL && strstr(row, "Enter submit") != NULL);
}

TEST(the_marker_follows_the_focus)
{
    ToiForm f;
    char row[96];
    int i;
    const int label_rows[4] = {0, 3, 6, 11};

    mixed(&f);
    for (i = 0; i < 4; i++) {
        int j;

        toi_form_focus(&f, i);
        scr_draw(&f, 60, 20, IRODORI_COLOR_NONE);
        for (j = 0; j < 4; j++) {
            scr_row(&g_scr, label_rows[j], row, sizeof row);
            TT_CHECK_EQ(row[0] == '>', i == j);
        }
    }
}

TEST(the_caret_sits_in_the_focused_text_field_only)
{
    ToiForm f;

    mixed(&f);
    keys(&f, "type:ab tab type:xyz");
    scr_draw(&f, 60, 20, IRODORI_COLOR_NONE);
    TT_CHECK(g_scr.cur_r == 4 && g_scr.cur_c == 5); /* after the password's three stars */
    toi_form_focus(&f, 0);
    scr_draw(&f, 60, 20, IRODORI_COLOR_NONE);
    TT_CHECK(g_scr.cur_r == 1 && g_scr.cur_c == 4);
}

TEST(a_short_terminal_draws_what_fits_and_nothing_overflows)
{
    ToiForm f;
    int rows;

    mixed(&f);
    for (rows = 1; rows <= 20; rows++) {
        scr_draw(&f, 60, rows, IRODORI_COLOR_NONE);
        TT_CHECK_EQ(g_scr.overflow, 0);
        TT_CHECK_EQ(g_scr.unknown, 0);
    }
}

TEST(a_sweep_of_widths_never_overflows_or_leaves_unknown_sequences)
{
    ToiForm f;
    int cols;
    int level;

    mixed(&f);
    keys(&f, "type:" NICHI HON "abc tab type:abcdef tab down");
    toi_form_set_error(&f, 0, "A message " NICHI HON GO " that can be long enough to be cut");
    for (level = IRODORI_COLOR_NONE; level <= IRODORI_COLOR_TRUE; level++) {
        for (cols = 1; cols <= 80; cols++) {
            TT_CHECK(scr_draw(&f, cols, 20, (irodori_color_level)level) >= 0);
            TT_CHECK_EQ(g_scr.overflow, 0);
            TT_CHECK_EQ(g_scr.unknown, 0);
        }
    }
}

TEST(a_narrow_terminal_still_shows_the_choices_and_the_labels_clipped)
{
    ToiForm f;
    char row[96];

    mixed(&f);
    scr_draw(&f, 6, 20, IRODORI_COLOR_NONE);
    scr_row(&g_scr, 0, row, sizeof row);
    TT_CHECK_STR(row, "> Name");
    scr_row(&g_scr, 8, row, sizeof row);
    TT_CHECK(irodori_width(row, strlen(row)) <= 6);
    TT_CHECK_EQ(g_scr.overflow, 0);
}

TEST(the_biggest_form_fits_in_the_biggest_terminal)
{
    static ToiForm f;
    static char bufs[TOI_MAX_FIELDS][8];
    static char out[262144];
    int i;
    int n;

    new_form(&f);
    for (i = 0; i < TOI_MAX_FIELDS; i++) {
        add_text_rule(&f, bufs[i], sizeof bufs[i], "Field", true, 0);
    }
    toi_form_validate(&f);
    n = toi_form_render(&f, TOI_MAX_VIEW_WIDTH, TOI_MAX_VIEW_HEIGHT, IRODORI_COLOR_TRUE, out, sizeof out);
    TT_CHECK(n > 0);
    TT_CHECK_EQ(toi_form_render(&f, TOI_MAX_VIEW_WIDTH + 1, 10, IRODORI_COLOR_NONE, out, sizeof out), TOI_ERR_ARG);
    TT_CHECK_EQ(toi_form_render(&f, 10, TOI_MAX_VIEW_HEIGHT + 1, IRODORI_COLOR_NONE, out, sizeof out), TOI_ERR_ARG);
}

TEST(the_size_query_matches_the_rendered_length)
{
    ToiForm f;
    static char out[16384];
    int need;
    int n;

    mixed(&f);
    need = toi_form_render(&f, 60, 20, IRODORI_COLOR_16, NULL, 0);
    n = toi_form_render(&f, 60, 20, IRODORI_COLOR_16, out, sizeof out);
    TT_CHECK(need > 0);
    TT_CHECK_EQ(need, n);
    TT_CHECK_EQ(toi_form_render(&f, 60, 20, IRODORI_COLOR_16, out, (size_t)need), TOI_ERR_BUFFER); /* no room for the NUL */
    TT_CHECK_EQ(toi_form_render(&f, 60, 20, IRODORI_COLOR_16, out, (size_t)need + 1), need);
}

TEST(zero_sized_terminals_draw_nothing)
{
    ToiForm f;
    static char out[64];

    mixed(&f);
    TT_CHECK_EQ(toi_form_render(&f, 0, 10, IRODORI_COLOR_NONE, out, sizeof out), 0);
    TT_CHECK_EQ(toi_form_render(&f, 10, 0, IRODORI_COLOR_NONE, out, sizeof out), 0);
    TT_CHECK_EQ(toi_form_render(&f, -1, 10, IRODORI_COLOR_NONE, out, sizeof out), TOI_ERR_ARG);
}

TEST(a_resize_message_changes_the_layout_of_every_text_field)
{
    ToiForm f;

    mixed(&f);
    keys(&f, "type:abcdefghijklmnop resize:12x20");
    scr_draw(&f, 12, 20, IRODORI_COLOR_NONE);
    TT_CHECK(g_scr.cur_r == 1 && g_scr.cur_c <= 11); /* the caret is kept inside the narrow field */
    TT_CHECK_EQ(g_scr.overflow, 0);
    keys(&f, "resize:80x24");
    scr_draw(&f, 80, 24, IRODORI_COLOR_NONE);
    TT_CHECK(g_scr.cur_c > 11);
}

TEST(the_view_never_changes_the_form)
{
    ToiForm f;
    ToiForm copy;
    static char out[16384];

    mixed(&f);
    keys(&f, "type:abc");
    memcpy(&copy, &f, sizeof f); /* a byte copy: assignment may skip padding */
    TT_CHECK(toi_form_render(&f, 60, 20, IRODORI_COLOR_16, out, sizeof out) > 0);
    TT_CHECK(memcmp(&copy, &f, sizeof f) == 0);
}

int main(int argc, char **argv)
{
    static const tt_case cases[] = {
        TT_CASE(golden_a_mixed_form_with_the_first_field_focused),
        TT_CASE(the_hint_names_the_keys_of_the_focused_field),
        TT_CASE(the_marker_follows_the_focus),
        TT_CASE(the_caret_sits_in_the_focused_text_field_only),
        TT_CASE(a_short_terminal_draws_what_fits_and_nothing_overflows),
        TT_CASE(a_sweep_of_widths_never_overflows_or_leaves_unknown_sequences),
        TT_CASE(a_narrow_terminal_still_shows_the_choices_and_the_labels_clipped),
        TT_CASE(the_biggest_form_fits_in_the_biggest_terminal),
        TT_CASE(the_size_query_matches_the_rendered_length),
        TT_CASE(zero_sized_terminals_draw_nothing),
        TT_CASE(a_resize_message_changes_the_layout_of_every_text_field),
        TT_CASE(the_view_never_changes_the_form),
    };
    return tt_main("test_form_layout", cases, sizeof cases / sizeof cases[0], argc, argv);
}
