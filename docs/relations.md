# Toi - Relations

## Requires

| Dependency | Kind | Min version | Pinned (default) | Linked in | Used for |
|------------|------|-------------|------------------|-----------|----------|
| Chakai | hard | v0.2.0 (M0: `chakai_view_color_level`; also what Ishidatami v0.2.0 needs) | v0.2.0 | core | Host loop and message types |
| Ishidatami | hard | v0.2.0 for M0 (Input); v0.3.0 (M2: the five widgets exist) kept as the conservative minimum for M1-M3 until they are implemented | v0.2.0 | core | Field UI primitives |
| Irodori | hard | v0.2.0 (M0: `irodori_truncate`) | v0.2.0 | core | Labels / error styling, truncation |
| Ryouiki | optional | TBD | - | optional target `toi_ryouiki` | Click-to-focus fields; apps compose it, Toi must not require it (see [contract.md](contract.md#open-items)) |

Test and example dependencies (not part of the Requires of a consumer):

| What | Needs | Used for |
|------|-------|----------|
| Unit tests (`ctest -L unit`) | the three hard dependencies above (real Ishidatami / Irodori; Chakai's types and `chakai_cmd_*`, with `tests/fakes/chakai_fake.c` replacing Chakai's loop and its frame buffer) | state machine, goldens, program wiring; no terminal |
| Example `text_form` and the pty tests (`ctest -L integration`) | the three hard dependencies, real Chakai (and Kuchi through it); Linux `openpty` for the tests (libutil on older glibc) | the M0 demo and its integration tests; built only when Toi is the top-level project (`TOI_BUILD_EXAMPLES` / `TOI_BUILD_TESTS`) |
| CI / dev image | git and network access to the upstream repos (FetchContent), CMake >= 3.20, a C17 compiler | see [development.md](development.md) |

Notes:

- Only the rows above are dependencies. Kuchi is **indirect only** (see Layering rules) and is not listed.
- Optional rows are OFF by default (`TOI_WITH_RYOUIKI`) and never needed to build the core or run `ctest -L unit`.
- Per-milestone minimums are in [milestones.md](milestones.md#milestones). Only M0's Ishidatami minimum was relaxed (to v0.2.0, the tag that ships the Input widget); the Chakai and Irodori minimums are v0.2.0 for every milestone because M0 already uses APIs from that tag. The `Pinned (default)` column is what `cmake/Dependencies.cmake` fetches.
- Transitive pins: Chakai v0.2.0 and Ishidatami v0.2.0 pin Irodori v0.1.0 in their own `cmake/Dependencies.cmake`. FetchContent keeps the first declaration, so Toi declares Irodori (v0.2.0), then Kuchi (v0.1.0, only reached through Chakai), then Chakai, then Ishidatami; every package links the single Irodori target at Toi's pin. Ishidatami v0.2.0 was verified to build and pass Toi's tests against Irodori v0.2.0 (v0.2.0 is a superset of v0.1.0).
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
