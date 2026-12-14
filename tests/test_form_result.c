/* toi_form_finished / toi_form_wipe / toi_form_reset: outcome reporting and buffer lifecycle. */
#include <toi/toi.h>

#include "toi_test.h"

static CfRun g_run;

static void plain_update(void *model, const ChakaiMsg *msg, ChakaiCmd *out)
{
    toi_form_update((ToiForm *)model, msg, out);
}

static void feed(ToiForm *f, const char *script)
{
    ChakaiProgram p = {f, NULL, plain_update, NULL, NULL};

    cf_start(&g_run, &p, 80, 24, IRODORI_COLOR_NONE);
    TT_CHECK(cf_script(&g_run, script) >= 0);
}

static void make(ToiForm *f, char *buf, size_t cap)
{
    ToiTextSpec spec = {"Label", NULL, NULL, 0, 0, NULL};

    spec.buf = buf;
    spec.cap = cap;
    TT_CHECK_EQ(toi_form_init_text(f, &spec), TOI_OK);
}

TEST(running_form_is_not_finished)
{
    ToiForm f;
    char buf[16];
    ToiResult r;

    make(&f, buf, sizeof buf);
    feed(&f, "type:abc");
    memset(&r, 0xFF, sizeof r);
    TT_CHECK(!toi_form_finished(&f, &r));
    TT_CHECK(!r.ok);
    TT_CHECK_EQ(r.status, TOI_STATUS_RUNNING);
    TT_CHECK(r.value == NULL);
    TT_CHECK_EQ(r.len, 0);
}

TEST(submitted_result_points_at_the_callers_buffer)
{
    ToiForm f;
    char buf[16];
    ToiResult r;

    make(&f, buf, sizeof buf);
    feed(&f, "type:value enter");
    TT_CHECK(toi_form_finished(&f, &r));
    TT_CHECK(r.ok);
    TT_CHECK_EQ(r.status, TOI_STATUS_SUBMITTED);
    TT_CHECK(r.value == buf); /* no copy: the bound out buffer is the result */
    TT_CHECK_EQ(r.len, 5);
    TT_CHECK_STR(r.value, "value");
}

TEST(cancelled_result_has_no_value)
{
    ToiForm f;
    char buf[16];
    ToiResult r;

    make(&f, buf, sizeof buf);
    feed(&f, "type:value esc");
    TT_CHECK(toi_form_finished(&f, &r));
    TT_CHECK(!r.ok); /* ok is false on cancel, as in the API sketch */
    TT_CHECK_EQ(r.status, TOI_STATUS_CANCELLED);
    TT_CHECK(r.value == NULL);
    TT_CHECK_EQ(r.len, 0);
}

TEST(finished_accepts_null_arguments_and_uninitialized_forms)
{
    ToiForm f;
    ToiForm zero;
    char buf[16];
    ToiResult r;

    make(&f, buf, sizeof buf);
    feed(&f, "enter");
    TT_CHECK(toi_form_finished(&f, NULL)); /* the result is optional */
    TT_CHECK(!toi_form_finished(NULL, &r));
    TT_CHECK_EQ(r.status, TOI_STATUS_RUNNING);
    memset(&zero, 0, sizeof zero);
    TT_CHECK(!toi_form_finished(&zero, &r));
    TT_CHECK(r.value == NULL);
}

TEST(wipe_zeroes_the_whole_buffer_but_keeps_the_status)
{
    ToiForm f;
    char buf[16];
    ToiResult r;
    size_t i;

    memset(buf, 0x5A, sizeof buf);
    make(&f, buf, sizeof buf);
    feed(&f, "type:secret enter");
    toi_form_wipe(&f);
    for (i = 0; i < sizeof buf; i++) {
        TT_CHECK_EQ(buf[i], 0);
    }
    TT_CHECK(toi_form_finished(&f, &r)); /* still submitted, with an empty value */
    TT_CHECK(r.ok && r.len == 0);
    TT_CHECK_EQ(f.fields[0].input.len, 0);
    TT_CHECK_EQ(f.fields[0].input.cursor, 0);
}

TEST(wipe_while_running_empties_the_field)
{
    ToiForm f;
    char buf[16];

    make(&f, buf, sizeof buf);
    feed(&f, "type:abc");
    toi_form_wipe(&f);
    TT_CHECK_STR(buf, "");
    TT_CHECK_EQ(f.status, TOI_STATUS_RUNNING);
    feed(&f, "type:xy"); /* and the field keeps working afterwards */
    TT_CHECK_STR(buf, "xy");
}

TEST(wipe_and_reset_ignore_null_and_uninitialized_forms)
{
    ToiForm zero;

    memset(&zero, 0, sizeof zero);
    toi_form_wipe(NULL);
    toi_form_reset(NULL);
    toi_form_wipe(&zero);
    toi_form_reset(&zero);
    TT_CHECK_EQ(zero.status, TOI_STATUS_RUNNING);
    TT_CHECK(zero.fields[0].input.buf == NULL);
}

TEST(reset_starts_a_finished_form_over)
{
    ToiForm f;
    char buf[16];
    ToiResult r;

    make(&f, buf, sizeof buf);
    feed(&f, "type:one enter");
    TT_CHECK(toi_form_finished(&f, NULL));
    toi_form_reset(&f);
    TT_CHECK(!toi_form_finished(&f, &r));
    TT_CHECK_STR(buf, "");
    TT_CHECK(f.fields[0].input.focused);
    feed(&f, "type:two enter"); /* it can be submitted again */
    TT_CHECK(toi_form_finished(&f, &r) && r.ok);
    TT_CHECK_STR(r.value, "two");
}

TEST(reset_after_cancel_and_label_survive)
{
    ToiForm f;
    char buf[16];

    make(&f, buf, sizeof buf);
    feed(&f, "type:x esc");
    TT_CHECK_EQ(f.status, TOI_STATUS_CANCELLED);
    toi_form_reset(&f);
    TT_CHECK_EQ(f.status, TOI_STATUS_RUNNING);
    TT_CHECK_STR(f.fields[0].label, "Label");
}

TEST(a_form_can_be_copied_by_value)
{
    ToiForm a;
    ToiForm b;
    char buf[16];
    ToiResult r;

    make(&a, buf, sizeof buf);
    b = a; /* no pointer into the struct itself: the copy works on the same caller buffer */
    feed(&b, "type:hi enter");
    TT_CHECK(toi_form_finished(&b, &r) && r.ok);
    TT_CHECK_STR(buf, "hi");
    TT_CHECK(!toi_form_finished(&a, NULL)); /* the original did not see it */
}

int main(int argc, char **argv)
{
    static const tt_case cases[] = {
        TT_CASE(running_form_is_not_finished),
        TT_CASE(submitted_result_points_at_the_callers_buffer),
        TT_CASE(cancelled_result_has_no_value),
        TT_CASE(finished_accepts_null_arguments_and_uninitialized_forms),
        TT_CASE(wipe_zeroes_the_whole_buffer_but_keeps_the_status),
        TT_CASE(wipe_while_running_empties_the_field),
        TT_CASE(wipe_and_reset_ignore_null_and_uninitialized_forms),
        TT_CASE(reset_starts_a_finished_form_over),
        TT_CASE(reset_after_cancel_and_label_survive),
        TT_CASE(a_form_can_be_copied_by_value),
    };
    return tt_main("test_form_result", cases, sizeof cases / sizeof cases[0], argc, argv);
}
