# Toi - Milestones

## Milestones

| Milestone | Release tag | Requires (upstream) |
|-----------|-------------|---------------------|
| M0 — Single-field text form | v0.1.0 | Chakai >= v0.2.0, Ishidatami >= v0.2.0, Irodori >= v0.2.0 |
| M1 — Multi-field + select | v0.2.0 | Chakai >= v0.2.0, Ishidatami >= v0.3.0, Irodori >= v0.2.0 |
| M2 — Validation + confirm | v0.3.0 | Chakai >= v0.2.0, Ishidatami >= v0.3.0, Irodori >= v0.2.0 |
| M3 — Polish | v0.4.0 | Chakai >= v0.2.0, Ishidatami >= v0.3.0, Irodori >= v0.2.0 |

Authoritative dependency list: [relations.md#requires](relations.md#requires). Optional Ryouiki is not required by any milestone.

Note on the Ishidatami minimum: by widget, M0 only needs Ishidatami's Input (Ishidatami M1 = v0.2.0), and M1/M2 use List and Confirm (available since v0.1.0). The original phase gate ("start after Ishidatami M2, five widgets exist" = v0.3.0) was a conservative minimum for all milestones. **Decision (made in M0):** it is relaxed to v0.2.0 for the M0 row only, because that is what M0 actually needs and uses; M1-M3 keep v0.3.0 until they are implemented and their real needs are known. The Chakai and Irodori minimums rose from v0.1.0 to v0.2.0 for all milestones because M0 calls `chakai_view_color_level` (Chakai v0.2.0) and `irodori_truncate` (Irodori v0.2.0) and Ishidatami v0.2.0 itself builds against Chakai v0.2.0.

### M0 — Single-field text form (release: v0.1.0)
**Goal:** a single text field with submit/cancel running as a Chakai program.
**Deliverables:**
- [x] One text field + submit/cancel
- [x] Wired as Chakai program
- [x] Demo prints result to stderr after leave alt screen

**Verify:** `ctest -L unit` (text field state machine via `chakai_fake`); run the demo on a real tty (`ctest -L integration`) and see the typed value on stderr after the alt screen is left.
**Requires:** Chakai >= v0.2.0, Ishidatami >= v0.2.0, Irodori >= v0.2.0.

**Status: implemented, tagged as v0.1.0 when released.** Public API and decisions: [contract.md](contract.md#decisions-made-in-m0).

**Verified (honest scope).** In the Linux container (gcc 15, Podman): Debug with `-Werror`, Release, and ASan + UBSan builds; all 67 unit tests; the 12 pty integration tests, repeated 20 times per build type (no flake). A clean configure fetched every dependency by tag with no `FETCHCONTENT_SOURCE_DIR_*` override. The pty tests drive the demo through a pseudo-terminal that the test itself implements (xterm-256color environment, stdin/stdout on the pty, stderr on a pipe).
**Not verified:** native Windows (MinGW / MSVC) was not built here; it is covered only by the CI unit-test job on `windows-latest` (MSVC), and there is no automated Windows console test. No real terminal emulator was used: key encodings, Esc timing, resize behavior, wide-character and combining-mark rendering and the visible look of the colors are checked only against Kuchi's input decoder and the byte stream the demo writes, not on screen. macOS was not built.

### M1 — Multi-field + select (release: v0.2.0)
**Goal:** several fields with navigation, including a select field, and per-field errors.
**Deliverables:**
- [ ] Next/prev navigation
- [ ] Select field on Ishidatami list
- [ ] Per-field error strings

**Verify:** `ctest -L unit` (navigation and select tests pass with `chakai_fake`, no tty).
**Requires:** Chakai >= v0.2.0, Ishidatami >= v0.3.0, Irodori >= v0.2.0.

### M2 — Validation + confirm (release: v0.3.0)
**Goal:** validated forms with a confirm field and whole-form validation on submit.
**Deliverables:**
- [ ] Required / min-length validators
- [ ] Confirm field
- [ ] Whole-form validate on submit

**Exit:** multi-field demo with validation + cancel.

**Verify:** `ctest -L unit` (validation tests need no tty); run the `signup_form` example on a real tty and confirm validation errors show and cancel works.
**Requires:** Chakai >= v0.2.0, Ishidatami >= v0.3.0, Irodori >= v0.2.0.

### M3 — Polish (release: v0.4.0)
**Goal:** password field, snapshot-tested error layouts and a documented keymap.
**Deliverables:**
- [ ] Password field (optional) with buffer wipe
- [ ] Snapshot tests for error layouts
- [ ] Document keymap

**Verify:** `ctest -L unit` (golden render tests for error layouts, password wipe test); keymap documented and matching behavior in the `signup_form` example.
**Requires:** Chakai >= v0.2.0, Ishidatami >= v0.3.0, Irodori >= v0.2.0.

---

## Suggested start

Guidance, not a requirement: begin once the Ishidatami widgets Toi wraps (input, list, confirm) are usable; the Requires rows above are what the build actually enforces.

---

## Success metrics

1. No Toi code includes console headers.
2. Cancel and submit both restore the terminal cleanly.
3. Validation tests do not need a real tty.
4. Field set stays small enough to list on one README table.

Features beyond M3: see [roadmap.md](roadmap.md).
