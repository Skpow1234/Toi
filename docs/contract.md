# Toi - Contract

What a consumer can rely on. Derived from the "Suggested layout" and "API sketch" in [architecture.md](architecture.md); nothing here adds new APIs.

## Public headers

| Header | Purpose | Stability |
|--------|---------|-----------|
| `include/toi/toi.h` | Main (and only planned) public header: field kinds, `ToiForm` / `ToiField` / `ToiResult`, `toi_form_update`, `toi_form_view`, `toi_form_finished`, version macros | experimental |

Everything under `src/` (`toi_form.c`, `toi_field_text.c`, `toi_field_select.c`, `toi_field_confirm.c`, `toi_validate.c`) is internal. Upstream types used in signatures (`ChakaiMsg`, `ChakaiCmd`) come from Chakai's own headers at the pinned tag; Toi never redefines them.

---

## Versioning

- Tag scheme (same in every repo): M0 -> `v0.1.0`, M1 -> `v0.2.0`, M2 -> `v0.3.0`, M3 -> `v0.4.0`.
- `v1.0.0` = success metrics in [milestones.md](milestones.md#success-metrics) met **and** this contract declared stable.
- All `0.x` releases: a minor bump **may** break the API. Consumers pin an **exact tag**.
- Version macros in `toi/toi.h`: `TOI_VERSION_MAJOR`, `TOI_VERSION_MINOR`, `TOI_VERSION_PATCH`.
- Exported CMake targets: `Toi::toi` (the plain target `toi` is also created).
- Upgrade flow: tag the upstream repo first, then bump the consumer's `<DEP>_TAG` (for example `TOI_TAG` in a consumer of Toi) and run its integration tests.
- Changes are recorded in `CHANGELOG.md`.

---

## API stability

| API group | Status | Notes |
|-----------|--------|-------|
| Form model: `ToiForm`, `toi_form_update`, `toi_form_view`, `toi_form_finished` | experimental | Core of the library (Chakai-shaped update/view); shape may still change before v1.0.0 |
| Result: `ToiResult` (`ok` false on cancel, values via app-bound out pointers) | experimental | Value delivery is only sketched |
| Fields: `ToiField`, `ToiFieldKind` (`TOI_FIELD_TEXT`, `TOI_FIELD_SELECT`, `TOI_FIELD_CONFIRM`) | experimental | Password kind planned for M3, not part of the sketch yet |
| Validation (per-field, whole-form, message strings) | experimental | No public API in the sketch yet; see Open items |
| Version macros (`TOI_VERSION_*`) | experimental | Names fixed by the shared scheme; stable at v1.0.0 |
| `src/*` | internal | Not installed, not supported |

Nothing is `stable` before v1.0.0.

---

## Conventions

- **Prefix:** public symbols use `toi_` (functions) and `Toi` / `TOI_` (types, enums, macros).
- **Ownership / lifetime:** Toi does not own app memory. Result values go to out pointers the app binds when creating fields; those buffers must outlive the form. Text buffers are bounded (see [security.md](security.md)). Exact create/free ownership of forms and fields is not decided yet (see Open items).
- **Errors:** validation failures are data (messages kept in the model), never modal traps. Programming errors are reported via return values, not `exit`/`abort`.
- **Thread safety:** a form is not thread-safe; use it from the Chakai update/view context only.
- **No hidden global state / no console I/O:** Toi never includes console headers, never reads stdin or writes the terminal; all I/O goes through Chakai messages and commands.
- **Static library only:** source compatibility at a given tag; no ABI promise.

---

## Compatibility

Current Toi version works with the upstream versions below (mirrors [relations.md](relations.md#requires)). See `CHANGELOG.md` for per-release notes.

| Dependency | Kind | Min version |
|------------|------|-------------|
| Chakai | hard | v0.1.0 (M0) |
| Ishidatami | hard | v0.3.0 (M2) |
| Irodori | hard | v0.1.0 (M0) |
| Ryouiki | optional | TBD |

---

## Open items

Not yet decided; flagged here on purpose.

- **Ryouiki hook:** click-to-focus needs field regions registered into Ryouiki. Whether Toi needs a public hook (for example to expose field rectangles) or whether apps can compose it using only the existing view output is undecided. Toi must not require Ryouiki either way, and the `toi_ryouiki` target and its minimum Ryouiki version are TBD.
- **Ishidatami minimum:** the Requires row keeps the original "start after Ishidatami M2" gate (v0.3.0), although M0-M2 only visibly use Ishidatami's Input (v0.2.0), List and Confirm widgets. Whether to relax it to v0.2.0 is undecided.
- **Transitive tag alignment:** Ishidatami may itself fetch Chakai and Irodori; how Toi's `CHAKAI_TAG` / `IRODORI_TAG` pins are reconciled with Ishidatami's (FetchContent keeps the first declaration) is undecided.
- **Chakai ticks / min Chakai version:** Toi text uses no ticks, so Chakai stays at v0.1.0; revisit if validation timing or spinners need ticks.
- **Form/field lifecycle API:** creation, adding fields with bound out pointers, and freeing are not in the API sketch.
- **`toi_form_view` output:** the sketch uses `void *out_buf`; the real output type (string buffer, Ishidatami view, ...) is undecided. Kuchi v0.1.0 presents an ANSI string, so a string result is the likely fit.
- **Validation API:** how validators are registered and how error messages are exposed is undecided.
- **Password field:** optional, planned for M3; echo behavior and wipe API undecided.
- **Chakai fake scope:** how closely `chakai_fake` must mirror Chakai's real message types is undecided (headers always come from Chakai).
