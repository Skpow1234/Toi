/* The password field: masked on screen, wiped on cancel and by toi_form_wipe. (M3) */
#include <toi/toi.h>

#include "toi_test.h"
#include "form_helpers.h"
#include "screen.h"

#define SECRET "hunter2-" EACUTE NICHI "-xyzzy"

/* Is `needle` anywhere in the bytes of `hay`? */
static int contains(const void *hay, size_t hay_len, const char *needle)
{
    const unsigned char *h = (const unsigned char *)hay;
    size_t nl = strlen(needle);
    size_t i;

    for (i = 0; i + nl <= hay_len; i++) {
        if (memcmp(h + i, needle, nl) == 0) {
            return 1;
        }
    }
    return 0;
}

static void only_password(ToiForm *f, char *buf, size_t cap)
{
    new_form(f);
    add_password(f, buf, cap, "Password");
}

TEST(typed_characters_show_as_stars_one_per_character)
{
    ToiForm f;
    char buf[32];

    only_password(&f, buf, sizeof buf);
    keys(&f, "type:abc");
    scr_draw(&f, 40, 6, IRODORI_COLOR_NONE);
    TT_ROWS(g_scr, "Password", "> ***", "", "Enter submit  Esc cancel");
    TT_CHECK(g_scr.cur_r == 1 && g_scr.cur_c == 5); /* the caret is after the third star */
    TT_CHECK_STR(buf, "abc"); /* the buffer holds the real text */
}

TEST(characters_are_counted_not_bytes_or_columns)
{
    ToiForm f;
    char buf[64];
    char row[64];

    only_password(&f, buf, sizeof buf);
    keys(&f, "type:a" EACUTE NICHI);
    scr_draw(&f, 40, 6, IRODORI_COLOR_NONE);
    scr_row(&g_scr, 1, row, sizeof row);
    TT_CHECK_STR(row, "> ***"); /* three characters: one star each, whatever their width or byte length */
    TT_CHECK_EQ(g_scr.cur_c, 5);
}

TEST(the_secret_never_appears_in_any_frame)
{
    ToiForm f;
    char buf[64];
    static char out[8192];
    int level;

    only_password(&f, buf, sizeof buf);
    keys(&f, "type:" SECRET);
    TT_CHECK_STR(buf, SECRET);
    for (level = IRODORI_COLOR_NONE; level <= IRODORI_COLOR_TRUE; level++) {
        TT_CHECK(toi_form_render(&f, 40, 6, (irodori_color_level)level, out, sizeof out) > 0);
        TT_CHECK(!contains(out, strlen(out), "hunter2"));
        TT_CHECK(!contains(out, strlen(out), NICHI));
        TT_CHECK(!contains(out, strlen(out), "xyzzy"));
    }
    /* nor in the frames a running program drew while the secret was typed */
    {
        ChakaiProgram p;
        CfRun run;

        memset(buf, 0, sizeof buf);
        TT_CHECK_EQ(toi_form_init(&f), TOI_OK);
        add_password(&f, buf, sizeof buf, "Password");
        TT_CHECK_EQ(toi_program_init(&p, &f), TOI_OK);
        cf_start(&run, &p, 40, 6, IRODORI_COLOR_NONE);
        (void)cf_script(&run, "type:" SECRET);
        TT_CHECK(!contains(run.frame, run.frame_len, "hunter2"));
        TT_CHECK(contains(run.frame, run.frame_len, "***"));
    }
}

TEST(submit_keeps_the_real_text_in_the_buffer)
{
    ToiForm f;
    char buf[32];
    ToiResult r;

    only_password(&f, buf, sizeof buf);
    keys(&f, "type:s3cret enter");
    TT_CHECK_EQ(f.status, TOI_STATUS_SUBMITTED);
    TT_CHECK(toi_form_finished(&f, &r) && r.ok);
    TT_CHECK(r.value == buf && r.len == 6);
    TT_CHECK_STR(r.value, "s3cret");
    scr_draw(&f, 40, 6, IRODORI_COLOR_NONE);
    TT_ROWS(g_scr, "Password", "> ******", "", "Enter submit  Esc cancel"); /* still masked after submit */
}

TEST(cancel_wipes_the_whole_buffer_stale_bytes_included)
{
    ToiForm f;
    char buf[32];
    size_t i;

    memset(buf, 0x5A, sizeof buf);
    only_password(&f, buf, sizeof buf);
    keys(&f, "type:topsecret esc");
    TT_CHECK_EQ(f.status, TOI_STATUS_CANCELLED);
    for (i = 0; i < sizeof buf; i++) {
        TT_CHECK_EQ(buf[i], 0);
    }
    only_password(&f, buf, sizeof buf);
    keys(&f, "type:topsecret ctrl+c");
    TT_CHECK_EQ(buf[0], 0);
    TT_CHECK(!contains(buf, sizeof buf, "topsecret"));
}

TEST(wipe_zeroes_the_buffer_and_the_form_never_held_a_copy)
{
    ToiForm f;
    char buf[32];
    size_t i;

    only_password(&f, buf, sizeof buf);
    keys(&f, "type:topsecret enter");
    TT_CHECK(contains(buf, sizeof buf, "topsecret"));
    TT_CHECK(!contains(&f, sizeof f, "topsecret")); /* the form struct holds no copy of the text */
    toi_form_wipe(&f);
    for (i = 0; i < sizeof buf; i++) {
        TT_CHECK_EQ(buf[i], 0);
    }
    TT_CHECK_EQ(f.fields[0].input.len, 0);
    TT_CHECK_EQ(f.fields[0].input.cursor, 0);
    TT_CHECK_EQ(f.fields[0].input.scroll, 0);
    TT_CHECK_EQ(f.status, TOI_STATUS_SUBMITTED); /* wiping does not change the status */
}

TEST(rendering_does_not_leave_the_secret_anywhere_but_the_callers_buffer)
{
    ToiForm f;
    char buf[32];
    static char out[4096];

    only_password(&f, buf, sizeof buf);
    keys(&f, "type:topsecret");
    toi_form_render(&f, 40, 6, IRODORI_COLOR_NONE, out, sizeof out);
    TT_CHECK(!contains(&f, sizeof f, "topsecret"));
    TT_CHECK(!contains(out, sizeof out, "topsecret"));
}

TEST(editing_keys_work_on_the_masked_field)
{
    ToiForm f;
    char buf[32];

    only_password(&f, buf, sizeof buf);
    keys(&f, "type:abcdef left left bs");
    TT_CHECK_STR(buf, "abcef");
    keys(&f, "home del");
    TT_CHECK_STR(buf, "bcef");
    keys(&f, "end type:!");
    TT_CHECK_STR(buf, "bcef!");
    keys(&f, "ctrl+u");
    TT_CHECK_STR(buf, "");
    scr_draw(&f, 40, 6, IRODORI_COLOR_NONE);
    TT_CHECK_EQ(g_scr.cur_c, 2); /* back at the start of the (empty) field */
}

TEST(the_caret_follows_the_stars_when_it_is_moved)
{
    ToiForm f;
    char buf[32];

    only_password(&f, buf, sizeof buf);
    keys(&f, "type:a" NICHI "b left");
    scr_draw(&f, 40, 6, IRODORI_COLOR_NONE);
    TT_CHECK_EQ(g_scr.cur_c, 2 + 2); /* before the "b": two stars to the left */
    keys(&f, "home");
    scr_draw(&f, 40, 6, IRODORI_COLOR_NONE);
    TT_CHECK_EQ(g_scr.cur_c, 2);
}

TEST(a_long_password_scrolls_and_keeps_the_caret_in_view)
{
    ToiForm f;
    char buf[64];
    char row[64];

    only_password(&f, buf, sizeof buf);
    keys(&f, "resize:12x6 type:abcdefghijklmno"); /* 15 characters in a 10 column field */
    scr_draw(&f, 12, 6, IRODORI_COLOR_NONE);
    scr_row(&g_scr, 1, row, sizeof row);
    TT_CHECK_STR(row, "> *********"); /* 9 stars and the caret cell */
    TT_CHECK(g_scr.cur_r == 1 && g_scr.cur_c == 11);
    TT_CHECK_EQ(g_scr.overflow, 0);
    keys(&f, "home");
    scr_draw(&f, 12, 6, IRODORI_COLOR_NONE);
    TT_CHECK_EQ(g_scr.cur_c, 2);
}

TEST(max_chars_and_the_buffer_size_limit_a_password)
{
    ToiForm f;
    char buf[32];
    char small[4];
    ToiTextSpec spec = {"P", NULL, buf, sizeof buf, 4, NULL};

    TT_CHECK_EQ(toi_form_init(&f), TOI_OK);
    TT_CHECK_EQ(toi_form_add_password(&f, &spec), 0);
    keys(&f, "type:abcdefgh");
    TT_CHECK_STR(buf, "abcd");
    only_password(&f, small, sizeof small); /* cap 4: three bytes of text */
    keys(&f, "type:abcdef");
    TT_CHECK_STR(small, "abc");
    TT_CHECK_EQ(f.status, TOI_STATUS_RUNNING);
}

TEST(required_and_min_chars_apply_to_a_password)
{
    ToiForm f;
    char buf[32];

    only_password(&f, buf, sizeof buf);
    require(&f, 0, true, 8);
    keys(&f, "enter");
    TT_CHECK_EQ(f.status, TOI_STATUS_RUNNING);
    TT_CHECK_STR(toi_form_error(&f, 0), "This field is required.");
    keys(&f, "type:1234567 enter");
    TT_CHECK_EQ(f.status, TOI_STATUS_RUNNING);
    TT_CHECK_STR(toi_form_error(&f, 0), "Must be at least 8 characters.");
    keys(&f, "type:8 enter");
    TT_CHECK_EQ(f.status, TOI_STATUS_SUBMITTED);
}

TEST(the_placeholder_of_an_empty_password_is_shown_as_written)
{
    ToiForm f;
    char buf[32];
    ToiTextSpec spec = {"Password", "min 8 chars", buf, sizeof buf, 0, NULL};
    char row[64];

    TT_CHECK_EQ(toi_form_init(&f), TOI_OK);
    TT_CHECK_EQ(toi_form_add_password(&f, &spec), 0);
    scr_draw(&f, 40, 6, IRODORI_COLOR_NONE);
    scr_row(&g_scr, 1, row, sizeof row);
    TT_CHECK_STR(row, "> min 8 chars"); /* a placeholder is not a secret */
    keys(&f, "type:x");
    scr_draw(&f, 40, 6, IRODORI_COLOR_NONE);
    scr_row(&g_scr, 1, row, sizeof row);
    TT_CHECK_STR(row, "> *");
}

TEST(only_the_password_is_masked_in_a_form_with_other_fields)
{
    ToiForm f;
    char user[16];
    char pass[16];

    new_form(&f);
    add_text(&f, user, sizeof user, "User");
    add_password(&f, pass, sizeof pass, "Password");
    keys(&f, "type:alice tab type:pw123");
    scr_draw(&f, 60, 10, IRODORI_COLOR_NONE);
    TT_ROWS(g_scr, "  User", "  alice", "", "> Password", "  *****", "", "Tab/Shift+Tab move  Enter submit  Esc cancel");
}

TEST(an_initial_password_value_is_masked_too)
{
    ToiForm f;
    char buf[32];
    ToiTextSpec spec = {"P", NULL, buf, sizeof buf, 0, "preset"};
    char row[64];

    TT_CHECK_EQ(toi_form_init(&f), TOI_OK);
    TT_CHECK_EQ(toi_form_add_password(&f, &spec), 0);
    scr_draw(&f, 40, 6, IRODORI_COLOR_NONE);
    scr_row(&g_scr, 1, row, sizeof row);
    TT_CHECK_STR(row, "> ******");
    TT_CHECK_EQ(g_scr.cur_c, 8);
}

TEST(the_biggest_password_still_renders)
{
    static ToiForm f;
    static char buf[TOI_TEXT_MAX_CAP];
    static char out[16384];
    ToiTextSpec spec = {"P", NULL, buf, sizeof buf, 0, NULL};
    int i;

    memset(buf, 'x', sizeof buf - 1);
    buf[sizeof buf - 1] = '\0';
    TT_CHECK_EQ(toi_form_init(&f), TOI_OK);
    spec.initial = buf;
    TT_CHECK_EQ(toi_form_add_password(&f, &spec), 0);
    i = toi_form_render(&f, 80, 6, IRODORI_COLOR_NONE, out, sizeof out);
    TT_CHECK(i > 0);
    TT_CHECK(!contains(out, (size_t)i, "xxx"));
}

int main(int argc, char **argv)
{
    static const tt_case cases[] = {
        TT_CASE(typed_characters_show_as_stars_one_per_character),
        TT_CASE(characters_are_counted_not_bytes_or_columns),
        TT_CASE(the_secret_never_appears_in_any_frame),
        TT_CASE(submit_keeps_the_real_text_in_the_buffer),
        TT_CASE(cancel_wipes_the_whole_buffer_stale_bytes_included),
        TT_CASE(wipe_zeroes_the_buffer_and_the_form_never_held_a_copy),
        TT_CASE(rendering_does_not_leave_the_secret_anywhere_but_the_callers_buffer),
        TT_CASE(editing_keys_work_on_the_masked_field),
        TT_CASE(the_caret_follows_the_stars_when_it_is_moved),
        TT_CASE(a_long_password_scrolls_and_keeps_the_caret_in_view),
        TT_CASE(max_chars_and_the_buffer_size_limit_a_password),
        TT_CASE(required_and_min_chars_apply_to_a_password),
        TT_CASE(the_placeholder_of_an_empty_password_is_shown_as_written),
        TT_CASE(only_the_password_is_masked_in_a_form_with_other_fields),
        TT_CASE(an_initial_password_value_is_masked_too),
        TT_CASE(the_biggest_password_still_renders),
    };
    return tt_main("test_field_password", cases, sizeof cases / sizeof cases[0], argc, argv);
}
