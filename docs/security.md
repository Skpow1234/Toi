# Toi - Security notes

## Security notes

- Bound all text field buffers.
- Wipe secrets on free if password fields exist.
- Do not log field values by default.
- Submit handlers in apps must still treat values as untrusted.

## What M0 does about them

- **Bounded buffers:** the result buffer is the caller's (`cap` 2 .. `TOI_TEXT_MAX_CAP` = 4096 bytes); the field never writes past `cap`, drops characters that do not fit and honors `max_chars`. Toi never allocates.
- **Wipe:** `toi_form_wipe` zeroes the *whole* buffer (all `cap` bytes, through a volatile write the compiler may not drop) and empties the field. Cancel (Esc / Ctrl+C) wipes it automatically. Submit leaves the value in place for the app, which should call `toi_form_wipe` when done; the demo does. This is the contract the planned password field (M3) will reuse. Not covered: copies the *terminal* or the OS may hold (scrollback, the typed bytes in Kuchi's input buffer or in the kernel tty buffer), and stack copies the compiler may leave of a `ToiForm` copied by value (the struct holds no text, only the label and placeholder).
- **No logging, no stdout:** the library never writes anything outside the Chakai frame. The demo prints the submitted value to stderr on purpose (that is its job); it prints no value on cancel.
- **Terminal escape injection:** `label` and `placeholder` come from the app and may come from untrusted data, so they are sanitized when the form is created (control characters, including ESC, are dropped; invalid UTF-8 becomes `?`), and are always printed as plain text. Typed and `initial` text is limited by Ishidatami's input to valid UTF-8 without control characters. Values handed to the app are therefore free of control characters, but are still untrusted input: validate length, content and meaning.
- **Untrusted size values:** terminal sizes are clamped to 1024 x 1024; the rendering scratch buffer is fixed-size and sized for that maximum (a unit test renders the maximum case).
