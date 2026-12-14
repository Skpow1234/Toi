/* Internal to Toi (not installed). */
#ifndef TOI_INTERNAL_H
#define TOI_INTERNAL_H

#include <toi/toi.h>

#include <stddef.h>

/* True if `f` looks like a form made by toi_form_init_text (not NULL, known kind, buffer set). */
int toi_form_valid(const ToiForm *f);

/* Columns the field gets for a terminal `cols` wide: room for the "> " prompt when there is any. */
int toi_field_width(int cols);

/*
 * Copy `src` (may be NULL) into dst[0..cap) as sanitized UTF-8: control characters (C0, DEL, C1)
 * are dropped except TAB / LF / CR, which become a space; invalid UTF-8 bytes become '?'; the
 * copy is cut at a character boundary so that it fits with its NUL. Returns the bytes written
 * (excluding the NUL). cap must be >= 1.
 */
size_t toi_sanitize(char *dst, size_t cap, const char *src);

#endif /* TOI_INTERNAL_H */
