# Unit tests (label "unit"): the real Toi, real Ishidatami and Irodori, driven by tests/fakes/chakai_fake.c
# (a scripted stand-in for Chakai's loop and frame buffer; message types come from the real Chakai headers).
# Integration tests (label "integration", Linux): the text_form demo inside a pty.

# Registers every TEST(name) of tests/<suite>.c as its own CTest test "<suite>.<name>".
function(toi_add_unit_test suite)
  add_executable(${suite} ${suite}.c fakes/chakai_fake.c)
  target_link_libraries(${suite} PRIVATE toi)
  target_include_directories(${suite} PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/fakes)
  target_compile_definitions(${suite} PRIVATE
    TOI_EXPECT_MAJOR=${PROJECT_VERSION_MAJOR}
    TOI_EXPECT_MINOR=${PROJECT_VERSION_MINOR}
    TOI_EXPECT_PATCH=${PROJECT_VERSION_PATCH})
  toi_configure_target(${suite})

  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
    ${CMAKE_CURRENT_SOURCE_DIR}/${suite}.c)
  file(STRINGS ${CMAKE_CURRENT_SOURCE_DIR}/${suite}.c _cases REGEX "^TEST\\(")
  foreach(_line IN LISTS _cases)
    string(REGEX REPLACE "^TEST\\(([A-Za-z0-9_]+)\\).*$" "\\1" _case "${_line}")
    add_test(NAME ${suite}.${_case} COMMAND ${suite} ${_case})
    set_tests_properties(${suite}.${_case} PROPERTIES LABELS unit TIMEOUT 30)
  endforeach()
endfunction()

toi_add_unit_test(test_version)
toi_add_unit_test(test_form_init)
toi_add_unit_test(test_form_update)
toi_add_unit_test(test_form_result)
toi_add_unit_test(test_form_render)
toi_add_unit_test(test_form_build)
toi_add_unit_test(test_form_nav)
toi_add_unit_test(test_field_select)
toi_add_unit_test(test_field_confirm)
toi_add_unit_test(test_field_password)
toi_add_unit_test(test_validate)
toi_add_unit_test(test_form_submit)
toi_add_unit_test(test_form_errors)
toi_add_unit_test(test_error_layouts)
toi_add_unit_test(test_form_layout)
toi_add_unit_test(test_keymap)
toi_add_unit_test(test_program)

# Toi draws only through Ishidatami widgets and Irodori styles: its sources spell no escape character.
# The check is a CMake script, so it runs wherever the unit tests run (also on Windows). The `detects_*`
# cases prove the script is not vacuous: each feeds it a generated file with one escape spelling and must fail.
file(GLOB _toi_sources ${PROJECT_SOURCE_DIR}/src/*.c ${PROJECT_SOURCE_DIR}/src/*.h
                       ${PROJECT_SOURCE_DIR}/include/toi/*.h ${PROJECT_SOURCE_DIR}/examples/*.c)
string(REPLACE ";" "|" _toi_sources_arg "${_toi_sources}") # a list can not cross the add_test boundary
add_test(NAME sources.no_raw_vt
         COMMAND ${CMAKE_COMMAND} "-DFILES=${_toi_sources_arg}" -P ${CMAKE_CURRENT_SOURCE_DIR}/check_no_raw_vt.cmake)
set_tests_properties(sources.no_raw_vt PROPERTIES LABELS unit TIMEOUT 30)

string(ASCII 27 _toi_esc)
function(toi_add_vt_sample name body)
  set(_file "${CMAKE_CURRENT_BINARY_DIR}/vt_sample_${name}.c")
  file(WRITE "${_file}" "char *s = \"${body}\"\n")
  add_test(NAME check_no_raw_vt.detects_${name}
           COMMAND ${CMAKE_COMMAND} -DFILES=${_file} -P ${CMAKE_CURRENT_SOURCE_DIR}/check_no_raw_vt.cmake)
  set_tests_properties(check_no_raw_vt.detects_${name} PROPERTIES LABELS unit TIMEOUT 30 WILL_FAIL TRUE)
endfunction()
toi_add_vt_sample(hex_lower  "\\x1b[2J")
toi_add_vt_sample(hex_upper  "\\x1B[H")
toi_add_vt_sample(hex_padded "\\x001b[0m")
toi_add_vt_sample(octal      "\\033[K")
toi_add_vt_sample(gnu_e      "\\e[31m")
toi_add_vt_sample(ucn        "\\u001b[1m")
toi_add_vt_sample(c1_csi     "\\x9b2J")
toi_add_vt_sample(raw_byte   "${_toi_esc}[2J")

# POSIX pseudo-terminal integration tests. Linux only; there is no automated Windows console test.
if(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND NOT CMAKE_CROSSCOMPILING AND TARGET text_form AND TARGET signup_form)
  find_library(TOI_UTIL_LIBRARY util) # openpty(): separate libutil on glibc < 2.34

  # toi_add_pty_test(<test target> <demo target> <scenario>...)
  function(toi_add_pty_test test demo)
    add_executable(${test} ${test}.c pty_harness.h)
    toi_configure_target(${test})
    if(TOI_UTIL_LIBRARY)
      target_link_libraries(${test} PRIVATE ${TOI_UTIL_LIBRARY})
    endif()
    add_dependencies(${test} ${demo})
    foreach(_scenario IN LISTS ARGN)
      add_test(NAME ${test}.${_scenario}
               COMMAND ${test} $<TARGET_FILE:${demo}> ${_scenario})
      set_tests_properties(${test}.${_scenario} PROPERTIES LABELS integration TIMEOUT 60)
    endforeach()
  endfunction()

  toi_add_pty_test(test_text_form_pty text_form
    submit_text submit_edited_utf8 submit_empty submit_max_chars submit_initial cancel_esc
    cancel_ctrl_c resize_relayout label_is_sanitized raw_mode_and_restore bad_arguments not_a_tty)

  toi_add_pty_test(test_signup_form_pty signup_form
    submit_full password_is_masked validation_errors_are_shown submit_is_blocked_until_valid
    password_min_length tab_navigation select_and_confirm_keys cancel_esc cancel_ctrl_c resize_relayout
    raw_mode_and_restore bad_arguments not_a_tty)
endif()
