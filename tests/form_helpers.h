/*
 * Small helpers shared by the form tests: drive a ToiForm with a key script through the scripted
 * Chakai fake, and build forms quickly. Include after toi_test.h. Header-only (static inline).
 */
#ifndef TOI_TEST_FORM_HELPERS_H
#define TOI_TEST_FORM_HELPERS_H

#include <toi/toi.h>

#include "toi_test.h"

#define EACUTE "\xC3\xA9"
#define NICHI  "\xE6\x97\xA5"
#define HON    "\xE6\x9C\xAC"
#define GO     "\xE8\xAA\x9E"

static CfRun g_run;

static void plain_update(void *model, const ChakaiMsg *msg, ChakaiCmd *out)
{
    toi_form_update((ToiForm *)model, msg, out);
}

/* Deliver the script's messages to the form (an 80 x 24 fake terminal). */
static inline void keys(ToiForm *f, const char *script)
{
    ChakaiProgram p = {f, NULL, plain_update, NULL, NULL};

    cf_start(&g_run, &p, 80, 24, IRODORI_COLOR_NONE);
    TT_CHECK(cf_script(&g_run, script) >= 0);
}

/* Add a text field with a label and an optional rule; returns its index. */
static inline int add_text_rule(ToiForm *f, char *buf, size_t cap, const char *label, bool required, int min_chars)
{
    ToiTextSpec spec = {NULL, NULL, NULL, 0, 0, NULL};
    ToiRules rules;
    int idx;

    spec.label = label;
    spec.buf = buf;
    spec.cap = cap;
    idx = toi_form_add_text(f, &spec);
    TT_CHECK(idx >= 0);
    rules.required = required;
    rules.min_chars = min_chars;
    TT_CHECK_EQ(toi_form_set_rules(f, idx, &rules), TOI_OK);
    return idx;
}

static inline int add_text(ToiForm *f, char *buf, size_t cap, const char *label)
{
    return add_text_rule(f, buf, cap, label, false, 0);
}

static inline int add_password(ToiForm *f, char *buf, size_t cap, const char *label)
{
    ToiTextSpec spec = {NULL, NULL, NULL, 0, 0, NULL};
    int idx;

    spec.label = label;
    spec.buf = buf;
    spec.cap = cap;
    idx = toi_form_add_password(f, &spec);
    TT_CHECK(idx >= 0);
    return idx;
}

static inline int add_select(ToiForm *f, const char *label, const char *const *options, int count, int initial,
                             int visible, int *out)
{
    ToiSelectSpec spec = {NULL, NULL, 0, -1, 0, NULL};
    int idx;

    spec.label = label;
    spec.options = options;
    spec.count = count;
    spec.initial = initial;
    spec.visible_rows = visible;
    spec.out = out;
    idx = toi_form_add_select(f, &spec);
    TT_CHECK(idx >= 0);
    return idx;
}

static inline int add_confirm(ToiForm *f, const char *label, bool default_yes, bool *out)
{
    ToiConfirmSpec spec = {NULL, false, NULL};
    int idx;

    spec.label = label;
    spec.default_yes = default_yes;
    spec.out = out;
    idx = toi_form_add_confirm(f, &spec);
    TT_CHECK(idx >= 0);
    return idx;
}

static inline void require(ToiForm *f, int idx, bool required, int min_chars)
{
    ToiRules rules;

    rules.required = required;
    rules.min_chars = min_chars;
    TT_CHECK_EQ(toi_form_set_rules(f, idx, &rules), TOI_OK);
}

static inline void new_form(ToiForm *f)
{
    TT_CHECK_EQ(toi_form_init(f), TOI_OK);
}

#endif /* TOI_TEST_FORM_HELPERS_H */
