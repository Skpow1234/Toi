/* toi_program_init / toi_form_view: the form as a whole Chakai program, driven by chakai_fake. */
#include <toi/toi.h>

#include "toi_test.h"

#define ELLIPSIS "\xE2\x80\xA6"

static CfRun g_run;
static ToiForm g_form;
static char g_buf[64];

static ChakaiProgram start(int cols, int rows, irodori_color_level level, const char *label)
{
    ChakaiProgram p;
    ToiTextSpec spec = {NULL, "type", g_buf, sizeof g_buf, 0, NULL};

    spec.label = label;
    TT_CHECK_EQ(toi_form_init_text(&g_form, &spec), TOI_OK);
    TT_CHECK_EQ(toi_program_init(&p, &g_form), TOI_OK);
    cf_start(&g_run, &p, cols, rows, level);
    return p;
}

TEST(program_init_fills_the_callbacks_and_rejects_null)
{
    ChakaiProgram p;
    ToiForm f;
    char buf[8];
    ToiTextSpec spec = {NULL, NULL, buf, sizeof buf, 0, NULL};

    TT_CHECK_EQ(toi_form_init_text(&f, &spec), TOI_OK);
    TT_CHECK_EQ(toi_program_init(&p, &f), TOI_OK);
    TT_CHECK(p.model == &f && p.update != NULL && p.view != NULL);
    TT_CHECK(p.init == NULL && p.free_model == NULL); /* the caller keeps ownership of the form */
    TT_CHECK_EQ(toi_program_init(NULL, &f), TOI_ERR_ARG);
    TT_CHECK_EQ(toi_program_init(&p, NULL), TOI_ERR_ARG);
}

TEST(the_first_frame_is_drawn_before_any_message)
{
    start(60, 10, IRODORI_COLOR_NONE, "Your name");
    TT_CHECK_EQ(g_run.frames, 1);
    TT_CHECK_EQ(g_run.view_err, 0);
    TT_CHECK(strstr(g_run.frame, ESC "[1;1HYour name") != NULL);
    TT_CHECK(strstr(g_run.frame, "Enter submit  Esc cancel") != NULL);
    TT_CHECK(strstr(g_run.frame, "type") != NULL); /* the placeholder */
    TT_CHECK(g_run.frame_len == strlen(g_run.frame));
}

TEST(the_view_tells_the_field_the_size_without_a_resize_message)
{
    start(60, 10, IRODORI_COLOR_NONE, "L");
    TT_CHECK(g_form.cols == 60 && g_form.rows == 10);
    TT_CHECK_EQ(g_form.fields[0].input.width, 58);
}

TEST(typing_redraws_and_does_not_quit)
{
    start(60, 10, IRODORI_COLOR_NONE, "L");
    TT_CHECK(cf_script(&g_run, "type:hi") == 2);
    TT_CHECK_EQ(g_run.frames, 3);
    TT_CHECK(!g_run.quit);
    TT_CHECK_EQ(g_run.last_cmd, CHAKAI_CMD_NONE);
    TT_CHECK(strstr(g_run.frame, ESC "[2;3Hhi") != NULL);
    TT_CHECK(strstr(g_run.frame, "type") == NULL); /* the placeholder is gone */
}

TEST(enter_returns_quit_and_no_frame_follows)
{
    ToiResult r;

    start(60, 10, IRODORI_COLOR_NONE, "L");
    TT_CHECK(cf_script(&g_run, "type:ok") == 2);
    TT_CHECK_EQ(g_run.frames, 3);
    TT_CHECK(cf_script(&g_run, "enter") == 1);
    TT_CHECK(g_run.quit);
    TT_CHECK_EQ(g_run.last_cmd, CHAKAI_CMD_QUIT);
    TT_CHECK_EQ(g_run.frames, 3); /* like Chakai: no frame after the quit command */
    TT_CHECK(toi_form_finished(&g_form, &r) && r.ok);
    TT_CHECK_STR(r.value, "ok");
}

TEST(esc_and_ctrl_c_quit_with_a_cancelled_form)
{
    ToiResult r;

    start(60, 10, IRODORI_COLOR_NONE, "L");
    cf_script(&g_run, "type:x esc");
    TT_CHECK(g_run.quit && g_run.last_cmd == CHAKAI_CMD_QUIT);
    TT_CHECK(toi_form_finished(&g_form, &r) && !r.ok);
    TT_CHECK_EQ(r.status, TOI_STATUS_CANCELLED);
    start(60, 10, IRODORI_COLOR_NONE, "L");
    cf_script(&g_run, "type:x ctrl+c");
    TT_CHECK(g_run.quit && g_run.last_cmd == CHAKAI_CMD_QUIT);
    TT_CHECK_EQ(g_form.status, TOI_STATUS_CANCELLED);
    TT_CHECK_STR(g_buf, "");
}

TEST(messages_after_the_quit_are_not_delivered)
{
    start(60, 10, IRODORI_COLOR_NONE, "L");
    cf_script(&g_run, "type:ab enter type:cd esc");
    TT_CHECK_EQ(g_run.dropped, 3);
    TT_CHECK_EQ(g_run.updates, 3); /* a, b, enter */
    TT_CHECK_STR(g_buf, "ab");
    TT_CHECK_EQ(g_form.status, TOI_STATUS_SUBMITTED);
}

TEST(a_resize_message_lays_the_frame_out_again)
{
    start(60, 10, IRODORI_COLOR_NONE, "A fairly long label for a narrow terminal");
    TT_CHECK(strstr(g_run.frame, "A fairly long label for a narrow terminal") != NULL);
    cf_script(&g_run, "resize:20x10");
    TT_CHECK(g_form.cols == 20 && g_form.rows == 10);
    TT_CHECK(strstr(g_run.frame, "narrow terminal") == NULL);
    TT_CHECK(strstr(g_run.frame, ESC "[1;1HA fairly long label" ELLIPSIS) != NULL); /* 19 + 1 = 20 columns */
    cf_script(&g_run, "resize:60x10");
    TT_CHECK(strstr(g_run.frame, "A fairly long label for a narrow terminal") != NULL);
    TT_CHECK_EQ(g_run.frames, 3);
}

TEST(the_color_level_comes_from_the_chakai_view)
{
    start(60, 10, IRODORI_COLOR_TRUE, "Name");
    TT_CHECK(strstr(g_run.frame, ESC "[1mName ") != NULL);
    start(60, 10, IRODORI_COLOR_NONE, "Name");
    TT_CHECK(strstr(g_run.frame, ESC "[") != NULL && strstr(g_run.frame, ESC "[0m") == NULL);
    TT_CHECK(strstr(g_run.frame, ESC "[1;1HName") != NULL);
}

TEST(view_adapter_checks_its_arguments_and_appends_to_the_frame)
{
    char out[8192];
    int n;

    start(60, 10, IRODORI_COLOR_NONE, "L");
    TT_CHECK_EQ(toi_form_view(NULL, NULL), TOI_ERR_ARG);
    /* toi_form_view equals toi_form_render for the size and color level the view reports */
    n = toi_form_render(&g_form, 60, 10, IRODORI_COLOR_NONE, out, sizeof out);
    TT_CHECK(n > 0);
    TT_CHECK_STR(g_run.frame, out);
}

TEST(update_forwards_a_missing_command_slot_safely)
{
    ChakaiProgram p = start(60, 10, IRODORI_COLOR_NONE, "L");
    ChakaiMsg enter = cf_key(KUCHI_KEY_ENTER, 0);

    p.update(p.model, &enter, NULL); /* Chakai always passes a slot; NULL must not crash */
    TT_CHECK_EQ(g_form.status, TOI_STATUS_SUBMITTED);
}

static ChakaiProgram start_signup(int cols, int rows, irodori_color_level level)
{
    static char user[16];
    static char pass[16];
    static int plan;
    static bool terms;
    static const char *const plans[] = {"Free", "Pro"};
    ChakaiProgram p;
    ToiTextSpec us = {"User", NULL, user, sizeof user, 0, NULL};
    ToiTextSpec ps = {"Password", NULL, pass, sizeof pass, 0, NULL};
    ToiSelectSpec sl = {"Plan", plans, 2, -1, 2, &plan};
    ToiConfirmSpec cf = {"Terms?", false, &terms};
    ToiRules need = {true, 0};
    ToiRules need_4 = {true, 4};

    TT_CHECK_EQ(toi_form_init(&g_form), TOI_OK);
    TT_CHECK_EQ(toi_form_set_rules(&g_form, toi_form_add_text(&g_form, &us), &need), TOI_OK);
    TT_CHECK_EQ(toi_form_set_rules(&g_form, toi_form_add_password(&g_form, &ps), &need_4), TOI_OK);
    TT_CHECK_EQ(toi_form_set_rules(&g_form, toi_form_add_select(&g_form, &sl), &need), TOI_OK);
    TT_CHECK_EQ(toi_form_set_rules(&g_form, toi_form_add_confirm(&g_form, &cf), &need), TOI_OK);
    TT_CHECK_EQ(toi_program_init(&p, &g_form), TOI_OK);
    cf_start(&g_run, &p, cols, rows, level);
    return p;
}

TEST(a_multi_field_program_submits_and_quits_on_the_last_field)
{
    ToiResult r;

    start_signup(60, 20, IRODORI_COLOR_NONE);
    TT_CHECK(cf_script(&g_run, "type:bob tab type:abcd tab down tab y") == 12);
    TT_CHECK(!g_run.quit);
    TT_CHECK(cf_script(&g_run, "enter") == 1);
    TT_CHECK(g_run.quit && g_run.last_cmd == CHAKAI_CMD_QUIT);
    TT_CHECK(toi_form_finished(&g_form, &r) && r.ok);
}

TEST(a_failed_validation_does_not_quit_and_the_frame_shows_the_messages)
{
    start_signup(60, 20, IRODORI_COLOR_NONE);
    TT_CHECK(cf_script(&g_run, "type:bob tab type:ab tab tab y enter") == 10);
    TT_CHECK(!g_run.quit);
    TT_CHECK(strstr(g_run.frame, "Must be at least 4 characters.") != NULL);
    TT_CHECK(strstr(g_run.frame, "Choose one of the options.") != NULL);
    TT_CHECK_EQ(toi_form_focused(&g_form), 1); /* the first invalid field has the focus */
    TT_CHECK_EQ(g_run.view_err, 0);
}

TEST(cancelling_a_multi_field_program_quits_and_wipes_the_password)
{
    ToiResult r;

    start_signup(60, 20, IRODORI_COLOR_NONE);
    TT_CHECK(cf_script(&g_run, "type:bob tab type:abcd esc") == 9);
    TT_CHECK(g_run.quit);
    TT_CHECK(toi_form_finished(&g_form, &r) && r.status == TOI_STATUS_CANCELLED);
    TT_CHECK_EQ(g_form.fields[1].input.buf[0], 0);
    TT_CHECK(strstr(g_run.frame, "abcd") == NULL);
}

TEST(the_password_is_never_in_a_frame_of_the_program)
{
    start_signup(60, 20, IRODORI_COLOR_16);
    TT_CHECK(cf_script(&g_run, "tab type:hunter2") == 8);
    TT_CHECK(strstr(g_run.frame, "hunter2") == NULL);
    TT_CHECK(strstr(g_run.frame, "*******") != NULL);
}

TEST(a_resize_relays_a_multi_field_form_out_and_keeps_the_frame_whole)
{
    start_signup(60, 20, IRODORI_COLOR_NONE);
    TT_CHECK(cf_script(&g_run, "resize:20x6") == 1);
    TT_CHECK(g_form.cols == 20 && g_form.rows == 6);
    TT_CHECK_EQ(g_run.view_err, 0);
    TT_CHECK(strstr(g_run.frame, ESC "[1;1H") != NULL);
    TT_CHECK(cf_script(&g_run, "resize:1x1") == 1);
    TT_CHECK_EQ(g_run.view_err, 0);
    TT_CHECK(cf_script(&g_run, "resize:200x60") == 1);
    TT_CHECK_EQ(g_run.view_err, 0);
}

TEST(a_huge_terminal_with_a_tall_form_is_drawn_narrower_not_dropped)
{
    static const char *const opts[] = {"a", "b", "c", "d", "e", "f", "g", "h"};
    static int sel[TOI_MAX_FIELDS];
    ChakaiProgram p;
    int i;

    TT_CHECK_EQ(toi_form_init(&g_form), TOI_OK);
    for (i = 0; i < TOI_MAX_FIELDS; i++) {
        ToiSelectSpec spec = {"Choice", opts, 8, -1, 8, NULL};

        spec.out = &sel[i];
        TT_CHECK_EQ(toi_form_add_select(&g_form, &spec), i);
    }
    TT_CHECK_EQ(toi_program_init(&p, &g_form), TOI_OK);
    cf_start(&g_run, &p, TOI_MAX_VIEW_WIDTH, TOI_MAX_VIEW_HEIGHT, IRODORI_COLOR_NONE);
    TT_CHECK_EQ(g_run.view_err, 0);
    TT_CHECK(g_run.frame_len > 0);
    TT_CHECK(strstr(g_run.frame, "Choice") != NULL);
}
int main(int argc, char **argv)
{
    static const tt_case cases[] = {
        TT_CASE(program_init_fills_the_callbacks_and_rejects_null),
        TT_CASE(the_first_frame_is_drawn_before_any_message),
        TT_CASE(the_view_tells_the_field_the_size_without_a_resize_message),
        TT_CASE(typing_redraws_and_does_not_quit),
        TT_CASE(enter_returns_quit_and_no_frame_follows),
        TT_CASE(esc_and_ctrl_c_quit_with_a_cancelled_form),
        TT_CASE(messages_after_the_quit_are_not_delivered),
        TT_CASE(a_resize_message_lays_the_frame_out_again),
        TT_CASE(the_color_level_comes_from_the_chakai_view),
        TT_CASE(view_adapter_checks_its_arguments_and_appends_to_the_frame),
        TT_CASE(update_forwards_a_missing_command_slot_safely),
        TT_CASE(a_multi_field_program_submits_and_quits_on_the_last_field),
        TT_CASE(a_failed_validation_does_not_quit_and_the_frame_shows_the_messages),
        TT_CASE(cancelling_a_multi_field_program_quits_and_wipes_the_password),
        TT_CASE(the_password_is_never_in_a_frame_of_the_program),
        TT_CASE(a_resize_relays_a_multi_field_form_out_and_keeps_the_frame_whole),
        TT_CASE(a_huge_terminal_with_a_tall_form_is_drawn_narrower_not_dropped),
    };
    return tt_main("test_program", cases, sizeof cases / sizeof cases[0], argc, argv);
}
