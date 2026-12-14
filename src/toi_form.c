/* The form model: create, fields, navigation, update (state machine), result, wipe. No terminal
 * and no drawing here. */
#include "internal.h"

#include <string.h>

void toi_secure_zero(void *p, size_t n)
{
    /* memset on a buffer that is never read again is a classic dead store; memset_s is optional in C17. */
    volatile unsigned char *v = (volatile unsigned char *)p;

    while (n-- > 0) {
        *v++ = 0;
    }
}

static int field_valid(const ToiField *fld)
{
    switch (fld->kind) {
    case TOI_FIELD_TEXT:
    case TOI_FIELD_PASSWORD:
        return fld->input.buf != NULL && fld->input.cap >= 2 && fld->input.cap <= TOI_TEXT_MAX_CAP;
    case TOI_FIELD_SELECT:
        return fld->list.items != NULL && fld->list.count >= 1 && fld->list.count <= TOI_SELECT_MAX_OPTIONS &&
               fld->out_index != NULL && fld->visible_rows >= 1 && fld->visible_rows <= TOI_SELECT_MAX_VISIBLE;
    case TOI_FIELD_CONFIRM:
        return fld->out_yes != NULL;
    default:
        return 0;
    }
}

int toi_form_valid(const ToiForm *f)
{
    int i;

    if (f == NULL || !f->initialized || f->count < 1 || f->count > TOI_MAX_FIELDS || f->focus < 0 ||
        f->focus >= f->count) {
        return 0;
    }
    for (i = 0; i < f->count; i++) {
        if (!field_valid(&f->fields[i])) {
            return 0;
        }
    }
    return 1;
}

int toi_field_width(int cols)
{
    if (cols <= 0) {
        return 0;
    }
    return cols >= 3 ? cols - 2 : cols;
}

/* Only the focused field of a running form takes keys and shows a caret / highlight. */
static void sync_focus(ToiForm *f)
{
    int i;

    for (i = 0; i < f->count; i++) {
        ToiField *fld = &f->fields[i];
        bool on = f->status == TOI_STATUS_RUNNING && i == f->focus;

        fld->input.focused = on;
        fld->list.focused = on;
        fld->confirm.focused = on;
    }
}

/* ---- create ------------------------------------------------------------------------------------ */

int toi_form_init(ToiForm *f)
{
    if (f == NULL) {
        return TOI_ERR_ARG;
    }
    memset(f, 0, sizeof *f);
    f->initialized = true;
    f->status = TOI_STATUS_RUNNING;
    f->label_style = irodori_style_with_attrs(irodori_style_plain(), IRODORI_ATTR_BOLD);
    f->prompt_style = irodori_style_with_fg(irodori_style_plain(), irodori_color_indexed(6));
    f->hint_style = irodori_style_with_attrs(irodori_style_plain(), IRODORI_ATTR_DIM);
    f->error_style = irodori_style_with_fg(irodori_style_plain(), irodori_color_indexed(1));
    return TOI_OK;
}

/* Checks shared by every add: the form must be able to take one more field. */
static int can_add(const ToiForm *f)
{
    if (!f->initialized || f->status != TOI_STATUS_RUNNING || f->count < 0 || f->count > TOI_MAX_FIELDS) {
        return TOI_ERR_STATE;
    }
    return f->count == TOI_MAX_FIELDS ? TOI_ERR_FULL : TOI_OK;
}

static int commit_field(ToiForm *f, const ToiField *fld)
{
    f->fields[f->count] = *fld;
    f->count++;
    sync_focus(f);
    return f->count - 1;
}

static int add_text_kind(ToiForm *f, const ToiTextSpec *spec, ToiFieldKind kind)
{
    ToiField fld;
    int rc;

    if (f == NULL || spec == NULL || spec->buf == NULL || spec->cap < 2 || spec->cap > TOI_TEXT_MAX_CAP ||
        spec->max_chars < 0) {
        return TOI_ERR_ARG;
    }
    rc = can_add(f);
    if (rc != TOI_OK) {
        return rc;
    }
    memset(&fld, 0, sizeof fld);
    fld.kind = kind;
    if (ishidatami_input_init(&fld.input, spec->buf, spec->cap) != ISHIDATAMI_OK) {
        return TOI_ERR_ARG;
    }
    fld.input.max_chars = spec->max_chars;
    if (spec->initial != NULL) {
        rc = ishidatami_input_set_text(&fld.input, spec->initial);
        if (rc != ISHIDATAMI_OK) {
            return rc == ISHIDATAMI_ERR_BUFFER ? TOI_ERR_BUFFER : TOI_ERR_ARG;
        }
    }
    (void)toi_sanitize(fld.label, sizeof fld.label, spec->label);
    (void)toi_sanitize(fld.placeholder, sizeof fld.placeholder, spec->placeholder);
    return commit_field(f, &fld);
}

int toi_form_add_text(ToiForm *f, const ToiTextSpec *spec)
{
    return add_text_kind(f, spec, TOI_FIELD_TEXT);
}

int toi_form_add_password(ToiForm *f, const ToiTextSpec *spec)
{
    return add_text_kind(f, spec, TOI_FIELD_PASSWORD);
}

int toi_form_add_select(ToiForm *f, const ToiSelectSpec *spec)
{
    ToiField fld;
    int rc;

    if (f == NULL || spec == NULL || spec->options == NULL || spec->out == NULL || spec->count < 1 ||
        spec->count > TOI_SELECT_MAX_OPTIONS || spec->initial < -1 || spec->initial >= spec->count ||
        spec->visible_rows < 0 || spec->visible_rows > TOI_SELECT_MAX_VISIBLE) {
        return TOI_ERR_ARG;
    }
    rc = can_add(f);
    if (rc != TOI_OK) {
        return rc;
    }
    rc = toi_select_make(&fld, spec);
    if (rc != TOI_OK) {
        return rc;
    }
    (void)toi_sanitize(fld.label, sizeof fld.label, spec->label);
    return commit_field(f, &fld);
}

int toi_form_add_confirm(ToiForm *f, const ToiConfirmSpec *spec)
{
    ToiField fld;
    int rc;

    if (f == NULL || spec == NULL || spec->out == NULL) {
        return TOI_ERR_ARG;
    }
    rc = can_add(f);
    if (rc != TOI_OK) {
        return rc;
    }
    rc = toi_confirm_make(&fld, spec);
    if (rc != TOI_OK) {
        return rc;
    }
    (void)toi_sanitize(fld.label, sizeof fld.label, spec->label);
    fld.confirm.prompt_style = f->label_style;
    return commit_field(f, &fld);
}

int toi_form_init_text(ToiForm *f, const ToiTextSpec *spec)
{
    ToiForm t;
    int rc;

    if (f == NULL || spec == NULL) {
        return TOI_ERR_ARG;
    }
    (void)toi_form_init(&t);
    rc = toi_form_add_text(&t, spec);
    if (rc < 0) {
        return rc;
    }
    *f = t;
    return TOI_OK;
}

int toi_form_set_rules(ToiForm *f, int field, const ToiRules *rules)
{
    ToiField *fld;

    if (f == NULL || rules == NULL || rules->min_chars < 0) {
        return TOI_ERR_ARG;
    }
    if (!f->initialized) {
        return TOI_ERR_STATE;
    }
    if (field < 0 || field >= f->count) {
        return TOI_ERR_ARG;
    }
    fld = &f->fields[field];
    if (fld->kind == TOI_FIELD_TEXT || fld->kind == TOI_FIELD_PASSWORD) {
        size_t reach = fld->input.cap - 1; /* characters that can ever be stored: bytes of room */

        if (fld->input.max_chars > 0 && (size_t)fld->input.max_chars < reach) {
            reach = (size_t)fld->input.max_chars;
        }
        if ((size_t)rules->min_chars > reach) {
            return TOI_ERR_ARG;
        }
    }
    fld->rules = *rules;
    return TOI_OK;
}

/* ---- errors ------------------------------------------------------------------------------------ */

int toi_form_set_error(ToiForm *f, int field, const char *message)
{
    if (f == NULL) {
        return TOI_ERR_ARG;
    }
    if (!f->initialized) {
        return TOI_ERR_STATE;
    }
    if (field < 0 || field >= f->count) {
        return TOI_ERR_ARG;
    }
    (void)toi_sanitize(f->fields[field].error, sizeof f->fields[field].error, message);
    return TOI_OK;
}

const char *toi_form_error(const ToiForm *f, int field)
{
    if (f == NULL || !f->initialized || field < 0 || field >= f->count || f->fields[field].error[0] == '\0') {
        return NULL;
    }
    return f->fields[field].error;
}

/* ---- focus, wipe, reset, size ---------------------------------------------------------------- */

int toi_form_field_count(const ToiForm *f)
{
    return f != NULL && f->initialized ? f->count : 0;
}

int toi_form_focused(const ToiForm *f)
{
    return toi_form_valid(f) ? f->focus : -1;
}

int toi_form_focus(ToiForm *f, int field)
{
    if (f == NULL) {
        return TOI_ERR_ARG;
    }
    if (!toi_form_valid(f) || f->status != TOI_STATUS_RUNNING) {
        return TOI_ERR_STATE;
    }
    if (field < 0 || field >= f->count) {
        return TOI_ERR_ARG;
    }
    f->focus = field;
    sync_focus(f);
    return TOI_OK;
}

void toi_form_wipe(ToiForm *f)
{
    int i;

    if (!toi_form_valid(f)) {
        return;
    }
    for (i = 0; i < f->count; i++) {
        ToiField *fld = &f->fields[i];

        switch (fld->kind) {
        case TOI_FIELD_TEXT:
        case TOI_FIELD_PASSWORD:
            (void)ishidatami_input_set_text(&fld->input, "");
            toi_secure_zero(fld->input.buf, fld->input.cap);
            fld->input.len = 0;
            fld->input.cursor = 0;
            fld->input.scroll = 0;
            break;
        case TOI_FIELD_SELECT:
            toi_select_wipe(fld);
            break;
        case TOI_FIELD_CONFIRM:
            toi_confirm_wipe(fld);
            break;
        default:
            break;
        }
        fld->error[0] = '\0';
    }
}

void toi_form_reset(ToiForm *f)
{
    int i;

    if (!toi_form_valid(f)) {
        return;
    }
    toi_form_wipe(f);
    for (i = 0; i < f->count; i++) {
        if (f->fields[i].kind == TOI_FIELD_CONFIRM) {
            toi_confirm_reset(&f->fields[i]);
        }
    }
    f->status = TOI_STATUS_RUNNING;
    f->focus = 0;
    sync_focus(f);
}

int toi_form_set_size(ToiForm *f, int cols, int rows)
{
    int i;
    int rc = TOI_OK;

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
    for (i = 0; i < f->count; i++) {
        ToiField *fld = &f->fields[i];

        if ((fld->kind == TOI_FIELD_TEXT || fld->kind == TOI_FIELD_PASSWORD) &&
            ishidatami_input_set_width(&fld->input, toi_field_width(f->cols)) != ISHIDATAMI_OK) {
            rc = TOI_ERR_STATE;
        }
    }
    return rc;
}

/* ---- update ------------------------------------------------------------------------------------ */

static void finish(ToiForm *f, ToiStatus status)
{
    f->status = status;
    sync_focus(f);
}

static void cancel(ToiForm *f)
{
    toi_form_wipe(f); /* a cancelled form must not leave half-typed text (or a password) behind */
    finish(f, TOI_STATUS_CANCELLED);
}

static bool is_ctrl_c(const ChakaiMsg *msg)
{
    return msg->key == KUCHI_KEY_CHAR && (msg->codepoint == 'c' || msg->codepoint == 'C') &&
           (msg->mods & KUCHI_MOD_CTRL) != 0 && (msg->mods & KUCHI_MOD_ALT) == 0;
}

static bool is_plain(const ChakaiMsg *msg) /* no Ctrl / Alt (Shift is allowed) */
{
    return (msg->mods & (KUCHI_MOD_CTRL | KUCHI_MOD_ALT)) == 0;
}

/* Leaving a field (Tab, Up, Down, Enter) checks it; the message appears under it. */
static int go_to(ToiForm *f, int idx)
{
    if (idx == f->focus) {
        return 0;
    }
    (void)toi_validate_field(f, f->focus);
    f->focus = idx;
    sync_focus(f);
    return 1;
}

/* Enter on a field: the field must be valid to move on; the last field submits the whole form. */
static void advance_or_submit(ToiForm *f)
{
    if (f->focus < f->count - 1) {
        if (!toi_validate_field(f, f->focus)) {
            f->focus++;
            sync_focus(f);
        }
        return;
    }
    if (toi_form_validate(f) == 0) {
        finish(f, TOI_STATUS_SUBMITTED);
    }
}

static void on_key(ToiForm *f, const ChakaiMsg *msg)
{
    ToiField *fld = &f->fields[f->focus];
    ToiKeyResult res = TOI_KEY_IGNORED;

    if (is_ctrl_c(msg) || (msg->key == KUCHI_KEY_ESC && is_plain(msg))) {
        cancel(f);
        return;
    }
    if (f->count > 1 && is_plain(msg)) {
        if (msg->key == KUCHI_KEY_TAB) {
            int step = (msg->mods & KUCHI_MOD_SHIFT) != 0 ? f->count - 1 : 1;

            (void)go_to(f, (f->focus + step) % f->count);
            return;
        }
        if (msg->mods == 0 && fld->kind != TOI_FIELD_SELECT) { /* a select keeps Up / Down for its options */
            if (msg->key == KUCHI_KEY_UP && f->focus > 0) {
                (void)go_to(f, f->focus - 1);
                return;
            }
            if (msg->key == KUCHI_KEY_DOWN && f->focus < f->count - 1) {
                (void)go_to(f, f->focus + 1);
                return;
            }
        }
    }
    if (msg->key == KUCHI_KEY_ENTER && is_plain(msg) &&
        (fld->kind == TOI_FIELD_TEXT || fld->kind == TOI_FIELD_PASSWORD)) {
        advance_or_submit(f);
        return;
    }

    switch (fld->kind) {
    case TOI_FIELD_TEXT:
    case TOI_FIELD_PASSWORD:
        if (ishidatami_input_update(&fld->input, msg) == ISHIDATAMI_INPUT_CHANGED) {
            res = TOI_KEY_EDITED;
        }
        break;
    case TOI_FIELD_SELECT:
        res = toi_select_key(fld, msg);
        break;
    case TOI_FIELD_CONFIRM:
        res = toi_confirm_key(fld, msg);
        break;
    default:
        break;
    }
    if (res != TOI_KEY_IGNORED) {
        fld->error[0] = '\0'; /* the old message is about the old value */
    }
    if (res == TOI_KEY_DONE) {
        advance_or_submit(f);
    }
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
    on_key(f, msg);
}

bool toi_form_finished(const ToiForm *f, ToiResult *out)
{
    ToiResult r;

    r.ok = false;
    r.status = TOI_STATUS_RUNNING;
    r.value = NULL;
    r.len = 0;
    if (toi_form_valid(f)) {
        r.status = f->status;
        if (f->status == TOI_STATUS_SUBMITTED) {
            r.ok = true;
            if (f->count == 1 && (f->fields[0].kind == TOI_FIELD_TEXT || f->fields[0].kind == TOI_FIELD_PASSWORD)) {
                const void *nul = memchr(f->fields[0].input.buf, '\0', f->fields[0].input.cap);

                r.value = f->fields[0].input.buf;
                r.len = nul != NULL ? (size_t)((const char *)nul - f->fields[0].input.buf) : 0;
            }
        }
    }
    if (out != NULL) {
        *out = r;
    }
    return r.status != TOI_STATUS_RUNNING;
}
