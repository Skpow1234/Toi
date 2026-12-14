/* Per-field error strings: set, read, clear, sanitize, clip. (M1) */
#include <toi/toi.h>

#include "toi_test.h"
#include "form_helpers.h"
#include "screen.h"

static char g_a[16];
static char g_b[16];

static void two(ToiForm *f)
{
    new_form(f);
    add_text(f, g_a, sizeof g_a, "A");
    add_text(f, g_b, sizeof g_b, "B");
}

TEST(a_new_field_has_no_error)
{
    ToiForm f;

    two(&f);
    TT_CHECK(toi_form_error(&f, 0) == NULL);
    TT_CHECK(toi_form_error(&f, 1) == NULL);
}

TEST(set_error_stores_the_message_per_field)
{
    ToiForm f;

    two(&f);
    TT_CHECK_EQ(toi_form_set_error(&f, 0, "first"), TOI_OK);
    TT_CHECK_EQ(toi_form_set_error(&f, 1, "second"), TOI_OK);
    TT_CHECK_STR(toi_form_error(&f, 0), "first");
    TT_CHECK_STR(toi_form_error(&f, 1), "second");
    TT_CHECK_EQ(toi_form_set_error(&f, 0, "again"), TOI_OK);
    TT_CHECK_STR(toi_form_error(&f, 0), "again");
    TT_CHECK_STR(toi_form_error(&f, 1), "second");
}

TEST(null_or_empty_clears_the_error)
{
    ToiForm f;

    two(&f);
    toi_form_set_error(&f, 0, "x");
    TT_CHECK_EQ(toi_form_set_error(&f, 0, NULL), TOI_OK);
    TT_CHECK(toi_form_error(&f, 0) == NULL);
    toi_form_set_error(&f, 0, "x");
    TT_CHECK_EQ(toi_form_set_error(&f, 0, ""), TOI_OK);
    TT_CHECK(toi_form_error(&f, 0) == NULL);
    toi_form_set_error(&f, 0, "\x01\x02"); /* only control characters: nothing left */
    TT_CHECK(toi_form_error(&f, 0) == NULL);
}

TEST(bad_arguments_are_rejected_and_reads_are_safe)
{
    ToiForm f;
    ToiForm cold;

    two(&f);
    memset(&cold, 0, sizeof cold);
    TT_CHECK_EQ(toi_form_set_error(NULL, 0, "x"), TOI_ERR_ARG);
    TT_CHECK_EQ(toi_form_set_error(&f, -1, "x"), TOI_ERR_ARG);
    TT_CHECK_EQ(toi_form_set_error(&f, 2, "x"), TOI_ERR_ARG);
    TT_CHECK_EQ(toi_form_set_error(&cold, 0, "x"), TOI_ERR_STATE);
    TT_CHECK(toi_form_error(NULL, 0) == NULL);
    TT_CHECK(toi_form_error(&f, -1) == NULL);
    TT_CHECK(toi_form_error(&f, 2) == NULL);
    TT_CHECK(toi_form_error(&cold, 0) == NULL);
}

TEST(control_characters_are_dropped_and_bad_utf8_becomes_a_question_mark)
{
    ToiForm f;

    two(&f);
    toi_form_set_error(&f, 0, "a\x1b[31mb\tc\n");
    TT_CHECK_STR(toi_form_error(&f, 0), "a[31mb c "); /* ESC dropped, tab and newline become spaces */
    toi_form_set_error(&f, 0, "x\xFF" "y\xC3");
    TT_CHECK_STR(toi_form_error(&f, 0), "x?y?");
    toi_form_set_error(&f, 0, "ok " EACUTE NICHI);
    TT_CHECK_STR(toi_form_error(&f, 0), "ok " EACUTE NICHI);
}

TEST(a_long_message_is_cut_at_the_limit_on_a_character_boundary)
{
    ToiForm f;
    char big[600];

    two(&f);
    memset(big, 'a', sizeof big - 1);
    big[sizeof big - 1] = '\0';
    toi_form_set_error(&f, 0, big);
    TT_CHECK_EQ(strlen(toi_form_error(&f, 0)), TOI_TEXT_MAX_ERROR);
    memset(big, 'a', TOI_TEXT_MAX_ERROR - 1); /* the 2-byte character would straddle the limit */
    strcpy(big + TOI_TEXT_MAX_ERROR - 1, EACUTE EACUTE);
    toi_form_set_error(&f, 1, big);
    TT_CHECK_EQ(strlen(toi_form_error(&f, 1)), TOI_TEXT_MAX_ERROR - 1);
    TT_CHECK(strcmp(toi_form_error(&f, 0), toi_form_error(&f, 1)) != 0);
}

TEST(the_message_is_copied_not_referenced)
{
    ToiForm f;
    char msg[16] = "copy me";

    two(&f);
    toi_form_set_error(&f, 0, msg);
    memset(msg, 'z', sizeof msg - 1);
    TT_CHECK_STR(toi_form_error(&f, 0), "copy me");
}

TEST(editing_the_field_clears_only_that_fields_error)
{
    ToiForm f;

    two(&f);
    toi_form_set_error(&f, 0, "first");
    toi_form_set_error(&f, 1, "second");
    keys(&f, "x");
    TT_CHECK(toi_form_error(&f, 0) == NULL);
    TT_CHECK_STR(toi_form_error(&f, 1), "second");
}

TEST(leaving_a_valid_field_replaces_a_message_set_by_the_caller)
{
    ToiForm f;

    two(&f);
    toi_form_set_error(&f, 0, "stale");
    keys(&f, "tab");
    TT_CHECK(toi_form_error(&f, 0) == NULL); /* the field is valid by its rules: the check wins */
}

TEST(the_message_is_drawn_under_its_field)
{
    ToiForm f;

    two(&f);
    toi_form_set_error(&f, 0, "Name already taken.");
    scr_draw(&f, 60, 10, IRODORI_COLOR_NONE);
    TT_ROWS(g_scr, "> A", "", "  ! Name already taken.", "  B", "", "", "Tab/Shift+Tab move  Enter next  Esc cancel");
}

TEST(a_message_with_an_escape_sequence_never_reaches_the_screen)
{
    ToiForm f;
    static char out[4096];

    two(&f);
    toi_form_set_error(&f, 0, "bad \x1b[31mred\x1b[0m \x9b" "2J end");
    toi_form_render(&f, 60, 10, IRODORI_COLOR_NONE, out, sizeof out);
    TT_CHECK(strstr(out, "\x1b[31m") == NULL);
    TT_CHECK(strstr(out, "\x9b") == NULL);
    scr_draw(&f, 60, 10, IRODORI_COLOR_NONE);
    TT_CHECK_EQ(g_scr.unknown, 0);
}

TEST(wipe_and_reset_clear_every_error)
{
    ToiForm f;

    two(&f);
    toi_form_set_error(&f, 0, "x");
    toi_form_set_error(&f, 1, "y");
    toi_form_wipe(&f);
    TT_CHECK(toi_form_error(&f, 0) == NULL && toi_form_error(&f, 1) == NULL);
    toi_form_set_error(&f, 1, "y");
    toi_form_reset(&f);
    TT_CHECK(toi_form_error(&f, 1) == NULL);
}

TEST(set_error_works_on_select_and_confirm_fields_too)
{
    ToiForm f;
    const char *const opts[] = {"a", "b"};
    int sel = 0;
    bool yes = false;

    new_form(&f);
    add_select(&f, "S", opts, 2, -1, 2, &sel);
    add_confirm(&f, "C", false, &yes);
    TT_CHECK_EQ(toi_form_set_error(&f, 0, "pick"), TOI_OK);
    TT_CHECK_EQ(toi_form_set_error(&f, 1, "agree"), TOI_OK);
    TT_CHECK_STR(toi_form_error(&f, 0), "pick");
    keys(&f, "down");
    TT_CHECK(toi_form_error(&f, 0) == NULL);
    TT_CHECK_STR(toi_form_error(&f, 1), "agree");
}

int main(int argc, char **argv)
{
    static const tt_case cases[] = {
        TT_CASE(a_new_field_has_no_error),
        TT_CASE(set_error_stores_the_message_per_field),
        TT_CASE(null_or_empty_clears_the_error),
        TT_CASE(bad_arguments_are_rejected_and_reads_are_safe),
        TT_CASE(control_characters_are_dropped_and_bad_utf8_becomes_a_question_mark),
        TT_CASE(a_long_message_is_cut_at_the_limit_on_a_character_boundary),
        TT_CASE(the_message_is_copied_not_referenced),
        TT_CASE(editing_the_field_clears_only_that_fields_error),
        TT_CASE(leaving_a_valid_field_replaces_a_message_set_by_the_caller),
        TT_CASE(the_message_is_drawn_under_its_field),
        TT_CASE(a_message_with_an_escape_sequence_never_reaches_the_screen),
        TT_CASE(wipe_and_reset_clear_every_error),
        TT_CASE(set_error_works_on_select_and_confirm_fields_too),
    };
    return tt_main("test_form_errors", cases, sizeof cases / sizeof cases[0], argc, argv);
}
