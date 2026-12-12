# Toi - Milestones

## Milestones

| Milestone | Release tag | Requires (upstream) |
|-----------|-------------|---------------------|
| M0 — Single-field text form | v0.1.0 | Chakai >= v0.1.0, Ishidatami >= v0.3.0, Irodori >= v0.1.0 |
| M1 — Multi-field + select | v0.2.0 | Chakai >= v0.1.0, Ishidatami >= v0.3.0, Irodori >= v0.1.0 |
| M2 — Validation + confirm | v0.3.0 | Chakai >= v0.1.0, Ishidatami >= v0.3.0, Irodori >= v0.1.0 |
| M3 — Polish | v0.4.0 | Chakai >= v0.1.0, Ishidatami >= v0.3.0, Irodori >= v0.1.0 |

Authoritative dependency list: [relations.md#requires](relations.md#requires). Optional Ryouiki is not required by any milestone.

Note on the Ishidatami minimum: by widget, M0 only needs Ishidatami's Input (Ishidatami M1 = v0.2.0), and M1/M2 use List and Confirm (available since v0.1.0). The original phase gate ("start after Ishidatami M2, five widgets exist" = v0.3.0) is kept as the conservative minimum for all milestones; relaxing it is an open item in [contract.md](contract.md#open-items).

### M0 — Single-field text form (release: v0.1.0)
**Goal:** a single text field with submit/cancel running as a Chakai program.
**Deliverables:**
- [ ] One text field + submit/cancel
- [ ] Wired as Chakai program
- [ ] Demo prints result to stderr after leave alt screen

**Verify:** `ctest -L unit` (text field state machine via `chakai_fake`); run the demo on a real tty (`ctest -L integration`) and see the typed value on stderr after the alt screen is left.
**Requires:** Chakai >= v0.1.0, Ishidatami >= v0.3.0, Irodori >= v0.1.0.

### M1 — Multi-field + select (release: v0.2.0)
**Goal:** several fields with navigation, including a select field, and per-field errors.
**Deliverables:**
- [ ] Next/prev navigation
- [ ] Select field on Ishidatami list
- [ ] Per-field error strings

**Verify:** `ctest -L unit` (navigation and select tests pass with `chakai_fake`, no tty).
**Requires:** Chakai >= v0.1.0, Ishidatami >= v0.3.0, Irodori >= v0.1.0.

### M2 — Validation + confirm (release: v0.3.0)
**Goal:** validated forms with a confirm field and whole-form validation on submit.
**Deliverables:**
- [ ] Required / min-length validators
- [ ] Confirm field
- [ ] Whole-form validate on submit

**Exit:** multi-field demo with validation + cancel.

**Verify:** `ctest -L unit` (validation tests need no tty); run the `signup_form` example on a real tty and confirm validation errors show and cancel works.
**Requires:** Chakai >= v0.1.0, Ishidatami >= v0.3.0, Irodori >= v0.1.0.

### M3 — Polish (release: v0.4.0)
**Goal:** password field, snapshot-tested error layouts and a documented keymap.
**Deliverables:**
- [ ] Password field (optional) with buffer wipe
- [ ] Snapshot tests for error layouts
- [ ] Document keymap

**Verify:** `ctest -L unit` (golden render tests for error layouts, password wipe test); keymap documented and matching behavior in the `signup_form` example.
**Requires:** Chakai >= v0.1.0, Ishidatami >= v0.3.0, Irodori >= v0.1.0.

---

## Suggested start

Guidance, not a requirement: begin once the Ishidatami widgets Toi wraps (input, list, confirm) are usable; the Requires rows above are what the build actually enforces.

---

## Success metrics

1. No Toi code includes console headers.
2. Cancel and submit both restore the terminal cleanly.
3. Validation tests do not need a real tty.
4. Field set stays small enough to list on one README table.
