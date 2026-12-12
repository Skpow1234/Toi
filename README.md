# Toi

**問い** — *question*  
Forms and multi-step prompts for the Chakai Stack. C17 static library.

Requires: Chakai >= v0.1.0, Ishidatami >= v0.3.0, Irodori >= v0.1.0 (optional: Ryouiki). Details: [docs/relations.md](docs/relations.md#requires).

## Documentation

All project documentation lives in [`docs/`](docs/).

| Doc | What it covers |
|-----|----------------|
| [docs/overview.md](docs/overview.md) | What the project is, in/out of scope, summary |
| [docs/architecture.md](docs/architecture.md) | Suggested layout, API sketch, best approaches, tradeoffs |
| [docs/contract.md](docs/contract.md) | Public headers, versioning, API stability |
| [docs/relations.md](docs/relations.md) | Requires table, place in the stack and relation to other packages |
| [docs/tech-stack.md](docs/tech-stack.md) | Language (C17), build, platform and library choices |
| [docs/milestones.md](docs/milestones.md) | Milestones M0-M3 and success metrics |
| [docs/security.md](docs/security.md) | Security considerations and threat notes |
| [docs/development.md](docs/development.md) | Build, test and run locally (Podman and native gcc), dependencies, standalone mode |

## Root files

- `CHANGELOG.md` - release notes (versions follow [docs/contract.md](docs/contract.md#versioning))
- `Containerfile` - Linux build/test image (Podman or Docker)
- `CONTRIBUTING.md` - rules: compile and test before pushing; at least 5 unit tests per feature (read it before contributing)

## How to reference these docs

- **Inside this repo:** use relative links, e.g. `[architecture](docs/architecture.md)` from the root, or `[relations](relations.md)` between docs.
- **To a section:** append the heading anchor, e.g. `docs/milestones.md#milestones`.
- **From another project:** use plain text `Toi/docs/<doc>.md` or the GitHub URL `https://github.com/Skpow1234/Toi/blob/main/docs/<doc>.md`. Do not use relative `../Toi/...` links.
- **Independence:** repos are independent; a sibling-folder layout (`Foundation/`) is only a local convenience.
- **In chat or commits:** use the short form `Toi/docs/<doc>.md` (for example `Toi/docs/tech-stack.md`).

## Tech stack at a glance

C17. See [docs/tech-stack.md](docs/tech-stack.md) for details.

Build and run: [docs/development.md](docs/development.md) (Podman `Containerfile` included).
