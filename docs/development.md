# Toi - Local development

How to build, test and run Toi locally. See [architecture.md](architecture.md) for the layout.

## Quick start (this repo only)

Clone only this repo; upstream dependencies are fetched automatically (by git tag).

```powershell
git clone https://github.com/Skpow1234/Toi.git
cd Toi
```

Podman (Linux, gcc 15) is the reference environment: it is what CI's Linux job mirrors and the only place the pty integration tests run.

```powershell
podman build -t toi-dev -f Containerfile .
podman run --rm -v "${PWD}:/work/Toi" -w /work/Toi toi-dev bash -c "cmake -S . -B /tmp/b -G Ninja -DTOI_WARNINGS_AS_ERRORS=ON && cmake --build /tmp/b && ctest --test-dir /tmp/b --output-on-failure"
```

That builds the library, the `text_form` and `signup_form` demos and all tests in `/tmp/b` inside the container (nothing is written to your checkout) and runs `unit` and `integration` tests. Interactive shell instead:

```powershell
podman run --rm -it -v "${PWD}:/work/Toi" -w /work/Toi toi-dev bash
# inside the container
cmake -S . -B build-linux -G Ninja -DTOI_WARNINGS_AS_ERRORS=ON
cmake --build build-linux
ctest --test-dir build-linux -L unit --output-on-failure
ctest --test-dir build-linux -L integration --output-on-failure   # pty tests (Linux only)
```

Use a separate build folder per environment (`build-win`, `build-linux`, `build-msvc`; all are gitignored) so CMake caches do not clash.

### Before a release / a risky change

Debug with `-Werror` and Release, plus an AddressSanitizer + UBSan build, and the pty tests repeated to catch flakes:

```bash
cmake -S . -B /tmp/san -G Ninja -DTOI_WARNINGS_AS_ERRORS=ON -DCMAKE_BUILD_TYPE=Debug \
  "-DCMAKE_C_FLAGS=-fsanitize=address,undefined -fno-sanitize-recover=undefined -fno-omit-frame-pointer"
cmake --build /tmp/san && ctest --test-dir /tmp/san --output-on-failure
ctest --test-dir /tmp/san -L integration --repeat until-fail:20 --output-on-failure
cmake -S . -B /tmp/rel -G Ninja -DTOI_WARNINGS_AS_ERRORS=ON -DCMAKE_BUILD_TYPE=Release && cmake --build /tmp/rel && ctest --test-dir /tmp/rel
```

### Run the demo

The demos need a real terminal (stdin and stdout must be a tty). In an interactive container shell, or natively on Linux, first `text_form` (one field):

```bash
/tmp/b/text_form --label "Your name" --placeholder "type here" --max 32
# Enter submits, Esc / Ctrl+C cancels. The result goes to stderr after the alt screen is left:
/tmp/b/text_form 2>result.txt; echo "exit=$?"     # 0 submitted, 2 cancelled, 1 error
```

Options: `--label TEXT`, `--placeholder TEXT`, `--max CHARS` (0-255), `--initial TEXT`.

Then `signup_form`, the multi-field demo (username, e-mail, password, plan select, newsletter and terms confirms, with validation; it takes no arguments):

```bash
/tmp/b/signup_form 2>result.txt; echo "exit=$?"   # 0 submitted, 2 cancelled, 1 error
# Tab / Shift+Tab move, Enter next / submit, Esc or Ctrl+C cancel; docs/keymap.md has the full table
```

### Native Windows

Native Windows, gcc (MinGW-w64):

```powershell
cmake -S . -B build-win -G "MinGW Makefiles"
cmake --build build-win
ctest --test-dir build-win -L unit --output-on-failure
```

Native Windows, MSVC (Developer PowerShell for VS):

```powershell
cmake -S . -B build-msvc
cmake --build build-msvc --config Debug
ctest --test-dir build-msvc -C Debug -L unit --output-on-failure
```

Install a gcc toolchain with WinLibs (<https://winlibs.com/>, UCRT + POSIX threads; or `winget install BrechtSanders.WinLibs.POSIX.UCRT`) or MSYS2 (<https://www.msys2.org/>), open a new terminal so `gcc` is on `PATH`. These native builds were **not** run while developing M0-M3; only CI's `windows-latest` (MSVC) job builds Toi there and runs the unit tests. The pty tests are skipped automatically off Linux.

---

## Dependencies

Authoritative list: [relations.md#requires](relations.md#requires).

Dependencies are declared in `cmake/Dependencies.cmake` and fetched by git tag with CMake `FetchContent`. Each one has a CACHE variable `<DEP>_TAG` (`IRODORI_TAG`, `KUCHI_TAG`, `CHAKAI_TAG`, `ISHIDATAMI_TAG`):

```cmake
# cmake/Dependencies.cmake (abridged)
include(FetchContent)

set(IRODORI_TAG "v0.2.0" CACHE STRING "Irodori git tag to fetch (use a vX.Y.Z tag once released)")
FetchContent_Declare(irodori GIT_REPOSITORY https://github.com/Skpow1234/Irodori.git GIT_TAG ${IRODORI_TAG})
FetchContent_MakeAvailable(irodori)     # Irodori::irodori

set(KUCHI_TAG "v0.1.0" CACHE STRING "...")
FetchContent_Declare(kuchi GIT_REPOSITORY https://github.com/Skpow1234/Kuchi.git GIT_TAG ${KUCHI_TAG})
FetchContent_MakeAvailable(kuchi)       # Kuchi::kuchi, linked only through Chakai

set(CHAKAI_TAG "v0.2.0" CACHE STRING "...")        # Chakai::chakai
set(ISHIDATAMI_TAG "v0.3.0" CACHE STRING "...")    # Ishidatami::ishidatami
```

- **Order matters.** FetchContent keeps the first declaration of a name. Chakai declares Irodori (v0.1.0) and Kuchi, and Ishidatami declares Irodori (v0.2.0), in their own files, so Toi declares Irodori (and Kuchi, which only Chakai uses) **before** them; Toi's pins win and everything links one Irodori. Kuchi is declared in Toi's file only to pin it in one place; no Toi source includes a Kuchi header or links `Kuchi::kuchi` directly.
- **Optional dependency:** Ryouiki is not used yet. When it is, it will only be fetched with `-DTOI_WITH_RYOUIKI=ON` (default OFF), add the optional target `toi_ryouiki` and a `RYOUIKI_TAG` variable; the core never needs it.
- CI needs git access to the upstream repos; if they are private, add the read-only token as the repository secret `UPSTREAM_READ_TOKEN` (the workflow configures git with it).

---

## Working on several repos at once

The `Foundation/` folder (all repos side by side) is only a local convenience; nothing in this repo requires it or references it. To use local checkouts instead of the fetched tags, override with CMake's built-in flags:

```powershell
# native, repos side by side
cmake -S . -B build-win -G "MinGW Makefiles" `
  -DFETCHCONTENT_SOURCE_DIR_IRODORI=../Irodori `
  -DFETCHCONTENT_SOURCE_DIR_KUCHI=../Kuchi `
  -DFETCHCONTENT_SOURCE_DIR_CHAKAI=../Chakai `
  -DFETCHCONTENT_SOURCE_DIR_ISHIDATAMI=../Ishidatami
```

Inside Podman, mount the Foundation folder (`-v "$((Resolve-Path ..).Path):/work"`) and point to `/work/<Name>`:

```bash
cmake -S . -B /tmp/b -G Ninja -DFETCHCONTENT_SOURCE_DIR_IRODORI=/work/Irodori -DFETCHCONTENT_SOURCE_DIR_KUCHI=/work/Kuchi -DFETCHCONTENT_SOURCE_DIR_CHAKAI=/work/Chakai -DFETCHCONTENT_SOURCE_DIR_ISHIDATAMI=/work/Ishidatami
```

Offline: add `-DFETCHCONTENT_FULLY_DISCONNECTED=ON` together with the overrides. Mind that a local checkout may be ahead of its tag; the default (no override) is what CI and consumers get.

Keep personal overrides in `CMakeUserPresets.json` (gitignored); there is no committed `CMakePresets.json`, so a user preset does not inherit anything:

```json
{
  "version": 3,
  "configurePresets": [
    {
      "name": "local-siblings",
      "generator": "Ninja",
      "binaryDir": "${sourceDir}/build-local",
      "cacheVariables": {
        "FETCHCONTENT_SOURCE_DIR_IRODORI": "../Irodori",
        "FETCHCONTENT_SOURCE_DIR_KUCHI": "../Kuchi",
        "FETCHCONTENT_SOURCE_DIR_CHAKAI": "../Chakai",
        "FETCHCONTENT_SOURCE_DIR_ISHIDATAMI": "../Ishidatami"
      }
    }
  ]
}
```

Release flow: tag the upstream repo -> bump the matching `<DEP>_TAG` in `cmake/Dependencies.cmake` here -> run the integration tests (`ctest -L integration`) -> update `CHANGELOG.md` and the Requires table if the minimum changed.

---

## Standalone mode

After cloning only this repo and running cmake, `ctest -L unit` passes. Upstream headers (and real code for the non-faked parts) are fetched at the pinned tag; fakes replace upstream behavior (I/O, runtime), never upstream headers.

| CTest label | Needs | Tests |
|-------------|-------|-------|
| `unit` | no terminal, no network peers (the dependencies are fetched at configure time); uses the fake from `tests/fakes/` | 233 tests: 224 in the suites `test_version`, `test_form_init`, `test_form_build` (adding fields, limits), `test_form_nav` (Tab / Shift+Tab / Up / Down), `test_field_select`, `test_field_confirm`, `test_field_password` (mask, wipe), `test_validate` (required, min length, `toi_form_validate`), `test_form_submit` (whole-form validation, cancel), `test_form_errors` (error strings), `test_error_layouts` (snapshots), `test_form_layout`, `test_keymap`, `test_form_update`, `test_form_result`, `test_form_render`, `test_program`; plus 9 source checks (`sources.no_raw_vt` and eight `check_no_raw_vt.detects_*`) |
| `integration` | the real `text_form` and `signup_form` demos in a pseudo-terminal created by the test; Linux only | 25 scenarios: 13 in `test_signup_form_pty` (full submit, masked password, validation messages, submit blocked until valid, password minimum, Tab navigation, select and confirm keys, Esc and Ctrl+C cancel, resize, raw mode and restore, bad arguments, not a tty) and 12 in `test_text_form_pty`: type + Enter (value on stderr), UTF-8 and editing keys, empty submit, `--max`, `--initial`, Esc and Ctrl+C cancel (exit 2), resize, label sanitizing, raw mode and restore, bad arguments, not a tty |

Fakes:

| Fake | Replaces upstream behavior | What it provides | Path |
|------|---------------------------|------------------|------|
| `chakai_fake` | Chakai's run-time loop and its frame buffer | A scripted driver: `cf_start` (init + first frame), `cf_feed` / `cf_script` (messages: keys, `type:text`, resize, tick -> `update` -> `view`, no frame after a quit command), the captured last frame, and the public `chakai_view_*` functions over a fixed buffer with a configurable size and color level. Message / command types and `chakai_cmd_*` are real | `tests/fakes/chakai_fake.{h,c}` |

Ishidatami and Irodori are used for real in unit tests: their widgets and string logic are pure retained state / pure functions, driven through `chakai_fake`.

Snapshot tests (`test_form_render`, `test_error_layouts`, `test_form_layout`, `test_field_*`) use `tests/screen.h`: it plays a rendered frame onto a character grid (absolute cursor moves, SGR styles, no erase sequences expected) and compares the rows as plain text, so an expected layout reads like the screen (`TT_ROWS`). A mismatch prints the actual and wanted rows side by side. `tests/form_helpers.h` has the key-script and field-builder helpers. `tests/check_no_raw_vt.cmake` (test `sources.no_raw_vt`) keeps raw terminal escapes out of `src/`, `include/` and `examples/`.

The pty harness (`tests/pty_harness.h`) runs the demo with stdin / stdout on a pty and stderr on a pipe, waits for specific output before each key (no sleeps), and checks the exit code, the exact stderr text, that the terminal modes are restored and that nothing of the result is written to the terminal. It cannot run natively on Windows; there is no automated Windows console test.

---

## Podman

Run from the root of this repo in PowerShell. Mount the parent folder only if you want local overrides of sibling repos (they are then visible at `/work/<Name>`); otherwise mount just this repo.

```powershell
# one-time: build the image
podman build -t toi-dev -f Containerfile .

# start a shell (repo + siblings mounted, for local overrides)
podman run --rm -it -v "$((Resolve-Path ..).Path):/work" -w /work/Toi toi-dev bash
```

If the mount is empty, run `podman machine start` first and make sure the repo is under a folder shared with the Podman machine (`C:\Users\...` by default).

The pty integration tests run inside the container (a pty is created by the test, no host terminal is needed); `podman run -it` is only required to try the demo by hand.
