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

foreach(case IN ITEMS defaults threshold kinds modules disabled invalid_threshold invalid_kinds
    nonansi_port_names attributed_connections nested_module nested_module_shadowing
    nested_module_checker_scope local_checker_shadowing nested_bind bound_checker_shadowing)
  add_test(NAME Modules.NamedPortConnections.${case}
    COMMAND ${CMAKE_COMMAND}
      "-DLINTER=$<TARGET_FILE:verihogg-lint>"
      "-DFIXTURES=${CMAKE_CURRENT_SOURCE_DIR}/Modules"
      "-DWORK_DIR=${CMAKE_CURRENT_BINARY_DIR}/Modules/${case}"
      "-DCASE=${case}" -P "${CMAKE_CURRENT_SOURCE_DIR}/Modules/check_named_port_connections.cmake")
endforeach()

foreach(case IN ITEMS same_file separate_files nested_type nested_instance
                      bound_nested_shadowing bound_nested_out_of_scope
                      bound_nested_imports bound_checker_shadowing nested_extern
                      wildcard_checker_shadowed)
  add_test(NAME Modules.SameFileBind.${case}
    COMMAND ${CMAKE_COMMAND}
      "-DLINTER=$<TARGET_FILE:verihogg-lint>"
      "-DFIXTURES=${CMAKE_CURRENT_SOURCE_DIR}/Modules/Bind"
      "-DWORK_DIR=${CMAKE_CURRENT_BINARY_DIR}/Modules/Bind/${case}"
      "-DCASE=${case}" -P "${CMAKE_CURRENT_SOURCE_DIR}/Modules/Bind/check_same_file_bind.cmake")
endforeach()

foreach(case IN ITEMS majority configured uvm_include uvm_hidden_include project_include)
  add_test(NAME Modules.DeclarationStyle.${case}
    COMMAND ${CMAKE_COMMAND}
      "-DLINTER=$<TARGET_FILE:verihogg-lint>"
      "-DFIXTURES=${CMAKE_CURRENT_SOURCE_DIR}/Modules/DeclarationStyle"
      "-DWORK_DIR=${CMAKE_CURRENT_BINARY_DIR}/Modules/DeclarationStyle/${case}"
      "-DCASE=${case}" -P "${CMAKE_CURRENT_SOURCE_DIR}/Modules/DeclarationStyle/check_module_declaration_style.cmake")
endforeach()
