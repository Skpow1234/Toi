# Toi - Security notes

## Security notes

- Bound all text field buffers.
- Wipe secrets on free if password fields exist.
- Do not log field values by default.
- Submit handlers in apps must still treat values as untrusted.

## What Toi does about them

- **Bounded buffers:** the result buffer is the caller's (`cap` 2 .. `TOI_TEXT_MAX_CAP` = 4096 bytes); the field never writes past `cap`, drops characters that do not fit and honors `max_chars`. Toi never allocates.
- **Wipe:** `toi_form_wipe` zeroes the *whole* buffer (all `cap` bytes, through a volatile write the compiler may not drop) and empties the field. Cancel (Esc / Ctrl+C) wipes it automatically. Submit leaves the value in place for the app, which should call `toi_form_wipe` when done; the demo does. This is the contract the password field (M3) reuses. Not covered: copies the *terminal* or the OS may hold (scrollback, the typed bytes in Kuchi's input buffer or in the kernel tty buffer), and stack copies the compiler may leave of a `ToiForm` copied by value (the struct holds no text, only the label and placeholder).
- **Password field (M3):** a password field is an ordinary text field whose frames show one `*` per character: the renderer is given a copy that holds only the stars, so the secret never reaches the output (the length does show; there is no way to hide it without hiding the caret). Cancel wipes the whole buffer, stale bytes after the terminating NUL included; `toi_form_wipe` does the same on demand and also resets the field's caret and scroll. A submitted password stays in the caller's buffer until the caller wipes it. The form struct holds no copy of the text (a test searches the struct for the secret). The `signup_form` demo prints only the password's length and wipes every buffer before it exits. Same limits as above: terminal and OS copies are out of Toi's reach.
- **Validation messages:** the built-in messages are fixed English strings; a message set with `toi_form_set_error` is sanitized like a label (control characters dropped, tab / newline become a space, invalid UTF-8 becomes `?`) and cut at `TOI_TEXT_MAX_ERROR` (256) bytes, then clipped to the terminal width with an ellipsis. Messages never contain the field's value.
- **No logging, no stdout:** the library never writes anything outside the Chakai frame. The demo prints the submitted value to stderr on purpose (that is its job); it prints no value on cancel.
- **Terminal escape injection:** `label`, `placeholder` and error messages come from the app and may come from untrusted data, so they are sanitized when the form is created (control characters, including ESC, are dropped; invalid UTF-8 becomes `?`), and are always printed as plain text. Toi writes no escape sequence of its own either: every row is drawn by the Ishidatami widgets, and `tests/check_no_raw_vt.cmake` fails the tests if `src/`, `include/` or `examples/` spell one. Typed and `initial` text is limited by Ishidatami's input to valid UTF-8 without control characters. Values handed to the app are therefore free of control characters, but are still untrusted input: validate length, content and meaning.
- **Untrusted size values:** terminal sizes are clamped to 1024 x 1024; the rendering buffer is fixed-size. When a very wide terminal and a very tall form would not fit the frame buffer, the program view draws the form narrower instead of failing (a unit test covers it). Field counts are bounded (`TOI_MAX_FIELDS`), select options by `TOI_SELECT_MAX_OPTIONS`.
