file(MAKE_DIRECTORY "${WORK_DIR}")
set(config "${WORK_DIR}/checks.yaml")
file(WRITE "${config}" "Checks:\n  - MODULE_DECLARATION_STYLE\n")
set(inputs "${FIXTURES}/ansi.sv" "${FIXTURES}/non_ansi.sv")
set(expected_exit 2)

if(CASE STREQUAL "majority")
  set(style ANSI)
  set(expected non_ansi.sv:1:8)
elseif(CASE STREQUAL "configured")
  set(style non-ANSI)
  set(expected ansi.sv:1:8 ansi.sv:5:8)
  file(APPEND "${config}"
    "CheckOptions:\n  MODULE_DECLARATION_STYLE:\n    styleName: ${style}\n")
elseif(CASE STREQUAL "uvm_include" OR CASE STREQUAL "uvm_hidden_include"
       OR CASE STREQUAL "project_include")
  set(uvm_dir "${WORK_DIR}/uvm")
  file(MAKE_DIRECTORY "${uvm_dir}")
  file(WRITE "${uvm_dir}/uvm_pkg.sv" "package uvm_pkg; endpackage\n")
  if(CASE STREQUAL "project_include")
    set(header_dir "${WORK_DIR}/uvm-project")
    set(style non-ANSI)
    set(expected include_vote.sv:3:8)
  else()
    set(header_dir "${uvm_dir}")
    if(CASE STREQUAL "uvm_hidden_include")
      set(header_dir "${uvm_dir}/.support")
    endif()
    set(expected_exit 0)
  endif()
  configure_file("${FIXTURES}/included_module.svh"
    "${header_dir}/included_module.svh" COPYONLY)
  set(inputs "--uvm=${uvm_dir}" "+incdir+${header_dir}"
    "${FIXTURES}/include_vote.sv")
else()
  message(FATAL_ERROR "Unknown module declaration style test: ${CASE}")
endif()

execute_process(
  COMMAND "${LINTER}" "--config-file=${config}" -nobuiltin ${inputs}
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
if(NOT count EQUAL expected_count OR NOT status EQUAL expected_exit)
  message(FATAL_ERROR "Expected ${expected_count} LN0816 reports and exit ${expected_exit}:\n${output}")
endif()
foreach(location IN LISTS expected)
  string(FIND "${diagnostics}" "${location}: Use ${style} port declarations" match)
  if(match EQUAL -1)
    message(FATAL_ERROR "Missing ${style} diagnostic at ${location}:\n${output}")
  endif()
endforeach()
