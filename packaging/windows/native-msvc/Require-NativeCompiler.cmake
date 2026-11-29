# SPDX-License-Identifier: GPL-2.0-only
# Included at the end of each dependency project() call.
if(NOT WIN32 OR NOT CMAKE_GENERATOR MATCHES "^Visual Studio" OR
   NOT CMAKE_VS_PLATFORM_NAME STREQUAL "x64")
    message(FATAL_ERROR "Direct SDK dependencies require native Visual Studio x64.")
endif()
foreach(lang C CXX)
    if(CMAKE_${lang}_COMPILER_LOADED AND NOT CMAKE_${lang}_COMPILER_ID STREQUAL "MSVC")
        message(FATAL_ERROR "Non-MSVC ${lang} compiler rejected.")
    endif()
endforeach()
