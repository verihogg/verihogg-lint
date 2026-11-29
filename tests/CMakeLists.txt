add_executable(autofix_unit_tests
    unit/test_replacements.cpp
    unit/test_source_manager.cpp
    unit/test_diff.cpp
)

target_link_libraries(autofix_unit_tests PUBLIC verihoggLintLib)
target_link_libraries(autofix_unit_tests PUBLIC gtest gtest_main)
target_link_libraries(autofix_unit_tests PUBLIC ${GTEST_LIBRARY})

target_include_directories(autofix_unit_tests
  PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/../linter/include>
    ${SURELOG_INCLUDE_DIR}
    ${GTEST_INCLUDE_DIR}
)

include(GoogleTest)
gtest_discover_tests(autofix_unit_tests)

set(NON_STANDARD_CHECK_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/NonStandardChecks")

add_executable(autofix_check_test autofix_check.cpp)

target_link_libraries(autofix_check_test PUBLIC verihoggLintLib)
target_link_libraries(autofix_check_test PUBLIC gtest gtest_main)
target_link_libraries(autofix_check_test PUBLIC ${GTEST_LIBRARY})

target_include_directories(autofix_check_test
  PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/../linter/include>
    ${SURELOG_INCLUDE_DIR}
    ${GTEST_INCLUDE_DIR}
)

target_compile_definitions(autofix_check_test PRIVATE
  VERIHOGG_TEST_NON_STANDARD_ROOT="${NON_STANDARD_CHECK_ROOT}"
)

gtest_discover_tests(autofix_check_test)

add_executable(class_checks_test $<TARGET_OBJECTS:verihoggLintLib> class_checks_test.cpp utils.cpp)

target_link_libraries(class_checks_test PUBLIC verihoggLintLib)
target_link_libraries(class_checks_test PUBLIC gtest gtest_main)
target_link_libraries(class_checks_test PUBLIC ${GTEST_LIBRARY})

target_include_directories(class_checks_test
  PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/tests>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/linter/include>
    ${SURELOG_INCLUDE_DIR}
    ${GTEST_INCLUDE_DIR}
  )

add_executable(configurations_checks_test $<TARGET_OBJECTS:verihoggLintLib> configurations_checks_test.cpp utils.cpp)

target_link_libraries(configurations_checks_test
  PUBLIC
   verihoggLintLib
   gtest gtest_main
   ${GTEST_LIBRARY}
   ${SURELOG_LIBRARY}
   ${UHDM_LIBRARY}
   ${CAPNP_LIBRARY}
   ${ANTLR_LIBRARY}
   ${ZLIB_LIBRARY}
)

target_include_directories(configurations_checks_test
  PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/tests>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/linter/include>
    ${SURELOG_INCLUDE_DIR}
    ${GTEST_INCLUDE_DIR}
)

add_executable(non_standard_checks_test $<TARGET_OBJECTS:verihoggLintLib> Non_standard_check.cpp)

target_link_libraries(non_standard_checks_test PUBLIC verihoggLintLib)
target_link_libraries(non_standard_checks_test PUBLIC gtest gtest_main)
target_link_libraries(non_standard_checks_test PUBLIC ${GTEST_LIBRARY})

target_include_directories(non_standard_checks_test
  PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/linter/include>
    ${SURELOG_INCLUDE_DIR}
    ${GTEST_INCLUDE_DIR}
)
add_executable(event_checks_test $<TARGET_OBJECTS:verihoggLintLib> event_checks_test.cpp)

target_link_libraries(event_checks_test PUBLIC verihoggLintLib)
target_link_libraries(event_checks_test PUBLIC gtest gtest_main)
target_link_libraries(event_checks_test PUBLIC ${GTEST_LIBRARY})

target_include_directories(event_checks_test
  PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/linter/include>
    ${SURELOG_INCLUDE_DIR}
    ${GTEST_INCLUDE_DIR}
)

set(NON_STANDARD_CHECK_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/NonStandardChecks")

target_compile_definitions(non_standard_checks_test PRIVATE
  VERIHOGG_TEST_NON_STANDARD_ROOT="${NON_STANDARD_CHECK_ROOT}"
)


add_executable(assignment_pattern_checks_test $<TARGET_OBJECTS:verihoggLintLib> assignment_pattern_checks_test.cpp)

target_link_libraries(assignment_pattern_checks_test PUBLIC verihoggLintLib)
target_link_libraries(assignment_pattern_checks_test PUBLIC gtest gtest_main)
target_link_libraries(assignment_pattern_checks_test PUBLIC ${GTEST_LIBRARY})

target_include_directories(assignment_pattern_checks_test
  PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/linter/include>
    ${SURELOG_INCLUDE_DIR}
    ${GTEST_INCLUDE_DIR}
)
include(GoogleTest)
gtest_discover_tests(event_checks_test)

add_executable(cover_group_checks_test $<TARGET_OBJECTS:verihoggLintLib> cover_group_checks_test.cpp)

target_link_libraries(cover_group_checks_test PUBLIC verihoggLintLib gtest gtest_main ${GTEST_LIBRARY})
target_include_directories(cover_group_checks_test
  PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/linter/include>
    ${SURELOG_INCLUDE_DIR}
    ${GTEST_INCLUDE_DIR}
)

add_executable(associated_types_checks_test $<TARGET_OBJECTS:verihoggLintLib> associated_types_checks_test.cpp)

target_link_libraries(associated_types_checks_test PUBLIC verihoggLintLib)
target_link_libraries(associated_types_checks_test PUBLIC gtest gtest_main)
target_link_libraries(associated_types_checks_test PUBLIC ${GTEST_LIBRARY})

target_include_directories(associated_types_checks_test
  PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/linter/include>
    ${SURELOG_INCLUDE_DIR}
    ${GTEST_INCLUDE_DIR}
)

gtest_discover_tests(associated_types_checks_test)

include(GoogleTest)
gtest_discover_tests(class_checks_test)
gtest_discover_tests(non_standard_checks_test)
gtest_discover_tests(assignment_pattern_checks_test)
gtest_discover_tests(configurations_checks_test)
gtest_discover_tests(cover_group_checks_test)

add_executable(enum_checks_test $<TARGET_OBJECTS:verihoggLintLib> enum_checks_test.cpp)

target_link_libraries(enum_checks_test PUBLIC verihoggLintLib)
target_link_libraries(enum_checks_test PUBLIC gtest gtest_main)
target_link_libraries(enum_checks_test PUBLIC ${GTEST_LIBRARY})

target_include_directories(enum_checks_test
  PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/linter/include>
    ${SURELOG_INCLUDE_DIR}
    ${GTEST_INCLUDE_DIR}
)

include(GoogleTest)
gtest_discover_tests(enum_checks_test)

add_executable(cli_test $<TARGET_OBJECTS:verihoggLintLib> cli_test.cpp)

target_link_libraries(cli_test PUBLIC verihoggLintLib)
target_link_libraries(cli_test PUBLIC gtest gtest_main)
target_link_libraries(cli_test PUBLIC ${GTEST_LIBRARY})

target_include_directories(cli_test
  PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/linter/include>
    ${SURELOG_INCLUDE_DIR}
    ${GTEST_INCLUDE_DIR}
)

add_executable(checker_checks_test $<TARGET_OBJECTS:verihoggLintLib> checker_checks_test.cpp)

target_link_libraries(checker_checks_test PUBLIC verihoggLintLib)
target_link_libraries(checker_checks_test PUBLIC gtest gtest_main)
target_link_libraries(checker_checks_test PUBLIC ${GTEST_LIBRARY})

target_include_directories(checker_checks_test
  PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/linter/include>
    ${SURELOG_INCLUDE_DIR}
    ${GTEST_INCLUDE_DIR}
)

gtest_discover_tests(cli_test)
gtest_discover_tests(checker_checks_test)

add_executable(assignment_statements_checks_test assignment_statements_checks_test.cpp)
target_link_libraries(assignment_statements_checks_test PRIVATE verihoggLintLib gtest gtest_main ${GTEST_LIBRARY})
target_include_directories(assignment_statements_checks_test PRIVATE ${SURELOG_INCLUDE_DIR} ${GTEST_INCLUDE_DIR})
target_compile_definitions(assignment_statements_checks_test PRIVATE
  VERIHOGG_TEST_ASSIGNMENT_ROOT="${CMAKE_CURRENT_SOURCE_DIR}/AssignmentStatements"
)
gtest_discover_tests(assignment_statements_checks_test)

foreach(cli_case IN ITEMS default_violation selected_violation selected_clean disabled
    always_ff always_comb always_clean always_disabled
    self_violation self_clean self_disabled self_default
    keys_violation keys_clean keys_disabled keys_default keys_multifile
    keys_list_rules keys_dump_config keys_repeated_include keys_repeated_macro
    keys_repeated_include_blocks keys_anonymous_first keys_anonymous_second
    keys_anonymous_both keys_included_decl_first keys_included_decl_second
    keys_included_decl_clean keys_declaration_order_include keys_timing_include
    keys_uvm_constant keys_uvm_library_only keys_uvm_user_violation)
  add_test(NAME AssignmentStatements.CLI.${cli_case}
    COMMAND ${CMAKE_COMMAND}
      "-DLINTER_BINARY=$<TARGET_FILE:verihogg-lint>"
      "-DFIXTURE_ROOT=${CMAKE_CURRENT_SOURCE_DIR}/AssignmentStatements"
      "-DWORK_DIR=${CMAKE_CURRENT_BINARY_DIR}/assignment_cli/${cli_case}"
      "-DCLI_CASE=${cli_case}"
      -P "${CMAKE_CURRENT_SOURCE_DIR}/assignment_statements_cli_test.cmake"
  )
endforeach()
