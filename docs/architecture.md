# Toi - Architecture

## Suggested layout

```text
toi/
  include/toi/toi.h
  src/
    toi_form.c
    toi_field_text.c
    toi_field_select.c
    toi_field_confirm.c
    toi_validate.c
  cmake/Dependencies.cmake      # FetchContent pins (CHAKAI_TAG, ISHIDATAMI_TAG, IRODORI_TAG)
  tests/
    fakes/chakai_fake.{h,c}     # scripted msg driver for unit tests
  examples/signup_form.c
  docs/
  CMakeLists.txt
  CHANGELOG.md
  Containerfile
  .gitignore
  README.md
```

---

## API sketch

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

Forms are Chakai-shaped: same update/view discipline.

---

## Best approaches

1. **Chakai-native** — no second loop; Toi is a model.
2. **Reuse Ishidatami** — text field wraps input; select wraps list; confirm wraps confirm.
3. **Validation returns data** — messages in the model, not modal traps.
4. **Cancel restores** — leaving a form does not leave the tty dirty (Kuchi via Chakai).
5. **Tiny field catalog** — add types only when an app needs them twice.
6. **Bind out-params explicitly** — C-friendly; avoid dynamic reflection.
7. **Accessible keyboard path** — tab/enter/esc documented.

---

## Tradeoffs

| Topic | Tradeoff |
|-------|----------|
| Sub-program vs embedded model | Isolation vs composition complexity |
| Dynamic field lists | Flexible vs ownership headaches in C |
| Inline validation vs on-submit | UX vs simpler state |
| Password fields | Needed for real apps; careful echo + memory zeroing |
