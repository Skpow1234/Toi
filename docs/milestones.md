# Toi - Milestones

## Milestones

### M0 — Single-field text form
- [ ] One text field + submit/cancel
- [ ] Wired as Chakai program
- [ ] Demo prints result to stderr after leave alt screen

### M1 — Multi-field + select
- [ ] Next/prev navigation
- [ ] Select field on Ishidatami list
- [ ] Per-field error strings

### M2 — Validation + confirm
- [ ] Required / min-length validators
- [ ] Confirm field
- [ ] Whole-form validate on submit

**Exit:** multi-field demo with validation + cancel.

### M3 — Polish
- [ ] Password field (optional) with buffer wipe
- [ ] Snapshot tests for error layouts
- [ ] Document keymap

---

## Success metrics

1. No Toi code includes console headers.
2. Cancel and submit both restore the terminal cleanly.
3. Validation tests do not need a real tty.
4. Field set stays small enough to list on one README table.
