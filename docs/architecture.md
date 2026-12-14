# Toi - Architecture

## Layout

As implemented in M0 (v0.1.0); `(planned)` files arrive with later milestones.

```text
toi/
  include/toi/toi.h             # the one public header
  src/
    internal.h                  # not installed
    toi_form.c                  # create, update (state machine), result, wipe / reset, size
    toi_render.c                # ANSI string rendering of the form, label sanitizing
    toi_program.c               # the only file touching ChakaiView; ready-made ChakaiProgram
    toi_field_select.c          # (planned, M1)
    toi_field_confirm.c         # (planned, M2)
    toi_validate.c              # (planned, M2)
  cmake/Dependencies.cmake      # FetchContent pins (IRODORI_TAG, KUCHI_TAG, CHAKAI_TAG, ISHIDATAMI_TAG)
  examples/text_form.c          # M0 demo (examples/signup_form.c planned for M3)
  tests/
    fakes/chakai_fake.{h,c}     # scripted loop + frame buffer standing in for Chakai's runtime
    pty_harness.h               # pseudo-terminal harness for the integration tests
    test_*.c                    # unit tests (label unit) and test_text_form_pty.c (label integration)
    CMakeLists.txt
  .github/workflows/ci.yml
  docs/
  CMakeLists.txt
  CHANGELOG.md
  Containerfile
  .gitignore
  README.md
```

Data flow in M0 (everything inside Chakai's loop; Toi has no loop, no I/O and no allocation):

```text
 Chakai key / resize message
        |
  toi_program update -> toi_form_update -> ishidatami_input_update   (edits the caller's buffer in place)
        |                    |
        |                    +-> status RUNNING / SUBMITTED / CANCELLED
        +-> chakai_cmd_quit once the status is not RUNNING
        |
  toi_program view -> chakai_view_size / color level -> toi_form_render
        |                 (label row, "> " + ishidatami_input_view, hint row; Irodori styles)
        +-> chakai_view_append
```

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

Implemented in M0 (see `include/toi/toi.h`): `toi_form_init_text(ToiForm *, const ToiTextSpec *)`, `toi_form_update` (as sketched), `toi_form_render` (string) and `toi_form_view(const ToiForm *, ChakaiView *)` (replaces `void *out_buf`), `toi_form_finished` (as sketched, `ToiResult` gained `status`, `value`, `len`), `toi_form_wipe`, `toi_form_reset`, `toi_form_set_size` and `toi_program_init` (the ready-made init/update/view bundle for `chakai_run`).

Forms are Chakai-shaped: same update/view discipline.

---

## Best approaches

1. **Chakai-native** — no second loop; Toi is a model.
2. **Reuse Ishidatami** — text field wraps input; select wraps list; confirm wraps confirm.
3. **Validation returns data** — messages in the model, not modal traps.
4. **Cancel restores** — leaving a form does not leave the tty dirty (Kuchi via Chakai); a cancelled form also wipes its buffer.
5. **Tiny field catalog** — add types only when an app needs them twice.
6. **Bind out-params explicitly** — C-friendly; avoid dynamic reflection. In M0 the bound out parameter is the caller's text buffer.
7. **Accessible keyboard path** — tab/enter/esc documented (M0: Enter submits, Esc and Ctrl+C cancel; editing keys are Ishidatami's input keys).
8. **A pure string renderer next to the Chakai adapter** — `toi_form_render` can be unit-tested with goldens; only `toi_program.c` touches `ChakaiView`.

---

## Tradeoffs

| Topic | Tradeoff |
|-------|----------|
| Sub-program vs embedded model | Isolation vs composition complexity. M0 offers both: `toi_program_init` for a whole-program form, the plain `toi_form_*` calls for embedding (the form never emits quit itself) |
| Dynamic field lists | Flexible vs ownership headaches in C |
| Inline validation vs on-submit | UX vs simpler state |
| Password fields | Needed for real apps; careful echo + memory zeroing |
| Copy vs borrow label / placeholder | Copied (<= 512 bytes each) into the form: safe against caller lifetime and sanitized once, at the cost of ~1 KB in `ToiForm` |
| Size known to the field | Chakai sends no initial resize, so the program view tells the field its size (a const-cast on the caller's own mutable form) to keep horizontal scroll correct |
