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
toi_add_unit_test(test_program)

# POSIX pseudo-terminal integration tests. Linux only; there is no automated Windows console test.
if(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND NOT CMAKE_CROSSCOMPILING AND TARGET text_form)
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
endif()
