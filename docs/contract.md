# Toi - Contract

What a consumer can rely on. Derived from the "Suggested layout" and "API sketch" in [architecture.md](architecture.md); the additions and deviations made for v0.1.0 are listed under [Decisions (made in M0)](#decisions-made-in-m0).

## Public headers

| Header | Purpose | Stability |
|--------|---------|-----------|
| `include/toi/toi.h` | Main (and only planned) public header: field kind, `ToiForm` / `ToiTextSpec` / `ToiResult` / `ToiStatus`, `toi_form_init_text`, `toi_form_update`, `toi_form_view`, `toi_form_render`, `toi_form_finished`, `toi_form_wipe` / `toi_form_reset` / `toi_form_set_size`, `toi_program_init`, version macros | experimental |

Everything under `src/` (`toi_form.c`, `toi_render.c`, `toi_program.c`, `internal.h`) is internal. The planned `toi_field_select.c`, `toi_field_confirm.c` and `toi_validate.c` of the layout arrive with M1 / M2. Upstream types used in signatures (`ChakaiMsg`, `ChakaiCmd`, `ChakaiView`, `ChakaiProgram`, `IshidatamiInput`, `irodori_color_level`) come from the upstream headers at the pinned tags, which `toi/toi.h` includes; Toi never redefines them.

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
| Form model: `ToiForm`, `toi_form_init_text`, `toi_form_update`, `toi_form_view`, `toi_form_render`, `toi_form_finished` | experimental | Core of the library (Chakai-shaped update/view); shape may still change before v1.0.0 |
| Chakai program bundle: `toi_program_init` | experimental | A ready-made `ChakaiProgram` that runs one form as the whole program |
| Result: `ToiResult` (`ok` false on cancel), `ToiStatus` | experimental | Value delivery is via the bound caller buffer (see Decisions) |
| Buffer lifecycle: `toi_form_wipe`, `toi_form_reset` | experimental | Wipe is meant for later password fields too (M3) |
| Fields: `ToiFieldKind` (`TOI_FIELD_TEXT`), `ToiTextSpec` | experimental | `TOI_FIELD_SELECT` / `TOI_FIELD_CONFIRM` come in M1 / M2; the password kind in M3 |
| Validation (per-field, whole-form, message strings) | experimental | No public API yet; see Open items |
| Version macros (`TOI_VERSION_*`) | experimental | Names fixed by the shared scheme; stable at v1.0.0 |
| `src/*` | internal | Not installed, not supported |

Nothing is `stable` before v1.0.0.

---

## Conventions

- **Prefix:** public symbols use `toi_` (functions) and `Toi` / `TOI_` (types, enums, macros).
- **Ownership / lifetime:** Toi never allocates. The caller owns the `ToiForm` struct (stack or static) and the result buffer (`ToiTextSpec.buf` / `cap`), which must outlive the form; the field edits it in place. `label` and `placeholder` are copied (sanitized) into the form, so they need not outlive `toi_form_init_text`. There is no `free`: call `toi_form_wipe` when the buffer held something sensitive.
- **Errors:** `toi_form_init_text`, `toi_form_render`, `toi_form_view`, `toi_form_set_size` and `toi_program_init` return `int` (`>= 0` success, a negative `ToiError` on failure); programming errors are reported via return values, never `exit` / `abort`. Validation failures (M2) will be data in the model, never modal traps. `toi_form_update` and `toi_form_finished` are total: bad arguments are ignored.
- **Thread safety:** a form is not thread-safe; use it from the Chakai update/view context only.
- **No hidden global state / no console I/O:** Toi never includes console headers, never reads stdin and never writes to stdout or stderr (the demo, not the library, prints the result); all I/O goes through Chakai messages and the Chakai view. No static mutable state.
- **Static library only:** source compatibility at a given tag; no ABI promise.

---

## Compatibility

Current Toi version works with the upstream versions below (mirrors [relations.md](relations.md#requires)). See `CHANGELOG.md` for per-release notes.

| Dependency | Kind | Min version (M0) | Pinned by default |
|------------|------|------------------|-------------------|
| Chakai | hard | v0.2.0 | v0.2.0 |
| Ishidatami | hard | v0.2.0 (v0.3.0 planned for M1-M3) | v0.2.0 |
| Irodori | hard | v0.2.0 | v0.2.0 |
| Ryouiki | optional | TBD | - |

Kuchi (v0.1.0) is fetched because Chakai needs it; Toi never includes or links it directly.

---

## Decisions (made in M0)

Made while implementing M0 (v0.1.0); all of them stay `experimental` and may change in a 0.x minor. They resolve the matching items that used to be open. Where the API sketch in [architecture.md](architecture.md#api-sketch) differs, this section wins.

- **Shape.** M0 has one form kind: a single text field. Create with `toi_form_init_text(ToiForm *, const ToiTextSpec *)` (spec: `label`, `placeholder`, `buf`, `cap`, `max_chars`, `initial`). *Resolves "Form/field lifecycle API" for M0*: no allocation, no free; `toi_form_wipe` zeroes the buffer, `toi_form_reset` restarts a finished form. The multi-field API (adding fields to one form) is still open for M1.
- **Update.** `void toi_form_update(ToiForm *, const ChakaiMsg *, ChakaiCmd *)` as in the sketch. It always sets `*cmd` to "none": a form never asks Chakai to quit, so it can be embedded in a bigger model that checks `toi_form_finished`. Messages after the form finished are ignored.
- **Program bundle.** `toi_program_init(ChakaiProgram *, ToiForm *)` fills a ready-made `ChakaiProgram`: update forwards to `toi_form_update` and returns `chakai_cmd_quit` once the form finished; view keeps the form's size in sync and calls `toi_form_view`; `init` and `free_model` are NULL (the app keeps ownership). The app calls `chakai_run(&prog, NULL)` itself, so the terminal is opened and restored by Chakai. Chakai sends no resize message before the first frame, so the program view reads `chakai_view_size` and updates the field's width (it casts the const model pointer, which is the caller's mutable form, to do so); the plain `toi_form_view` / `toi_form_render` never mutate.
- **View output type** (*resolves the `toi_form_view` open item*). The sketch's `void *out_buf` is replaced by two functions: `int toi_form_render(const ToiForm *, int cols, int rows, irodori_color_level, char *dst, size_t dst_sz)` renders into a caller buffer as an ANSI string (pure, size-query with `dst == NULL`, all-or-nothing, same rules as Ishidatami's views) and `int toi_form_view(const ToiForm *, ChakaiView *)` renders for Chakai's size and color level and appends to the frame. `ChakaiView` is opaque and exists only in a running program, so the string function is what the unit tests golden. Layout, top to bottom: label row, `> ` + field row, blank row, hint row (`Enter submit  Esc cancel`), then the rest of the screen is cleared; every row is addressed absolutely and cleared, the field row is drawn last so the terminal cursor ends on the caret. Below 4 rows the hint is dropped, below 2 rows the label; below 3 columns the `> ` prompt is dropped. Wider texts are cut with an ellipsis (U+2026). Maximum size: `TOI_MAX_VIEW_WIDTH` x `TOI_MAX_VIEW_HEIGHT` (1024 x 1024); larger terminals are drawn as 1024 wide / tall.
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

## Open items

Not yet decided; flagged here on purpose.

- **Ryouiki hook:** click-to-focus needs field regions registered into Ryouiki. Whether Toi needs a public hook (for example to expose field rectangles) or whether apps can compose it using only the existing view output is undecided. Toi must not require Ryouiki either way, and the `toi_ryouiki` target and its minimum Ryouiki version are TBD.
- **Multi-field API (M1):** how fields are added to one form with their bound out pointers, how the single-field `ToiForm` generalizes, and `ToiFieldKind` values for select / confirm.
- **Validation API (M2):** how validators are registered and how error messages are exposed is undecided. M0 has none: every submit succeeds.
- **Password field (M3):** optional; echo behavior and the wipe contract beyond `toi_form_wipe` are undecided.
- **Windows:** the ready-made program and demo are expected to work wherever Kuchi's Windows backend works, but this has only CI unit-test coverage (MSVC); no console test exists.
