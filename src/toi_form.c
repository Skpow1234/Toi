/* The text-field form model: create, update, result, wipe. No terminal and no drawing here. */
#include "internal.h"

#include <string.h>

/* Zero memory in a way the compiler may not remove (memset on a buffer that is never read again
 * is a classic dead store; memset_s is optional in C17). */
static void secure_zero(void *p, size_t n)
{
    volatile unsigned char *v = (volatile unsigned char *)p;

    while (n-- > 0) {
        *v++ = 0;
    }
}

int toi_form_valid(const ToiForm *f)
{
    return f != NULL && f->kind == TOI_FIELD_TEXT && f->input.buf != NULL && f->input.cap >= 2 &&
           f->input.cap <= TOI_TEXT_MAX_CAP;
}

int toi_field_width(int cols)
{
    if (cols <= 0) {
        return 0;
    }
    return cols >= 3 ? cols - 2 : cols;
}

int toi_form_init_text(ToiForm *f, const ToiTextSpec *spec)
{
    ToiForm t;
    int rc;

    if (f == NULL || spec == NULL || spec->buf == NULL || spec->cap < 2 || spec->cap > TOI_TEXT_MAX_CAP ||
        spec->max_chars < 0) {
        return TOI_ERR_ARG;
    }
    memset(&t, 0, sizeof t);
    t.kind = TOI_FIELD_TEXT;
    t.status = TOI_STATUS_RUNNING;
    if (ishidatami_input_init(&t.input, spec->buf, spec->cap) != ISHIDATAMI_OK) {
        return TOI_ERR_ARG;
    }
    t.input.max_chars = spec->max_chars;
    t.input.focused = true;
    if (spec->initial != NULL) {
        rc = ishidatami_input_set_text(&t.input, spec->initial);
        if (rc != ISHIDATAMI_OK) {
            return rc == ISHIDATAMI_ERR_BUFFER ? TOI_ERR_BUFFER : TOI_ERR_ARG;
        }
    }
    (void)toi_sanitize(t.label, sizeof t.label, spec->label);
    (void)toi_sanitize(t.placeholder, sizeof t.placeholder, spec->placeholder);
    t.label_style = irodori_style_with_attrs(irodori_style_plain(), IRODORI_ATTR_BOLD);
    t.prompt_style = irodori_style_with_fg(irodori_style_plain(), irodori_color_indexed(6));
    t.hint_style = irodori_style_with_attrs(irodori_style_plain(), IRODORI_ATTR_DIM);
    *f = t;
    return TOI_OK;
}

void toi_form_wipe(ToiForm *f)
{
    if (!toi_form_valid(f)) {
        return;
    }
    (void)ishidatami_input_set_text(&f->input, "");
    secure_zero(f->input.buf, f->input.cap);
    f->input.len = 0;
    f->input.cursor = 0;
    f->input.scroll = 0;
}

void toi_form_reset(ToiForm *f)
{
    if (!toi_form_valid(f)) {
        return;
    }
    toi_form_wipe(f);
    f->status = TOI_STATUS_RUNNING;
    f->input.focused = true;
}

int toi_form_set_size(ToiForm *f, int cols, int rows)
{
    if (f == NULL) {
        return TOI_ERR_ARG;
    }
    if (!toi_form_valid(f)) {
        return TOI_ERR_STATE;
    }
    if (cols < 0) {
        cols = 0;
    }
    if (rows < 0) {
        rows = 0;
    }
    f->cols = cols > TOI_MAX_VIEW_WIDTH ? TOI_MAX_VIEW_WIDTH : cols;
    f->rows = rows > TOI_MAX_VIEW_HEIGHT ? TOI_MAX_VIEW_HEIGHT : rows;
    return ishidatami_input_set_width(&f->input, toi_field_width(f->cols)) == ISHIDATAMI_OK ? TOI_OK
                                                                                          : TOI_ERR_STATE;
}

static void finish(ToiForm *f, ToiStatus status)
{
    f->status = status;
    f->input.focused = false;
}

static int is_ctrl_c(const ChakaiMsg *msg)
{
    return msg->key == KUCHI_KEY_CHAR && (msg->codepoint == 'c' || msg->codepoint == 'C') &&
           (msg->mods & KUCHI_MOD_CTRL) != 0 && (msg->mods & KUCHI_MOD_ALT) == 0;
}

void toi_form_update(ToiForm *f, const ChakaiMsg *msg, ChakaiCmd *cmd)
{
    if (cmd != NULL) {
        chakai_cmd_none(cmd);
    }
    if (msg == NULL || !toi_form_valid(f) || f->status != TOI_STATUS_RUNNING) {
        return;
    }
    if (msg->type == CHAKAI_MSG_RESIZE) {
        (void)toi_form_set_size(f, msg->cols, msg->rows);
        return;
    }
    if (msg->type != CHAKAI_MSG_KEY) {
        return;
    }
    if (is_ctrl_c(msg)) {
        toi_form_wipe(f);
        finish(f, TOI_STATUS_CANCELLED);
        return;
    }
    switch (ishidatami_input_update(&f->input, msg)) {
    case ISHIDATAMI_INPUT_SUBMITTED:
        finish(f, TOI_STATUS_SUBMITTED);
        break;
    case ISHIDATAMI_INPUT_CANCELLED:
        toi_form_wipe(f); /* a cancelled form must not leave half-typed text behind */
        finish(f, TOI_STATUS_CANCELLED);
        break;
    default:
        break;
    }
}

bool toi_form_finished(const ToiForm *f, ToiResult *out)
{
    ToiResult r;
    const void *nul;

    r.ok = false;
    r.status = TOI_STATUS_RUNNING;
    r.value = NULL;
    r.len = 0;
    if (toi_form_valid(f)) {
        r.status = f->status;
        if (f->status == TOI_STATUS_SUBMITTED) {
            nul = memchr(f->input.buf, '\0', f->input.cap);
            r.ok = true;
            r.value = f->input.buf;
            r.len = nul != NULL ? (size_t)((const char *)nul - f->input.buf) : 0;
        }
    }
    if (out != NULL) {
        *out = r;
    }
    return r.status != TOI_STATUS_RUNNING;
}
