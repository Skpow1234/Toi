/* The select field: a choice from a list of options (Ishidatami list). (M1) */
#include <toi/toi.h>

#include "toi_test.h"
#include "form_helpers.h"
#include "screen.h"

static const char *const k_colors[] = {"Red", "Green", "Blue"};

/* A form with just a select. */
static void only_select(ToiForm *f, const char *const *opts, int count, int initial, int visible, int *out)
{
    new_form(f);
    add_select(f, "Color", opts, count, initial, visible, out);
}

TEST(initial_choice_is_bound_at_once)
{
    ToiForm f;
    int sel = 99;

    only_select(&f, k_colors, 3, 1, 0, &sel);
    TT_CHECK_EQ(sel, 1);
    TT_CHECK_EQ(f.fields[0].list.cursor, 1);
    only_select(&f, k_colors, 3, -1, 0, &sel);
    TT_CHECK_EQ(sel, -1); /* nothing chosen yet */
    TT_CHECK_EQ(f.fields[0].list.cursor, 0);
    only_select(&f, k_colors, 3, 2, 0, &sel);
    TT_CHECK_EQ(sel, 2);
}

TEST(up_and_down_move_the_highlight_and_the_value_follows)
{
    ToiForm f;
    int sel = 0;

    only_select(&f, k_colors, 3, 0, 0, &sel);
    keys(&f, "down");
    TT_CHECK_EQ(sel, 1);
    keys(&f, "down");
    TT_CHECK_EQ(sel, 2);
    keys(&f, "up");
    TT_CHECK_EQ(sel, 1);
    TT_CHECK_EQ(f.status, TOI_STATUS_RUNNING); /* moving does not submit */
}

TEST(vi_keys_and_jumps_work_like_the_list)
{
    ToiForm f;
    int sel = 0;

    only_select(&f, k_colors, 3, 0, 0, &sel);
    keys(&f, "j");
    TT_CHECK_EQ(sel, 1);
    keys(&f, "G");
    TT_CHECK_EQ(sel, 2);
    keys(&f, "k");
    TT_CHECK_EQ(sel, 1);
    keys(&f, "g");
    TT_CHECK_EQ(sel, 0);
    keys(&f, "end");
    TT_CHECK_EQ(sel, 2);
    keys(&f, "home");
    TT_CHECK_EQ(sel, 0);
}

TEST(the_highlight_stops_at_both_ends)
{
    ToiForm f;
    int sel = 0;

    only_select(&f, k_colors, 3, 0, 0, &sel);
    keys(&f, "up up");
    TT_CHECK_EQ(sel, 0);
    keys(&f, "down down down down");
    TT_CHECK_EQ(sel, 2);
}

TEST(enter_chooses_the_highlighted_option_and_submits_a_single_select)
{
    ToiForm f;
    int sel = 77;
    ToiResult r;

    only_select(&f, k_colors, 3, -1, 0, &sel);
    keys(&f, "enter"); /* Enter alone picks the highlighted first option */
    TT_CHECK_EQ(sel, 0);
    TT_CHECK_EQ(f.status, TOI_STATUS_SUBMITTED);
    TT_CHECK(toi_form_finished(&f, &r) && r.ok);
    TT_CHECK(r.value == NULL); /* not a text form: the value is the bound index */
}

TEST(enter_on_a_middle_select_moves_to_the_next_field)
{
    ToiForm f;
    char buf[8];
    int sel = -1;

    new_form(&f);
    add_select(&f, "Color", k_colors, 3, -1, 0, &sel);
    add_text(&f, buf, sizeof buf, "Note");
    keys(&f, "down enter");
    TT_CHECK_EQ(sel, 1);
    TT_CHECK_EQ(toi_form_focused(&f), 1);
    TT_CHECK_EQ(f.status, TOI_STATUS_RUNNING);
}

TEST(leaving_an_untouched_select_keeps_nothing_chosen)
{
    ToiForm f;
    char buf[8];
    int sel = 5;

    new_form(&f);
    add_select(&f, "Color", k_colors, 3, -1, 0, &sel);
    add_text(&f, buf, sizeof buf, "Note");
    keys(&f, "tab");
    TT_CHECK_EQ(sel, -1); /* Tab is not a choice */
    keys(&f, "shift+tab up");
    TT_CHECK_EQ(sel, -1); /* Up on the first option moves nowhere */
    keys(&f, "down");
    TT_CHECK_EQ(sel, 1);
}

TEST(many_options_scroll_inside_the_visible_rows)
{
    static const char *const many[] = {"o0", "o1", "o2", "o3", "o4", "o5", "o6", "o7", "o8", "o9", "o10", "o11"};
    ToiForm f;
    int sel = 0;

    only_select(&f, many, 12, 0, 3, &sel);
    keys(&f, "down down down down down down down down down down");
    TT_CHECK_EQ(sel, 10);
    scr_draw(&f, 40, 12, IRODORI_COLOR_NONE);
    TT_ROWS(g_scr, "Color", "  o8", "  o9", "> o10", "", "Up/Down choose  Enter submit  Esc cancel");
}

TEST(an_initial_choice_beyond_the_window_is_visible)
{
    static const char *const many[] = {"o0", "o1", "o2", "o3", "o4", "o5", "o6", "o7", "o8", "o9"};
    ToiForm f;
    int sel = 0;

    only_select(&f, many, 10, 8, 3, &sel);
    TT_CHECK_EQ(sel, 8);
    scr_draw(&f, 40, 12, IRODORI_COLOR_NONE);
    TT_ROWS(g_scr, "Color", "  o6", "  o7", "> o8", "", "Up/Down choose  Enter submit  Esc cancel");
}

TEST(cancel_resets_the_bound_choice)
{
    ToiForm f;
    int sel = 0;

    only_select(&f, k_colors, 3, 1, 0, &sel);
    keys(&f, "down");
    TT_CHECK_EQ(sel, 2);
    keys(&f, "esc");
    TT_CHECK_EQ(f.status, TOI_STATUS_CANCELLED);
    TT_CHECK_EQ(sel, -1); /* a caller that ignores the status cannot pick up an answer */
    TT_CHECK_EQ(f.fields[0].list.selected, -1);
}

TEST(golden_single_select)
{
    ToiForm f;
    int sel = 0;

    only_select(&f, k_colors, 3, 1, 0, &sel);
    scr_draw(&f, 40, 10, IRODORI_COLOR_NONE);
    TT_ROWS(g_scr, "Color", "  Red", "> Green", "  Blue", "", "Up/Down choose  Enter submit  Esc cancel");
    TT_CHECK_EQ(g_scr.unknown, 0);
}

TEST(visible_rows_default_to_five_and_never_exceed_the_option_count)
{
    static const char *const seven[] = {"a", "b", "c", "d", "e", "f", "g"};
    ToiForm f;
    int sel = 0;

    only_select(&f, seven, 7, 0, 0, &sel);
    TT_CHECK_EQ(f.fields[0].visible_rows, TOI_SELECT_DEFAULT_VISIBLE);
    only_select(&f, k_colors, 3, 0, 0, &sel);
    TT_CHECK_EQ(f.fields[0].visible_rows, 3);
    only_select(&f, k_colors, 3, 0, TOI_SELECT_MAX_VISIBLE, &sel);
    TT_CHECK_EQ(f.fields[0].visible_rows, 3); /* asking for more rows than options shows only the options */
    only_select(&f, seven, 7, 0, 1, &sel);
    TT_CHECK_EQ(f.fields[0].visible_rows, 1);
}

TEST(a_single_option_select_works)
{
    static const char *const one[] = {"Only"};
    ToiForm f;
    int sel = -1;

    only_select(&f, one, 1, -1, 0, &sel);
    keys(&f, "down up j k");
    TT_CHECK_EQ(sel, -1); /* no movement is possible, so nothing is chosen by moving */
    keys(&f, "enter");
    TT_CHECK_EQ(sel, 0);
    TT_CHECK_EQ(f.status, TOI_STATUS_SUBMITTED);
}

TEST(options_with_controls_and_wide_characters_are_drawn_safely)
{
    static const char *const odd[] = {"a\x1b[31mb", "" NICHI HON, "x\ty"};
    ToiForm f;
    int sel = 0;

    only_select(&f, odd, 3, 0, 0, &sel);
    scr_draw(&f, 20, 10, IRODORI_COLOR_NONE);
    TT_CHECK_EQ(g_scr.unknown, 0); /* the ESC never reaches the screen */
    TT_CHECK_EQ(g_scr.overflow, 0);
    {
        char row[64];

        scr_row(&g_scr, 2, row, sizeof row);
        TT_CHECK_STR(row, "  " NICHI HON);
    }
}

TEST(an_unfocused_select_still_shows_its_choice)
{
    ToiForm f;
    char buf[8];
    int sel = 0;

    new_form(&f);
    add_select(&f, "Color", k_colors, 3, 2, 0, &sel);
    add_text(&f, buf, sizeof buf, "Note");
    keys(&f, "tab");
    scr_draw(&f, 60, 14, IRODORI_COLOR_NONE);
    TT_ROWS(g_scr, "  Color", "    Red", "    Green", "  > Blue", "", "> Note", "", "", "Tab/Shift+Tab move  Enter submit  Esc cancel");
}

TEST(a_short_terminal_keeps_the_highlight_in_view)
{
    static const char *const many[] = {"o0", "o1", "o2", "o3", "o4", "o5", "o6", "o7"};
    ToiForm f;
    int sel = 0;

    only_select(&f, many, 8, 7, 8, &sel); /* the highlight is on the last of eight rows */
    scr_draw(&f, 30, 4, IRODORI_COLOR_NONE); /* only 4 rows: label + 3 list rows */
    TT_ROWS(g_scr, "Color", "  o5", "  o6", "> o7");
    scr_draw(&f, 30, 2, IRODORI_COLOR_NONE); /* label + 1 list row */
    TT_ROWS(g_scr, "Color", "> o7");
}

TEST(a_new_choice_clears_the_selects_error)
{
    ToiForm f;
    int sel = -1;

    only_select(&f, k_colors, 3, -1, 0, &sel);
    require(&f, 0, true, 0);
    TT_CHECK_EQ(toi_form_validate(&f), 1);
    TT_CHECK(toi_form_error(&f, 0) != NULL);
    keys(&f, "down");
    TT_CHECK(toi_form_error(&f, 0) == NULL);
    TT_CHECK_EQ(sel, 1);
}

TEST(select_list_state_is_never_hand_edited_inconsistently)
{
    ToiForm f;
    int sel = 0;
    char out[4096];

    only_select(&f, k_colors, 3, 2, 2, &sel); /* 2 rows for 3 options, highlight on the last */
    TT_CHECK(f.fields[0].list.offset == 1 && f.fields[0].list.cursor == 2);
    TT_CHECK(toi_form_render(&f, 40, 10, IRODORI_COLOR_NONE, out, sizeof out) > 0);
    keys(&f, "up up");
    TT_CHECK(f.fields[0].list.offset == 0 && f.fields[0].list.cursor == 0);
    TT_CHECK(toi_form_render(&f, 40, 10, IRODORI_COLOR_NONE, out, sizeof out) > 0);
}

int main(int argc, char **argv)
{
    static const tt_case cases[] = {
        TT_CASE(initial_choice_is_bound_at_once),
        TT_CASE(up_and_down_move_the_highlight_and_the_value_follows),
        TT_CASE(vi_keys_and_jumps_work_like_the_list),
        TT_CASE(the_highlight_stops_at_both_ends),
        TT_CASE(enter_chooses_the_highlighted_option_and_submits_a_single_select),
        TT_CASE(enter_on_a_middle_select_moves_to_the_next_field),
        TT_CASE(leaving_an_untouched_select_keeps_nothing_chosen),
        TT_CASE(many_options_scroll_inside_the_visible_rows),
        TT_CASE(an_initial_choice_beyond_the_window_is_visible),
        TT_CASE(cancel_resets_the_bound_choice),
        TT_CASE(golden_single_select),
        TT_CASE(visible_rows_default_to_five_and_never_exceed_the_option_count),
        TT_CASE(a_single_option_select_works),
        TT_CASE(options_with_controls_and_wide_characters_are_drawn_safely),
        TT_CASE(an_unfocused_select_still_shows_its_choice),
        TT_CASE(a_short_terminal_keeps_the_highlight_in_view),
        TT_CASE(a_new_choice_clears_the_selects_error),
        TT_CASE(select_list_state_is_never_hand_edited_inconsistently),
    };
    return tt_main("test_field_select", cases, sizeof cases / sizeof cases[0], argc, argv);
}
