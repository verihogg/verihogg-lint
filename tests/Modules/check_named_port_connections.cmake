file(MAKE_DIRECTORY "${WORK_DIR}")
set(config "${WORK_DIR}/checks.yaml")
set(checks "Checks:\n  - NAMED_PORT_CONNECTIONS\n")
set(options "")
if(CASE STREQUAL "defaults")
  set(expected ordered partial mux_i bus_i monitor_i)
elseif(CASE STREQUAL "threshold")
  set(options "    checkIffNofPortsGreaterThan: 4\n")
  set(expected mux_i)
elseif(CASE STREQUAL "kinds")
  set(options "    elementKind: interface, program\n")
  set(expected bus_i monitor_i)
elseif(CASE STREQUAL "modules")
  set(options "    elementKind: module\n    checkIffNofPortsGreaterThan: 2\n")
  set(expected ordered partial mux_i buffer_i)
elseif(CASE STREQUAL "disabled")
  set(checks "Checks: []\n")
else()
  message(FATAL_ERROR "Unknown named-port test: ${CASE}")
endif()

file(WRITE "${config}" "${checks}")
if(options)
  file(APPEND "${config}" "CheckOptions:\n  NAMED_PORT_CONNECTIONS:\n${options}")
endif()
execute_process(
  COMMAND "${LINTER}" "--config-file=${config}" -nobuiltin
    -v "${FIXTURES}/port_definitions.sv" "${FIXTURES}/port_connections.sv"
  WORKING_DIRECTORY "${WORK_DIR}"
  RESULT_VARIABLE status
  OUTPUT_VARIABLE out
  ERROR_VARIABLE err
  TIMEOUT 30
)
set(output "${out}\n${err}")
string(REGEX MATCHALL "[[]ERR:LN0814[]][^\n]*" diagnostics "${output}")
list(LENGTH diagnostics count)
list(LENGTH expected expected_count)
if(NOT count EQUAL expected_count)
  message(FATAL_ERROR "Expected ${expected_count} LN0814 reports, got ${count}:\n${output}")
endif()
if((expected AND NOT status EQUAL 2) OR (NOT expected AND NOT status EQUAL 0))
  message(FATAL_ERROR "Unexpected exit ${status}:\n${output}")
endif()
foreach(instance IN LISTS expected)
  if(NOT diagnostics MATCHES "port_connections[.]sv:[0-9]+:[0-9]+: [^\n]*'${instance}'")
    message(FATAL_ERROR "Missing diagnostic for ${instance}:\n${output}")
  endif()
endforeach()
