# Changelog

All notable changes to Toi are recorded here. Versions follow the policy in
[docs/contract.md](docs/contract.md#versioning).

## [Unreleased]

## [0.4.0] - 2026-12-14

Milestone M3 (polish). Developed together with 0.2.0 and 0.3.0 and to be tagged together with them; the
tags v0.2.0, v0.3.0 and v0.4.0 are not created yet. API is experimental.

### Added

- Password field: `toi_form_add_password` (`TOI_FIELD_PASSWORD`). Edits like a text field, is drawn as one
  `*` per character (the text is never given to the renderer), is wiped completely on cancel and by
  `toi_form_wipe`.
- Snapshot tests of the error layouts (`test_error_layouts`) on a small screen model (`tests/screen.h`).
- `docs/keymap.md`: every key per field kind, checked by `test_keymap` and by the `signup_form` pty tests.
- `tests/check_no_raw_vt.cmake` (test `sources.no_raw_vt` plus eight `check_no_raw_vt.detects_*`): fails if
  `src/`, `include/` or `examples/` spell a raw terminal escape.
- Tests: `test_field_password` (16), `test_error_layouts` (11), `test_keymap` (10), 6 more `test_program`
  tests, the `signup_form` pty scenarios (13, label `integration`).

### Changed

- Rendering no longer writes erase sequences: every row is drawn by the Ishidatami widgets, padded to the
  full width (see contract, "Decisions (made in M1-M3)"). The first row of a frame is now the hint row, then
  the unfocused fields, then the focused field.
- `toi_form_view` draws a very wide, very tall form narrower instead of failing when the frame outgrows its
  buffer.
- Version macros and `project(VERSION)` are 0.4.0.

## [0.3.0] - 2026-12-14

Milestone M2 (validation + confirm). Developed together with 0.2.0 and 0.4.0 and to be tagged together with
them. API is experimental.

### Added

- `ToiRules` and `toi_form_set_rules`: `required` and `min_chars` (counted in characters) for text and
  password fields; `required` for a select (something chosen) and a confirm (must be Yes).
- `toi_form_validate`: checks every field, sets or clears every message, focuses the first invalid field;
  Enter on the last field (or the answer that ends a last select / confirm) submits only when all fields are
  valid. A field is also checked when it is left (Tab, Shift+Tab, Up, Down, Enter).
- Confirm field: `toi_form_add_confirm` (`TOI_FIELD_CONFIRM`) on the Ishidatami confirm; the bound `bool`
  follows the highlighted answer (Left / `y` Yes, Right / `n` No).
- `examples/signup_form`: multi-field demo with validation and cancel (username, e-mail, password, plan,
  newsletter, terms).
- Tests: `test_validate` (16), `test_form_submit` (13), `test_field_confirm` (14), `test_program` additions.

### Changed

- Requires: Ishidatami v0.3.0 is now the pinned and tested minimum (`ISHIDATAMI_TAG`).

## [0.2.0] - 2026-12-14

Milestone M1 (multi-field + select). Developed together with 0.3.0 and 0.4.0 and to be tagged together with
them. API is experimental.

### Added

- Multi-field forms: `toi_form_init`, `toi_form_add_text`, `toi_form_add_select`, up to `TOI_MAX_FIELDS`
  (8) fields, `TOI_ERR_FULL`; `toi_form_focus`, `toi_form_focused`, `toi_form_field_count`.
- Navigation: Tab / Shift+Tab (wrapping), Up / Down (no wrap; a select keeps them for its options); a form
  with one field behaves as in 0.1.0.
- Select field on the Ishidatami list: `ToiSelectSpec`, the bound `int` follows the highlight, Enter chooses
  and moves on, `-1` = nothing chosen.
- Per-field error strings: `toi_form_set_error`, `toi_form_error` (sanitized, clipped when drawn), shown in
  a row under the field; editing the field clears its message.
- New public types: `ToiField`, `ToiSelectSpec`, `ToiConfirmSpec`, `ToiRules`; limits `TOI_TEXT_MAX_ERROR`,
  `TOI_SELECT_*`.
- Tests: `test_form_build` (13), `test_form_nav` (13), `test_field_select` (18), `test_form_errors` (13),
  `test_form_layout` (12), `test_form_render` rewritten on the screen model.

### Changed

- A single-field form now has an error row between the field and the hint row; `ToiTextSpec` and the
  one-field API are unchanged.
- The M0 sources are unchanged in meaning except `ToiForm` now holds an array of fields
  (`f.fields[0].input` instead of `f.input`).

### Not verified (0.2.0 - 0.4.0)

- Run on a real terminal by eye; native Windows (MinGW / MSVC) builds and tests; macOS. Checked in the
  Linux container (gcc 15; Debug and Release with `-Werror`, ASan + UBSan) and through the pty harness only.
## [0.1.0] - 2026-12-14

First code release (milestone M0, single-field text form). API is experimental.

### Added

- Initial documentation baseline (`docs/`).
- `include/toi/toi.h`: `ToiForm`, `ToiTextSpec`, `ToiResult`, `ToiStatus`, `ToiError`, `TOI_VERSION_*`;
  `toi_form_init_text`, `toi_form_update`, `toi_form_render`, `toi_form_view`, `toi_form_finished`,
  `toi_form_wipe`, `toi_form_reset`, `toi_form_set_size` and `toi_program_init` (a ready-made Chakai
  program bundle for `chakai_run`).
- One text field (Ishidatami input) with label, placeholder, `max_chars` and initial text, in a
  caller-owned result buffer; Enter submits, Esc and Ctrl+C cancel (distinct `TOI_STATUS_CANCELLED`
  result, buffer wiped); resize handling; labels and placeholders sanitized against escape injection.
- `examples/text_form`: demo that prints the result to stderr after leaving the alternate screen
  (exit 0 submitted, 2 cancelled, 1 error); never writes to stdout.
- CMake: `Toi::toi` / `toi`, options `TOI_WARNINGS_AS_ERRORS`, `TOI_BUILD_TESTS`, `TOI_BUILD_EXAMPLES`,
  version macros checked against `project(VERSION)`, install rules, `cmake/Dependencies.cmake`
  (Irodori v0.2.0, Kuchi v0.1.0, Chakai v0.2.0, Ishidatami v0.2.0, fetched by tag; Irodori declared first
  so Toi's pin wins).
- Tests: 67 unit tests (`unit`, with `tests/fakes/chakai_fake`), 12 pty integration tests (`integration`,
  Linux), CI workflow (Linux gcc with `-Werror`, Windows MSVC unit tests).

### Changed

- Requires: Ishidatami minimum relaxed from v0.3.0 to v0.2.0 for M0 (it only needs Input); Chakai and
  Irodori minimums are now v0.2.0 (`chakai_view_color_level`, `irodori_truncate`). M1-M3 keep Ishidatami v0.3.0.
- Docs updated with the implemented API and decisions (contract, relations, milestones, architecture,
  development, security, tech-stack); resolved the matching open items in `docs/contract.md`.

### Not verified

- Native Windows (MinGW / MSVC) builds and tests were not run locally (only in CI); no real terminal
  emulator was used (pty tests only); macOS not built.