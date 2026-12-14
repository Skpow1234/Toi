/* Internal to Toi (not installed). */
#ifndef TOI_INTERNAL_H
#define TOI_INTERNAL_H

#include <toi/toi.h>

#include <stddef.h>

/* The glyph that shows where a text is cut off, and the mask a password field draws. */
#define TOI_ELLIPSIS "\xE2\x80\xA6" /* U+2026 */
#define TOI_MASK_CHAR '*'

/* Built-in validation messages (docs/contract.md lists them; the tests spell them out). */
#define TOI_MSG_REQUIRED        "This field is required."
#define TOI_MSG_MIN_CHARS       "Must be at least %d characters."
#define TOI_MSG_CHOOSE          "Choose one of the options."
#define TOI_MSG_MUST_BE_YES     "You must answer Yes."

/* True if `f` looks like a form built by toi_form_init / toi_form_add_* (not NULL, initialized,
 * 1..TOI_MAX_FIELDS fields, a focus in range, every field consistent). */
int toi_form_valid(const ToiForm *f);

/* Columns a text field gets for a terminal `cols` wide: room for the 2-column gutter when there is any. */
int toi_field_width(int cols);

/*
 * Copy `src` (may be NULL) into dst[0..cap) as sanitized UTF-8: control characters (C0, DEL, C1)
 * are dropped except TAB / LF / CR, which become a space; invalid UTF-8 bytes become '?'; the
 * copy is cut at a character boundary so that it fits with its NUL. Returns the bytes written
 * (excluding the NUL). cap must be >= 1.
 */
size_t toi_sanitize(char *dst, size_t cap, const char *src);

/* Characters (code points) in the first `len` bytes of valid UTF-8 `s`. */
size_t toi_count_chars(const char *s, size_t len);

/* Zero memory in a way the compiler may not remove. */
void toi_secure_zero(void *p, size_t n);

/* ---- validation (toi_validate.c) ---- */

/* Check one field against its rules. Returns 0 if valid; otherwise 1 and the message in msg. */
int toi_field_check(const ToiField *fld, char *msg, size_t cap);

/* Validate field `idx` now: set or clear its error. Returns 1 if it is invalid, else 0. */
int toi_validate_field(ToiForm *f, int idx);

/* ---- fields (toi_field_select.c / toi_field_confirm.c) ---- */

/* Build a select / confirm field from a checked spec into `out` (zeroed first). Return TOI_OK or a ToiError. */
int toi_select_make(ToiField *out, const ToiSelectSpec *spec);
int toi_confirm_make(ToiField *out, const ToiConfirmSpec *spec);

/* Result of a field consuming a key. */
typedef enum {
    TOI_KEY_IGNORED = 0, /* nothing happened */
    TOI_KEY_EDITED  = 1, /* the value (or the caret / highlight) changed: the error is stale */
    TOI_KEY_DONE    = 2  /* Enter: the field is finished, move on */
} ToiKeyResult;

ToiKeyResult toi_select_key(ToiField *fld, const ChakaiMsg *msg);
ToiKeyResult toi_confirm_key(ToiField *fld, const ChakaiMsg *msg);

/* Set the field's bound value to "nothing" (select -1, confirm No) and drop its state. */
void toi_select_wipe(ToiField *fld);
void toi_confirm_wipe(ToiField *fld);
/* Put a confirm field back to its default choice (and its bound value). */
void toi_confirm_reset(ToiField *fld);

#endif /* TOI_INTERNAL_H */
