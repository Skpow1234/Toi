/* Building a form with several fields: toi_form_init, toi_form_add_*, the accessors. (M1) */
#include <toi/toi.h>

#include "toi_test.h"
#include "form_helpers.h"

static const char *const k_opts[] = {"One", "Two", "Three"};

TEST(init_gives_an_empty_running_form)
{
    ToiForm f;
    ToiResult r;

    memset(&f, 0xAB, sizeof f);
    TT_CHECK_EQ(toi_form_init(&f), TOI_OK);
    TT_CHECK(f.initialized);
    TT_CHECK_EQ(f.status, TOI_STATUS_RUNNING);
    TT_CHECK_EQ(toi_form_field_count(&f), 0);
    TT_CHECK_EQ(toi_form_focused(&f), -1); /* nothing to focus yet */
    TT_CHECK(!toi_form_finished(&f, &r) && !r.ok);
    TT_CHECK_EQ(toi_form_init(NULL), TOI_ERR_ARG);
}

TEST(add_returns_consecutive_indexes_and_the_first_field_has_the_focus)
{
    ToiForm f;
    char a[8];
    char b[8];
    int sel = 0;
    bool yes = false;

    new_form(&f);
    TT_CHECK_EQ(add_text(&f, a, sizeof a, "A"), 0);
    TT_CHECK_EQ(add_text(&f, b, sizeof b, "B"), 1);
    TT_CHECK_EQ(add_select(&f, "S", k_opts, 3, -1, 0, &sel), 2);
    TT_CHECK_EQ(add_confirm(&f, "C", false, &yes), 3);
    TT_CHECK_EQ(toi_form_field_count(&f), 4);
    TT_CHECK_EQ(toi_form_focused(&f), 0);
    TT_CHECK(f.fields[0].input.focused && !f.fields[1].input.focused);
    TT_CHECK(!f.fields[2].list.focused && !f.fields[3].confirm.focused);
}

TEST(all_four_field_kinds_live_in_one_form)
{
    ToiForm f;
    char t[8];
    char p[8];
    int sel = 0;
    bool yes = true;

    new_form(&f);
    add_text(&f, t, sizeof t, "T");
    add_password(&f, p, sizeof p, "P");
    add_select(&f, "S", k_opts, 3, 1, 0, &sel);
    add_confirm(&f, "C", true, &yes);
    TT_CHECK_EQ(f.fields[0].kind, TOI_FIELD_TEXT);
    TT_CHECK_EQ(f.fields[1].kind, TOI_FIELD_PASSWORD);
    TT_CHECK_EQ(f.fields[2].kind, TOI_FIELD_SELECT);
    TT_CHECK_EQ(f.fields[3].kind, TOI_FIELD_CONFIRM);
    TT_CHECK_EQ(sel, 1); /* the bound values show the initial state at once */
    TT_CHECK(yes);
}

TEST(a_form_holds_at_most_max_fields)
{
    ToiForm f;
    char bufs[TOI_MAX_FIELDS + 1][4];
    char guard[8] = "keep";
    ToiTextSpec spec = {"x", NULL, NULL, 8, 0, NULL};
    int i;

    new_form(&f);
    for (i = 0; i < TOI_MAX_FIELDS; i++) {
        TT_CHECK_EQ(add_text(&f, bufs[i], sizeof bufs[i], "F"), i);
    }
    spec.buf = guard;
    TT_CHECK_EQ(toi_form_add_text(&f, &spec), TOI_ERR_FULL);
    TT_CHECK_STR(guard, "keep"); /* a full form never touches the new buffer */
    TT_CHECK_EQ(toi_form_field_count(&f), TOI_MAX_FIELDS);
}

TEST(null_and_bad_arguments_are_rejected)
{
    ToiForm f;
    char buf[8];
    int sel = 0;
    bool yes = false;
    ToiTextSpec t = {"L", NULL, buf, sizeof buf, 0, NULL};
    ToiSelectSpec s = {"L", k_opts, 3, -1, 0, &sel};
    ToiConfirmSpec c = {"L", false, &yes};

    new_form(&f);
    TT_CHECK_EQ(toi_form_add_text(NULL, &t), TOI_ERR_ARG);
    TT_CHECK_EQ(toi_form_add_text(&f, NULL), TOI_ERR_ARG);
    TT_CHECK_EQ(toi_form_add_password(NULL, &t), TOI_ERR_ARG);
    TT_CHECK_EQ(toi_form_add_select(NULL, &s), TOI_ERR_ARG);
    TT_CHECK_EQ(toi_form_add_select(&f, NULL), TOI_ERR_ARG);
    TT_CHECK_EQ(toi_form_add_confirm(NULL, &c), TOI_ERR_ARG);
    TT_CHECK_EQ(toi_form_add_confirm(&f, NULL), TOI_ERR_ARG);
    s.options = NULL;
    TT_CHECK_EQ(toi_form_add_select(&f, &s), TOI_ERR_ARG);
    s.options = k_opts;
    s.out = NULL;
    TT_CHECK_EQ(toi_form_add_select(&f, &s), TOI_ERR_ARG);
    c.out = NULL;
    TT_CHECK_EQ(toi_form_add_confirm(&f, &c), TOI_ERR_ARG);
    TT_CHECK_EQ(toi_form_field_count(&f), 0);
}

TEST(select_specs_are_range_checked)
{
    ToiForm f;
    int sel = 0;
    ToiSelectSpec s = {"L", k_opts, 3, -1, 0, &sel};

    new_form(&f);
    s.count = 0;
    TT_CHECK_EQ(toi_form_add_select(&f, &s), TOI_ERR_ARG);
    s.count = -1;
    TT_CHECK_EQ(toi_form_add_select(&f, &s), TOI_ERR_ARG);
    s.count = TOI_SELECT_MAX_OPTIONS + 1;
    TT_CHECK_EQ(toi_form_add_select(&f, &s), TOI_ERR_ARG);
    s.count = 3;
    s.initial = -2;
    TT_CHECK_EQ(toi_form_add_select(&f, &s), TOI_ERR_ARG);
    s.initial = 3; /* one past the last option */
    TT_CHECK_EQ(toi_form_add_select(&f, &s), TOI_ERR_ARG);
    s.initial = 2;
    s.visible_rows = -1;
    TT_CHECK_EQ(toi_form_add_select(&f, &s), TOI_ERR_ARG);
    s.visible_rows = TOI_SELECT_MAX_VISIBLE + 1;
    TT_CHECK_EQ(toi_form_add_select(&f, &s), TOI_ERR_ARG);
    s.visible_rows = TOI_SELECT_MAX_VISIBLE;
    TT_CHECK_EQ(toi_form_add_select(&f, &s), 0);
}

TEST(a_failed_add_leaves_the_form_and_the_buffer_alone)
{
    ToiForm f;
    ToiForm before;
    char a[8];
    char keep[8] = "keep";
    ToiTextSpec bad = {"B", NULL, keep, 1, 0, NULL}; /* cap too small */
    ToiTextSpec toolong = {"B", NULL, keep, sizeof keep, 0, "abcdefgh"}; /* does not fit */

    new_form(&f);
    add_text(&f, a, sizeof a, "A");
    memcpy(&before, &f, sizeof f);
    TT_CHECK_EQ(toi_form_add_text(&f, &bad), TOI_ERR_ARG);
    TT_CHECK_STR(keep, "keep");
    TT_CHECK(memcmp(&before, &f, sizeof f) == 0);
    TT_CHECK_EQ(toi_form_add_text(&f, &toolong), TOI_ERR_BUFFER);
    TT_CHECK(memcmp(&before, &f, sizeof f) == 0); /* no half-added field */
}

TEST(adding_needs_an_initialized_running_form)
{
    ToiForm f;
    ToiForm zero;
    char a[8];
    char b[8];
    ToiTextSpec spec = {"B", NULL, b, sizeof b, 0, NULL};

    memset(&zero, 0, sizeof zero);
    TT_CHECK_EQ(toi_form_add_text(&zero, &spec), TOI_ERR_STATE); /* never initialized */
    new_form(&f);
    add_text(&f, a, sizeof a, "A");
    keys(&f, "esc");
    TT_CHECK_EQ(f.status, TOI_STATUS_CANCELLED);
    TT_CHECK_EQ(toi_form_add_text(&f, &spec), TOI_ERR_STATE); /* finished */
    TT_CHECK_EQ(toi_form_field_count(&f), 1);
}

TEST(init_again_drops_the_fields)
{
    ToiForm f;
    char a[8];
    char b[8];

    new_form(&f);
    add_text(&f, a, sizeof a, "A");
    add_text(&f, b, sizeof b, "B");
    keys(&f, "tab");
    TT_CHECK_EQ(toi_form_focused(&f), 1);
    new_form(&f);
    TT_CHECK_EQ(toi_form_field_count(&f), 0);
    TT_CHECK_EQ(f.focus, 0);
    TT_CHECK_EQ(add_text(&f, a, sizeof a, "A2"), 0);
    TT_CHECK_STR(f.fields[0].label, "A2");
}

TEST(init_text_is_init_plus_one_text_field)
{
    ToiForm f;
    char buf[16];
    ToiTextSpec spec = {"Name", "ph", buf, sizeof buf, 0, "hi"};

    TT_CHECK_EQ(toi_form_init_text(&f, &spec), TOI_OK);
    TT_CHECK_EQ(toi_form_field_count(&f), 1);
    TT_CHECK_EQ(toi_form_focused(&f), 0);
    TT_CHECK_STR(buf, "hi");
    TT_CHECK_STR(f.fields[0].label, "Name");
    TT_CHECK_STR(f.fields[0].placeholder, "ph");
    TT_CHECK_EQ(toi_form_add_text(&f, &spec), 1); /* a one-field form can grow */
}

TEST(a_form_can_be_copied_by_value)
{
    ToiForm f;
    ToiForm copy;
    char a[16];
    int sel = -1;
    bool yes = false;

    new_form(&f);
    add_text(&f, a, sizeof a, "A");
    add_select(&f, "S", k_opts, 3, -1, 0, &sel);
    add_confirm(&f, "C", false, &yes);
    copy = f; /* no pointer into the struct itself: the copy is a working form */
    keys(&copy, "type:xy tab down");
    TT_CHECK_STR(a, "xy"); /* the buffer is the caller's, shared by both */
    TT_CHECK_EQ(sel, 1);
    TT_CHECK_EQ(copy.focus, 1);
    TT_CHECK_EQ(f.focus, 0); /* the original did not move */
    TT_CHECK_EQ(f.fields[1].list.cursor, 0);
}

TEST(labels_of_every_kind_are_sanitized_copies)
{
    ToiForm f;
    char a[8];
    int sel = 0;
    bool yes = false;
    char label[] = "L\x1b[31m\tx";

    new_form(&f);
    add_text(&f, a, sizeof a, label);
    add_select(&f, label, k_opts, 3, -1, 0, &sel);
    add_confirm(&f, label, false, &yes);
    TT_CHECK_STR(f.fields[0].label, "L[31m x");
    TT_CHECK_STR(f.fields[1].label, "L[31m x");
    TT_CHECK_STR(f.fields[2].label, "L[31m x");
    label[0] = 'Z';
    TT_CHECK_EQ(f.fields[2].label[0], 'L');
}

TEST(field_accessors_tolerate_null)
{
    TT_CHECK_EQ(toi_form_field_count(NULL), 0);
    TT_CHECK_EQ(toi_form_focused(NULL), -1);
    TT_CHECK_EQ(toi_form_focus(NULL, 0), TOI_ERR_ARG);
    TT_CHECK(toi_form_error(NULL, 0) == NULL);
    toi_form_wipe(NULL);
    toi_form_reset(NULL);
}

int main(int argc, char **argv)
{
    static const tt_case cases[] = {
        TT_CASE(init_gives_an_empty_running_form),
        TT_CASE(add_returns_consecutive_indexes_and_the_first_field_has_the_focus),
        TT_CASE(all_four_field_kinds_live_in_one_form),
        TT_CASE(a_form_holds_at_most_max_fields),
        TT_CASE(null_and_bad_arguments_are_rejected),
        TT_CASE(select_specs_are_range_checked),
        TT_CASE(a_failed_add_leaves_the_form_and_the_buffer_alone),
        TT_CASE(adding_needs_an_initialized_running_form),
        TT_CASE(init_again_drops_the_fields),
        TT_CASE(init_text_is_init_plus_one_text_field),
        TT_CASE(a_form_can_be_copied_by_value),
        TT_CASE(labels_of_every_kind_are_sanitized_copies),
        TT_CASE(field_accessors_tolerate_null),
    };
    return tt_main("test_form_build", cases, sizeof cases / sizeof cases[0], argc, argv);
}
