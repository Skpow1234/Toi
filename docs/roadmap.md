# Toi - Roadmap

Backlog of features planned **beyond** the current milestones (M0-M3, tags v0.1.0-v0.4.0, see [milestones.md](milestones.md)). Nothing here is a promise: no order, no dates, and no tag is assigned. Existing milestone tags are not renumbered; items that graduate get picked into a milestone (or a later tag) in [milestones.md](milestones.md) first.

How to read the tables:

- **Needs**: the upstream repo and the minimum tag the item relies on, or `none`. "(new)" means the upstream feature does not exist yet and would need its own request there; Toi never reaches around Chakai (see [relations.md](relations.md#layering-rules)).
- **Priority**: P1 = needed for a form library to be usable for real (target: before v1.0.0), P2 = clearly useful, P3 = nice to have.
- **Status**: `Planned` = we intend to do it, shape mostly clear; `Idea` = worth keeping, shape or scope not decided.
- Items marked "(M1)" / "(M2)" / "(M3)" are milestone deliverables; they appear here only so the backlog is complete, with their status. The single text field (M0, v0.1.0) exists and is not listed. M1-M3 are implemented and not yet tagged.
- "(found in review)" = added while reviewing the docs, not part of the original seed list.

---

## Field types

| Feature | What it is / why | Needs | Priority | Status |
|---------|------------------|-------|----------|--------|
| Password field | Text field without echo (mask or nothing), buffer wipe on cancel / finish; reuses the `toi_form_wipe` contract (M3) | none | P1 | Done in M3 (v0.4.0, untagged): masked, wiped on cancel and by `toi_form_wipe` |
| Select (single) | One choice from a list, bound to an index or string out pointer (M1) | Ishidatami >= v0.3.0 (List) | P1 | Done in M1 (v0.2.0, untagged), bound to an index |
| Multi-select | Several choices with toggle marks; optional min / max selections; result as a bitset or index array | Ishidatami >= v0.3.0 (List; toggle marks to be checked) | P1 | Planned |
| Confirm | Yes / no field with a default (M2) | Ishidatami >= v0.3.0 (Confirm) | P1 | Done in M2 (v0.3.0, untagged) |
| Note (static text) | Non-input row: explanatory text, section heading or warning; skipped by navigation | none | P2 | Planned |
| Multi-line text | Several lines of input with scrolling (notes, descriptions); bounded caller buffer | Ishidatami (new: editable multi-line widget; Viewport is read-only) | P2 | Planned |
| Filterable select | Select with a type-to-filter input above the list, for long option lists | Ishidatami (new: list filtering) | P2 | Idea |
| Number / range | Integer (and maybe fixed-point) input with min / max / step, optional left-right stepping; built on the text field plus a numeric validator | none | P2 | Planned |
| Autocomplete input | Text input with a suggestion list fed by an app callback (`prefix -> candidates`); Tab accepts | Ishidatami (new: list popup under an input) | P3 | Idea |
| File picker | Choose a file or directory; Toi does no I/O, so the app supplies a directory-listing callback | Ishidatami >= v0.3.0 (List) | P3 | Idea |
| Date | Scope to decide: a text field with a format check (`YYYY-MM-DD`, range) is cheap; a calendar picker is not planned | none | P3 | Idea |
| Custom field kind (found in review) | App-defined field with its own update / view / value callbacks, so apps are not blocked on the catalog (keeps the built-in catalog small) | none | P2 | Idea |
| Read-only / disabled field (found in review) | Shown but not editable or focusable; value still bound; combines with conditional fields | none | P2 | Planned |
| Inline choice (found in review) | Select with few options drawn on one row (`( ) a  (x) b`), left / right to change | Ishidatami (new or Toi-drawn) | P3 | Idea |
| Repeatable group (found in review) | "Add another" rows (for example several e-mail addresses) with a caller-bounded maximum | none | P3 | Idea |

---

## Layout, groups and navigation

| Feature | What it is / why | Needs | Priority | Status |
|---------|------------------|-------|----------|--------|
| Multi-field navigation | Next / previous field with Tab / Shift+Tab / arrows, submit on the last field (M1) | none | P1 | Done in M1 (v0.2.0, untagged) |
| Groups / pages | Fields grouped into pages with next / prev and a progress indicator ("step 2 of 4") | Ishidatami >= v0.3.0 (Progress) | P1 | Planned |
| Conditional / dynamic fields | Visibility and option lists computed from earlier answers through app callbacks; hidden fields are skipped and excluded from validation | none | P2 | Planned |
| Field titles, descriptions, inline help | Title, a one-line description and optional help text per field (shown on focus) | none | P2 | Planned |
| Confirmation summary page | Read-only review of all answers before the final submit; jump back to a field to edit | none | P2 | Planned |
| Long forms in small terminals (found in review) | Scroll the form so the focused field stays visible; minimum-size message instead of a broken layout | Ishidatami >= v0.2.0 (Viewport) | P1 | Planned |
| Label alignment (found in review) | Aligned label column and consistent widths across fields; narrow terminals fall back to stacked labels | Irodori >= v0.3.0 (join helpers) | P3 | Idea |
| Jump to field / back without losing answers (found in review) | Navigating back keeps entered values and error state per field | none | P2 | Planned |

---

## Validation and errors

| Feature | What it is / why | Needs | Priority | Status |
|---------|------------------|-------|----------|--------|
| Required, min / max length | Built-in validators; messages are data in the model (M2) | none | P1 | Required and min length done in M2 (v0.3.0, untagged); max length is the field's `max_chars` limit, no message |
| Numeric range | Min / max for number fields, with a clear message | none | P1 | Planned |
| Pattern | Match against a simple pattern (character classes, prefix / suffix, length); a full regular-expression engine is not in the C standard library, so scope is open | none | P2 | Idea |
| Custom callback validator | App function `(value, ctx) -> error string or NULL`; the escape hatch for anything else | none | P1 | Planned |
| Per-field and whole-form validation | Field validators on leave / submit and form validators on submit (M2) | none | P1 | Done in M2 (v0.3.0, untagged): per field on leave, every field on submit; form-level rules over several fields are the cross-field item |
| Cross-field validation | A rule over several values ("end after start", "passwords match"); error attached to a named field | none | P2 | Planned |
| Validation timing (found in review) | Choose per form: on change, on leave, or on submit only | none | P2 | Idea |
| Error layout | Inline error under the field, optional error summary at the top; golden-tested (M3) | Irodori >= v0.2.0 | P1 | Inline error under the field and golden snapshots done in M3 (v0.4.0, untagged); the error summary at the top is not done |
| Warnings (found in review) | A non-blocking message severity ("this looks unusual, continue?") next to errors | none | P3 | Idea |
| Input masks (found in review) | Auto-formatting while typing (phone, card-like groups); display only, value stays raw | none | P3 | Idea |
| Async validation | Validation that waits for I/O (for example a lookup). **Not planned**: validators stay pure and synchronous; apps check after submit | none | P3 | Idea |

---

## Results and data binding

| Feature | What it is / why | Needs | Priority | Status |
|---------|------------------|-------|----------|--------|
| Caller variables / pointers | Each field binds an app-owned out pointer at creation; no allocation, no reflection (M0 does this for the text buffer) | none | P1 | Done for every field kind (text / password buffer, select `int`, confirm `bool`) |
| Struct-of-results helper | Table-driven binding: an array of `{name, kind, offset}` filled into one caller struct (`offsetof`) | none | P2 | Idea |
| Wipe-able secrets | Mark any field secret; one call (and cancel) wipes all of them; no copies kept inside the form | none | P1 | Planned |
| Result serialization (found in review) | Write the answers as `name=value` lines (or JSON) into a caller buffer; lets Kogatana print multi-field results | none | P2 | Idea |
| Changed / dirty tracking (found in review) | Know which fields changed from their defaults; "reset to defaults" | none | P3 | Idea |
| Default values and placeholders | Defaults for every kind (text `initial` and placeholder exist since M0); select default index, confirm default | none | P1 | Planned |

---

## Look, input and accessibility

| Feature | What it is / why | Needs | Priority | Status |
|---------|------------------|-------|----------|--------|
| Theme struct | One struct of Irodori styles (label, focus, error, hint, placeholder) passed to the form | Irodori >= v0.2.0 | P2 | Planned |
| Built-in themes | Light, dark and high-contrast presets; colors degrade per capability level through Irodori | Irodori >= v0.2.0 | P2 | Planned |
| Accessible / plain mode | Line-by-line prompts, no cursor movement, screen-reader friendly, and a non-tty fallback. Needs a line I/O path that is not the Chakai loop; who owns it is open | Chakai or the app (new: line-mode I/O; Toi stays free of console I/O) | P1 | Idea |
| Configurable keymaps | Rebind navigation / submit / cancel keys; documented default map (M3) | none | P2 | The default map is documented ([keymap.md](keymap.md), M3); rebinding is not done: Planned |
| Vim-style keymap option | `j` / `k` / `h` / `l` navigation preset (not while editing text) | none | P3 | Idea |
| Help line | Bottom hint row generated from the active keymap and the focused field | none | P2 | Planned |
| i18n hooks | App-supplied strings for hints and built-in error messages (message ids + lookup callback); no locale logic inside Toi | none | P3 | Idea |
| ASCII-only glyphs (found in review) | Marker and border glyph set that needs no Unicode (dumb or legacy terminals) | Irodori >= v0.2.0 | P3 | Idea |
| Bracketed paste (found in review) | Treat a paste as one edit (strip newlines and controls); network and shell pastes otherwise arrive as key storms | Kuchi (new: paste event, not on its plan), Chakai | P3 | Idea |
| Mouse click-to-focus | Register field rectangles in Ryouiki so a click focuses a field; optional target `toi_ryouiki`, never required | Ryouiki >= v0.4.0 (M3 region API) | P3 | Idea |

---

## Running a form

| Feature | What it is / why | Needs | Priority | Status |
|---------|------------------|-------|----------|--------|
| Single-field quick prompt | One call asks one question (`toi_ask_text(label, buf, cap)`): builds the form, runs Chakai, wipes on cancel; the building block for CLI helpers | none | P1 | Planned |
| Embedded vs standalone | Documented, tested patterns for a form as a sub-model inside a bigger Chakai app (focus handoff, the form never quits) and as its own program (M0 offers both shapes) | Ishidatami >= v0.4.0 (focus handoff, M3); Chakai >= v0.4.0 (custom messages) for richer cases | P1 | Planned |
| Timeouts | Auto-cancel after idle time or a deadline, with a distinct status; reset on key press | Chakai >= v0.2.0 (ticks) | P2 | Planned |
| Cancel semantics | Documented matrix: Esc / Ctrl+C, cancel with changes ("discard changes?"), what is wiped | none | P2 | Planned |
| Action step after submit | Run work after the last page while a spinner or progress bar is shown, then report success or failure | Ishidatami >= v0.3.0 (Spinner, Progress); Chakai >= v0.2.0 (ticks) | P2 | Idea |
| External editor | Hand long text to `$EDITOR` and read it back; needs the terminal suspended and restored safely | Chakai / Kuchi (new: suspend and resume the terminal) | P3 | Idea |
| State save / restore | Export the answers and position into a caller buffer and restore them later (interrupted long forms, tests) | none | P3 | Idea |

---

## Quality and release

| Feature | What it is / why | Needs | Priority | Status |
|---------|------------------|-------|----------|--------|
| Snapshot tests for layouts | Golden renders of every field kind and error layout at several sizes and color levels (M3) | none | P1 | Error layouts, every field kind and several sizes done in M3 (plain text; color levels only checked for the styles used) |
| Key-sequence fuzzing (found in review) | Random keys, resizes and sizes (including 0 and 1024+) must never crash or write outside caller buffers | none | P2 | Planned |
| Windows console check (found in review) | Run the form tests on native Windows Terminal / conhost (today: CI unit tests only) | Kuchi (Windows backend verified) | P2 | Planned |
| API freeze checklist (found in review) | What must hold for v1.0.0: field catalog, validator API, result API, keymap doc | none | P2 | Planned |
| Example gallery (found in review) | One small example per field kind and flow (`signup_form` is already an M2 / M3 item) | none | P3 | Idea |

---

## Open questions

1. **Form storage in C without allocation:** caller-provided field array (fixed capacity) vs a builder with a caller arena? Drives the multi-field API (M1) and everything that adds fields later.
2. **Plain / accessible mode ownership:** Toi must not do console I/O. Does Chakai grow a line mode, does Toi expose a pure "next prompt / feed answer" state machine the app drives, or is this a separate helper?
3. **Date scope:** format-checked text only, or a picker? Locale and calendar rules are a long tail.
4. **Pattern validator:** a small built-in matcher (classes, anchors), a callback only, or an optional regex target?
5. **Conditional fields:** callback signature and when it runs (every key, or on field leave); how hidden fields count for validation and results.
6. **Custom field kinds:** is a public field vtable worth the API surface, or do apps compose Ishidatami widgets themselves?
7. **Action step:** Chakai has ticks but no background-work command; can the app drive the work from ticks, or is an upstream command needed?
8. **Suspend / resume for `$EDITOR`:** lives in Kuchi or Chakai? Needed by other repos too.
9. **Result serialization format:** one format, or only `name=value` lines? Shared with Kogatana's output formats?
10. **Ishidatami gaps:** which of multi-line input, list filtering and list popups belong in Ishidatami (and at which tag) vs inside Toi.
