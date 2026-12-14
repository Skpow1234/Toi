/* Version macros must agree with project(VERSION) in CMakeLists.txt (passed in as definitions);
 * nothing here hard-codes a Toi version, so the tests keep passing across releases. */
#include <toi/toi.h>

#include "toi_test.h"

TEST(macros_match_project_version)
{
    TT_CHECK_EQ(TOI_VERSION_MAJOR, TOI_EXPECT_MAJOR);
    TT_CHECK_EQ(TOI_VERSION_MINOR, TOI_EXPECT_MINOR);
    TT_CHECK_EQ(TOI_VERSION_PATCH, TOI_EXPECT_PATCH);
}

TEST(macros_are_usable_in_constant_expressions)
{
    enum { v = TOI_VERSION_MAJOR * 10000 + TOI_VERSION_MINOR * 100 + TOI_VERSION_PATCH };

    TT_CHECK_EQ(v, TOI_EXPECT_MAJOR * 10000 + TOI_EXPECT_MINOR * 100 + TOI_EXPECT_PATCH);
}

TEST(upstream_headers_meet_the_minimum)
{
    /* Requires table (docs/relations.md): Chakai >= v0.2.0, Ishidatami >= v0.3.0, Irodori >= v0.2.0. */
    TT_CHECK(CHAKAI_VERSION_MAJOR > 0 || CHAKAI_VERSION_MINOR >= 2);
    TT_CHECK(ISHIDATAMI_VERSION_MAJOR > 0 || ISHIDATAMI_VERSION_MINOR >= 3);
    TT_CHECK(IRODORI_VERSION_MAJOR > 0 || IRODORI_VERSION_MINOR >= 2);
}

TEST(error_codes_are_negative_and_distinct)
{
    TT_CHECK_EQ(TOI_OK, 0);
    TT_CHECK(TOI_ERR_ARG < 0 && TOI_ERR_BUFFER < 0 && TOI_ERR_STATE < 0 && TOI_ERR_FULL < 0);
    TT_CHECK(TOI_ERR_FULL != TOI_ERR_ARG && TOI_ERR_FULL != TOI_ERR_BUFFER && TOI_ERR_FULL != TOI_ERR_STATE);
    TT_CHECK(TOI_ERR_ARG != TOI_ERR_BUFFER);
    TT_CHECK(TOI_ERR_BUFFER != TOI_ERR_STATE);
    TT_CHECK(TOI_ERR_ARG != TOI_ERR_STATE);
}

TEST(status_values_are_distinct_and_running_is_zero)
{
    TT_CHECK_EQ(TOI_STATUS_RUNNING, 0); /* a zeroed ToiResult / form means "still running" */
    TT_CHECK(TOI_STATUS_SUBMITTED != TOI_STATUS_CANCELLED);
    TT_CHECK(TOI_STATUS_SUBMITTED != TOI_STATUS_RUNNING && TOI_STATUS_CANCELLED != TOI_STATUS_RUNNING);
    TT_CHECK_EQ(TOI_FIELD_TEXT, 0);
    TT_CHECK(TOI_FIELD_SELECT != TOI_FIELD_CONFIRM && TOI_FIELD_CONFIRM != TOI_FIELD_PASSWORD);
    TT_CHECK(TOI_FIELD_PASSWORD != TOI_FIELD_TEXT && TOI_FIELD_SELECT != TOI_FIELD_TEXT);
}

TEST(limits_are_sane_and_follow_ishidatami)
{
    TT_CHECK_EQ(TOI_TEXT_MAX_CAP, ISHIDATAMI_INPUT_MAX_CAP);
    TT_CHECK(TOI_MAX_VIEW_WIDTH >= 80 && TOI_MAX_VIEW_HEIGHT >= 24);
    TT_CHECK(TOI_MAX_VIEW_WIDTH <= ISHIDATAMI_MAX_VIEW_WIDTH);
    TT_CHECK(TOI_TEXT_MAX_LABEL > 0 && TOI_TEXT_MAX_ERROR > 0);
    TT_CHECK(TOI_MAX_FIELDS >= 6 && TOI_MAX_FIELDS <= 64);
    TT_CHECK(TOI_SELECT_DEFAULT_VISIBLE <= TOI_SELECT_MAX_VISIBLE);
    TT_CHECK_EQ(TOI_SELECT_MAX_OPTIONS, ISHIDATAMI_LIST_MAX_ITEMS);
}

int main(int argc, char **argv)
{
    static const tt_case cases[] = {
        TT_CASE(macros_match_project_version),
        TT_CASE(macros_are_usable_in_constant_expressions),
        TT_CASE(upstream_headers_meet_the_minimum),
        TT_CASE(error_codes_are_negative_and_distinct),
        TT_CASE(status_values_are_distinct_and_running_is_zero),
        TT_CASE(limits_are_sane_and_follow_ishidatami),
    };
    return tt_main("test_version", cases, sizeof cases / sizeof cases[0], argc, argv);
}
