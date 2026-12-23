execute_process(COMMAND "${EXE}" INPUT_FILE "${INPUT}"
                OUTPUT_VARIABLE out RESULT_VARIABLE rc)
if(NOT rc EQUAL 0 OR NOT out MATCHES "cP +10\\.0 +10\\.0 +10\\.0")
  message(FATAL_ERROR "CmdBgaol smoke test failed (exit ${rc}):\n${out}")
endif()
