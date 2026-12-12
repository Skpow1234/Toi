# Toi - Local development

How to build, test and run Toi locally. The commands assume the project
has a `CMakeLists.txt` (see [architecture.md](architecture.md) for the planned layout).

## Quick start (this repo only)

Clone only this repo; upstream dependencies are fetched automatically (by git tag).

```powershell
git clone https://github.com/Skpow1234/Toi.git
cd Toi
```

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

Podman (Linux, gcc):

```powershell
podman build -t toi-dev -f Containerfile .
podman run --rm -it -v "${PWD}:/work/Toi" -w /work/Toi toi-dev bash
# inside the container
cmake -S . -B build-linux -G Ninja
cmake --build build-linux
ctest --test-dir build-linux -L unit --output-on-failure
```

Use a separate build folder per environment (`build-win`, `build-linux`, `build-msvc`) so CMake caches do not clash.

---

## Dependencies

Authoritative list: [relations.md#requires](relations.md#requires).

Dependencies are declared in `cmake/Dependencies.cmake` (planned) and fetched by git tag with CMake `FetchContent`. Each one has a CACHE variable `<DEP>_TAG` (`CHAKAI_TAG`, `ISHIDATAMI_TAG`, `IRODORI_TAG`):

```cmake
# cmake/Dependencies.cmake
include(FetchContent)
set(CHAKAI_TAG "main" CACHE STRING "Chakai git tag to fetch (use a vX.Y.Z tag once released)")
FetchContent_Declare(chakai
  GIT_REPOSITORY https://github.com/Skpow1234/Chakai.git
  GIT_TAG        ${CHAKAI_TAG})
FetchContent_MakeAvailable(chakai)   # provides Chakai::chakai

set(ISHIDATAMI_TAG "main" CACHE STRING "Ishidatami git tag to fetch (use a vX.Y.Z tag once released)")
FetchContent_Declare(ishidatami
  GIT_REPOSITORY https://github.com/Skpow1234/Ishidatami.git
  GIT_TAG        ${ISHIDATAMI_TAG})
FetchContent_MakeAvailable(ishidatami)   # provides Ishidatami::ishidatami

set(IRODORI_TAG "v0.1.0" CACHE STRING "Irodori git tag to fetch (use a vX.Y.Z tag once released)")
FetchContent_Declare(irodori
  GIT_REPOSITORY https://github.com/Skpow1234/Irodori.git
  GIT_TAG        ${IRODORI_TAG})
FetchContent_MakeAvailable(irodori)   # provides Irodori::irodori
```

- **Bootstrap rule:** until the first tag of a dependency exists, the default pin is `main`. This is temporary; switch the default to the tag (at least the Min version in Requires) as soon as it exists.
- **Optional dependency:** Ryouiki is only fetched when `-DTOI_WITH_RYOUIKI=ON` (default OFF). It adds the optional target `toi_ryouiki` and a `RYOUIKI_TAG` variable; the core never needs it.
- Kuchi is not fetched or linked by Toi; it only appears indirectly through Chakai.

---

## Working on several repos at once

The `Foundation/` folder (all repos side by side) is only a local convenience; nothing in this repo requires it. To use local checkouts instead of the fetched tags, override with CMake's built-in flags:

```powershell
# native, repos side by side
cmake -S . -B build-win -G "MinGW Makefiles" `
  -DFETCHCONTENT_SOURCE_DIR_CHAKAI=../Chakai `
  -DFETCHCONTENT_SOURCE_DIR_ISHIDATAMI=../Ishidatami `
  -DFETCHCONTENT_SOURCE_DIR_IRODORI=../Irodori
```

Inside Podman, mount the Foundation folder (`-v "$((Resolve-Path ..).Path):/work"`, see [Podman](#podman)) and point to `/work/<Name>`:

```bash
cmake -S . -B build-linux -G Ninja -DFETCHCONTENT_SOURCE_DIR_CHAKAI=/work/Chakai -DFETCHCONTENT_SOURCE_DIR_ISHIDATAMI=/work/Ishidatami -DFETCHCONTENT_SOURCE_DIR_IRODORI=/work/Irodori
```

Offline: add `-DFETCHCONTENT_FULLY_DISCONNECTED=ON` together with the overrides.

Keep personal overrides in `CMakeUserPresets.json` (gitignored):

```json
{
  "version": 3,
  "configurePresets": [
    {
      "name": "local-siblings",
      "inherits": "default",
      "cacheVariables": {
        "FETCHCONTENT_SOURCE_DIR_CHAKAI": "../Chakai",
        "FETCHCONTENT_SOURCE_DIR_ISHIDATAMI": "../Ishidatami",
        "FETCHCONTENT_SOURCE_DIR_IRODORI": "../Irodori"
      }
    }
  ]
}
```

(`inherits` assumes a committed `default` preset in `CMakePresets.json`; drop it if none exists.)

Release flow: tag the upstream repo -> bump the matching `<DEP>_TAG` here -> run the integration tests (`ctest -L integration`) -> update `CHANGELOG.md` and the Requires table if the minimum changed.

---

## Standalone mode

After cloning only this repo and running cmake, `ctest -L unit` passes. Upstream headers (and real code for the non-faked parts) are fetched at the pinned tag; fakes replace upstream behavior (I/O, runtime), never upstream headers.

| CTest label | Needs | Tests |
|-------------|-------|-------|
| `unit` | no terminal, no network peers; uses fakes from `tests/fakes/` | Field navigation (next/prev), validation (required / min-length, per-field and whole-form), submit/cancel results, select and confirm fields, golden render |
| `integration` | real upstream, real tty | `signup_form` example on a real tty; the result printed to stderr after leaving the alt screen |

Fakes:

| Fake | Replaces upstream behavior | Minimal subset it must provide | Planned path |
|------|---------------------------|--------------------------------|--------------|
| `chakai_fake` | Chakai host loop / tty I/O | Scripted msg driver: feeds a fixed sequence of messages (keys, resize) into `toi_form_update`, executes returned commands as no-ops or records them, and captures the rendered view per step (as Ishidatami's fake does) | `tests/fakes/chakai_fake.{h,c}` |

Ishidatami and Irodori are used for real in unit tests: their widgets and string logic are pure retained state / pure functions, and their I/O-free update/view can be driven by `chakai_fake`.

Cannot run in a plain container: the `integration` tier (needs a real tty), and any Windows-only backend. Run those natively.

---

## Podman

Run from the root of this repo in PowerShell. Mount the parent folder only if you want local overrides of sibling repos (they are then visible at `/work/<Name>`); otherwise mount just this repo.

```powershell
# one-time: build the image
podman build -t toi-dev -f Containerfile .

# start a shell (repo + siblings mounted, for local overrides)
podman run --rm -it -v "$((Resolve-Path ..).Path):/work" -w /work/Toi toi-dev bash
```

```bash
# inside the container (drop the -D overrides to use the fetched tags instead)
cmake -S . -B build-linux -G Ninja -DFETCHCONTENT_SOURCE_DIR_CHAKAI=/work/Chakai -DFETCHCONTENT_SOURCE_DIR_ISHIDATAMI=/work/Ishidatami -DFETCHCONTENT_SOURCE_DIR_IRODORI=/work/Irodori
cmake --build build-linux
ctest --test-dir build-linux -L unit --output-on-failure
```

If the mount is empty, run `podman machine start` first and make sure the repo
is under a folder shared with the Podman machine (`C:\Users\...` by default).

Toi only offers unit tests in the container; run `ctest -L integration` natively (real tty needed).

---

## Native Windows (gcc / MSVC)

Install a gcc toolchain (WinLibs build of MinGW-w64):

- Download: <https://winlibs.com/> (pick a UCRT, POSIX threads build)
- Or with winget: `winget install BrechtSanders.WinLibs.POSIX.UCRT`
- Alternative: MSYS2, <https://www.msys2.org/>

Open a new terminal so `gcc` is on `PATH`, then:

```powershell
gcc --version
cmake -S . -B build-win -G "MinGW Makefiles"
cmake --build build-win
ctest --test-dir build-win -L unit --output-on-failure
```

MSVC is also supported (see [tech-stack.md](tech-stack.md)); use the
"Developer PowerShell for VS" and `cmake -S . -B build-msvc`.
