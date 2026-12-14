# Toi - Keymap

The keys a Toi form understands, as implemented in `toi_form_update` and checked by `tests/test_keymap.c` (and, on a pseudo-terminal, by `tests/test_signup_form_pty.c` against the `signup_form` example). The hint row at the bottom of the form shows the keys of the focused field.

Keys reach the form as Chakai messages decoded by Kuchi: Toi never reads the terminal. A key with Ctrl or Alt is ignored unless this table lists it (Shift is allowed). Esc shares its first byte with escape sequences, so how quickly a lone Esc is recognized is up to Kuchi and the terminal (not measured here); Ctrl+C is an ordinary key in raw mode, so it does not depend on that.

## Form level (every field kind)

Checked first, before the focused field sees the key.

| Key | Effect |
|-----|--------|
| Esc, Ctrl+C | Cancel: every buffer is wiped (a password included), every error is cleared, the status becomes `TOI_STATUS_CANCELLED`. Alt+Esc, Ctrl+Esc and other Ctrl / Alt combinations do nothing. |
| Tab | Next field; the last one wraps to the first. The field being left is validated and its message (if any) appears under it. |
| Shift+Tab | Previous field; the first one wraps to the last. Same validation of the field being left. |
| Down | Next field, no wrap. Not in a select (see below). |
| Up | Previous field, no wrap. Not in a select (see below). |
| Enter (text, password) | If the field is valid: next field, or submit when it is the last one. If it is not valid, the focus stays and the message is shown. |

Tab, Shift+Tab, Up and Down navigate only when the form has more than one field. In a single-field form they go to the field instead (a text field ignores them, a confirm toggles on Tab).

Submitting (Enter on the last field, or the answer that ends a select / confirm that is last) validates **every** field: all messages are set, and if any field is invalid the form does not submit and the focus moves to the first invalid field.

## Text field and password field

The key bindings are those of the Ishidatami input; a password field edits exactly like a text field and only draws differently (one `*` per character).

| Key | Effect |
|-----|--------|
| a printable character | insert at the caret (up to `max_chars` and the buffer size) |
| Left, Right | move the caret by one character |
| Home, End, Ctrl+A, Ctrl+E | caret to the start / end |
| Backspace, Delete | delete the character before / under the caret |
| Ctrl+U, Ctrl+K, Ctrl+W | delete to the start / to the end / the word before the caret |

Any edit clears the field's error message.

## Select field

| Key | Effect |
|-----|--------|
| Up, `k` / Down, `j` | highlight the previous / next option (clamped); the highlighted option is the value |
| Home, `g` / End, `G` | first / last option |
| PageUp / PageDown | move by one page (the visible rows) |
| Enter | choose the highlighted option and move on (or submit when the select is the last field) |

The value (`*out`) follows the highlight, so moving the highlight chooses an option; `-1` means nothing was chosen yet. Up and Down belong to the list inside a select, so leave it with Tab / Shift+Tab or Enter.

## Confirm field

| Key | Effect |
|-----|--------|
| Left | answer Yes |
| Right | answer No |
| `y`, `Y` / `n`, `N` | answer Yes / No |
| Tab | in a single-field form only: toggle the answer (in a bigger form Tab moves to the next field) |
| Enter | keep the highlighted answer and move on (or submit when the confirm is the last field) |

Esc cancels the whole form; it does not answer No. `*out` follows the highlighted answer.

## Not bound

PageUp / PageDown in a text field, function keys, the mouse (click-to-focus is a roadmap item), Ctrl+Z and every other Ctrl / Alt combination: ignored.

See also [contract.md](contract.md) for the API and [architecture.md](architecture.md) for the layout.
