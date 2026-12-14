/* Next / previous navigation between the fields of a form. (M1) */
#include <toi/toi.h>

#include "toi_test.h"
#include "form_helpers.h"

static const char *const k_opts[] = {"Red", "Green", "Blue"};

/* Three plain text fields A, B, C. */
static char g_a[16];
static char g_b[16];
static char g_c[16];

static void three(ToiForm *f)
{
    new_form(f);
    add_text(f, g_a, sizeof g_a, "A");
    add_text(f, g_b, sizeof g_b, "B");
    add_text(f, g_c, sizeof g_c, "C");
}

TEST(tab_moves_to_the_next_field_and_wraps_around)
{
    ToiForm f;

    three(&f);
    keys(&f, "tab");
    TT_CHECK_EQ(toi_form_focused(&f), 1);
    keys(&f, "tab");
    TT_CHECK_EQ(toi_form_focused(&f), 2);
    keys(&f, "tab");
    TT_CHECK_EQ(toi_form_focused(&f), 0); /* the last field wraps to the first */
    TT_CHECK_EQ(f.status, TOI_STATUS_RUNNING);
}

TEST(shift_tab_moves_back_and_wraps_around)
{
    ToiForm f;

    three(&f);
    keys(&f, "shift+tab");
    TT_CHECK_EQ(toi_form_focused(&f), 2); /* the first field wraps to the last */
    keys(&f, "shift+tab");
    TT_CHECK_EQ(toi_form_focused(&f), 1);
    keys(&f, "shift+tab shift+tab");
    TT_CHECK_EQ(toi_form_focused(&f), 2);
}

TEST(down_and_up_move_between_fields_without_wrapping)
{
    ToiForm f;

    three(&f);
    keys(&f, "up");
    TT_CHECK_EQ(toi_form_focused(&f), 0); /* already first */
    keys(&f, "down down");
    TT_CHECK_EQ(toi_form_focused(&f), 2);
    keys(&f, "down");
    TT_CHECK_EQ(toi_form_focused(&f), 2); /* already last: no wrap, and no submit */
    TT_CHECK_EQ(f.status, TOI_STATUS_RUNNING);
    keys(&f, "up");
    TT_CHECK_EQ(toi_form_focused(&f), 1);
}

TEST(enter_moves_on_and_the_last_field_submits)
{
    ToiForm f;

    three(&f);
    keys(&f, "enter");
    TT_CHECK_EQ(toi_form_focused(&f), 1);
    TT_CHECK_EQ(f.status, TOI_STATUS_RUNNING);
    keys(&f, "enter");
    TT_CHECK_EQ(toi_form_focused(&f), 2);
    TT_CHECK_EQ(f.status, TOI_STATUS_RUNNING);
    keys(&f, "enter");
    TT_CHECK_EQ(f.status, TOI_STATUS_SUBMITTED);
}

TEST(only_the_focused_field_takes_the_typing)
{
    ToiForm f;

    three(&f);
    keys(&f, "type:one tab type:two tab type:three");
    TT_CHECK_STR(g_a, "one");
    TT_CHECK_STR(g_b, "two");
    TT_CHECK_STR(g_c, "three");
    TT_CHECK(!f.fields[0].input.focused && !f.fields[1].input.focused && f.fields[2].input.focused);
}

TEST(each_field_keeps_its_text_and_caret_while_the_focus_is_elsewhere)
{
    ToiForm f;

    three(&f);
    keys(&f, "type:abc left tab type:x shift+tab");
    TT_CHECK_STR(g_a, "abc");
    TT_CHECK_EQ(f.fields[0].input.cursor, 2); /* the caret is where it was left */
    keys(&f, "type:Z");
    TT_CHECK_STR(g_a, "abZc");
    TT_CHECK_STR(g_b, "x");
}

TEST(a_select_keeps_up_and_down_for_its_options)
{
    ToiForm f;
    int sel = -1;

    new_form(&f);
    add_text(&f, g_a, sizeof g_a, "A");
    add_select(&f, "Color", k_opts, 3, 0, 0, &sel);
    add_text(&f, g_b, sizeof g_b, "B");
    keys(&f, "tab");
    TT_CHECK_EQ(toi_form_focused(&f), 1);
    keys(&f, "down down");
    TT_CHECK_EQ(toi_form_focused(&f), 1); /* Down chose options, it did not leave the select */
    TT_CHECK_EQ(sel, 2);
    keys(&f, "up");
    TT_CHECK_EQ(toi_form_focused(&f), 1);
    TT_CHECK_EQ(sel, 1);
    keys(&f, "tab");
    TT_CHECK_EQ(toi_form_focused(&f), 2); /* Tab always leaves */
    keys(&f, "shift+tab");
    TT_CHECK_EQ(toi_form_focused(&f), 1);
}

TEST(a_single_field_form_does_not_navigate)
{
    ToiForm f;
    ToiTextSpec spec = {"A", NULL, g_a, sizeof g_a, 0, NULL};

    TT_CHECK_EQ(toi_form_init_text(&f, &spec), TOI_OK);
    keys(&f, "type:ab tab shift+tab up down");
    TT_CHECK_EQ(toi_form_focused(&f), 0);
    TT_CHECK_STR(g_a, "ab");
    TT_CHECK_EQ(f.status, TOI_STATUS_RUNNING);
}

TEST(modified_tab_and_arrows_are_not_navigation)
{
    ToiForm f;

    three(&f);
    keys(&f, "ctrl+tab alt+tab ctrl+shift+tab shift+down alt+down ctrl+up");
    TT_CHECK_EQ(toi_form_focused(&f), 0);
    TT_CHECK_EQ(f.status, TOI_STATUS_RUNNING);
}

TEST(toi_form_focus_moves_the_focus_without_validating)
{
    ToiForm f;

    three(&f);
    require(&f, 0, true, 0);
    TT_CHECK_EQ(toi_form_focus(&f, 2), TOI_OK);
    TT_CHECK_EQ(toi_form_focused(&f), 2);
    TT_CHECK(toi_form_error(&f, 0) == NULL); /* leaving A by API does not run its rules */
    TT_CHECK(f.fields[2].input.focused && !f.fields[0].input.focused);
    TT_CHECK_EQ(toi_form_focus(&f, 3), TOI_ERR_ARG);
    TT_CHECK_EQ(toi_form_focus(&f, -1), TOI_ERR_ARG);
    TT_CHECK_EQ(toi_form_focused(&f), 2);
}

TEST(focus_cannot_move_in_a_finished_or_empty_form)
{
    ToiForm f;
    ToiForm empty;

    three(&f);
    keys(&f, "esc");
    TT_CHECK_EQ(toi_form_focus(&f, 1), TOI_ERR_STATE);
    TT_CHECK(!f.fields[0].input.focused && !f.fields[1].input.focused && !f.fields[2].input.focused);
    new_form(&empty);
    TT_CHECK_EQ(toi_form_focus(&empty, 0), TOI_ERR_STATE);
}

TEST(a_resize_keeps_the_focus_and_sizes_every_text_field)
{
    ToiForm f;

    three(&f);
    keys(&f, "tab resize:50x10");
    TT_CHECK_EQ(toi_form_focused(&f), 1);
    TT_CHECK(f.cols == 50 && f.rows == 10);
    TT_CHECK_EQ(f.fields[0].input.width, 48);
    TT_CHECK_EQ(f.fields[1].input.width, 48);
    TT_CHECK_EQ(f.fields[2].input.width, 48);
    keys(&f, "resize:2x2");
    TT_CHECK_EQ(f.fields[2].input.width, 2);
}

TEST(enter_on_a_middle_confirm_moves_on)
{
    ToiForm f;
    bool yes = false;

    new_form(&f);
    add_confirm(&f, "Sure?", false, &yes);
    add_text(&f, g_a, sizeof g_a, "A");
    keys(&f, "left enter");
    TT_CHECK(yes);
    TT_CHECK_EQ(toi_form_focused(&f), 1);
    TT_CHECK_EQ(f.status, TOI_STATUS_RUNNING);
}

int main(int argc, char **argv)
{
    static const tt_case cases[] = {
        TT_CASE(tab_moves_to_the_next_field_and_wraps_around),
        TT_CASE(shift_tab_moves_back_and_wraps_around),
        TT_CASE(down_and_up_move_between_fields_without_wrapping),
        TT_CASE(enter_moves_on_and_the_last_field_submits),
        TT_CASE(only_the_focused_field_takes_the_typing),
        TT_CASE(each_field_keeps_its_text_and_caret_while_the_focus_is_elsewhere),
        TT_CASE(a_select_keeps_up_and_down_for_its_options),
        TT_CASE(a_single_field_form_does_not_navigate),
        TT_CASE(modified_tab_and_arrows_are_not_navigation),
        TT_CASE(toi_form_focus_moves_the_focus_without_validating),
        TT_CASE(focus_cannot_move_in_a_finished_or_empty_form),
        TT_CASE(a_resize_keeps_the_focus_and_sizes_every_text_field),
        TT_CASE(enter_on_a_middle_confirm_moves_on),
    };
    return tt_main("test_form_nav", cases, sizeof cases / sizeof cases[0], argc, argv);
}
