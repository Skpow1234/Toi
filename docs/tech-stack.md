# Toi - Tech stack

## Tech stack

| Choice | Recommendation |
|--------|----------------|
| Language | **C17** |
| Build | CMake target `toi` (static), exported as `Toi::toi`; dependencies fetched by tag via FetchContent (see [development.md](development.md#dependencies)) |
| Containers | Podman (Linux gcc image via `Containerfile`); see [development.md](development.md) |
| Test | Validation unit tests; form navigation tests with fake msgs (`chakai_fake`, see [development.md](development.md#standalone-mode)) |
| Deps | Fetched by git tag via FetchContent (see [development.md](development.md#dependencies)); list and minimum versions in [relations.md#requires](relations.md#requires) |
| Requires | See [relations.md#requires](relations.md#requires) |
