/* Validators (required, minimum length) and toi_form_validate. (M2) */
#include <toi/toi.h>

#include "toi_test.h"
#include "form_helpers.h"

static const char *const k_opts[] = {"Red", "Green", "Blue"};

TEST(a_required_empty_text_field_is_invalid)
{
    ToiForm f;
    char buf[16];

    new_form(&f);
    add_text_rule(&f, buf, sizeof buf, "Name", true, 0);
    TT_CHECK_EQ(toi_form_validate(&f), 1);
    TT_CHECK_STR(toi_form_error(&f, 0), "This field is required.");
    keys(&f, "type:a");
    TT_CHECK(toi_form_error(&f, 0) == NULL); /* editing drops the stale message */
    TT_CHECK_EQ(toi_form_validate(&f), 0);
    TT_CHECK(toi_form_error(&f, 0) == NULL);
}

TEST(spaces_count_as_text_for_required)
{
    ToiForm f;
    char buf[16];

    new_form(&f);
    add_text_rule(&f, buf, sizeof buf, "Name", true, 0);
    keys(&f, "space space");
    TT_CHECK_EQ(toi_form_validate(&f), 0); /* Toi does not trim: that is the caller's policy */
}

TEST(min_length_is_checked_when_there_is_text)
{
    ToiForm f;
    char buf[16];

    new_form(&f);
    add_text_rule(&f, buf, sizeof buf, "Name", false, 4);
    keys(&f, "type:abc");
    TT_CHECK_EQ(toi_form_validate(&f), 1);
    TT_CHECK_STR(toi_form_error(&f, 0), "Must be at least 4 characters.");
    keys(&f, "type:d");
    TT_CHECK_EQ(toi_form_validate(&f), 0); /* exactly the minimum is fine */
    keys(&f, "bs bs");
    TT_CHECK_EQ(toi_form_validate(&f), 1);
}

TEST(min_length_counts_characters_not_bytes)
{
    ToiForm f;
    char buf[32];

    new_form(&f);
    add_text_rule(&f, buf, sizeof buf, "Name", false, 3);
    keys(&f, "type:" EACUTE NICHI); /* 2 characters, 5 bytes, 3 columns */
    TT_CHECK_EQ(toi_form_validate(&f), 1);
    keys(&f, "type:" HON);
    TT_CHECK_EQ(toi_form_validate(&f), 0);
}

TEST(an_optional_empty_field_ignores_the_minimum)
{
    ToiForm f;
    char buf[16];

    new_form(&f);
    add_text_rule(&f, buf, sizeof buf, "Nick", false, 5);
    TT_CHECK_EQ(toi_form_validate(&f), 0);
    keys(&f, "x");
    TT_CHECK_EQ(toi_form_validate(&f), 1);
    keys(&f, "bs");
    TT_CHECK_EQ(toi_form_validate(&f), 0);
}

TEST(required_plus_min_reports_required_first)
{
    ToiForm f;
    char buf[16];

    new_form(&f);
    add_text_rule(&f, buf, sizeof buf, "Pass", true, 8);
    TT_CHECK_EQ(toi_form_validate(&f), 1);
    TT_CHECK_STR(toi_form_error(&f, 0), "This field is required.");
    keys(&f, "type:abc");
    TT_CHECK_EQ(toi_form_validate(&f), 1);
    TT_CHECK_STR(toi_form_error(&f, 0), "Must be at least 8 characters.");
}

TEST(set_rules_checks_its_arguments)
{
    ToiForm f;
    char buf[8];
    char other[16];
    ToiRules r = {true, 3};
    ToiTextSpec spec = {"L", NULL, NULL, 16, 4, NULL};

    new_form(&f);
    add_text(&f, buf, sizeof buf, "A");
    TT_CHECK_EQ(toi_form_set_rules(NULL, 0, &r), TOI_ERR_ARG);
    TT_CHECK_EQ(toi_form_set_rules(&f, 0, NULL), TOI_ERR_ARG);
    TT_CHECK_EQ(toi_form_set_rules(&f, 1, &r), TOI_ERR_ARG);
    TT_CHECK_EQ(toi_form_set_rules(&f, -1, &r), TOI_ERR_ARG);
    r.min_chars = -1;
    TT_CHECK_EQ(toi_form_set_rules(&f, 0, &r), TOI_ERR_ARG);
    r.min_chars = 8; /* cap 8 holds at most 7 characters */
    TT_CHECK_EQ(toi_form_set_rules(&f, 0, &r), TOI_ERR_ARG);
    r.min_chars = 7;
    TT_CHECK_EQ(toi_form_set_rules(&f, 0, &r), TOI_OK);
    spec.buf = other;
    TT_CHECK_EQ(toi_form_add_text(&f, &spec), 1);
    r.min_chars = 5; /* max_chars is 4 */
    TT_CHECK_EQ(toi_form_set_rules(&f, 1, &r), TOI_ERR_ARG);
    r.min_chars = 4;
    TT_CHECK_EQ(toi_form_set_rules(&f, 1, &r), TOI_OK);
    {
        ToiForm cold;

        memset(&cold, 0, sizeof cold);
        r.min_chars = 1;
        TT_CHECK_EQ(toi_form_set_rules(&cold, 0, &r), TOI_ERR_STATE);
    }
}

TEST(new_rules_replace_the_old_and_empty_rules_remove_them)
{
    ToiForm f;
    char buf[16];

    new_form(&f);
    add_text_rule(&f, buf, sizeof buf, "A", true, 3);
    TT_CHECK_EQ(toi_form_validate(&f), 1);
    require(&f, 0, false, 0);
    TT_CHECK_EQ(toi_form_validate(&f), 0);
    keys(&f, "type:ab");
    require(&f, 0, false, 2);
    TT_CHECK_EQ(toi_form_validate(&f), 0);
    require(&f, 0, false, 3);
    TT_CHECK_EQ(toi_form_validate(&f), 1);
}

TEST(the_biggest_reachable_minimum_is_accepted)
{
    ToiForm f;
    char buf[6];

    new_form(&f);
    add_text_rule(&f, buf, sizeof buf, "A", true, 5); /* cap 6: five characters fit */
    keys(&f, "type:abcde");
    TT_CHECK_STR(buf, "abcde");
    TT_CHECK_EQ(toi_form_validate(&f), 0);
}

TEST(a_required_select_needs_a_choice)
{
    ToiForm f;
    int sel = 0;

    new_form(&f);
    add_select(&f, "Color", k_opts, 3, -1, 3, &sel);
    require(&f, 0, true, 0);
    TT_CHECK_EQ(toi_form_validate(&f), 1);
    TT_CHECK_STR(toi_form_error(&f, 0), "Choose one of the options.");
    keys(&f, "down"); /* the highlight starts on the first option, Down moves it to the second */
    TT_CHECK_EQ(sel, 1);
    TT_CHECK_EQ(toi_form_validate(&f), 0);
}

TEST(an_optional_select_may_stay_empty_and_min_chars_is_ignored)
{
    ToiForm f;
    int sel = 0;

    new_form(&f);
    add_select(&f, "Color", k_opts, 3, -1, 3, &sel);
    require(&f, 0, false, 9); /* min_chars means nothing to a select */
    TT_CHECK_EQ(toi_form_validate(&f), 0);
    TT_CHECK_EQ(sel, -1);
}

TEST(a_required_confirm_needs_yes)
{
    ToiForm f;
    bool yes = false;

    new_form(&f);
    add_confirm(&f, "Agree?", false, &yes);
    require(&f, 0, true, 0);
    TT_CHECK_EQ(toi_form_validate(&f), 1);
    TT_CHECK_STR(toi_form_error(&f, 0), "You must answer Yes.");
    keys(&f, "y");
    TT_CHECK_EQ(toi_form_validate(&f), 0);
    keys(&f, "n");
    TT_CHECK_EQ(toi_form_validate(&f), 1);
}

TEST(validate_counts_every_invalid_field_and_focuses_the_first)
{
    ToiForm f;
    char a[16];
    char b[16];
    char c[16];
    bool yes = false;

    new_form(&f);
    add_text_rule(&f, a, sizeof a, "A", true, 0);
    add_text_rule(&f, b, sizeof b, "B", false, 0);
    add_text_rule(&f, c, sizeof c, "C", true, 0);
    add_confirm(&f, "D", false, &yes);
    require(&f, 3, true, 0);
    toi_form_focus(&f, 3);
    TT_CHECK_EQ(toi_form_validate(&f), 3);
    TT_CHECK_EQ(toi_form_focused(&f), 0);
    TT_CHECK(toi_form_error(&f, 0) != NULL);
    TT_CHECK(toi_form_error(&f, 1) == NULL);
    TT_CHECK(toi_form_error(&f, 2) != NULL);
    TT_CHECK(toi_form_error(&f, 3) != NULL);
}

TEST(validate_replaces_messages_set_by_the_caller_and_never_submits)
{
    ToiForm f;
    char a[16];

    new_form(&f);
    add_text(&f, a, sizeof a, "A");
    TT_CHECK_EQ(toi_form_set_error(&f, 0, "taken"), TOI_OK);
    TT_CHECK_EQ(toi_form_validate(&f), 0);
    TT_CHECK(toi_form_error(&f, 0) == NULL);
    TT_CHECK_EQ(f.status, TOI_STATUS_RUNNING); /* validate only checks */
}

TEST(validate_rejects_bad_arguments)
{
    ToiForm f;
    ToiForm cold;
    char a[16];

    TT_CHECK_EQ(toi_form_validate(NULL), TOI_ERR_ARG);
    memset(&cold, 0, sizeof cold);
    TT_CHECK_EQ(toi_form_validate(&cold), TOI_ERR_STATE);
    new_form(&f);
    TT_CHECK_EQ(toi_form_validate(&f), TOI_ERR_STATE); /* no fields yet: not usable */
    add_text(&f, a, sizeof a, "A");
    TT_CHECK_EQ(toi_form_validate(&f), 0);
}

TEST(validate_after_the_form_finished_reports_but_keeps_the_focus)
{
    ToiForm f;
    char a[16];
    char b[16];

    new_form(&f);
    add_text(&f, a, sizeof a, "A");
    add_text_rule(&f, b, sizeof b, "B", false, 0);
    keys(&f, "esc");
    TT_CHECK_EQ(f.status, TOI_STATUS_CANCELLED);
    require(&f, 1, true, 0);
    TT_CHECK_EQ(toi_form_validate(&f), 1);
    TT_CHECK_EQ(toi_form_focused(&f), 0); /* a finished form does not move the focus */
}

int main(int argc, char **argv)
{
    static const tt_case cases[] = {
        TT_CASE(a_required_empty_text_field_is_invalid),
        TT_CASE(spaces_count_as_text_for_required),
        TT_CASE(min_length_is_checked_when_there_is_text),
        TT_CASE(min_length_counts_characters_not_bytes),
        TT_CASE(an_optional_empty_field_ignores_the_minimum),
        TT_CASE(required_plus_min_reports_required_first),
        TT_CASE(set_rules_checks_its_arguments),
        TT_CASE(new_rules_replace_the_old_and_empty_rules_remove_them),
        TT_CASE(the_biggest_reachable_minimum_is_accepted),
        TT_CASE(a_required_select_needs_a_choice),
        TT_CASE(an_optional_select_may_stay_empty_and_min_chars_is_ignored),
        TT_CASE(a_required_confirm_needs_yes),
        TT_CASE(validate_counts_every_invalid_field_and_focuses_the_first),
        TT_CASE(validate_replaces_messages_set_by_the_caller_and_never_submits),
        TT_CASE(validate_rejects_bad_arguments),
        TT_CASE(validate_after_the_form_finished_reports_but_keeps_the_focus),
    };
    return tt_main("test_validate", cases, sizeof cases / sizeof cases[0], argc, argv);
}
