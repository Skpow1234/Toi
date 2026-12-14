# Toi - Contract

What a consumer can rely on. Derived from the "Suggested layout" and "API sketch" in [architecture.md](architecture.md); the additions and deviations made for v0.1.0 are listed under [Decisions (made in M0)](#decisions-made-in-m0) and those of v0.2.0-v0.4.0 under [Decisions (made in M1-M3)](#decisions-made-in-m1-m3). The keys are in [keymap.md](keymap.md).

## Public headers

| Header | Purpose | Stability |
|--------|---------|-----------|
| `include/toi/toi.h` | Main (and only planned) public header: `ToiFieldKind`, `ToiForm` / `ToiField` / `ToiTextSpec` / `ToiSelectSpec` / `ToiConfirmSpec` / `ToiRules` / `ToiResult` / `ToiStatus` / `ToiError`, `toi_form_init` + `toi_form_add_text` / `_password` / `_select` / `_confirm` (or `toi_form_init_text`), `toi_form_set_rules`, `toi_form_validate`, `toi_form_set_error` / `toi_form_error`, `toi_form_field_count` / `_focused` / `_focus`, `toi_form_update`, `toi_form_view`, `toi_form_render`, `toi_form_finished`, `toi_form_wipe` / `toi_form_reset` / `toi_form_set_size`, `toi_program_init`, limits (`TOI_MAX_FIELDS` ...), version macros | experimental |

Everything under `src/` (`toi_form.c`, `toi_field_select.c`, `toi_field_confirm.c`, `toi_validate.c`, `toi_render.c`, `toi_program.c`, `internal.h`) is internal. Upstream types used in signatures (`ChakaiMsg`, `ChakaiCmd`, `ChakaiView`, `ChakaiProgram`, `IshidatamiInput`, `IshidatamiList`, `IshidatamiConfirm`, `irodori_color_level`, `IrodoriStyle`) come from the upstream headers at the pinned tags, which `toi/toi.h` includes; Toi never redefines them.

---

## Versioning

- Tag scheme (same in every repo): M0 -> `v0.1.0`, M1 -> `v0.2.0`, M2 -> `v0.3.0`, M3 -> `v0.4.0`.
- `v1.0.0` = success metrics in [milestones.md](milestones.md#success-metrics) met **and** this contract declared stable.
- All `0.x` releases: a minor bump **may** break the API. Consumers pin an **exact tag**.
- Version macros in `toi/toi.h`: `TOI_VERSION_MAJOR`, `TOI_VERSION_MINOR`, `TOI_VERSION_PATCH`. CMake fails at configure time if they disagree with `project(Toi VERSION ...)`, and `test_version` checks them again against the project version (so the tests do not hard-code a release).
- Exported CMake targets: `Toi::toi` (the plain target `toi` is also created). Options: `TOI_WARNINGS_AS_ERRORS` (default OFF), `TOI_BUILD_TESTS` and `TOI_BUILD_EXAMPLES` (default ON only when Toi is the top-level project).
- Upgrade flow: tag the upstream repo first, then bump the consumer's `<DEP>_TAG` (for example `TOI_TAG` in a consumer of Toi) and run its integration tests.
- Changes are recorded in `CHANGELOG.md`.

---

## API stability

| API group | Status | Notes |
|-----------|--------|-------|
| Form model: `ToiForm`, `toi_form_init`, `toi_form_init_text`, `toi_form_update`, `toi_form_view`, `toi_form_render`, `toi_form_finished` | experimental | Core of the library (Chakai-shaped update/view); shape may still change before v1.0.0 |
| Chakai program bundle: `toi_program_init` | experimental | A ready-made `ChakaiProgram` that runs one form as the whole program |
| Result: `ToiResult` (`ok` false on cancel), `ToiStatus` | experimental | Value delivery is via the bound caller buffers / out pointers (see Decisions) |
| Buffer lifecycle: `toi_form_wipe`, `toi_form_reset` | experimental | Wipe covers password fields (M3) |
| Fields: `ToiFieldKind` (text, select, confirm, password), `ToiTextSpec`, `ToiSelectSpec`, `ToiConfirmSpec`, `toi_form_add_*` | experimental | Fixed capacity `TOI_MAX_FIELDS` = 8; the struct `ToiField` is public for sizing only |
| Navigation: `toi_form_focus`, `toi_form_focused`, `toi_form_field_count` and the Tab / Shift+Tab / Up / Down keys | experimental | Keys: [keymap.md](keymap.md) |
| Validation: `ToiRules`, `toi_form_set_rules`, `toi_form_validate`, `toi_form_set_error`, `toi_form_error` | experimental | Only `required` and `min_chars`; built-in English messages; no custom validators yet (see Open items) |
| Version macros (`TOI_VERSION_*`) | experimental | Names fixed by the shared scheme; stable at v1.0.0 |
| `src/*` | internal | Not installed, not supported |

Nothing is `stable` before v1.0.0.

---

## Conventions

- **Prefix:** public symbols use `toi_` (functions) and `Toi` / `TOI_` (types, enums, macros).
- **Ownership / lifetime:** Toi never allocates. The caller owns the `ToiForm` struct (stack or static) and the result buffer (`ToiTextSpec.buf` / `cap`) and every bound out pointer (`int *` for a select, `bool *` for a confirm), which must outlive the form; a text field edits its buffer in place. The select `options` array must outlive the form too. Labels, placeholders and error messages are copied (sanitized) into the form, so they need not outlive the call that took them. There is no `free`: call `toi_form_wipe` when the buffer held something sensitive.
- **Errors:** every function that can fail returns `int` (`>= 0` success, the field index for the `toi_form_add_*` functions, a negative `ToiError` on failure); programming errors are reported via return values, never `exit` / `abort`. Validation failures are data in the model (`toi_form_error`), never modal traps. `toi_form_update` and `toi_form_finished` are total: bad arguments are ignored.
- **Thread safety:** a form is not thread-safe; use it from the Chakai update/view context only.
- **No hidden global state / no console I/O:** Toi never includes console headers, never reads stdin and never writes to stdout or stderr (the demo, not the library, prints the result); all I/O goes through Chakai messages and the Chakai view. No static mutable state.
- **Static library only:** source compatibility at a given tag; no ABI promise.

---

## Compatibility

Current Toi version works with the upstream versions below (mirrors [relations.md](relations.md#requires)). See `CHANGELOG.md` for per-release notes.

| Dependency | Kind | Min version (M1-M3) | Pinned by default |
|------------|------|------------------|-------------------|
| Chakai | hard | v0.2.0 | v0.2.0 |
| Ishidatami | hard | v0.3.0 (M0 alone needed only v0.2.0) | v0.3.0 |
| Irodori | hard | v0.2.0 | v0.2.0 |
| Ryouiki | optional | TBD | - |

Kuchi (v0.1.0) is fetched because Chakai needs it; Toi never includes or links it directly. Irodori v0.2.0 is pinned (not v0.3.0): Toi does not use the join / stack helpers of v0.3.0, and Ishidatami v0.3.0 itself pins v0.2.0.

---

## Decisions (made in M0)

Made while implementing M0 (v0.1.0); all of them stay `experimental` and may change in a 0.x minor. They resolve the matching items that used to be open. Where the API sketch in [architecture.md](architecture.md#api-sketch) differs, this section wins.

- **Shape.** M0 has one form kind: a single text field. Create with `toi_form_init_text(ToiForm *, const ToiTextSpec *)` (spec: `label`, `placeholder`, `buf`, `cap`, `max_chars`, `initial`). *Resolves "Form/field lifecycle API" for M0*: no allocation, no free; `toi_form_wipe` zeroes the buffer, `toi_form_reset` restarts a finished form. The multi-field API came in M1 (see [Decisions (made in M1-M3)](#decisions-made-in-m1-m3)).
- **Update.** `void toi_form_update(ToiForm *, const ChakaiMsg *, ChakaiCmd *)` as in the sketch. It always sets `*cmd` to "none": a form never asks Chakai to quit, so it can be embedded in a bigger model that checks `toi_form_finished`. Messages after the form finished are ignored.
- **Program bundle.** `toi_program_init(ChakaiProgram *, ToiForm *)` fills a ready-made `ChakaiProgram`: update forwards to `toi_form_update` and returns `chakai_cmd_quit` once the form finished; view keeps the form's size in sync and calls `toi_form_view`; `init` and `free_model` are NULL (the app keeps ownership). The app calls `chakai_run(&prog, NULL)` itself, so the terminal is opened and restored by Chakai. Chakai sends no resize message before the first frame, so the program view reads `chakai_view_size` and updates the field's width (it casts the const model pointer, which is the caller's mutable form, to do so); the plain `toi_form_view` / `toi_form_render` never mutate.
- **View output type** (*resolves the `toi_form_view` open item*). The sketch's `void *out_buf` is replaced by two functions: `int toi_form_render(const ToiForm *, int cols, int rows, irodori_color_level, char *dst, size_t dst_sz)` renders into a caller buffer as an ANSI string (pure, size-query with `dst == NULL`, all-or-nothing, same rules as Ishidatami's views) and `int toi_form_view(const ToiForm *, ChakaiView *)` renders for Chakai's size and color level and appends to the frame. `ChakaiView` is opaque and exists only in a running program, so the string function is what the unit tests golden. M0 layout of a single field, still true for a one-field form: label row, `> ` + field row, error row (blank, new in M1), hint row (`Enter submit  Esc cancel`); every row is addressed absolutely and padded to the full width, the field row is drawn last so the terminal cursor ends on the caret. Below 4 rows the hint is dropped, below 2 rows the label; below 3 columns the `> ` prompt is dropped. (M0 cleared with `ESC[K` / `ESC[J`; since M1 the widgets pad instead, see the M1-M3 layout decision.) Wider texts are cut with an ellipsis (U+2026). Maximum size: `TOI_MAX_VIEW_WIDTH` x `TOI_MAX_VIEW_HEIGHT` (1024 x 1024); larger terminals are drawn as 1024 wide / tall.
- **Result** (*resolves "Result: value delivery"*). The "app-defined out pointer bound at field create" is the text buffer in `ToiTextSpec`: `toi_form_finished(const ToiForm *, ToiResult *)` returns true once finished and fills `ToiResult { bool ok; ToiStatus status; const char *value; size_t len; }`. `ok` is true after submit and false after cancel and while running (as in the sketch); `status` is the distinct `TOI_STATUS_SUBMITTED` / `TOI_STATUS_CANCELLED` / `TOI_STATUS_RUNNING`; `value` is the caller's buffer itself when `ok`, `NULL` otherwise. `ToiResult` was a one-field struct in the sketch; the extra fields are additive.
- **Cancel semantics.** Esc and Ctrl+C (an ordinary key in Chakai's raw mode) both cancel. Cancel is final and **wipes the whole result buffer**, so a caller that ignores the status cannot pick up a half-typed value. Submit keeps the text (an empty text is a valid submit in M0; "required" is a validator planned for M2).
- **Demo exit codes and output.** `text_form` prints its result on stderr *after* Chakai left the alternate screen (`text_form: submitted: <value>` or `text_form: cancelled`) and never writes to stdout. Exit status: 0 submitted, 2 cancelled, 1 error (bad arguments, not an interactive terminal, Chakai failure; same code and polite message as the sibling demos). The buffer is wiped before exit.
- **Sanitizing.** `label` and `placeholder` are sanitized once at init into form-owned copies: C0 controls and DEL are dropped except TAB / LF / CR which become a space, C1 controls are dropped, invalid UTF-8 bytes become `?`, and the copy is cut at a character boundary at `TOI_TEXT_MAX_LABEL` (512) bytes. So an ESC in a label can never start a terminal sequence. Typed and `initial` text is validated by Ishidatami's input (valid UTF-8, no control characters).
- **Resize.** A resize message stores the size and passes the field width (`cols - 2`, or `cols` below 3) to the field so its horizontal scroll is retained; the next frame is laid out for the new size from `chakai_view_size`.
- **Transitive tag alignment** (*resolves the open item*). `cmake/Dependencies.cmake` declares Irodori first (v0.2.0), then Kuchi (v0.1.0), then Chakai, then Ishidatami, because FetchContent keeps the first declaration of a name: Toi's Irodori pin wins over the v0.1.0 pins in Chakai and Ishidatami, and all link one `Irodori::irodori`. Verified: Ishidatami v0.2.0 builds and its Input works with Irodori v0.2.0.
- **Ishidatami minimum** (*resolves the open item for M0*). Relaxed to v0.2.0 (Input) for M0; M1-M3 keep v0.3.0 until implemented. Chakai and Irodori minimums are v0.2.0 (see [milestones.md](milestones.md#milestones)).
- **Chakai fake scope** (*resolves the open item*). `tests/fakes/chakai_fake.{h,c}` replaces what Chakai does at run time: a scripted loop (init, first frame, message -> update -> view, nothing after a quit command) and the frame buffer behind `ChakaiView` (it defines the public `chakai_view_*` functions, which the real `chakai_view.c` would otherwise supply). Types, headers and `chakai_cmd_*` are the real Chakai's. This relies on nothing in Toi referencing `chakai_run`; a future Chakai tag that adds a public view function Toi uses must be added to the fake.
- **Chakai ticks / min Chakai version** (*resolves the open item*). The text field uses no ticks; the minimum is v0.2.0 only for `chakai_view_color_level` (and because Ishidatami v0.2.0 needs it).

---

## Decisions (made in M1-M3)

Made while implementing v0.2.0-v0.4.0 (developed together, to be tagged together); all stay `experimental`. They supersede the M0 decisions where they differ (the M0 layout paragraph and the "one form kind" shape).

- **Multi-field API** (*resolves "Multi-field API (M1)"*). `toi_form_init(ToiForm *)` creates an empty form; `toi_form_add_text` / `toi_form_add_password` (take a `ToiTextSpec`), `toi_form_add_select` (`ToiSelectSpec`) and `toi_form_add_confirm` (`ToiConfirmSpec`) append a field and return its index (or a negative `ToiError`, `TOI_ERR_FULL` when `TOI_MAX_FIELDS` = 8 fields exist). A form is a fixed-size struct, so there is no allocation and no free; the caller keeps the buffers and out pointers. `toi_form_init_text` stays as the one-call shortcut and re-initializes. A form needs at least one field before it can be updated, drawn, validated or finished (otherwise `TOI_ERR_STATE`); fields cannot be added to a finished form. `ToiFieldKind`: `TOI_FIELD_TEXT` = 0 (unchanged), `TOI_FIELD_SELECT` = 1, `TOI_FIELD_CONFIRM` = 2, `TOI_FIELD_PASSWORD` = 3. `ToiTextSpec` is unchanged (so M0 code keeps compiling); the new specs are separate structs. On a failed add the form is not modified.
- **Select.** The bound `int *out` is the chosen option index, `-1` for none. `initial` (-1 .. count-1) is applied at creation; the value then **follows the highlight**: Up / Down (and `k` / `j`, Home / End, PageUp / PageDown) choose what they highlight, Enter chooses the highlighted option and moves on. `visible_rows` (0 = default 5, at most `TOI_SELECT_MAX_VISIBLE` = 8, never more than the option count) is the number of list rows; up to `TOI_SELECT_MAX_OPTIONS` options. Cancel and `toi_form_wipe` set the value to -1. The options array and strings are borrowed (they must outlive the form) and are sanitized by Ishidatami when drawn. A select with nothing chosen still shows its highlight marker on the first option (the list widget has no "no highlight" state); the value stays -1 until the user moves or presses Enter.
- **Confirm.** The bound `bool *out` follows the highlighted answer from creation (`default_yes`). Left / `y` answer Yes, Right / `n` answer No; Enter keeps the highlighted answer and moves on; Tab toggles only in a single-field form. Esc cancels the form (it does not mean No). `toi_form_wipe` sets No, `toi_form_reset` restores the default.
- **Password.** A text field (same spec, same keys, same buffer rules) drawn as one `*` per character. See [security.md](security.md). `toi_form_finished` reports `value` / `len` for a single text **or password** field form only.
- **Navigation** (*M1; keys in [keymap.md](keymap.md)*). Tab / Shift+Tab wrap, Up / Down do not, and Up / Down belong to the list in a select. With a single field these keys go to the field, so an M0 form behaves as before. `toi_form_focus(f, i)` moves the focus without validating.
- **Validation** (*resolves "Validation API (M2)"* for the built-in rules). `ToiRules { bool required; int min_chars; }` per field via `toi_form_set_rules` (replaces the old rules; `{false, 0}` removes them): text / password: `required` = not empty, `min_chars` = at least that many **characters** (code points, not bytes or columns) when not empty (an optional empty field is valid whatever the minimum is; spaces count as text, Toi does not trim); select: `required` = something chosen; confirm: `required` = answered Yes. `set_rules` rejects a minimum the field can never reach (more than `cap - 1` or more than `max_chars`) with `TOI_ERR_ARG`. Built-in messages (English, fixed): `This field is required.`, `Must be at least N characters.`, `Choose one of the options.`, `You must answer Yes.`. A field is checked when it is **left** (Tab, Shift+Tab, Up, Down, Enter) and its message appears under it; Enter on a field that is not valid keeps the focus there. On **submit** (Enter on the last field, or the Enter that answers a last select / confirm) `toi_form_validate` checks every field, sets or clears every message, moves the focus to the first invalid field and submits only if all are valid; it does not submit by itself when called directly and returns the number of invalid fields. Editing a field clears its message. Nothing is modal: the user can always move, edit or cancel.
- **Error strings** (*M1*). `toi_form_set_error(f, i, msg)` attaches a caller message (sanitized, cut at `TOI_TEXT_MAX_ERROR` = 256 bytes at a character boundary, NULL or "" clears); `toi_form_error(f, i)` reads it (NULL when none or invalid arguments). A caller message lasts until the field is edited, or until the field is left or the form validated (those replace it by the rule check). Messages are drawn clipped to the terminal width with an ellipsis, under the field, in the error style (red at color levels that have color).
- **Layout.** Per field: label (the question for a confirm), control, error row; then one hint row for the whole form (`Up/Down choose` / `y/n choose`, `Tab/Shift+Tab move` when there are several fields, `Enter next` or `Enter submit`, `Esc cancel`). A form with several fields draws a two-column gutter with `>` on the focused field; a single field keeps the M0 layout (`> ` prompt, label, input, blank, hint). The focused field is painted last, so a text field leaves the cursor on its caret. A select block is its label, `visible_rows` list rows and the error row; a confirm block is its question, the buttons and the error row. Rows that do not fit the terminal are not drawn (hint first); there is **no scrolling of a form taller than the terminal** (a roadmap item). A select's highlight is kept visible when the terminal is shorter than its list. Rows are drawn by the Ishidatami widgets and padded to the full width, so Toi has no clear / erase sequence of its own; the program view draws a wide, tall form narrower when the frame would outgrow its buffer.
- **No raw terminal sequences in Toi** (*follows the Ishidatami rule*). `tests/check_no_raw_vt.cmake` (test `sources.no_raw_vt`, with eight `check_no_raw_vt.detects_*` tests proving the checker catches each spelling) fails if `src/`, `include/` or `examples/` contain an escape byte or any escape spelling (`\x1b`, `\033`, `\e`, `\u001b`, 8-bit CSI). M0's hand-written `ESC[K` suffixes were removed to meet this; the pty and unit tests still check the real byte stream.
- **Result and demo.** `ToiResult` is unchanged. `signup_form` prints `signup_form: submitted` plus one line per field to stderr after leaving the alternate screen (the password only as `N characters`), or `signup_form: cancelled`; exit codes as `text_form` (0, 2, 1); takes no arguments.
- **Dependencies.** Ishidatami pin v0.3.0 (the minimum for M1-M3). Irodori stays at v0.2.0, Chakai v0.2.0, Kuchi v0.1.0 (see [relations.md](relations.md#requires)).
- **Tests.** Unit tests per feature (label `unit`): build, navigation, select, confirm, password, validation, submit, errors, error-layout snapshots, layout, keymap, program, plus the render and version tests. Snapshots use `tests/screen.h`, a model that plays a frame onto a grid; they run at color level NONE, with a few checks at higher levels for the styles. Integration tests (label `integration`, Linux pty): `text_form` and `signup_form`.

---

## Open items

Not yet decided; flagged here on purpose.

- **Ryouiki hook:** click-to-focus needs field regions registered into Ryouiki. Whether Toi needs a public hook (for example to expose field rectangles) or whether apps can compose it using only the existing view output is undecided. Toi must not require Ryouiki either way, and the `toi_ryouiki` target and its minimum Ryouiki version are TBD.
- **Custom validators:** only `required` and `min_chars` exist. A callback validator (`value -> message or NULL`), cross-field rules ("passwords match") and a max-length message are undecided (roadmap).
- **Message language:** the built-in messages are English and fixed; a lookup hook for other languages is undecided (until then an app can set its own text with `toi_form_set_error` after `toi_form_validate`).
- **Long forms:** a form taller than the terminal is clipped, not scrolled; the capacity is 8 fields. Whether to scroll, page, or raise the limit is undecided.
- **Select without a highlight:** an unfocused or untouched select still draws its marker on the first option; hiding it needs support in the Ishidatami list or a Toi-drawn list.
- **Password echo options:** one `*` per character only; hiding the length or a custom mask character is undecided.
- **Windows:** the ready-made program and demos are expected to work wherever Kuchi's Windows backend works, but this has only CI unit-test coverage (MSVC); no console test exists. Nothing in M1-M3 was built on Windows here.