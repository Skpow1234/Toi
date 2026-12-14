/*
 * Toi - forms and prompts for the Chakai stack (C17, static library).
 *
 * The only public header. API status: experimental until v1.0.0 (see docs/contract.md).
 *
 * v0.1.0 (M0): one text field with submit / cancel, wired as a Chakai program.
 * v0.2.0 (M1): several fields in one form, next / previous navigation, a select field (an
 *              Ishidatami list) and per-field error strings.
 * v0.3.0 (M2): required / min-length rules, a confirm field and whole-form validation on submit.
 * v0.4.0 (M3): a password field (masked, wiped), a documented keymap (docs/keymap.md) and snapshot
 *              tests of the error layouts.
 *
 * A form is a Chakai-shaped model: `toi_form_update` is its only mutator, `toi_form_view` /
 * `toi_form_render` draw it, `toi_form_finished` reports the outcome. Toi never reads the
 * terminal, never writes to stdout/stderr and never allocates: all I/O goes through Chakai
 * messages and the Chakai view, the caller owns the ToiForm struct and every value buffer.
 *
 * Minimal program (one field):
 *
 *     char value[64];
 *     ToiForm form;
 *     ChakaiProgram prog;
 *     ToiTextSpec spec = {"Your name", "type here", value, sizeof value, 0, NULL};
 *
 *     toi_form_init_text(&form, &spec);
 *     toi_program_init(&prog, &form);
 *     chakai_run(&prog, NULL);                 // Chakai restores the terminal
 *     {
 *         ToiResult r;
 *         if (toi_form_finished(&form, &r) && r.ok) { use(r.value); }
 *         toi_form_wipe(&form);                // zero the buffer when done with it
 *     }
 *
 * Several fields:
 *
 *     ToiForm form;
 *     char user[32];
 *     int plan;
 *     ToiTextSpec  u = {"Username", NULL, user, sizeof user, 0, NULL};
 *     ToiSelectSpec p = {"Plan", plans, 3, -1, 0, &plan};
 *     ToiRules req = {true, 3};
 *
 *     toi_form_init(&form);
 *     toi_form_set_rules(&form, toi_form_add_text(&form, &u), &req);
 *     toi_form_add_select(&form, &p);
 *     ... toi_program_init(&prog, &form); chakai_run(&prog, NULL); ...
 *
 * Keys (the full table is docs/keymap.md):
 *   Tab / Shift+Tab   next / previous field (wraps)       Up / Down   previous / next field
 *                     (text, password, confirm; a select uses Up / Down for its options)
 *   Enter             next field, or submit on the last one (the field must be valid)
 *   Esc, Ctrl+C       cancel: every buffer is wiped
 *   everything else   goes to the focused field (Ishidatami input / list / confirm keys)
 */
#ifndef TOI_TOI_H
#define TOI_TOI_H

#include <chakai/chakai.h>
#include <irodori/irodori.h>
#include <ishidatami/confirm.h>
#include <ishidatami/input.h>
#include <ishidatami/list.h>

#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Keep in sync with project(Toi VERSION ...) in CMakeLists.txt (checked at configure time). */
#define TOI_VERSION_MAJOR 0
#define TOI_VERSION_MINOR 4
#define TOI_VERSION_PATCH 0

/* Largest result buffer (bytes, including the NUL) a text / password field accepts. */
#define TOI_TEXT_MAX_CAP ISHIDATAMI_INPUT_MAX_CAP
/* Largest terminal size (columns / rows) the render functions accept. */
#define TOI_MAX_VIEW_WIDTH  1024
#define TOI_MAX_VIEW_HEIGHT 1024
/* Longest label / placeholder (bytes, without the NUL) kept; longer text is cut at a character. */
#define TOI_TEXT_MAX_LABEL 512
/* Longest error message (bytes, without the NUL) kept; longer text is cut at a character. */
#define TOI_TEXT_MAX_ERROR 256
/* Most fields one form holds. */
#define TOI_MAX_FIELDS 8
/* Rows a select field shows at once: the default, and the largest value a spec may ask for. */
#define TOI_SELECT_DEFAULT_VISIBLE 5
#define TOI_SELECT_MAX_VISIBLE     8
/* Most options a select field accepts. */
#define TOI_SELECT_MAX_OPTIONS ISHIDATAMI_LIST_MAX_ITEMS

/*
 * Functions returning int return a value >= 0 on success (0 for init, the index of the new field
 * for the add functions, the number of bytes written for render) and one of these negative
 * values on failure.
 */
typedef enum {
    TOI_OK         =  0,
    TOI_ERR_ARG    = -1, /* NULL / out-of-range argument, or text that is not valid UTF-8 */
    TOI_ERR_BUFFER = -2, /* output buffer too small, or the initial text does not fit */
    TOI_ERR_STATE  = -3, /* the form struct is inconsistent (not initialized, hand-edited), or the call is
                            not allowed in the form's state (adding a field to a finished form) */
    TOI_ERR_FULL   = -4  /* the form already holds TOI_MAX_FIELDS fields */
} ToiError;

typedef enum {
    TOI_FIELD_TEXT     = 0, /* one line of text (Ishidatami input) */
    TOI_FIELD_SELECT   = 1, /* one choice from a list (Ishidatami list) */
    TOI_FIELD_CONFIRM  = 2, /* yes / no (Ishidatami confirm) */
    TOI_FIELD_PASSWORD = 3  /* a text field that shows one '*' per character */
} ToiFieldKind;

typedef enum {
    TOI_STATUS_RUNNING   = 0, /* still being edited */
    TOI_STATUS_SUBMITTED = 1, /* Enter on the last field and every field valid: the values are final */
    TOI_STATUS_CANCELLED = 2  /* Esc or Ctrl+C: every buffer was wiped */
} ToiStatus;

/* How to create a text or password field. Strings are copied; `buf` is borrowed. */
typedef struct {
    const char *label;       /* line above the field; may be NULL; control characters are dropped */
    const char *placeholder; /* dimmed hint while the text is empty; may be NULL; sanitized like label */
    char       *buf;         /* caller-owned result buffer: where the typed text lives (required) */
    size_t      cap;         /* size of buf in bytes including the NUL: 2 .. TOI_TEXT_MAX_CAP */
    int         max_chars;   /* most characters (code points) allowed; 0 = limited only by cap */
    const char *initial;     /* starting text, valid UTF-8 without control characters; may be NULL */
} ToiTextSpec;

/* How to create a select field. `label` is copied; `options` and `out` are borrowed. */
typedef struct {
    const char        *label;        /* line above the options; may be NULL; sanitized like a text label */
    const char *const *options;      /* `count` NUL-terminated UTF-8 strings; must outlive the form (required) */
    int                count;        /* 1 .. TOI_SELECT_MAX_OPTIONS */
    int                initial;      /* option chosen at the start, or -1 for "nothing chosen yet" */
    int                visible_rows; /* options shown at once, 1 .. TOI_SELECT_MAX_VISIBLE; 0 = default (5, fewer if count is smaller) */
    int               *out;          /* caller's int: the chosen option index, or -1 (required) */
} ToiSelectSpec;

/* How to create a confirm field. `label` is the question and is copied; `out` is borrowed. */
typedef struct {
    const char *label;       /* the question; may be NULL; sanitized like a text label */
    bool        default_yes; /* the choice highlighted at the start */
    bool       *out;         /* caller's bool: true for Yes (required) */
} ToiConfirmSpec;

/*
 * Per-field validation rules (see toi_form_set_rules). They are checked when the user leaves the
 * field with Enter, and for every field when the form is submitted (toi_form_validate).
 */
typedef struct {
    bool required; /* text / password: not empty; select: something chosen; confirm: answered Yes */
    int  min_chars; /* text / password: at least this many characters when not empty (0 = no minimum) */
} ToiRules;

/* One field of a form. For Toi's use: change it only through the toi_form_* functions. */
typedef struct ToiField {
    ToiFieldKind      kind;
    char              label[TOI_TEXT_MAX_LABEL + 1];       /* sanitized copy */
    char              placeholder[TOI_TEXT_MAX_LABEL + 1]; /* sanitized copy; "" = none */
    char              error[TOI_TEXT_MAX_ERROR + 1];       /* sanitized copy; "" = no error */
    ToiRules          rules;
    IshidatamiInput   input;        /* TEXT / PASSWORD: its buf / cap are the caller's result buffer */
    IshidatamiList    list;         /* SELECT: items are the caller's options */
    IshidatamiConfirm confirm;      /* CONFIRM */
    int              *out_index;    /* SELECT: the caller's int, mirrors list.selected */
    bool             *out_yes;      /* CONFIRM: the caller's bool, mirrors confirm.choice_yes */
    int               visible_rows; /* SELECT: rows of the list region */
} ToiField;

/*
 * The form model. The caller allocates it (stack or static) and initializes it with
 * toi_form_init (then toi_form_add_*) or toi_form_init_text; there is no free function, but call
 * toi_form_wipe when a value buffer held something sensitive. A ToiForm may be copied by value
 * (it holds no pointer into itself); the value buffers, the select options and the bound out
 * pointers stay the caller's.
 */
typedef struct ToiForm {
    bool         initialized;
    ToiStatus    status;
    int          count;                  /* fields added so far */
    int          focus;                  /* index of the focused field */
    ToiField     fields[TOI_MAX_FIELDS];
    int          cols;                   /* last known terminal size, 0 = unknown */
    int          rows;
    IrodoriStyle label_style;
    IrodoriStyle prompt_style;
    IrodoriStyle hint_style;
    IrodoriStyle error_style;
} ToiForm;

/* The outcome of a form. */
typedef struct ToiResult {
    bool        ok;     /* true after submit, false after cancel (and while still running) */
    ToiStatus   status;
    const char *value;  /* single text / password field forms only: the caller's buffer (NUL-terminated) when ok, else NULL */
    size_t      len;    /* bytes of value (strlen), 0 when value is NULL */
} ToiResult;

/* ------------------------------------------------------------------ */
/* Create                                                              */
/* ------------------------------------------------------------------ */

/*
 * Initialize `f` as an empty form (status RUNNING, no fields). Add fields with toi_form_add_*;
 * a form needs at least one before it can be updated, drawn or finished. Calling it again
 * re-initializes. Returns TOI_OK or TOI_ERR_ARG (NULL f).
 */
int toi_form_init(ToiForm *f);

/*
 * Append a text (or password) field. Returns the index of the new field (>= 0), or
 * TOI_ERR_ARG (NULL f / spec / buf, cap < 2 or > TOI_TEXT_MAX_CAP, negative max_chars, `initial`
 * that is not valid UTF-8 or holds a control character), TOI_ERR_BUFFER (`initial` does not fit in
 * cap or has more than max_chars characters), TOI_ERR_STATE (f is not initialized or is not
 * RUNNING) or TOI_ERR_FULL (TOI_MAX_FIELDS fields already). On failure the form is not modified;
 * the result buffer is never touched when the other arguments are invalid or the form is full,
 * but is left empty when only `initial` was rejected. The first field added has the focus.
 * A password field edits like a text field but draws one '*' per character, never the text.
 */
int toi_form_add_text(ToiForm *f, const ToiTextSpec *spec);
int toi_form_add_password(ToiForm *f, const ToiTextSpec *spec);

/*
 * Append a select field. `*out` is set to the initial choice (-1 for none) at once and follows the
 * highlighted option from then on: moving the highlight chooses that option. Errors as above
 * (TOI_ERR_ARG: NULL f / spec / options / out, count out of range, initial < -1 or >= count,
 * visible_rows out of range).
 */
int toi_form_add_select(ToiForm *f, const ToiSelectSpec *spec);

/*
 * Append a confirm field. `*out` is set to default_yes at once and follows the highlighted choice
 * (Left / Right / y / n) from then on. Errors as above (NULL f / spec / out).
 */
int toi_form_add_confirm(ToiForm *f, const ToiConfirmSpec *spec);

/*
 * Convenience for the common single text field: toi_form_init + toi_form_add_text. Returns
 * TOI_OK or the error of the add; on failure *f is not modified. Calling it again re-initializes.
 */
int toi_form_init_text(ToiForm *f, const ToiTextSpec *spec);

/*
 * Set the validation rules of field `field` (replaces the previous ones; {false, 0} removes them).
 * Returns TOI_OK, TOI_ERR_ARG (NULL f / rules, field out of range, min_chars < 0, min_chars that
 * the field can never reach: more than cap - 1 or more than max_chars) or TOI_ERR_STATE
 * (f is not initialized). min_chars applies to text / password fields only; it is ignored for the
 * other kinds. A non-required empty text field is valid whatever min_chars says.
 */
int toi_form_set_rules(ToiForm *f, int field, const ToiRules *rules);

/* ------------------------------------------------------------------ */
/* Errors and validation                                               */
/* ------------------------------------------------------------------ */

/*
 * Attach an error message to a field; it is shown under the field. `message` is copied
 * sanitized (control characters dropped, tab / newline become a space, invalid UTF-8 becomes '?', cut at
 * TOI_TEXT_MAX_ERROR bytes at a character boundary). NULL or "" clears the error. Editing the
 * field, or validating it, replaces the message. Returns TOI_OK, TOI_ERR_ARG (NULL f, field out
 * of range) or TOI_ERR_STATE.
 */
int toi_form_set_error(ToiForm *f, int field, const char *message);

/* The field's error message (valid until the next call that changes the form), or NULL if it has
 * none or `f` / `field` are invalid. */
const char *toi_form_error(const ToiForm *f, int field);

/*
 * Validate every field against its rules now (what Enter on the last field does): each field's
 * error is set or cleared, and if any field is invalid the first invalid one gets the focus.
 * Messages are data in the form (toi_form_error), never a modal trap. Returns the number of
 * invalid fields (0 = the form is valid), or TOI_ERR_ARG (NULL f) / TOI_ERR_STATE. Replaces
 * messages set with toi_form_set_error. Does not submit.
 */
int toi_form_validate(ToiForm *f);

/* ------------------------------------------------------------------ */
/* Focus, reset, wipe, size                                            */
/* ------------------------------------------------------------------ */

/* Number of fields, or 0 for NULL. */
int toi_form_field_count(const ToiForm *f);

/* Index of the focused field, or -1 if `f` is NULL or not usable. */
int toi_form_focused(const ToiForm *f);

/* Move the focus to field `field` without validating anything. Returns TOI_OK, TOI_ERR_ARG (NULL
 * f, field out of range) or TOI_ERR_STATE (not usable, or not RUNNING). */
int toi_form_focus(ToiForm *f, int field);

/*
 * Wipe every value: text and password buffers are zeroed completely (cap bytes, not optimized
 * away) and emptied, a select goes to "nothing chosen" (*out = -1), a confirm to No (*out =
 * false), and every error message is cleared. The status is unchanged. NULL or an unusable form:
 * ignored.
 */
void toi_form_wipe(ToiForm *f);

/* Wipe, then start over: status RUNNING, focus on the first field, confirm fields back to their
 * default choice. NULL: ignored. */
void toi_form_reset(ToiForm *f);

/*
 * Tell the form the terminal size so the fields keep their horizontal scroll between frames.
 * Done for you by the Chakai program (toi_program_init) and by RESIZE messages. cols / rows <= 0
 * mean unknown; larger than TOI_MAX_VIEW_* are clamped. Returns TOI_OK, TOI_ERR_ARG or
 * TOI_ERR_STATE.
 */
int toi_form_set_size(ToiForm *f, int cols, int rows);

/* ------------------------------------------------------------------ */
/* Chakai-shaped update / view                                         */
/* ------------------------------------------------------------------ */

/*
 * Apply one message. Total over its inputs: NULL arguments, an unusable form, messages that are
 * not keys or resizes, unknown keys and any message after the form finished are ignored. `*cmd`
 * (if cmd != NULL) is always set to "none": the form never asks Chakai to quit, so it can be
 * embedded in a bigger model; check toi_form_finished after each update (the ready-made program
 * from toi_program_init does that and returns the quit command).
 */
void toi_form_update(ToiForm *f, const ChakaiMsg *msg, ChakaiCmd *cmd);

/*
 * Draw the form into a caller buffer for a terminal of `cols` x `rows` as an ANSI string
 * (UTF-8, NUL-terminated). Rows, top to bottom: for every field its label, its control (the
 * input, the list or the buttons) and one row for its error; then the hint row. Every row is
 * addressed absolutely and padded to the full width, so stale cells are overwritten; the focused
 * field is drawn last so a text field leaves the terminal cursor on its caret. Rows that do not
 * fit are not drawn (the hint goes first); a single-field form on a one-row terminal draws only
 * its control. Output rules as in Ishidatami: size query with dst == NULL / dst_sz == 0,
 * all-or-nothing, cols == 0 or rows == 0 returns 0. Returns the bytes written (excluding the NUL)
 * or TOI_ERR_ARG (NULL form, cols / rows negative or above TOI_MAX_VIEW_*, dst == NULL with
 * dst_sz != 0) / TOI_ERR_BUFFER / TOI_ERR_STATE.
 */
int toi_form_render(const ToiForm *f, int cols, int rows, irodori_color_level level,
                    char *dst, size_t dst_sz);

/*
 * Append the form to a Chakai frame: renders for chakai_view_size / chakai_view_color_level
 * and calls chakai_view_append. On a very wide terminal with a very tall form the frame can
 * outgrow the internal scratch buffer; the form is then drawn narrower (never cut in the middle
 * of a row). Returns 0 or a negative value (a ToiError, or the Chakai error of the append);
 * nothing is appended on error. Does not change the form.
 */
int toi_form_view(const ToiForm *f, ChakaiView *out);

/*
 * True once the form left the RUNNING state. Fills *out (may be NULL) either way; while running
 * *out is { false, TOI_STATUS_RUNNING, NULL, 0 }. After a submit `value` / `len` describe the
 * buffer of a form that has exactly one text or password field; for any other form read the
 * values from the buffers and out pointers you bound.
 */
bool toi_form_finished(const ToiForm *f, ToiResult *out);

/* ------------------------------------------------------------------ */
/* Ready-made Chakai program                                           */
/* ------------------------------------------------------------------ */

/*
 * Fill `prog` so that chakai_run(prog, term) runs `form` as the whole program: update forwards
 * to toi_form_update and returns the quit command once the form finished; view keeps the form's
 * size in sync and calls toi_form_view. `form` must outlive the run (it is the program's
 * model); free_model is NULL, so the caller keeps ownership. Returns TOI_OK or TOI_ERR_ARG.
 */
int toi_program_init(ChakaiProgram *prog, ToiForm *form);

#ifdef __cplusplus
}
#endif

#endif /* TOI_TOI_H */
