# Toi - Relations

## Place in the stack

```text
apps / Kogatana (optional)
         │
        Toi   ← you are here
       ╱   ╲
Ishidatami  Chakai
       ╲   ╱
      Irodori
         │
       Kuchi
```

| May depend on | Must not |
|---------------|----------|
| **Chakai**, **Ishidatami**, **Irodori** | Raw console; ad-hoc blocking `scanf` loops |

---

## Relation to other packages

| Package | Relationship |
|---------|----------------|
| **Chakai** | Host loop |
| **Ishidatami** | Field UI primitives |
| **Irodori** | Labels / errors styling |
| **Kogatana** | May ship one-shot Toi prompts as CLIs later |
| **Ryouiki** | Optional click-to-focus fields |
| **Kuchi** | Indirect only |
