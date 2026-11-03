# Run the real CLI in a separate build directory for each CTest case.
file(MAKE_DIRECTORY "${WORK_DIR}")
set(input_file "${FIXTURE_ROOT}/direct.sv")
set(expected_exit 2)
set(expect_diagnostic TRUE)
set(config_arguments)
set(rule_name NONBLOCKING_ASSIGNMENT_IN_FUNCTION)
set(diagnostic_code LN0810)
set(expected_location "direct.sv:5:5:")
set(diagnostic_text "Non-blocking assignments are not allowed in functions")
if(CLI_CASE MATCHES "^always_")
  set(rule_name ALWAYS_ASSIGNMENT_KIND)
  set(diagnostic_code LN0811)
  set(input_file "${FIXTURE_ROOT}/AlwaysKind/ff_bad.sv")
  set(expected_location "ff_bad.sv:4:5:")
  set(diagnostic_text "always_ff requires non-blocking assignments")
  if(CLI_CASE STREQUAL "always_comb")
    set(input_file "${FIXTURE_ROOT}/AlwaysKind/comb_bad.sv")
    set(expected_location "comb_bad.sv:4:5:")
    set(diagnostic_text "always_comb requires blocking assignments")
  elseif(CLI_CASE STREQUAL "always_clean")
    set(input_file "${FIXTURE_ROOT}/AlwaysKind/clean.sv")
  endif()
endif()

if(CLI_CASE STREQUAL "always_clean")
  set(expected_exit 0)
  set(expect_diagnostic FALSE)
elseif(CLI_CASE STREQUAL "selected_clean")
  set(input_file "${FIXTURE_ROOT}/comparison.sv")
  set(expected_exit 0)
  set(expect_diagnostic FALSE)
elseif(CLI_CASE STREQUAL "disabled" OR CLI_CASE STREQUAL "always_disabled")
  set(expected_exit 0)
  set(expect_diagnostic FALSE)
endif()

if(NOT CLI_CASE STREQUAL "default_violation")
  set(config_file "${WORK_DIR}/checks.yaml")
  if(CLI_CASE STREQUAL "disabled" OR CLI_CASE STREQUAL "always_disabled")
    file(WRITE "${config_file}" "Checks: []\n")
  else()
    file(WRITE "${config_file}" "Checks:\n  - ${rule_name}\n")
  endif()
  list(APPEND config_arguments "--config-file=${config_file}")
endif()

execute_process(
  COMMAND "${LINTER_BINARY}" ${config_arguments} "${input_file}" -nobuiltin
  WORKING_DIRECTORY "${WORK_DIR}"
  RESULT_VARIABLE actual_exit
  OUTPUT_VARIABLE standard_output
  ERROR_VARIABLE standard_error
  TIMEOUT 30
)
set(output "${standard_output}\n${standard_error}")
if(NOT "${actual_exit}" STREQUAL "${expected_exit}")
  message(FATAL_ERROR "Expected exit ${expected_exit}, got ${actual_exit}:\n${output}")
endif()
if(expect_diagnostic)
  if(NOT output MATCHES "${diagnostic_code}" OR
     NOT output MATCHES "${expected_location}" OR
     NOT output MATCHES "${diagnostic_text}")
    message(FATAL_ERROR "Expected the function assignment diagnostic:\n${output}")
  endif()
elseif(output MATCHES "${diagnostic_code}")
  message(FATAL_ERROR "Unexpected function assignment diagnostic:\n${output}")
endif()
