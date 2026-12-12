# Toi

**問い** — *question*  
Forms and multi-step prompts for the Chakai Stack. C17 static library.

Inspiration (ideas only, not an API clone): **Huh** — structured forms and
prompts. **Toi** asks; it does not invent a second event loop or talk to the
console.

Toi is an independent repo: clone it alone, build it and run its unit tests;
upstream dependencies are fetched automatically and consumers pin an exact
release tag (see [contract.md](contract.md) and [development.md](development.md)).

---

## What we are building

A **forms layer** that:

1. Groups fields (text, select, confirm, later password)
2. Validates and surfaces error messages
3. Supports submit / cancel flows
4. Runs as a **Chakai** program or sub-model
5. Renders using **Ishidatami** stones + **Irodori** style

### In scope (v1; required upstream versions: see [relations.md#requires](relations.md#requires))

| Area | Details |
|------|---------|
| Field types | Text, select/list, confirm; password optional |
| Groups | Ordered fields; optional sections/titles |
| Validation | Per-field + whole-form; message strings |
| Navigation | Next/prev field; submit; cancel |
| Result | Struct or callback with values on submit |

### Out of scope (early)

- Parallel input stack bypassing Chakai
- Web-style reactive forms framework
- Every Huh field type on day one
- Direct Kuchi usage
- Cloning Huh APIs

---

## Summary

| Question | Answer |
|----------|--------|
| What is Toi? | **Questions / forms** on Chakai + Ishidatami |
| Requires? | See [relations.md#requires](relations.md#requires) |
| MVP? | Text + select + confirm, validate, submit/cancel |
| Must not? | Bypass Chakai with blocking prompts |
