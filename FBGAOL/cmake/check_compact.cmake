# Checks that the "compact" first line is honoured by fbgaol.
# FBGAOL_EXE, PLAIN_FILE, COMPACT_FILE and COMPACT_BLANK_FILE come from -D.
function(run_fbgaol infile outvar rcvar)
  execute_process(COMMAND ${FBGAOL_EXE} INPUT_FILE ${infile}
    OUTPUT_VARIABLE o ERROR_VARIABLE e RESULT_VARIABLE r)
  set(${outvar} "${o}${e}" PARENT_SCOPE)
  set(${rcvar} ${r} PARENT_SCOPE)
endfunction()

function(count_lines text var)
  string(REGEX MATCHALL "\n" nl "${text}")
  list(LENGTH nl n)
  set(${var} ${n} PARENT_SCOPE)
endfunction()

run_fbgaol(${PLAIN_FILE}         plain         rc1)
run_fbgaol(${COMPACT_FILE}       compact       rc2)
run_fbgaol(${COMPACT_BLANK_FILE} compact_blank rc3)

foreach(rc ${rc1} ${rc2} ${rc3})
  if(NOT rc EQUAL 0)
    message(FATAL_ERROR "fbgaol exited with ${rc}")
  endif()
endforeach()
foreach(t "${plain}" "${compact}" "${compact_blank}")
  if(t MATCHES "Fortran runtime error")
    message(FATAL_ERROR "Fortran runtime error:\n${t}")
  endif()
endforeach()

if(NOT compact MATCHES "; COMPACT")
  message(FATAL_ERROR "compact flag was not recognised:\n${compact}")
endif()

count_lines("${plain}" n_plain)
count_lines("${compact}" n_compact)
count_lines("${compact_blank}" n_blank)

if(NOT n_compact LESS n_plain)
  message(FATAL_ERROR "compact output (${n_compact} lines) is not shorter than plain (${n_plain})")
endif()
if(NOT n_blank LESS n_plain)
  message(FATAL_ERROR "compact+blank output (${n_blank} lines) is not shorter than plain (${n_plain})")
endif()
message(STATUS "plain ${n_plain} lines, compact ${n_compact}, compact+blank ${n_blank}")

