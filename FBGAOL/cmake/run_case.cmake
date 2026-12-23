# Run fbgaol on one test case.
#   FBGAOL_EXE and CASE_FILE are always passed with -D.
#   EXPECTED_FILE and CMP_EXE (and ACTUAL_FILE, where to put the output)
#   are passed when there is a stored expected output to compare with.
if(ACTUAL_FILE)
  set(_out_arg OUTPUT_FILE ${ACTUAL_FILE})
else()
  set(_out_arg OUTPUT_VARIABLE out)
endif()

execute_process(
  COMMAND ${FBGAOL_EXE}
  INPUT_FILE ${CASE_FILE}
  ${_out_arg}
  ERROR_VARIABLE  err
  RESULT_VARIABLE rc)

if(NOT rc EQUAL 0)
  message(FATAL_ERROR "fbgaol exited with ${rc} on ${CASE_FILE}\n${err}")
endif()
if(ACTUAL_FILE)
  file(READ ${ACTUAL_FILE} out)
endif()
if(err MATCHES "Fortran runtime error" OR out MATCHES "Fortran runtime error")
  message(FATAL_ERROR "Fortran runtime error on ${CASE_FILE}\n${err}")
endif()

if(EXPECTED_FILE AND CMP_EXE AND ACTUAL_FILE)
  execute_process(
    COMMAND ${CMP_EXE} ${EXPECTED_FILE} ${ACTUAL_FILE}
    OUTPUT_VARIABLE cmp_out
    RESULT_VARIABLE cmp_rc)
  if(NOT cmp_rc EQUAL 0)
    message(FATAL_ERROR
      "Output of ${CASE_FILE} differs from ${EXPECTED_FILE}\n${cmp_out}\n"
      "If the change is intended, regenerate the expected output with "
      "testcases/regen_expected.sh")
  endif()
endif()
