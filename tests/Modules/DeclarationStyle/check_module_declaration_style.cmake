file(MAKE_DIRECTORY "${WORK_DIR}")
set(config "${WORK_DIR}/checks.yaml")
file(WRITE "${config}" "Checks:\n  - MODULE_DECLARATION_STYLE\n")

if(CASE STREQUAL "majority")
  set(style ANSI)
  set(expected non_ansi.sv:1:8)
elseif(CASE STREQUAL "configured")
  set(style non-ANSI)
  set(expected ansi.sv:1:8 ansi.sv:5:8)
  file(APPEND "${config}"
    "CheckOptions:\n  MODULE_DECLARATION_STYLE:\n    styleName: ${style}\n")
else()
  message(FATAL_ERROR "Unknown module declaration style test: ${CASE}")
endif()

execute_process(
  COMMAND "${LINTER}" "--config-file=${config}" -nobuiltin
    "${FIXTURES}/ansi.sv" "${FIXTURES}/non_ansi.sv"
  WORKING_DIRECTORY "${WORK_DIR}"
  RESULT_VARIABLE status
  OUTPUT_VARIABLE out
  ERROR_VARIABLE err
  TIMEOUT 30
)
set(output "${out}\n${err}")
string(REGEX MATCHALL "[[]ERR:LN0816[]][^\n]*" diagnostics "${output}")
list(LENGTH diagnostics count)
list(LENGTH expected expected_count)
if(NOT count EQUAL expected_count OR NOT status EQUAL 2)
  message(FATAL_ERROR "Expected ${expected_count} LN0816 reports and exit 2:\n${output}")
endif()
foreach(location IN LISTS expected)
  string(FIND "${diagnostics}" "${location}: Use ${style} port declarations" match)
  if(match EQUAL -1)
    message(FATAL_ERROR "Missing ${style} diagnostic at ${location}:\n${output}")
  endif()
endforeach()
