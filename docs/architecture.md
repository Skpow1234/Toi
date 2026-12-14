# Toi - Architecture

## Layout

As implemented in M3 (v0.4.0; M1-M3 were developed together).

```text
toi/
  include/toi/toi.h             # the one public header
  src/
    internal.h                  # not installed
    toi_form.c                  # create / add fields, update (state machine, navigation), result, wipe / reset, size
    toi_field_select.c          # select field: wraps an Ishidatami list, value follows the highlight
    toi_field_confirm.c         # confirm field: wraps an Ishidatami confirm, value follows the highlighted answer
    toi_validate.c              # rules (required, min length) per field and for the whole form
    toi_render.c                # ANSI string rendering of the form (no raw escapes: widgets draw), label sanitizing
    toi_program.c               # the only file touching ChakaiView; ready-made ChakaiProgram
  cmake/Dependencies.cmake      # FetchContent pins (IRODORI_TAG, KUCHI_TAG, CHAKAI_TAG, ISHIDATAMI_TAG)
  examples/text_form.c          # M0 demo: one text field
  examples/signup_form.c        # M2 / M3 demo: validated multi-field form with select, confirm and password
  tests/
    fakes/chakai_fake.{h,c}     # scripted loop + frame buffer standing in for Chakai's runtime
    screen.h                    # tiny screen model: plays a frame onto a grid so snapshots read as text
    form_helpers.h              # key scripts and field builders shared by the form tests
    pty_harness.h               # pseudo-terminal harness for the integration tests
    check_no_raw_vt.cmake       # fails if src/, include/ or examples/ spell a raw terminal escape
    test_*.c                    # unit tests (label unit); test_text_form_pty.c, test_signup_form_pty.c (label integration)
    CMakeLists.txt
  .github/workflows/ci.yml
  docs/
  CMakeLists.txt
  CHANGELOG.md
  Containerfile
  .gitignore
  README.md
```

Data flow (everything inside Chakai's loop; Toi has no loop, no I/O and no allocation):

```text
 Chakai key / resize message
        |
  toi_program update -> toi_form_update
        |                    |  Esc / Ctrl+C ........ cancel: wipe every buffer, drop every error
        |                    |  Tab / Shift+Tab / Up / Down ... move the focus (validating the field left)
        |                    |  Enter (text, password) / Enter or a choice (select, confirm) on the last field
        |                    |        ... toi_form_validate on every field, submit only if all are valid
        |                    +-> the focused field: ishidatami_input_update / list_update / confirm_update
        |                    +-> status RUNNING / SUBMITTED / CANCELLED
        +-> chakai_cmd_quit once the status is not RUNNING
        |
  toi_program view -> chakai_view_size / color level -> toi_form_render
        |                 (per field: label, error row, control; then the hint row; the focused field last)
        +-> chakai_view_append
```

Rendering. Every row is addressed absolutely and padded to the full width by the Ishidatami widgets (viewport, input, list, confirm), so no row has to be cleared and Toi writes no escape sequence of its own: `tests/check_no_raw_vt.cmake` enforces this on `src/`, `include/` and `examples/`. A field is a block of rows: its label (the question for a confirm), its control (the input row, the list rows or the buttons) and one row for its error, always painted so a corrected field leaves nothing behind. A form with several fields has a two-column gutter marking the focused field with `>`; a single-field form keeps the M0 `> ` prompt in front of the input. After the last block comes the hint row. The focused field is painted last so a text field leaves the terminal cursor on its caret; rows that do not fit are not drawn (the hint goes first, nothing scrolls). A password field is drawn from a copy that holds one `*` per character, so the secret is never given to the renderer.

Validation. `ToiRules` (required, min characters) are checked on the field being left (Tab, Enter) and, on submit, for every field; messages are stored in the field (`toi_form_error`) and replaced when the field is edited. The built-in messages are English; `toi_form_set_error` lets the caller attach its own.
---

## API sketch

The original sketch (kept for orientation; the implemented signatures and the reasons for the differences are in [contract.md](contract.md#decisions-made-in-m0)):

```c
typedef enum {
    TOI_FIELD_TEXT,
    TOI_FIELD_SELECT,
    TOI_FIELD_CONFIRM
} ToiFieldKind;

typedef struct ToiField ToiField;
typedef struct ToiForm ToiForm;

typedef struct {
    bool ok;                 /* false on cancel */
    /* values: app-defined out pointers bound at field create */
} ToiResult;

void toi_form_update(ToiForm *f, const ChakaiMsg *msg, ChakaiCmd *cmd);
void toi_form_view(const ToiForm *f, void *out_buf);
bool toi_form_finished(const ToiForm *f, ToiResult *out);
```

Implemented in M0 (see `include/toi/toi.h`; the M1-M3 additions are the next paragraph): `toi_form_init_text(ToiForm *, const ToiTextSpec *)`, `toi_form_update` (as sketched), `toi_form_render` (string) and `toi_form_view(const ToiForm *, ChakaiView *)` (replaces `void *out_buf`), `toi_form_finished` (as sketched, `ToiResult` gained `status`, `value`, `len`), `toi_form_wipe`, `toi_form_reset`, `toi_form_set_size` and `toi_program_init` (the ready-made init/update/view bundle for `chakai_run`).

Added in M1-M3: `toi_form_init` + `toi_form_add_text` / `toi_form_add_password` / `toi_form_add_select` / `toi_form_add_confirm` (each binds the caller's buffer or out pointer), `toi_form_set_rules`, `toi_form_validate`, `toi_form_set_error` / `toi_form_error`, `toi_form_focus` / `toi_form_focused` / `toi_form_field_count`. `ToiFieldKind` gained `TOI_FIELD_PASSWORD` (value 3) next to the sketched text / select / confirm; there is no opaque `ToiField` (the struct is public but for Toi's use only, because Toi never allocates).

Forms are Chakai-shaped: same update/view discipline.

---

## Best approaches

1. **Chakai-native** — no second loop; Toi is a model.
2. **Reuse Ishidatami** — text field wraps input; select wraps list; confirm wraps confirm.
3. **Validation returns data** — messages in the model, not modal traps.
4. **Cancel restores** — leaving a form does not leave the tty dirty (Kuchi via Chakai); a cancelled form also wipes its buffer.
5. **Tiny field catalog** — add types only when an app needs them twice.
6. **Bind out-params explicitly** — C-friendly; avoid dynamic reflection. The bound out parameter is the caller's text buffer (text, password), `int` (select) or `bool` (confirm).
7. **Accessible keyboard path** — tab/enter/esc documented in [keymap.md](keymap.md) and checked by tests.
8. **A pure string renderer next to the Chakai adapter** — `toi_form_render` can be unit-tested with goldens; only `toi_program.c` touches `ChakaiView`.

---

## Tradeoffs

| Topic | Tradeoff |
|-------|----------|
| Sub-program vs embedded model | Isolation vs composition complexity. M0 offers both: `toi_program_init` for a whole-program form, the plain `toi_form_*` calls for embedding (the form never emits quit itself) |
| Dynamic field lists | Fixed capacity (`TOI_MAX_FIELDS` = 8) instead: no allocation, no ownership questions; `TOI_ERR_FULL` when exceeded |
| Inline validation vs on-submit | Both, kept simple: a field is checked when it is left, every field on submit; the form never traps the user in a modal state |
| Password fields | One `*` per character (the length is visible), never the text; the buffer is wiped on cancel and by `toi_form_wipe`. The caller still owns the buffer and must wipe it after use; Toi cannot clear copies the terminal or the OS made |
| Copy vs borrow label / placeholder | Copied (<= 512 bytes each) into the form: safe against caller lifetime and sanitized once, at the cost of ~1 KB in `ToiForm` |
| Size known to the field | Chakai sends no initial resize, so the program view tells the field its size (a const-cast on the caller's own mutable form) to keep horizontal scroll correct |
