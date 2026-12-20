file(MAKE_DIRECTORY "${WORK_DIR}")
set(config "${WORK_DIR}/checks.yaml")
file(WRITE "${config}" "Checks:\n  - SAME_FILE_BIND\n")

set(design "${FIXTURES}/design.sv")
if(CASE STREQUAL "same_file")
  set(expected 7:1 8:1 9:1 13:3 14:3 17:5 18:5 20:3)
  set(expected_exit 2)
elseif(CASE STREQUAL "separate_files")
  set(expected_exit 0)
  set(design -v "${design}")
elseif(CASE STREQUAL "nested_type")
  set(expected 5:5 6:5)
  set(expected_exit 2)
elseif(CASE STREQUAL "nested_instance")
  set(expected 6:5)
  set(expected_exit 2)
elseif(CASE STREQUAL "bound_nested_shadowing")
  set(expected 5:3)
  set(expected_exit 2)
elseif(CASE STREQUAL "bound_nested_out_of_scope")
  set(expected_exit 0)
elseif(CASE STREQUAL "bound_nested_imports")
  set(expected 20:3 21:3)
  set(expected_exit 2)
elseif(CASE STREQUAL "bound_checker_shadowing")
  set(design "${FIXTURES}/checker_targets.sv")
  set(expected 5:1)
  set(expected_exit 2)
else()
  message(FATAL_ERROR "Unknown bind test case ${CASE}")
endif()

execute_process(
  COMMAND "${LINTER}" "--config-file=${config}" -nobuiltin
    "+incdir+${FIXTURES}" ${design} "${FIXTURES}/${CASE}.sv"
  WORKING_DIRECTORY "${WORK_DIR}"
  RESULT_VARIABLE status
  OUTPUT_VARIABLE out
  ERROR_VARIABLE err
  TIMEOUT 30
)
set(output "${out}\n${err}")
string(REGEX MATCHALL "[[]ERR:LN0815[]][^\n]*" diagnostics "${output}")
list(LENGTH diagnostics count)
list(LENGTH expected expected_count)
if(NOT count EQUAL expected_count OR NOT status EQUAL expected_exit)
  message(FATAL_ERROR "Expected ${expected_count} LN0815 reports and exit ${expected_exit}:\n${output}")
endif()
foreach(position IN LISTS expected)
  if(NOT diagnostics MATCHES "${CASE}[.]sv:${position}: Place the bind directive")
    message(FATAL_ERROR "Missing bind diagnostic at ${position}:\n${output}")
  endif()
endforeach()
