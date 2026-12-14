# Toi - Tech stack

## Tech stack

| Choice | Recommendation |
|--------|----------------|
| Language | **C17** |
| Build | CMake >= 3.20, C17 where CMake knows it (C11 on CMake 3.20), warnings `-Wall -Wextra -Wpedantic` (`/W4` on MSVC), `TOI_WARNINGS_AS_ERRORS` / `TOI_BUILD_TESTS` / `TOI_BUILD_EXAMPLES`; CMake target `toi` (static), exported as `Toi::toi`; dependencies fetched by tag via FetchContent (see [development.md](development.md#dependencies)) |
| Containers | Podman (Linux gcc image via `Containerfile`); see [development.md](development.md) |
| Test | Unit tests (label `unit`) with a scripted Chakai fake (`chakai_fake`, see [development.md](development.md#standalone-mode)): state machine, golden renders, program wiring; pty integration tests (label `integration`, Linux) for the two demos. A small screen model (`tests/screen.h`) plays a frame onto a grid so snapshot tests read as plain text rows. `tests/check_no_raw_vt.cmake` keeps raw terminal escapes out of the sources. Self-written test helper, no external framework; ASan + UBSan and `-Werror` builds in the verification routine |
| Deps | Fetched by git tag via FetchContent (see [development.md](development.md#dependencies)); list and minimum versions in [relations.md#requires](relations.md#requires) |
| Requires | See [relations.md#requires](relations.md#requires) |
