/* The documented keymap (docs/keymap.md), checked key by key. (M3) */
#include <toi/toi.h>

#include "toi_test.h"
#include "form_helpers.h"

static const char *const k_opts[] = {"Red", "Green", "Blue", "Cyan"};

static char g_a[16];
static char g_b[16];
static int g_sel;
static bool g_yes;

/* text, select, confirm, text */
static void four(ToiForm *f)
{
    new_form(f);
    add_text(f, g_a, sizeof g_a, "A");
    add_select(f, "S", k_opts, 4, -1, 4, &g_sel);
    add_confirm(f, "C", false, &g_yes);
    add_text(f, g_b, sizeof g_b, "B");
}

TEST(every_field_kind_tab_and_shift_tab_move_the_focus)
{
    ToiForm f;
    int i;

    four(&f);
    for (i = 1; i < 4; i++) {
        keys(&f, "tab");
        TT_CHECK_EQ(toi_form_focused(&f), i);
    }
    for (i = 2; i >= 0; i--) {
        keys(&f, "shift+tab");
        TT_CHECK_EQ(toi_form_focused(&f), i);
    }
}

TEST(up_and_down_move_the_focus_except_inside_a_select)
{
    ToiForm f;

    four(&f);
    keys(&f, "down");
    TT_CHECK_EQ(toi_form_focused(&f), 1);
    keys(&f, "down down");
    TT_CHECK_EQ(toi_form_focused(&f), 1); /* the select used them for its options */
    TT_CHECK_EQ(g_sel, 2);
    keys(&f, "tab up");
    TT_CHECK_EQ(toi_form_focused(&f), 1); /* from the confirm, Up goes back to the select */
    keys(&f, "tab tab up");
    TT_CHECK_EQ(toi_form_focused(&f), 2);
}

TEST(modified_navigation_keys_are_ignored)
{
    ToiForm f;

    four(&f);
    keys(&f, "ctrl+tab alt+tab ctrl+down alt+up");
    TT_CHECK_EQ(toi_form_focused(&f), 0);
    TT_CHECK_EQ(f.status, TOI_STATUS_RUNNING);
}

TEST(esc_and_ctrl_c_cancel_everywhere_and_modified_esc_does_not)
{
    ToiForm f;
    int i;

    for (i = 0; i < 4; i++) {
        four(&f);
        toi_form_focus(&f, i);
        keys(&f, "esc");
        TT_CHECK_EQ(f.status, TOI_STATUS_CANCELLED);
        four(&f);
        toi_form_focus(&f, i);
        keys(&f, "ctrl+c");
        TT_CHECK_EQ(f.status, TOI_STATUS_CANCELLED);
    }
    four(&f);
    keys(&f, "alt+esc ctrl+esc alt+c ctrl+d");
    TT_CHECK_EQ(f.status, TOI_STATUS_RUNNING);
}

TEST(text_editing_keys)
{
    ToiForm f;

    four(&f);
    keys(&f, "type:hello left left");
    keys(&f, "bs");
    TT_CHECK_STR(g_a, "helo");
    keys(&f, "del");
    TT_CHECK_STR(g_a, "heo");
    keys(&f, "home type:>");
    TT_CHECK_STR(g_a, ">heo");
    keys(&f, "end type:<");
    TT_CHECK_STR(g_a, ">heo<");
    keys(&f, "ctrl+u");
    TT_CHECK_STR(g_a, "");
}

TEST(select_keys)
{
    ToiForm f;

    four(&f);
    keys(&f, "tab j"); /* the highlight starts on the first option; j moves it */
    TT_CHECK_EQ(g_sel, 1);
    keys(&f, "j");
    TT_CHECK_EQ(g_sel, 2);
    keys(&f, "k");
    TT_CHECK_EQ(g_sel, 1);
    keys(&f, "end");
    TT_CHECK_EQ(g_sel, 3);
    keys(&f, "home");
    TT_CHECK_EQ(g_sel, 0);
    keys(&f, "pgdn");
    TT_CHECK_EQ(g_sel, 3);
    keys(&f, "pgup");
    TT_CHECK_EQ(g_sel, 0);
    keys(&f, "down down up");
    TT_CHECK_EQ(g_sel, 1);
}

TEST(confirm_keys)
{
    ToiForm f;

    four(&f);
    keys(&f, "tab tab y");
    TT_CHECK(g_yes);
    keys(&f, "n");
    TT_CHECK(!g_yes);
    keys(&f, "left");
    TT_CHECK(g_yes);
    keys(&f, "right");
    TT_CHECK(!g_yes);
    keys(&f, "Y");
    TT_CHECK(g_yes);
    keys(&f, "N");
    TT_CHECK(!g_yes);
}

TEST(enter_moves_on_from_every_field_and_submits_on_the_last)
{
    ToiForm f;

    four(&f);
    keys(&f, "enter");
    TT_CHECK_EQ(toi_form_focused(&f), 1);
    keys(&f, "enter");
    TT_CHECK_EQ(toi_form_focused(&f), 2);
    keys(&f, "enter");
    TT_CHECK_EQ(toi_form_focused(&f), 3);
    TT_CHECK_EQ(f.status, TOI_STATUS_RUNNING);
    keys(&f, "enter");
    TT_CHECK_EQ(f.status, TOI_STATUS_SUBMITTED);
}

TEST(a_single_field_form_keeps_tab_for_the_widget)
{
    ToiForm f;
    int sel = 0;
    char a[8];

    new_form(&f);
    add_text(&f, a, sizeof a, "A");
    keys(&f, "tab shift+tab down up");
    TT_CHECK_EQ(toi_form_focused(&f), 0);
    TT_CHECK_STR(a, ""); /* a text field does nothing with them */
    new_form(&f);
    add_select(&f, "S", k_opts, 4, -1, 4, &sel);
    keys(&f, "tab"); /* nothing to move to, and a select ignores Tab */
    TT_CHECK_EQ(sel, -1);
}

TEST(unknown_keys_and_other_messages_are_ignored)
{
    ToiForm f;
    ChakaiMsg m;
    ChakaiCmd cmd;

    four(&f);
    keys(&f, "f5 pgup pgdn space ctrl+z alt+x");
    TT_CHECK_EQ(f.status, TOI_STATUS_RUNNING);
    TT_CHECK_EQ(toi_form_focused(&f), 0);
    memset(&m, 0, sizeof m);
    m.type = CHAKAI_MSG_TICK;
    toi_form_update(&f, &m, &cmd);
    TT_CHECK_EQ(cmd.type, CHAKAI_CMD_NONE);
    TT_CHECK_EQ(f.status, TOI_STATUS_RUNNING);
}

int main(int argc, char **argv)
{
    static const tt_case cases[] = {
        TT_CASE(every_field_kind_tab_and_shift_tab_move_the_focus),
        TT_CASE(up_and_down_move_the_focus_except_inside_a_select),
        TT_CASE(modified_navigation_keys_are_ignored),
        TT_CASE(esc_and_ctrl_c_cancel_everywhere_and_modified_esc_does_not),
        TT_CASE(text_editing_keys),
        TT_CASE(select_keys),
        TT_CASE(confirm_keys),
        TT_CASE(enter_moves_on_from_every_field_and_submits_on_the_last),
        TT_CASE(a_single_field_form_keeps_tab_for_the_widget),
        TT_CASE(unknown_keys_and_other_messages_are_ignored),
    };
    return tt_main("test_keymap", cases, sizeof cases / sizeof cases[0], argc, argv);
}
