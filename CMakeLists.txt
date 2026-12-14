cmake_minimum_required(VERSION 3.20)

project(Toi VERSION 0.4.0 LANGUAGES C)

include(GNUInstallDirs)

# Tests and examples default to ON only when Toi is the top-level project, so a consumer that
# fetches Toi builds just the library.
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
  set(TOI_IS_TOP_LEVEL ON)
else()
  set(TOI_IS_TOP_LEVEL OFF)
endif()

option(TOI_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" OFF)
option(TOI_BUILD_TESTS "Build the Toi tests" ${TOI_IS_TOP_LEVEL})
option(TOI_BUILD_EXAMPLES "Build the Toi examples" ${TOI_IS_TOP_LEVEL})

# --- version: include/toi/toi.h must agree with project(VERSION) ------------------------
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/include/toi/toi.h" _toi_ver_lines
     REGEX "^#define TOI_VERSION_(MAJOR|MINOR|PATCH) [0-9]+")
foreach(_part MAJOR MINOR PATCH)
  set(_hdr_${_part} "")
  foreach(_line IN LISTS _toi_ver_lines)
    if(_line MATCHES "^#define TOI_VERSION_${_part} ([0-9]+)")
      set(_hdr_${_part} "${CMAKE_MATCH_1}")
    endif()
  endforeach()
endforeach()
if(NOT "${_hdr_MAJOR}.${_hdr_MINOR}.${_hdr_PATCH}" STREQUAL "${PROJECT_VERSION}")
  message(FATAL_ERROR
    "TOI_VERSION_* in include/toi/toi.h (${_hdr_MAJOR}.${_hdr_MINOR}.${_hdr_PATCH}) "
    "does not match project(VERSION ${PROJECT_VERSION}) in CMakeLists.txt")
endif()

# --- dependencies (Chakai, Ishidatami, Irodori and, through Chakai, Kuchi) fetched by git tag ---
include(cmake/Dependencies.cmake)

# C17 where CMake knows it (3.21+); CMake 3.20 only knows up to C11.
if(CMAKE_VERSION VERSION_LESS 3.21)
  set(TOI_C_STANDARD 11)
else()
  set(TOI_C_STANDARD 17)
endif()

# Standard and warnings, applied per target and never leaked to consumers.
function(toi_configure_target tgt)
  set_target_properties(${tgt} PROPERTIES
    C_STANDARD ${TOI_C_STANDARD}
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF)
  if(MSVC)
    target_compile_options(${tgt} PRIVATE /W4)
    target_compile_definitions(${tgt} PRIVATE _CRT_SECURE_NO_WARNINGS)
    if(TOI_WARNINGS_AS_ERRORS)
      target_compile_options(${tgt} PRIVATE /WX)
    endif()
  else()
    target_compile_options(${tgt} PRIVATE -Wall -Wextra -Wpedantic)
    if(TOI_WARNINGS_AS_ERRORS)
      target_compile_options(${tgt} PRIVATE -Werror)
    endif()
  endif()
endfunction()

# --- library ------------------------------------------------------------------------------
# toi_program.c (the ChakaiView adapter) is the only source that touches Chakai's view output;
# nothing in the library calls chakai_run, so the unit tests can replace the view with a fake.
add_library(toi STATIC
  src/toi_form.c
  src/toi_field_select.c
  src/toi_field_confirm.c
  src/toi_validate.c
  src/toi_render.c
  src/toi_program.c)
add_library(Toi::toi ALIAS toi)
target_include_directories(toi
  PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
  PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(toi PUBLIC Ishidatami::ishidatami Chakai::chakai Irodori::irodori)
toi_configure_target(toi)

# --- install ------------------------------------------------------------------------------
install(TARGETS toi
  EXPORT ToiTargets
  ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
  INCLUDES DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
install(DIRECTORY include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
install(EXPORT ToiTargets
  NAMESPACE Toi::
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/Toi)

# --- examples -----------------------------------------------------------------------------
if(TOI_BUILD_EXAMPLES)
  foreach(_demo text_form signup_form)
    add_executable(${_demo} examples/${_demo}.c)
    target_link_libraries(${_demo} PRIVATE toi)
    toi_configure_target(${_demo})
  endforeach()
endif()

# --- tests --------------------------------------------------------------------------------
if(TOI_BUILD_TESTS)
  enable_testing()
  add_subdirectory(tests)
endif()
