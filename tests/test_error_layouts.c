/* Snapshot tests for the layouts that carry error messages (screen model, plain text). (M3) */
#include <toi/toi.h>

#include "toi_test.h"
#include "form_helpers.h"
#include "screen.h"

static const char *const k_plans[] = {"Free", "Pro", "Team"};

TEST(snapshot_single_field_with_a_required_error)
{
    ToiForm f;
    char buf[16];

    new_form(&f);
    add_text_rule(&f, buf, sizeof buf, "Name", true, 0);
    keys(&f, "enter");
    scr_draw(&f, 40, 8, IRODORI_COLOR_NONE);
    TT_ROWS(g_scr, "Name", ">", "! This field is required.", "Enter submit  Esc cancel");
    TT_CHECK(g_scr.cur_r == 1 && g_scr.cur_c == 2); /* the caret stays in the field, not on the message */
}

TEST(snapshot_two_fields_errors_under_each)
{
    ToiForm f;
    char a[16];
    char b[16];

    new_form(&f);
    add_text_rule(&f, a, sizeof a, "User", true, 3);
    add_text_rule(&f, b, sizeof b, "Email", true, 0);
    keys(&f, "type:al tab enter"); /* the submit check moves the focus back to the first invalid field */
    scr_draw(&f, 60, 10, IRODORI_COLOR_NONE);
    TT_ROWS(g_scr, "> User", "  al", "  ! Must be at least 3 characters.", "  Email", "", "  ! This field is required.",
            "Tab/Shift+Tab move  Enter next  Esc cancel");
    TT_CHECK(g_scr.cur_r == 1 && g_scr.cur_c == 4);
}

TEST(snapshot_select_with_an_error_and_the_list_open)
{
    ToiForm f;
    int sel = 0;
    char a[8];

    new_form(&f);
    add_select(&f, "Plan", k_plans, 3, -1, 3, &sel);
    require(&f, 0, true, 0);
    add_text(&f, a, sizeof a, "Note");
    keys(&f, "tab");
    scr_draw(&f, 60, 12, IRODORI_COLOR_NONE);
    TT_ROWS(g_scr, "  Plan", "  > Free", "    Pro", "    Team", "  ! Choose one of the options.", "> Note", "", "",
            "Tab/Shift+Tab move  Enter submit  Esc cancel");
}

TEST(snapshot_confirm_with_an_error_and_a_password_mask)
{
    ToiForm f;
    char p[16];
    bool yes = false;

    new_form(&f);
    add_password(&f, p, sizeof p, "Password");
    require(&f, 0, true, 6);
    add_confirm(&f, "Accept the terms?", false, &yes);
    require(&f, 1, true, 0);
    keys(&f, "type:abc tab enter");
    toi_form_focus(&f, 1);
    scr_draw(&f, 60, 12, IRODORI_COLOR_NONE);
    TT_ROWS(g_scr, "  Password", "  ***", "  ! Must be at least 6 characters.", "> Accept the terms?", "   Yes   [No]",
            "  ! You must answer Yes.", "y/n choose  Tab/Shift+Tab move  Enter submit  Esc cancel");
}

TEST(snapshot_a_long_message_is_cut_with_an_ellipsis)
{
    ToiForm f;
    char a[8];
    char row[96];

    new_form(&f);
    add_text(&f, a, sizeof a, "A");
    toi_form_set_error(&f, 0, "This message is far too long to fit in a narrow terminal window");
    scr_draw(&f, 30, 8, IRODORI_COLOR_NONE);
    scr_row(&g_scr, 2, row, sizeof row);
    TT_CHECK_EQ(irodori_width(row, strlen(row)), 30);
    TT_CHECK(strncmp(row, "! This message is far", 21) == 0);
    TT_CHECK(strstr(row, "\xE2\x80\xA6") != NULL);
    TT_CHECK_EQ(g_scr.overflow, 0);
}

TEST(snapshot_a_wide_character_message_is_cut_by_columns)
{
    ToiForm f;
    char a[8];
    char row[96];

    new_form(&f);
    add_text(&f, a, sizeof a, "A");
    toi_form_set_error(&f, 0, NICHI HON GO NICHI HON GO NICHI HON GO);
    scr_draw(&f, 15, 8, IRODORI_COLOR_NONE);
    scr_row(&g_scr, 2, row, sizeof row);
    TT_CHECK(irodori_width(row, strlen(row)) <= 15); /* never half of a wide character */
    TT_CHECK(strncmp(row, "! " NICHI HON, 2 + 6) == 0);
    TT_CHECK_EQ(g_scr.overflow, 0);
    TT_CHECK_EQ(g_scr.unknown, 0);
}

TEST(snapshot_a_tight_terminal_drops_the_hint_before_the_errors)
{
    ToiForm f;
    char a[8];

    new_form(&f);
    add_text_rule(&f, a, sizeof a, "A", true, 0);
    keys(&f, "enter");
    scr_draw(&f, 40, 3, IRODORI_COLOR_NONE);
    TT_ROWS(g_scr, "A", ">", "! This field is required.");
    TT_CHECK_EQ(g_scr.overflow, 0);
}

TEST(snapshot_a_form_taller_than_the_terminal_is_clipped_not_scrolled)
{
    ToiForm f;
    char a[8];
    char b[8];
    char row[96];

    new_form(&f);
    add_text_rule(&f, a, sizeof a, "A", true, 0);
    add_text_rule(&f, b, sizeof b, "B", true, 0);
    toi_form_validate(&f);
    scr_draw(&f, 40, 4, IRODORI_COLOR_NONE);
    TT_CHECK_EQ(g_scr.overflow, 0);
    scr_row(&g_scr, 0, row, sizeof row);
    TT_CHECK_STR(row, "> A");
    scr_row(&g_scr, 3, row, sizeof row);
    TT_CHECK_STR(row, "  B"); /* the rest of the form is simply not drawn */
}

TEST(snapshot_the_error_style_applies_with_colors_and_never_without)
{
    ToiForm f;
    char a[8];
    static char out[4096];

    new_form(&f);
    add_text_rule(&f, a, sizeof a, "A", true, 0);
    keys(&f, "enter");
    toi_form_render(&f, 40, 6, IRODORI_COLOR_16, out, sizeof out);
    TT_CHECK(strstr(out, ESC "[31m! This field is required.") != NULL); /* red message */
    toi_form_render(&f, 40, 6, IRODORI_COLOR_NONE, out, sizeof out);
    TT_CHECK(strstr(out, "\x1b[") != NULL); /* positioning only ... */
    TT_CHECK(strstr(out, "m") != NULL);
    scr_draw(&f, 40, 6, IRODORI_COLOR_NONE);
    TT_CHECK_EQ(g_scr.styles, 0); /* ... and no style at all */
}

TEST(snapshot_the_error_disappears_when_the_value_is_fixed)
{
    ToiForm f;
    char a[8];

    new_form(&f);
    add_text_rule(&f, a, sizeof a, "A", true, 0);
    keys(&f, "enter");
    scr_draw(&f, 40, 6, IRODORI_COLOR_NONE);
    TT_ROWS(g_scr, "A", ">", "! This field is required.", "Enter submit  Esc cancel");
    keys(&f, "type:x");
    scr_draw(&f, 40, 6, IRODORI_COLOR_NONE);
    TT_ROWS(g_scr, "A", "> x", "", "Enter submit  Esc cancel");
}

TEST(snapshot_resize_keeps_the_error_and_relays_out)
{
    ToiForm f;
    char a[8];
    char row[96];

    new_form(&f);
    add_text_rule(&f, a, sizeof a, "A", true, 0);
    keys(&f, "enter resize:20x6");
    scr_draw(&f, 20, 6, IRODORI_COLOR_NONE);
    scr_row(&g_scr, 2, row, sizeof row);
    TT_CHECK_STR(row, "! This field is req" "\xE2\x80\xA6");
    scr_draw(&f, 60, 6, IRODORI_COLOR_NONE);
    scr_row(&g_scr, 2, row, sizeof row);
    TT_CHECK_STR(row, "! This field is required.");
}

int main(int argc, char **argv)
{
    static const tt_case cases[] = {
        TT_CASE(snapshot_single_field_with_a_required_error),
        TT_CASE(snapshot_two_fields_errors_under_each),
        TT_CASE(snapshot_select_with_an_error_and_the_list_open),
        TT_CASE(snapshot_confirm_with_an_error_and_a_password_mask),
        TT_CASE(snapshot_a_long_message_is_cut_with_an_ellipsis),
        TT_CASE(snapshot_a_wide_character_message_is_cut_by_columns),
        TT_CASE(snapshot_a_tight_terminal_drops_the_hint_before_the_errors),
        TT_CASE(snapshot_a_form_taller_than_the_terminal_is_clipped_not_scrolled),
        TT_CASE(snapshot_the_error_style_applies_with_colors_and_never_without),
        TT_CASE(snapshot_the_error_disappears_when_the_value_is_fixed),
        TT_CASE(snapshot_resize_keeps_the_error_and_relays_out),
    };
    return tt_main("test_error_layouts", cases, sizeof cases / sizeof cases[0], argc, argv);
}
