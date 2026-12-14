/* toi_form_init_text: argument checks, defaults, initial text, label / placeholder copies. */
#include <toi/toi.h>

#include "toi_test.h"

#include <stdlib.h>

#define EACUTE "\xC3\xA9"

TEST(defaults_after_init)
{
    ToiForm f;
    char buf[32];
    ToiTextSpec spec = {"Name", "your name", buf, sizeof buf, 0, NULL};
    ToiResult r;

    memset(buf, 'x', sizeof buf);
    TT_CHECK_EQ(toi_form_init_text(&f, &spec), TOI_OK);
    TT_CHECK_EQ(f.fields[0].kind, TOI_FIELD_TEXT);
    TT_CHECK_EQ(f.status, TOI_STATUS_RUNNING);
    TT_CHECK(f.fields[0].input.focused);
    TT_CHECK(f.fields[0].input.buf == buf && f.fields[0].input.cap == sizeof buf);
    TT_CHECK_STR(buf, ""); /* the field starts empty */
    TT_CHECK_STR(f.fields[0].label, "Name");
    TT_CHECK_STR(f.fields[0].placeholder, "your name");
    TT_CHECK_EQ(f.cols, 0);
    TT_CHECK(!toi_form_finished(&f, &r));
}

TEST(null_arguments_are_rejected)
{
    ToiForm f;
    char buf[8];
    ToiTextSpec spec = {NULL, NULL, buf, sizeof buf, 0, NULL};
    ToiTextSpec nobuf = {NULL, NULL, NULL, 8, 0, NULL};

    TT_CHECK_EQ(toi_form_init_text(NULL, &spec), TOI_ERR_ARG);
    TT_CHECK_EQ(toi_form_init_text(&f, NULL), TOI_ERR_ARG);
    TT_CHECK_EQ(toi_form_init_text(&f, &nobuf), TOI_ERR_ARG);
}

TEST(cap_bounds_are_enforced)
{
    ToiForm f;
    static char big[TOI_TEXT_MAX_CAP + 1];
    ToiTextSpec spec = {NULL, NULL, big, 0, 0, NULL};

    spec.cap = 0;
    TT_CHECK_EQ(toi_form_init_text(&f, &spec), TOI_ERR_ARG);
    spec.cap = 1; /* no room for any character */
    TT_CHECK_EQ(toi_form_init_text(&f, &spec), TOI_ERR_ARG);
    spec.cap = 2;
    TT_CHECK_EQ(toi_form_init_text(&f, &spec), TOI_OK);
    spec.cap = TOI_TEXT_MAX_CAP;
    TT_CHECK_EQ(toi_form_init_text(&f, &spec), TOI_OK);
    spec.cap = TOI_TEXT_MAX_CAP + 1;
    TT_CHECK_EQ(toi_form_init_text(&f, &spec), TOI_ERR_ARG);
}

TEST(negative_max_chars_is_rejected)
{
    ToiForm f;
    char buf[8];
    ToiTextSpec spec = {NULL, NULL, buf, sizeof buf, -1, NULL};

    TT_CHECK_EQ(toi_form_init_text(&f, &spec), TOI_ERR_ARG);
    spec.max_chars = 3;
    TT_CHECK_EQ(toi_form_init_text(&f, &spec), TOI_OK);
    TT_CHECK_EQ(f.fields[0].input.max_chars, 3);
}

TEST(bad_arguments_leave_the_buffer_and_the_form_alone)
{
    ToiForm f;
    ToiForm before;
    char buf[8] = "keep";
    char other[8];
    ToiTextSpec good = {"L", NULL, other, sizeof other, 0, NULL};
    ToiTextSpec bad = {"L2", NULL, buf, 1, 0, NULL}; /* cap too small */

    TT_CHECK_EQ(toi_form_init_text(&f, &good), TOI_OK);
    memcpy(&before, &f, sizeof f);
    TT_CHECK_EQ(toi_form_init_text(&f, &bad), TOI_ERR_ARG);
    TT_CHECK_STR(buf, "keep");
    TT_CHECK(memcmp(&before, &f, sizeof f) == 0);
}

TEST(initial_text_is_placed_with_the_caret_at_the_end)
{
    ToiForm f;
    char buf[32];
    ToiTextSpec spec = {NULL, NULL, buf, sizeof buf, 0, "caf" EACUTE};

    TT_CHECK_EQ(toi_form_init_text(&f, &spec), TOI_OK);
    TT_CHECK_STR(buf, "caf" EACUTE);
    TT_CHECK_EQ(f.fields[0].input.cursor, strlen(buf));
    TT_CHECK_EQ(f.fields[0].input.len, strlen(buf));
}

TEST(initial_text_that_does_not_fit_is_a_buffer_error)
{
    ToiForm f;
    ToiForm before;
    char buf[4];
    char other[8];
    ToiTextSpec good = {NULL, NULL, other, sizeof other, 0, NULL};
    ToiTextSpec spec = {NULL, NULL, buf, sizeof buf, 0, "abcd"}; /* needs 5 bytes */

    TT_CHECK_EQ(toi_form_init_text(&f, &good), TOI_OK);
    memcpy(&before, &f, sizeof f);
    TT_CHECK_EQ(toi_form_init_text(&f, &spec), TOI_ERR_BUFFER);
    TT_CHECK(memcmp(&before, &f, sizeof f) == 0); /* the form is unchanged */
    spec.initial = "abc"; /* exactly fits */
    TT_CHECK_EQ(toi_form_init_text(&f, &spec), TOI_OK);
    TT_CHECK_STR(buf, "abc");
}

TEST(initial_text_over_max_chars_is_a_buffer_error)
{
    ToiForm f;
    char buf[32];
    ToiTextSpec spec = {NULL, NULL, buf, sizeof buf, 3, "abcd"};

    TT_CHECK_EQ(toi_form_init_text(&f, &spec), TOI_ERR_BUFFER);
    spec.initial = "abc";
    TT_CHECK_EQ(toi_form_init_text(&f, &spec), TOI_OK);
}

TEST(initial_text_must_be_valid_utf8_without_controls)
{
    ToiForm f;
    char buf[32];
    ToiTextSpec spec = {NULL, NULL, buf, sizeof buf, 0, "bad\xFF"};

    TT_CHECK_EQ(toi_form_init_text(&f, &spec), TOI_ERR_ARG);
    spec.initial = "esc\x1b[31m";
    TT_CHECK_EQ(toi_form_init_text(&f, &spec), TOI_ERR_ARG);
    spec.initial = "tab\there";
    TT_CHECK_EQ(toi_form_init_text(&f, &spec), TOI_ERR_ARG);
    spec.initial = "";
    TT_CHECK_EQ(toi_form_init_text(&f, &spec), TOI_OK);
}

TEST(init_again_starts_over)
{
    ToiForm f;
    char buf[16];
    ToiTextSpec spec = {"One", NULL, buf, sizeof buf, 0, NULL};
    ChakaiCmd cmd;
    ChakaiMsg esc = cf_key(KUCHI_KEY_ESC, 0);

    TT_CHECK_EQ(toi_form_init_text(&f, &spec), TOI_OK);
    toi_form_update(&f, &esc, &cmd);
    TT_CHECK_EQ(f.status, TOI_STATUS_CANCELLED);
    spec.label = "Two";
    TT_CHECK_EQ(toi_form_init_text(&f, &spec), TOI_OK);
    TT_CHECK_EQ(f.status, TOI_STATUS_RUNNING);
    TT_CHECK(f.fields[0].input.focused);
    TT_CHECK_STR(f.fields[0].label, "Two");
}

TEST(label_and_placeholder_are_sanitized_copies)
{
    ToiForm f;
    char buf[8];
    char label[] = "A\x1b[31mB\tC\xFF";
    ToiTextSpec spec = {label, "p\x01q\xC2\x85r", buf, sizeof buf, 0, NULL};

    TT_CHECK_EQ(toi_form_init_text(&f, &spec), TOI_OK);
    TT_CHECK_STR(f.fields[0].label, "A[31mB C?"); /* ESC dropped, TAB -> space, bad byte -> ? */
    TT_CHECK_STR(f.fields[0].placeholder, "pqr");  /* C0 and C1 controls dropped */
    label[0] = 'Z';
    TT_CHECK_EQ(f.fields[0].label[0], 'A'); /* a copy: later changes by the caller do not show */
}

TEST(long_label_is_cut_at_a_character_boundary)
{
    ToiForm f;
    char buf[8];
    char label[TOI_TEXT_MAX_LABEL + 64];
    ToiTextSpec spec = {label, NULL, buf, sizeof buf, 0, NULL};
    size_t i;
    size_t n;

    for (i = 0; i + 3 < sizeof label; i += 3) { /* "日" repeated: 3 bytes each, 512 is not a multiple of 3 */
        memcpy(label + i, "\xE6\x97\xA5", 3);
    }
    label[i] = '\0';
    TT_CHECK_EQ(toi_form_init_text(&f, &spec), TOI_OK);
    n = strlen(f.fields[0].label);
    TT_CHECK(n <= TOI_TEXT_MAX_LABEL && n + 3 > TOI_TEXT_MAX_LABEL);
    TT_CHECK_EQ(n % 3, 0); /* never half a character */
}

int main(int argc, char **argv)
{
    static const tt_case cases[] = {
        TT_CASE(defaults_after_init),
        TT_CASE(null_arguments_are_rejected),
        TT_CASE(cap_bounds_are_enforced),
        TT_CASE(negative_max_chars_is_rejected),
        TT_CASE(bad_arguments_leave_the_buffer_and_the_form_alone),
        TT_CASE(initial_text_is_placed_with_the_caret_at_the_end),
        TT_CASE(initial_text_that_does_not_fit_is_a_buffer_error),
        TT_CASE(initial_text_over_max_chars_is_a_buffer_error),
        TT_CASE(initial_text_must_be_valid_utf8_without_controls),
        TT_CASE(init_again_starts_over),
        TT_CASE(label_and_placeholder_are_sanitized_copies),
        TT_CASE(long_label_is_cut_at_a_character_boundary),
    };
    return tt_main("test_form_init", cases, sizeof cases / sizeof cases[0], argc, argv);
}
