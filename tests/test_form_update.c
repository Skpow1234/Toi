/* toi_form_update: the text field state machine, driven by scripted messages (chakai_fake). */
#include <toi/toi.h>

#include "toi_test.h"

#define EACUTE "\xC3\xA9"
#define NICHI  "\xE6\x97\xA5"

static CfRun g_run; /* 64 KB: static keeps the stack small */

static void plain_update(void *model, const ChakaiMsg *msg, ChakaiCmd *out)
{
    toi_form_update((ToiForm *)model, msg, out);
}

/* Feed `script` to the form (bare toi_form_update, no program wrapper). */
static void feed(ToiForm *f, const char *script)
{
    ChakaiProgram p = {f, NULL, plain_update, NULL, NULL};

    cf_start(&g_run, &p, 80, 24, IRODORI_COLOR_NONE);
    TT_CHECK(cf_script(&g_run, script) >= 0);
}

static void make(ToiForm *f, char *buf, size_t cap, int max_chars)
{
    ToiTextSpec spec = {"Label", NULL, NULL, 0, 0, NULL};

    spec.buf = buf;
    spec.cap = cap;
    spec.max_chars = max_chars;
    TT_CHECK_EQ(toi_form_init_text(f, &spec), TOI_OK);
}

TEST(typing_inserts_text_and_keeps_running)
{
    ToiForm f;
    char buf[32];

    make(&f, buf, sizeof buf, 0);
    feed(&f, "type:hello");
    TT_CHECK_STR(buf, "hello");
    TT_CHECK_EQ(f.status, TOI_STATUS_RUNNING);
    TT_CHECK(f.fields[0].input.focused);
}

TEST(enter_submits_and_the_text_stays_in_the_buffer)
{
    ToiForm f;
    char buf[32];
    ToiResult r;

    make(&f, buf, sizeof buf, 0);
    feed(&f, "type:ok enter");
    TT_CHECK_EQ(f.status, TOI_STATUS_SUBMITTED);
    TT_CHECK_STR(buf, "ok");
    TT_CHECK(toi_form_finished(&f, &r) && r.ok);
    TT_CHECK(!f.fields[0].input.focused); /* a finished form shows no caret */
}

TEST(enter_on_an_empty_field_is_a_valid_submit)
{
    ToiForm f;
    char buf[8];

    make(&f, buf, sizeof buf, 0);
    feed(&f, "enter");
    TT_CHECK_EQ(f.status, TOI_STATUS_SUBMITTED);
    TT_CHECK_STR(buf, "");
}

TEST(esc_cancels_and_wipes_the_whole_buffer)
{
    ToiForm f;
    char buf[16];
    size_t i;

    memset(buf, 0x5A, sizeof buf); /* stale bytes after the future NUL must go too */
    make(&f, buf, sizeof buf, 0);
    feed(&f, "type:secret esc");
    TT_CHECK_EQ(f.status, TOI_STATUS_CANCELLED);
    for (i = 0; i < sizeof buf; i++) {
        TT_CHECK_EQ(buf[i], 0);
    }
}

TEST(ctrl_c_cancels_like_esc)
{
    ToiForm f;
    char buf[16];

    make(&f, buf, sizeof buf, 0);
    feed(&f, "type:abc ctrl+c");
    TT_CHECK_EQ(f.status, TOI_STATUS_CANCELLED);
    TT_CHECK_STR(buf, "");
    make(&f, buf, sizeof buf, 0);
    feed(&f, "type:abc ctrl+C"); /* the shifted letter too */
    TT_CHECK_EQ(f.status, TOI_STATUS_CANCELLED);
    make(&f, buf, sizeof buf, 0);
    feed(&f, "type:abc alt+ctrl+c");
    TT_CHECK_EQ(f.status, TOI_STATUS_RUNNING); /* an Alt-modified Ctrl+C is not the cancel key */
    TT_CHECK_STR(buf, "abc");
}

TEST(editing_keys_come_from_the_ishidatami_input)
{
    ToiForm f;
    char buf[32];

    make(&f, buf, sizeof buf, 0);
    feed(&f, "type:hello home del end type:! left left bs");
    /* hello -> ello -> ello! -> caret between "ell" and "o!" -> backspace removes the second l */
    TT_CHECK_STR(buf, "elo!");
    feed(&f, "ctrl+u");
    TT_CHECK_STR(buf, "o!"); /* the caret was after "el": Ctrl+U deleted everything before it */
}

TEST(max_chars_and_cap_drop_extra_input)
{
    ToiForm f;
    char buf[32];
    char small[4];

    make(&f, buf, sizeof buf, 3);
    feed(&f, "type:abcdef");
    TT_CHECK_STR(buf, "abc");
    make(&f, small, sizeof small, 0); /* cap 4: three bytes of text */
    feed(&f, "type:abcdef");
    TT_CHECK_STR(small, "abc");
    TT_CHECK_EQ(f.status, TOI_STATUS_RUNNING);
}

TEST(utf8_text_is_typed_and_deleted_by_character)
{
    ToiForm f;
    char buf[32];

    make(&f, buf, sizeof buf, 0);
    feed(&f, "type:caf" EACUTE NICHI);
    TT_CHECK_STR(buf, "caf" EACUTE NICHI);
    feed(&f, "bs bs");
    TT_CHECK_STR(buf, "caf");
}

TEST(nothing_changes_after_the_form_finished)
{
    ToiForm f;
    char buf[32];

    make(&f, buf, sizeof buf, 0);
    feed(&f, "type:done enter type:more esc bs");
    TT_CHECK_EQ(f.status, TOI_STATUS_SUBMITTED); /* Esc after Enter does not turn it into a cancel */
    TT_CHECK_STR(buf, "done");
    TT_CHECK_EQ(g_run.last_cmd, CHAKAI_CMD_NONE);
}

TEST(cancel_is_final_too)
{
    ToiForm f;
    char buf[32];

    make(&f, buf, sizeof buf, 0);
    feed(&f, "type:a esc type:b enter");
    TT_CHECK_EQ(f.status, TOI_STATUS_CANCELLED);
    TT_CHECK_STR(buf, "");
}

TEST(unrelated_messages_are_ignored)
{
    ToiForm f;
    char buf[32];

    make(&f, buf, sizeof buf, 0);
    feed(&f, "type:ab tick:3 tab up down f5 pgup alt+x");
    TT_CHECK_STR(buf, "ab");
    TT_CHECK_EQ(f.status, TOI_STATUS_RUNNING);
}

TEST(update_never_asks_chakai_to_quit)
{
    ToiForm f;
    char buf[8];

    make(&f, buf, sizeof buf, 0);
    feed(&f, "enter");
    TT_CHECK_EQ(f.status, TOI_STATUS_SUBMITTED);
    TT_CHECK_EQ(g_run.last_cmd, CHAKAI_CMD_NONE); /* embedding code decides what to do next */
    TT_CHECK(!g_run.quit);
}

TEST(null_and_uninitialized_arguments_are_safe)
{
    ToiForm f;
    ToiForm zero;
    char buf[8];
    ChakaiMsg msg = cf_char('a', 0);
    ChakaiCmd cmd;

    make(&f, buf, sizeof buf, 0);
    memset(&cmd, 0xFF, sizeof cmd);
    toi_form_update(NULL, &msg, &cmd);
    TT_CHECK_EQ(cmd.type, CHAKAI_CMD_NONE); /* the command is set to none even when nothing is done */
    toi_form_update(&f, NULL, &cmd);
    toi_form_update(&f, &msg, NULL);
    TT_CHECK_STR(buf, "a"); /* only the call with a form, a message and no command typed */
    memset(&zero, 0, sizeof zero);
    toi_form_update(&zero, &msg, &cmd); /* an uninitialized form is ignored */
    TT_CHECK_EQ(zero.status, TOI_STATUS_RUNNING);
}

TEST(resize_messages_record_the_size)
{
    ToiForm f;
    char buf[8];

    make(&f, buf, sizeof buf, 0);
    feed(&f, "resize:100x30");
    TT_CHECK(f.cols == 100 && f.rows == 30);
    TT_CHECK_EQ(f.fields[0].input.width, 98); /* the field leaves room for the "> " prompt */
    feed(&f, "resize:2x1");
    TT_CHECK(f.cols == 2 && f.rows == 1);
    TT_CHECK_EQ(f.fields[0].input.width, 2); /* too narrow for a prompt: the field gets all of it */
    feed(&f, "resize:5000x5000");
    TT_CHECK(f.cols == TOI_MAX_VIEW_WIDTH && f.rows == TOI_MAX_VIEW_HEIGHT);
    feed(&f, "resize:0x0");
    TT_CHECK(f.cols == 0 && f.fields[0].input.width == 0);
    TT_CHECK_EQ(f.status, TOI_STATUS_RUNNING);
}

int main(int argc, char **argv)
{
    static const tt_case cases[] = {
        TT_CASE(typing_inserts_text_and_keeps_running),
        TT_CASE(enter_submits_and_the_text_stays_in_the_buffer),
        TT_CASE(enter_on_an_empty_field_is_a_valid_submit),
        TT_CASE(esc_cancels_and_wipes_the_whole_buffer),
        TT_CASE(ctrl_c_cancels_like_esc),
        TT_CASE(editing_keys_come_from_the_ishidatami_input),
        TT_CASE(max_chars_and_cap_drop_extra_input),
        TT_CASE(utf8_text_is_typed_and_deleted_by_character),
        TT_CASE(nothing_changes_after_the_form_finished),
        TT_CASE(cancel_is_final_too),
        TT_CASE(unrelated_messages_are_ignored),
        TT_CASE(update_never_asks_chakai_to_quit),
        TT_CASE(null_and_uninitialized_arguments_are_safe),
        TT_CASE(resize_messages_record_the_size),
    };
    return tt_main("test_form_update", cases, sizeof cases / sizeof cases[0], argc, argv);
}
