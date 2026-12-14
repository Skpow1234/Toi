# Changelog

All notable changes to Toi are recorded here. Versions follow the policy in
[docs/contract.md](docs/contract.md#versioning).

## [Unreleased]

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