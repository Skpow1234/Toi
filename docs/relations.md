# Toi - Relations

## Requires

| Dependency | Kind | Min version | Pinned (default) | Linked in | Used for |
|------------|------|-------------|------------------|-----------|----------|
| Chakai | hard | v0.2.0 (M0: `chakai_view_color_level`; also what Ishidatami v0.2.0 needs) | v0.2.0 | core | Host loop and message types |
| Ishidatami | hard | v0.2.0 for M0 (Input); v0.3.0 for M1-M3 (Input, List, Confirm and Viewport as drawn and tested at that tag) | v0.3.0 | core | Field UI primitives: text / password input, select list, confirm, static rows |
| Irodori | hard | v0.2.0 (M0: `irodori_truncate`) | v0.2.0 | core | Labels / error styling, truncation |
| Ryouiki | optional | TBD | - | optional target `toi_ryouiki` | Click-to-focus fields; apps compose it, Toi must not require it (see [contract.md](contract.md#open-items)) |

Test and example dependencies (not part of the Requires of a consumer):

| What | Needs | Used for |
|------|-------|----------|
| Unit tests (`ctest -L unit`) | the three hard dependencies above (real Ishidatami / Irodori; Chakai's types and `chakai_cmd_*`, with `tests/fakes/chakai_fake.c` replacing Chakai's loop and its frame buffer) | state machine, goldens, program wiring; no terminal |
| Examples `text_form` and `signup_form` and the pty tests (`ctest -L integration`) | the three hard dependencies, real Chakai (and Kuchi through it); Linux `openpty` for the tests (libutil on older glibc) | the demos and their integration tests; built only when Toi is the top-level project (`TOI_BUILD_EXAMPLES` / `TOI_BUILD_TESTS`) |
| CI / dev image | git and network access to the upstream repos (FetchContent), CMake >= 3.20, a C17 compiler | see [development.md](development.md) |

Notes:

- Only the rows above are dependencies. Kuchi is **indirect only** (see Layering rules) and is not listed.
- Optional rows are OFF by default (`TOI_WITH_RYOUIKI`) and never needed to build the core or run `ctest -L unit`.
- Per-milestone minimums are in [milestones.md](milestones.md#milestones). Only M0's Ishidatami minimum was relaxed (to v0.2.0, the tag that ships the Input widget); M1-M3 need v0.3.0, the tag they were built and tested against. The Chakai and Irodori minimums are v0.2.0 for every milestone because M0 already uses APIs from that tag. The `Pinned (default)` column is what `cmake/Dependencies.cmake` fetches.
- Transitive pins (checked against the sources fetched at these tags): Chakai v0.2.0 pins Kuchi v0.1.0 and Irodori v0.1.0; Ishidatami v0.3.0 pins Irodori v0.2.0 and Chakai v0.2.0. FetchContent keeps the first declaration, so Toi declares Irodori (v0.2.0), then Kuchi (v0.1.0, only reached through Chakai), then Chakai, then Ishidatami; every package links the single Irodori target at Toi's pin (v0.2.0 is a superset of the v0.1.0 that Chakai asks for). Toi's tests pass with this combination. Irodori v0.3.0 (join / stack helpers) exists upstream but Toi does not need it, so it is not pinned.
- Tags follow the shared scheme M0 -> v0.1.0 ... M3 -> v0.4.0; consumers pin an exact tag. See [development.md](development.md#dependencies) for how they are fetched.

---

## Layering rules

| May depend on | Must not |
|---------------|----------|
| **Chakai**, **Ishidatami**, **Irodori** (hard, see Requires) | Raw console; ad-hoc blocking `scanf` loops |
| **Ryouiki** only through the optional target (`TOI_WITH_RYOUIKI`, default OFF) | Require Ryouiki to build or test the core |
| | Use **Kuchi** directly: no `#include` of Kuchi headers, no link to `Kuchi::kuchi`; terminal access happens only through Chakai |
| | Redefine upstream headers (tests fake behavior, never headers) |

Kuchi is reached only indirectly, through Chakai. Irodori does not depend on Kuchi; Chakai or the app maps Kuchi's capability level to Irodori's own color-level enum.

---

## Place in the stack

```text
 future external apps / Kogatana   (informational: may consume Toi)
                     │
                    Toi   ← you are here
              ╱      │      ╲
     Ishidatami    Chakai    Irodori        ← upstream (see Requires)

 optional, OFF by default:          Toi ·····> Ryouiki  (apps compose it)
 indirect only, not a dependency:   Chakai ──> Kuchi    (Toi never uses Kuchi directly)
```

---

## Relation to other packages

| Package | Relationship |
|---------|----------------|
| **Chakai** | Upstream: host loop |
| **Ishidatami** | Upstream: field UI primitives |
| **Irodori** | Upstream: labels / errors styling |
| **Kogatana** | Consumer (informational, not a promise): may ship one-shot Toi prompts as CLIs later |
| **Ryouiki** | Optional: click-to-focus fields; apps (or Toi through the optional target) register field regions there |
| **Kuchi** | Indirect only, via Chakai; never used directly and not a dependency |
