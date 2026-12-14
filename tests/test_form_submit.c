/* Whole-form validation on submit, and the cancel flow of a multi-field form. (M2) */
#include <toi/toi.h>

#include "toi_test.h"
#include "form_helpers.h"

static const char *const k_plans[] = {"Free", "Pro", "Team"};

static char g_user[16];
static char g_mail[16];
static char g_pass[16];
static int g_plan;
static bool g_terms;

/* user (required, min 3), email (required), password (required, min 4), plan (required), terms (required). */
static void signup(ToiForm *f)
{
    new_form(f);
    add_text_rule(f, g_user, sizeof g_user, "User", true, 3);
    add_text_rule(f, g_mail, sizeof g_mail, "Email", true, 0);
    add_password(f, g_pass, sizeof g_pass, "Password");
    require(f, 2, true, 4);
    add_select(f, "Plan", k_plans, 3, -1, 3, &g_plan);
    require(f, 3, true, 0);
    add_confirm(f, "Terms", false, &g_terms);
    require(f, 4, true, 0);
}

TEST(a_complete_form_submits_from_the_last_field)
{
    ToiForm f;
    ToiResult r;

    signup(&f);
    keys(&f, "type:alice enter type:a@b enter type:secret enter down enter y enter");
    TT_CHECK_EQ(f.status, TOI_STATUS_SUBMITTED);
    TT_CHECK_STR(g_user, "alice");
    TT_CHECK_STR(g_mail, "a@b");
    TT_CHECK_STR(g_pass, "secret");
    TT_CHECK_EQ(g_plan, 1);
    TT_CHECK(g_terms);
    TT_CHECK(toi_form_finished(&f, &r) && r.ok);
    TT_CHECK(r.value == NULL && r.len == 0); /* several fields: read the bound values */
}

TEST(submit_validates_every_field_and_shows_all_the_messages)
{
    ToiForm f;

    signup(&f);
    keys(&f, "tab tab tab tab enter"); /* jump to the last field without typing, then submit */
    TT_CHECK_EQ(f.status, TOI_STATUS_RUNNING);
    TT_CHECK_STR(toi_form_error(&f, 0), "This field is required.");
    TT_CHECK_STR(toi_form_error(&f, 1), "This field is required.");
    TT_CHECK_STR(toi_form_error(&f, 2), "This field is required.");
    TT_CHECK_STR(toi_form_error(&f, 3), "Choose one of the options.");
    TT_CHECK_STR(toi_form_error(&f, 4), "You must answer Yes.");
    TT_CHECK_EQ(toi_form_focused(&f), 0); /* the first invalid field gets the focus */
}

TEST(the_focus_goes_to_the_first_invalid_field_only)
{
    ToiForm f;

    signup(&f);
    keys(&f, "type:alice tab type:a@b tab type:secret tab down tab y enter");
    TT_CHECK_EQ(f.status, TOI_STATUS_SUBMITTED);
    signup(&f);
    keys(&f, "type:alice tab type:a@b tab type:abc tab down tab y enter"); /* password too short */
    TT_CHECK_EQ(f.status, TOI_STATUS_RUNNING);
    TT_CHECK_EQ(toi_form_focused(&f), 2);
    TT_CHECK_STR(toi_form_error(&f, 2), "Must be at least 4 characters.");
    TT_CHECK(toi_form_error(&f, 0) == NULL);
    TT_CHECK(toi_form_error(&f, 4) == NULL);
}

TEST(fixing_the_field_and_submitting_again_works)
{
    ToiForm f;

    signup(&f);
    keys(&f, "type:al tab type:a@b tab type:secret tab down tab y enter");
    TT_CHECK_EQ(f.status, TOI_STATUS_RUNNING);
    TT_CHECK_EQ(toi_form_focused(&f), 0);
    TT_CHECK_STR(toi_form_error(&f, 0), "Must be at least 3 characters.");
    keys(&f, "type:ice");
    TT_CHECK(toi_form_error(&f, 0) == NULL);
    keys(&f, "enter enter enter"); /* each earlier field is valid: Enter moves on */
    TT_CHECK_EQ(toi_form_focused(&f), 3);
    keys(&f, "enter enter");
    TT_CHECK_EQ(f.status, TOI_STATUS_SUBMITTED);
}

TEST(enter_on_an_invalid_field_stays_and_enter_on_a_valid_one_moves_on)
{
    ToiForm f;

    signup(&f);
    keys(&f, "enter");
    TT_CHECK_EQ(toi_form_focused(&f), 0);
    TT_CHECK_STR(toi_form_error(&f, 0), "This field is required.");
    keys(&f, "type:bob");
    TT_CHECK(toi_form_error(&f, 0) == NULL);
    keys(&f, "enter");
    TT_CHECK_EQ(toi_form_focused(&f), 1);
    TT_CHECK(toi_form_error(&f, 0) == NULL);
}

TEST(tab_away_from_an_invalid_field_shows_its_message_but_moves)
{
    ToiForm f;

    signup(&f);
    keys(&f, "type:al tab");
    TT_CHECK_EQ(toi_form_focused(&f), 1);
    TT_CHECK_STR(toi_form_error(&f, 0), "Must be at least 3 characters.");
    keys(&f, "shift+tab type:i");
    TT_CHECK(toi_form_error(&f, 0) == NULL); /* editing clears it; the next check is on leaving */
    keys(&f, "tab shift+tab");
    TT_CHECK(toi_form_error(&f, 0) == NULL);
}

TEST(a_form_with_no_rules_submits_at_once_even_when_empty)
{
    ToiForm f;
    char a[8];
    char b[8];

    new_form(&f);
    add_text(&f, a, sizeof a, "A");
    add_text(&f, b, sizeof b, "B");
    keys(&f, "enter enter");
    TT_CHECK_EQ(f.status, TOI_STATUS_SUBMITTED);
    TT_CHECK_STR(a, "");
}

TEST(cancel_with_errors_showing_wipes_values_and_errors)
{
    ToiForm f;

    signup(&f);
    keys(&f, "type:alice tab tab tab tab enter");
    TT_CHECK_EQ(f.status, TOI_STATUS_RUNNING);
    TT_CHECK(toi_form_error(&f, 1) != NULL);
    keys(&f, "esc");
    TT_CHECK_EQ(f.status, TOI_STATUS_CANCELLED);
    TT_CHECK_STR(g_user, "");
    TT_CHECK_EQ(g_plan, -1);
    TT_CHECK(!g_terms);
    TT_CHECK(toi_form_error(&f, 1) == NULL);
}

TEST(ctrl_c_cancels_from_any_field_kind)
{
    ToiForm f;
    int i;

    for (i = 0; i < 5; i++) {
        signup(&f);
        keys(&f, "type:alice");
        while (toi_form_focused(&f) < i) {
            toi_form_focus(&f, toi_form_focused(&f) + 1);
        }
        keys(&f, "ctrl+c");
        TT_CHECK_EQ(f.status, TOI_STATUS_CANCELLED);
        TT_CHECK_STR(g_user, "");
    }
}

TEST(a_finished_form_ignores_every_further_message)
{
    ToiForm f;
    char a[8];

    new_form(&f);
    add_text(&f, a, sizeof a, "A");
    keys(&f, "type:ab enter");
    TT_CHECK_EQ(f.status, TOI_STATUS_SUBMITTED);
    keys(&f, "type:zz esc enter bs");
    TT_CHECK_EQ(f.status, TOI_STATUS_SUBMITTED);
    TT_CHECK_STR(a, "ab");
}

TEST(enter_on_a_select_chooses_the_highlighted_option_and_moves_on)
{
    ToiForm f;
    char a[8];
    char b[8];
    int sel = 0;

    new_form(&f);
    add_text(&f, a, sizeof a, "A");
    add_select(&f, "Plan", k_plans, 3, -1, 3, &sel);
    require(&f, 1, true, 0);
    add_text(&f, b, sizeof b, "B");
    keys(&f, "tab tab"); /* leave the select without choosing */
    TT_CHECK_STR(toi_form_error(&f, 1), "Choose one of the options.");
    keys(&f, "enter"); /* the last field: whole-form validation fails, the select gets the focus */
    TT_CHECK_EQ(f.status, TOI_STATUS_RUNNING);
    TT_CHECK_EQ(toi_form_focused(&f), 1);
    keys(&f, "enter"); /* Enter chooses the highlighted option */
    TT_CHECK_EQ(sel, 0); /* the highlighted (first) option */
    TT_CHECK(toi_form_error(&f, 1) == NULL);
    TT_CHECK_EQ(toi_form_focused(&f), 2);
    keys(&f, "enter");
    TT_CHECK_EQ(f.status, TOI_STATUS_SUBMITTED);
}

TEST(errors_set_by_the_caller_after_a_submit_check_are_kept_until_the_field_changes)
{
    ToiForm f;
    char a[8];

    new_form(&f);
    add_text(&f, a, sizeof a, "A");
    keys(&f, "type:bob");
    TT_CHECK_EQ(toi_form_set_error(&f, 0, "Name already taken."), TOI_OK);
    TT_CHECK_STR(toi_form_error(&f, 0), "Name already taken.");
    keys(&f, "left"); /* moving the caret does not change the value */
    TT_CHECK_STR(toi_form_error(&f, 0), "Name already taken.");
    keys(&f, "x");
    TT_CHECK(toi_form_error(&f, 0) == NULL);
}

TEST(submit_works_after_a_reset_of_a_previously_failed_form)
{
    ToiForm f;

    signup(&f);
    keys(&f, "tab tab tab tab enter esc");
    toi_form_reset(&f);
    TT_CHECK_EQ(f.status, TOI_STATUS_RUNNING);
    keys(&f, "type:alice enter type:a@b enter type:secret enter down enter y enter");
    TT_CHECK_EQ(f.status, TOI_STATUS_SUBMITTED);
}

int main(int argc, char **argv)
{
    static const tt_case cases[] = {
        TT_CASE(a_complete_form_submits_from_the_last_field),
        TT_CASE(submit_validates_every_field_and_shows_all_the_messages),
        TT_CASE(the_focus_goes_to_the_first_invalid_field_only),
        TT_CASE(fixing_the_field_and_submitting_again_works),
        TT_CASE(enter_on_an_invalid_field_stays_and_enter_on_a_valid_one_moves_on),
        TT_CASE(tab_away_from_an_invalid_field_shows_its_message_but_moves),
        TT_CASE(a_form_with_no_rules_submits_at_once_even_when_empty),
        TT_CASE(cancel_with_errors_showing_wipes_values_and_errors),
        TT_CASE(ctrl_c_cancels_from_any_field_kind),
        TT_CASE(a_finished_form_ignores_every_further_message),
        TT_CASE(enter_on_a_select_chooses_the_highlighted_option_and_moves_on),
        TT_CASE(errors_set_by_the_caller_after_a_submit_check_are_kept_until_the_field_changes),
        TT_CASE(submit_works_after_a_reset_of_a_previously_failed_form),
    };
    return tt_main("test_form_submit", cases, sizeof cases / sizeof cases[0], argc, argv);
}
