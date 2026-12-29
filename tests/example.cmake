if(NOT EXISTS "${SOURCE}")
  message(FATAL_ERROR "Example source does not exist: ${SOURCE}")
endif()
file(MAKE_DIRECTORY "${WORK}")
set(local_source "${WORK}/main.supy")
configure_file("${SOURCE}" "${local_source}" COPYONLY)
set(bin "${WORK}/main.spb")
execute_process(COMMAND "${SUPYC}" check "${local_source}"
  RESULT_VARIABLE check_rc OUTPUT_VARIABLE check_out ERROR_VARIABLE check_err)
if(NOT check_rc EQUAL 0)
  message(FATAL_ERROR "Inventory example failed semantic check: ${check_err}")
endif()
execute_process(COMMAND "${SUPYC}" build "${local_source}"
  RESULT_VARIABLE build_rc OUTPUT_VARIABLE build_out ERROR_VARIABLE build_err)
if(NOT build_rc EQUAL 0)
  message(FATAL_ERROR "Inventory example failed compilation: ${build_err}")
endif()
execute_process(COMMAND "${SUPYC}" run "${bin}"
  RESULT_VARIABLE run_rc OUTPUT_VARIABLE actual ERROR_VARIABLE run_err)
set(expected "=== INVENTORY SUMMARY ===
Notebooks:
18
Pens:
7
Folders:
12
Total items:
37
Notebooks: stock is OK
Alert: pens need restocking
Folders: stock is OK
Inventory category inspected
Inventory category inspected
Inventory category inspected
Inventory check complete
")
if(NOT run_rc EQUAL 0 OR NOT actual STREQUAL expected)
  message(FATAL_ERROR "Inventory example output mismatch. Got: [${actual}] ${run_err}")
endif()
