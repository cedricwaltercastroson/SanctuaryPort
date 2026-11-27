# SPDX-License-Identifier: GPL-2.0-only
execute_process(COMMAND "${PROGRAM}" "${MODE}" RESULT_VARIABLE result
    OUTPUT_VARIABLE out ERROR_VARIABLE err TIMEOUT 10)
if(NOT "${result}" STREQUAL "21" OR NOT err MATCHES "${DIAGNOSTIC}")
    message(FATAL_ERROR "Expected exit 21 and diagnostic '${DIAGNOSTIC}', got '${result}'\n${out}\n${err}")
endif()
