/*
 * Toi - forms and prompts for the Chakai stack (C17, static library).
 *
 * The only public header. API status: experimental until v1.0.0 (see docs/contract.md).
 *
 * v0.1.0 (M0): one text field with submit / cancel, wired as a Chakai program.
 *
 * A form is a Chakai-shaped model: `toi_form_update` is its only mutator, `toi_form_view` /
 * `toi_form_render` draw it, `toi_form_finished` reports the outcome. Toi never reads the
 * terminal, never writes to stdout/stderr and never allocates: all I/O goes through Chakai
 * messages and the Chakai view, the caller owns the ToiForm struct and the result buffer.
 *
 * Minimal program:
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
 * Keys of the text field (Ishidatami's input keys, see ishidatami/input.h, plus):
 *   Enter       submit (the text stays in the buffer; an empty text is a valid submit in M0)
 *   Esc         cancel (the buffer is wiped)
 *   Ctrl+C      cancel too (the terminal is raw, so it is an ordinary key)
 */
#ifndef TOI_TOI_H
#define TOI_TOI_H

#include <chakai/chakai.h>
#include <irodori/irodori.h>
#include <ishidatami/input.h>

#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Keep in sync with project(Toi VERSION ...) in CMakeLists.txt (checked at configure time). */
#define TOI_VERSION_MAJOR 0
#define TOI_VERSION_MINOR 1
#define TOI_VERSION_PATCH 0

/* Largest result buffer (bytes, including the NUL) a text field accepts. */
#define TOI_TEXT_MAX_CAP ISHIDATAMI_INPUT_MAX_CAP
/* Largest terminal size (columns / rows) the render functions accept. */
#define TOI_MAX_VIEW_WIDTH  1024
#define TOI_MAX_VIEW_HEIGHT 1024
/* Longest label / placeholder (bytes, without the NUL) kept; longer text is cut at a character. */
#define TOI_TEXT_MAX_LABEL 512

/*
 * Functions returning int return a value >= 0 on success (0 for init, the number of bytes
 * written for render) and one of these negative values on failure.
 */
typedef enum {
    TOI_OK         =  0,
    TOI_ERR_ARG    = -1, /* NULL / out-of-range argument, or text that is not valid UTF-8 */
    TOI_ERR_BUFFER = -2, /* output buffer too small, or the initial text does not fit */
    TOI_ERR_STATE  = -3  /* the form struct is inconsistent (not initialized, hand-edited) */
} ToiError;

typedef enum {
    TOI_FIELD_TEXT = 0   /* select and confirm fields are planned for M1 / M2 */
} ToiFieldKind;

typedef enum {
    TOI_STATUS_RUNNING   = 0, /* still being edited */
    TOI_STATUS_SUBMITTED = 1, /* Enter: the buffer holds the value */
    TOI_STATUS_CANCELLED = 2  /* Esc or Ctrl+C: the buffer was wiped */
} ToiStatus;

/* How to create a text field. Strings are copied; `buf` is borrowed. */
typedef struct {
    const char *label;       /* line above the field; may be NULL; control characters are dropped */
    const char *placeholder; /* dimmed hint while the text is empty; may be NULL; sanitized like label */
    char       *buf;         /* caller-owned result buffer: where the typed text lives (required) */
    size_t      cap;         /* size of buf in bytes including the NUL: 2 .. TOI_TEXT_MAX_CAP */
    int         max_chars;   /* most characters (code points) allowed; 0 = limited only by cap */
    const char *initial;     /* starting text, valid UTF-8 without control characters; may be NULL */
} ToiTextSpec;

/*
 * The form model. The caller allocates it (stack or static) and initializes it with
 * toi_form_init_text; there is no free function, but call toi_form_wipe when the result buffer
 * held something sensitive. Fields are for Toi's use: read the outcome with toi_form_finished.
 * A ToiForm may be copied by value (it holds no pointer into itself); the result buffer stays
 * the caller's.
 */
typedef struct ToiForm {
    ToiFieldKind    kind;
    ToiStatus       status;
    char            label[TOI_TEXT_MAX_LABEL + 1];       /* sanitized copy */
    char            placeholder[TOI_TEXT_MAX_LABEL + 1]; /* sanitized copy; "" = none */
    IshidatamiInput input;       /* the field: its buf / cap are the caller's result buffer */
    int             cols;        /* last known terminal size, 0 = unknown */
    int             rows;
    IrodoriStyle    label_style;
    IrodoriStyle    prompt_style;
    IrodoriStyle    hint_style;
} ToiForm;

/* The outcome of a form. */
typedef struct ToiResult {
    bool        ok;     /* true after submit, false after cancel (and while still running) */
    ToiStatus   status;
    const char *value;  /* the caller's result buffer (NUL-terminated) when ok, else NULL */
    size_t      len;    /* bytes of value (strlen), 0 when not ok */
} ToiResult;

/* ------------------------------------------------------------------ */
/* Create / reset / wipe                                               */
/* ------------------------------------------------------------------ */

/*
 * Initialize `f` as a single text field (status RUNNING, focused, empty or `spec->initial`).
 * Returns TOI_OK, TOI_ERR_ARG (NULL f / spec / buf, cap < 2 or > TOI_TEXT_MAX_CAP, negative
 * max_chars, `initial` that is not valid UTF-8 or holds a control character) or TOI_ERR_BUFFER
 * (`initial` does not fit in cap or has more than max_chars characters). On failure *f is not
 * modified; the result buffer is never touched when the other arguments are invalid, but is left
 * empty when only `initial` was rejected. Calling it again re-initializes the form.
 */
int toi_form_init_text(ToiForm *f, const ToiTextSpec *spec);

/* Zero the whole result buffer (cap bytes, not optimized away) and empty the text. The status
 * is unchanged. NULL or an uninitialized form: ignored. */
void toi_form_wipe(ToiForm *f);

/* Wipe, then start over: status RUNNING, field focused. NULL: ignored. */
void toi_form_reset(ToiForm *f);

/*
 * Tell the form the terminal size so the field keeps its horizontal scroll between frames.
 * Done for you by the Chakai program (toi_program_init) and by RESIZE messages. cols / rows <= 0
 * mean unknown; larger than TOI_MAX_VIEW_* are clamped. Returns TOI_OK, TOI_ERR_ARG or
 * TOI_ERR_STATE.
 */
int toi_form_set_size(ToiForm *f, int cols, int rows);

/* ------------------------------------------------------------------ */
/* Chakai-shaped update / view                                         */
/* ------------------------------------------------------------------ */

/*
 * Apply one message. Total over its inputs: NULL arguments, an uninitialized form, messages
 * that are not keys or resizes, unknown keys and any message after the form finished are
 * ignored. `*cmd` (if cmd != NULL) is always set to "none": the form never asks Chakai to
 * quit, so it can be embedded in a bigger model; check toi_form_finished after each update (the
 * ready-made program from toi_program_init does that and returns the quit command).
 */
void toi_form_update(ToiForm *f, const ChakaiMsg *msg, ChakaiCmd *cmd);

/*
 * Draw the form into a caller buffer for a terminal of `cols` x `rows` as an ANSI string
 * (UTF-8, NUL-terminated): label row, "> " + field row (last, so the terminal cursor ends on
 * the caret), blank row, hint row; every row is addressed absolutely and cleared, and the rest
 * of the screen below is cleared. A smaller terminal drops the hint first (< 4 rows), then the
 * label (1 row). Output rules as in Ishidatami: size query with dst == NULL / dst_sz == 0,
 * all-or-nothing, cols == 0 or rows == 0 returns 0. Returns the bytes written (excluding the
 * NUL) or TOI_ERR_ARG (NULL form, cols / rows negative or above TOI_MAX_VIEW_*, dst == NULL with
 * dst_sz != 0) / TOI_ERR_BUFFER / TOI_ERR_STATE.
 */
int toi_form_render(const ToiForm *f, int cols, int rows, irodori_color_level level,
                    char *dst, size_t dst_sz);

/*
 * Append the form to a Chakai frame: renders for chakai_view_size / chakai_view_color_level
 * and calls chakai_view_append. Returns 0 or a negative value (a ToiError, or the Chakai error
 * of the append); nothing is appended on error. Does not change the form.
 */
int toi_form_view(const ToiForm *f, ChakaiView *out);

/*
 * True once the form left the RUNNING state. Fills *out (may be NULL) either way; while running
 * *out is { false, TOI_STATUS_RUNNING, NULL, 0 }.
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
