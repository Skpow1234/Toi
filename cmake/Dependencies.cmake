# cmake/Dependencies.cmake
# Upstream dependencies, fetched by git tag. Override a tag with
# -DIRODORI_TAG=... / -DKUCHI_TAG=... / -DCHAKAI_TAG=... / -DISHIDATAMI_TAG=..., or use a local
# checkout with -DFETCHCONTENT_SOURCE_DIR_IRODORI=... (and KUCHI, CHAKAI, ISHIDATAMI).
#
# Order matters: FetchContent keeps the FIRST declaration of a dependency name.
# Chakai's and Ishidatami's own cmake/Dependencies.cmake declare Irodori (and Chakai declares
# Kuchi) at older pins (v0.1.0). Toi therefore declares and makes available the shared transitive
# dependencies BEFORE the packages that need them, so Toi's pins win and every package links the
# single Irodori::irodori / Kuchi::kuchi target:
#
#   Irodori  (shared by Chakai, Ishidatami and Toi; Toi needs irodori_truncate, v0.2.0)
#   Kuchi    (only reached through Chakai; Toi never includes or links it directly, it is
#             declared first only so the tag Chakai needs is pinned here, in one place)
#   Chakai
#   Ishidatami
#
# Ishidatami v0.2.0 itself pins Irodori v0.1.0; v0.2.0 is a compatible superset (checked by
# building Toi: Ishidatami compiles and its code runs against the Irodori pinned here).
include(FetchContent)

set(IRODORI_TAG "v0.2.0" CACHE STRING "Irodori git tag to fetch (use a vX.Y.Z tag once released)")
FetchContent_Declare(irodori
  GIT_REPOSITORY https://github.com/Skpow1234/Irodori.git
  GIT_TAG        ${IRODORI_TAG})
FetchContent_MakeAvailable(irodori)     # provides Irodori::irodori

set(KUCHI_TAG "v0.1.0" CACHE STRING "Kuchi git tag to fetch (use a vX.Y.Z tag once released)")
FetchContent_Declare(kuchi
  GIT_REPOSITORY https://github.com/Skpow1234/Kuchi.git
  GIT_TAG        ${KUCHI_TAG})
FetchContent_MakeAvailable(kuchi)       # provides Kuchi::kuchi (linked only through Chakai)

set(CHAKAI_TAG "v0.2.0" CACHE STRING "Chakai git tag to fetch (use a vX.Y.Z tag once released)")
FetchContent_Declare(chakai
  GIT_REPOSITORY https://github.com/Skpow1234/Chakai.git
  GIT_TAG        ${CHAKAI_TAG})
FetchContent_MakeAvailable(chakai)      # provides Chakai::chakai

set(ISHIDATAMI_TAG "v0.2.0" CACHE STRING "Ishidatami git tag to fetch (use a vX.Y.Z tag once released)")
FetchContent_Declare(ishidatami
  GIT_REPOSITORY https://github.com/Skpow1234/Ishidatami.git
  GIT_TAG        ${ISHIDATAMI_TAG})
FetchContent_MakeAvailable(ishidatami)  # provides Ishidatami::ishidatami
