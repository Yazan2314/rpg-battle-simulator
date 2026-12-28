# Runs GAME on CASE.events and CASE.players and compares its output with CASE.expected
execute_process(COMMAND ${GAME} ${CASE}.events ${CASE}.players
        OUTPUT_VARIABLE ACTUAL ERROR_VARIABLE ERRORS RESULT_VARIABLE STATUS)
file(READ ${CASE}.expected EXPECTED)

# Invalid input prints a single "Invalid ..." line and exits with 1
set(EXPECTED_STATUS 0)
if(EXPECTED MATCHES "^Invalid")
    set(EXPECTED_STATUS 1)
endif()

if(NOT STATUS STREQUAL EXPECTED_STATUS)
    message(FATAL_ERROR "Exit status is ${STATUS}, expected ${EXPECTED_STATUS}\n${ERRORS}")
endif()
if(NOT ACTUAL STREQUAL EXPECTED)
    message(FATAL_ERROR "Output differs from ${CASE}.expected. Actual output:\n${ACTUAL}")
endif()
