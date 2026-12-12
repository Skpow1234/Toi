# Toi - Relations

## Requires

| Dependency | Kind | Min version | Linked in | Used for |
|------------|------|-------------|-----------|----------|
| Chakai | hard | v0.1.0 (M0) | core | Host loop and message types |
| Ishidatami | hard | v0.3.0 (M2: the five widgets exist) | core | Field UI primitives |
| Irodori | hard | v0.1.0 (M0) | core | Labels / error styling |
| Ryouiki | optional | TBD | optional target `toi_ryouiki` | Click-to-focus fields; apps compose it, Toi must not require it (see [contract.md](contract.md#open-items)) |

Notes:

- Only the rows above are dependencies. Kuchi is **indirect only** (see Layering rules) and is not listed.
- Optional rows are OFF by default (`TOI_WITH_RYOUIKI`) and never needed to build the core or run `ctest -L unit`.
- Per-milestone minimums are in [milestones.md](milestones.md#milestones). The Ishidatami row is the highest tag any Toi milestone needs.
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
