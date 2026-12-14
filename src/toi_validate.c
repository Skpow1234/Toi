/* Validation: rules (required, min length) checked per field and for the whole form. Results are
 * data in the form (ToiField.error), never a modal state. No terminal here. */
#include "internal.h"

#include <stdio.h>
#include <string.h>

size_t toi_count_chars(const char *s, size_t len)
{
    size_t n = 0;
    size_t i;

    for (i = 0; i < len; i++) {
        if (((unsigned char)s[i] & 0xC0u) != 0x80u) {
            n++;
        }
    }
    return n;
}

int toi_field_check(const ToiField *fld, char *msg, size_t cap)
{
    msg[0] = '\0';
    switch (fld->kind) {
    case TOI_FIELD_TEXT:
    case TOI_FIELD_PASSWORD: {
        const void *nul = memchr(fld->input.buf, '\0', fld->input.cap);
        size_t len = nul != NULL ? (size_t)((const char *)nul - fld->input.buf) : fld->input.cap;
        size_t chars = toi_count_chars(fld->input.buf, len);

        if (chars == 0) {
            if (fld->rules.required) {
                (void)snprintf(msg, cap, "%s", TOI_MSG_REQUIRED);
                return 1;
            }
            return 0; /* an optional empty field is valid, whatever the minimum is */
        }
        if (fld->rules.min_chars > 0 && chars < (size_t)fld->rules.min_chars) {
            (void)snprintf(msg, cap, TOI_MSG_MIN_CHARS, fld->rules.min_chars);
            return 1;
        }
        return 0;
    }
    case TOI_FIELD_SELECT:
        if (fld->rules.required && fld->list.selected < 0) {
            (void)snprintf(msg, cap, "%s", TOI_MSG_CHOOSE);
            return 1;
        }
        return 0;
    case TOI_FIELD_CONFIRM:
        if (fld->rules.required && !fld->confirm.choice_yes) {
            (void)snprintf(msg, cap, "%s", TOI_MSG_MUST_BE_YES);
            return 1;
        }
        return 0;
    default:
        return 0;
    }
}

int toi_validate_field(ToiForm *f, int idx)
{
    ToiField *fld = &f->fields[idx];
    char msg[TOI_TEXT_MAX_ERROR + 1];
    int bad = toi_field_check(fld, msg, sizeof msg);

    (void)toi_sanitize(fld->error, sizeof fld->error, msg);
    return bad;
}

int toi_form_validate(ToiForm *f)
{
    int bad = 0;
    int first = -1;
    int i;

    if (f == NULL) {
        return TOI_ERR_ARG;
    }
    if (!toi_form_valid(f)) {
        return TOI_ERR_STATE;
    }
    for (i = 0; i < f->count; i++) {
        if (toi_validate_field(f, i)) {
            bad++;
            if (first < 0) {
                first = i;
            }
        }
    }
    if (first >= 0 && f->status == TOI_STATUS_RUNNING) {
        (void)toi_form_focus(f, first);
    }
    return bad;
}
