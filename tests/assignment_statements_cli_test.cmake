# Run the real CLI in a separate build directory for each CTest case.
file(MAKE_DIRECTORY "${WORK_DIR}")
set(input_file "${FIXTURE_ROOT}/direct.sv")
set(expected_exit 2)
set(expect_diagnostic TRUE)
set(config_arguments)

if(CLI_CASE STREQUAL "selected_clean")
  set(input_file "${FIXTURE_ROOT}/comparison.sv")
  set(expected_exit 0)
  set(expect_diagnostic FALSE)
elseif(CLI_CASE STREQUAL "disabled")
  set(expected_exit 0)
  set(expect_diagnostic FALSE)
endif()

if(NOT CLI_CASE STREQUAL "default_violation")
  set(config_file "${WORK_DIR}/checks.yaml")
  if(CLI_CASE STREQUAL "disabled")
    file(WRITE "${config_file}" "Checks: []\n")
  else()
    file(WRITE "${config_file}" "Checks:\n  - NONBLOCKING_ASSIGNMENT_IN_FUNCTION\n")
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
  if(NOT output MATCHES "LN0810" OR
     NOT output MATCHES "direct.sv:5:5:" OR
     NOT output MATCHES "Non-blocking assignments are not allowed in functions")
    message(FATAL_ERROR "Expected the function assignment diagnostic:\n${output}")
  endif()
elseif(output MATCHES "LN0810")
  message(FATAL_ERROR "Unexpected function assignment diagnostic:\n${output}")
endif()
