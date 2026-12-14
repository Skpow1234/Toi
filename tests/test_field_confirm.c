/* The confirm field: a yes / no answer (Ishidatami confirm) inside a form. (M2) */
#include <toi/toi.h>

#include "toi_test.h"
#include "form_helpers.h"
#include "screen.h"

static void only_confirm(ToiForm *f, bool default_yes, bool *out)
{
    new_form(f);
    add_confirm(f, "Accept the terms?", default_yes, out);
}

TEST(the_default_choice_is_bound_at_once)
{
    ToiForm f;
    bool yes = true;

    only_confirm(&f, false, &yes);
    TT_CHECK(!yes);
    TT_CHECK(!f.fields[0].confirm.choice_yes);
    only_confirm(&f, true, &yes);
    TT_CHECK(yes);
    TT_CHECK(f.fields[0].confirm.choice_yes);
}

TEST(left_right_and_y_n_set_the_answer_without_moving_on)
{
    ToiForm f;
    bool yes = false;

    only_confirm(&f, false, &yes);
    keys(&f, "left");
    TT_CHECK(yes);
    keys(&f, "right");
    TT_CHECK(!yes);
    keys(&f, "y");
    TT_CHECK(yes);
    keys(&f, "n");
    TT_CHECK(!yes);
    keys(&f, "Y");
    TT_CHECK(yes);
    keys(&f, "N");
    TT_CHECK(!yes);
    TT_CHECK_EQ(f.status, TOI_STATUS_RUNNING); /* a letter never submits the form by itself */
}

TEST(enter_keeps_the_highlighted_answer_and_submits_on_the_last_field)
{
    ToiForm f;
    bool yes = false;

    only_confirm(&f, true, &yes);
    keys(&f, "enter");
    TT_CHECK(yes);
    TT_CHECK_EQ(f.status, TOI_STATUS_SUBMITTED);
}

TEST(enter_on_no_submits_with_no)
{
    ToiForm f;
    bool yes = true;

    only_confirm(&f, false, &yes);
    keys(&f, "enter");
    TT_CHECK(!yes);
    TT_CHECK_EQ(f.status, TOI_STATUS_SUBMITTED);
}

TEST(esc_cancels_the_form_it_does_not_answer_no)
{
    ToiForm f;
    bool yes = false;

    only_confirm(&f, true, &yes);
    keys(&f, "esc");
    TT_CHECK_EQ(f.status, TOI_STATUS_CANCELLED);
    TT_CHECK(!yes); /* wiped */
    only_confirm(&f, true, &yes);
    keys(&f, "ctrl+c");
    TT_CHECK_EQ(f.status, TOI_STATUS_CANCELLED);
    TT_CHECK(!yes);
}

TEST(tab_navigates_in_a_multi_field_form_but_toggles_in_a_single_one)
{
    ToiForm f;
    char buf[8];
    bool yes = false;

    only_confirm(&f, false, &yes);
    keys(&f, "tab"); /* only field: Tab reaches the widget, which toggles */
    TT_CHECK(yes);
    new_form(&f);
    add_confirm(&f, "Sure?", false, &yes);
    add_text(&f, buf, sizeof buf, "A");
    yes = false;
    keys(&f, "tab");
    TT_CHECK(!yes); /* navigation, not a toggle */
    TT_CHECK_EQ(toi_form_focused(&f), 1);
}

TEST(the_answer_can_be_changed_after_moving_on_and_back)
{
    ToiForm f;
    char buf[8];
    bool yes = false;

    new_form(&f);
    add_confirm(&f, "Sure?", false, &yes);
    add_text(&f, buf, sizeof buf, "A");
    keys(&f, "y enter");
    TT_CHECK(yes);
    TT_CHECK_EQ(toi_form_focused(&f), 1);
    keys(&f, "shift+tab n");
    TT_CHECK(!yes);
    keys(&f, "right left");
    TT_CHECK(yes);
    TT_CHECK_EQ(f.fields[0].confirm.result, ISHIDATAMI_CONFIRM_PENDING); /* never stuck in "answered" */
}

TEST(a_required_confirm_must_be_yes)
{
    ToiForm f;
    bool yes = false;

    only_confirm(&f, false, &yes);
    require(&f, 0, true, 0);
    keys(&f, "enter");
    TT_CHECK_EQ(f.status, TOI_STATUS_RUNNING);
    TT_CHECK_STR(toi_form_error(&f, 0), "You must answer Yes.");
    keys(&f, "y");
    TT_CHECK(toi_form_error(&f, 0) == NULL); /* answering clears the old message */
    keys(&f, "enter");
    TT_CHECK_EQ(f.status, TOI_STATUS_SUBMITTED);
    TT_CHECK(yes);
}

TEST(golden_single_confirm_no_default)
{
    ToiForm f;
    bool yes = false;

    only_confirm(&f, false, &yes);
    scr_draw(&f, 40, 8, IRODORI_COLOR_NONE);
    TT_ROWS(g_scr, "Accept the terms?", " Yes   [No]", "", "y/n choose  Enter submit  Esc cancel");
    TT_CHECK_EQ(g_scr.unknown, 0);
}

TEST(golden_confirm_in_a_form_with_the_gutter_and_an_error)
{
    ToiForm f;
    char buf[8];
    bool yes = true;

    new_form(&f);
    add_text(&f, buf, sizeof buf, "Name");
    add_confirm(&f, "Accept?", true, &yes);
    require(&f, 1, true, 0);
    keys(&f, "tab n enter");
    scr_draw(&f, 60, 12, IRODORI_COLOR_NONE);
    TT_ROWS(g_scr, "  Name", "", "", "> Accept?", "   Yes   [No]", "  ! You must answer Yes.",
            "y/n choose  Tab/Shift+Tab move  Enter submit  Esc cancel");
}

TEST(a_long_question_is_cut_with_an_ellipsis_and_the_buttons_stay)
{
    ToiForm f;
    bool yes = false;
    char row[64];

    new_form(&f);
    add_confirm(&f, "Do you really want to delete everything?", false, &yes);
    scr_draw(&f, 16, 8, IRODORI_COLOR_NONE);
    scr_row(&g_scr, 0, row, sizeof row);
    TT_CHECK_EQ(irodori_width(row, strlen(row)), 16);
    TT_CHECK(strstr(row, "\xE2\x80\xA6") != NULL);
    scr_row(&g_scr, 1, row, sizeof row);
    TT_CHECK_STR(row, " Yes   [No]");
    TT_CHECK_EQ(g_scr.overflow, 0);
}

TEST(wipe_means_no_and_reset_restores_the_default)
{
    ToiForm f;
    bool yes = false;

    only_confirm(&f, true, &yes);
    TT_CHECK(yes);
    toi_form_wipe(&f);
    TT_CHECK(!yes);
    TT_CHECK(!f.fields[0].confirm.choice_yes);
    keys(&f, "esc");
    toi_form_reset(&f);
    TT_CHECK_EQ(f.status, TOI_STATUS_RUNNING);
    TT_CHECK(yes); /* back to the default, Yes */
    TT_CHECK(f.fields[0].confirm.choice_yes && f.fields[0].confirm.focused);
}

TEST(one_row_terminal_shows_question_and_buttons_together)
{
    ToiForm f;
    bool yes = false;

    only_confirm(&f, false, &yes);
    scr_draw(&f, 40, 1, IRODORI_COLOR_NONE);
    TT_CHECK_EQ(g_scr.overflow, 0);
    {
        char row[96];

        scr_row(&g_scr, 0, row, sizeof row);
        TT_CHECK(strstr(row, "[No]") != NULL);
    }
}

TEST(other_keys_do_nothing_to_a_confirm)
{
    ToiForm f;
    bool yes = false;

    only_confirm(&f, false, &yes);
    keys(&f, "x space pgup f5 home end bs del alt+y ctrl+y type:abc");
    TT_CHECK(!yes);
    TT_CHECK_EQ(f.status, TOI_STATUS_RUNNING);
}

int main(int argc, char **argv)
{
    static const tt_case cases[] = {
        TT_CASE(the_default_choice_is_bound_at_once),
        TT_CASE(left_right_and_y_n_set_the_answer_without_moving_on),
        TT_CASE(enter_keeps_the_highlighted_answer_and_submits_on_the_last_field),
        TT_CASE(enter_on_no_submits_with_no),
        TT_CASE(esc_cancels_the_form_it_does_not_answer_no),
        TT_CASE(tab_navigates_in_a_multi_field_form_but_toggles_in_a_single_one),
        TT_CASE(the_answer_can_be_changed_after_moving_on_and_back),
        TT_CASE(a_required_confirm_must_be_yes),
        TT_CASE(golden_single_confirm_no_default),
        TT_CASE(golden_confirm_in_a_form_with_the_gutter_and_an_error),
        TT_CASE(a_long_question_is_cut_with_an_ellipsis_and_the_buttons_stay),
        TT_CASE(wipe_means_no_and_reset_restores_the_default),
        TT_CASE(one_row_terminal_shows_question_and_buttons_together),
        TT_CASE(other_keys_do_nothing_to_a_confirm),
    };
    return tt_main("test_field_confirm", cases, sizeof cases / sizeof cases[0], argc, argv);
}
