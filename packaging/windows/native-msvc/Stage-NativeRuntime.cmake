# SPDX-License-Identifier: GPL-2.0-only
# Resolve the PE import closure using Microsoft dumpbin; never copy from PATH.
cmake_minimum_required(VERSION 3.24)
# CMake 4.4+ normalises dependency paths before applying the filters below.
# Both path separators are already accepted by the system DLL filters.
if(POLICY CMP0207)
    cmake_policy(SET CMP0207 NEW)
endif()
# Invalidate the previous release before any staging/validation can fail.
# Clean Solution removes the same exact generated ZIP via Directory.Build.targets.
# Do not touch older releases, the live game directory or dependency caches.
if(CONFIG STREQUAL "Release" AND DEFINED NEPHALEM_ROOT AND NOT NEPHALEM_ROOT STREQUAL ""
   AND DEFINED PORTABLE_PYTHON AND NOT PORTABLE_PYTHON STREQUAL "")
    set(previous_release "${NEPHALEM_ROOT}/dist/NEPHALEM_v0.8.79_Windows_x64.zip")
    if(EXISTS "${previous_release}" OR IS_SYMLINK "${previous_release}")
        if(IS_DIRECTORY "${previous_release}" AND NOT IS_SYMLINK "${previous_release}")
            message(FATAL_ERROR "Expected a generated ZIP, not a directory: ${previous_release}")
        endif()
        file(REMOVE "${previous_release}")
        if(EXISTS "${previous_release}" OR IS_SYMLINK "${previous_release}")
            message(FATAL_ERROR "Could not remove previous portable release: ${previous_release}")
        endif()
        message(STATUS "Removed previous portable release: ${previous_release}")
    endif()
endif()
foreach(required PROBE ATRAC9 PREFIX DUMPBIN CONFIG)
    if(NOT DEFINED ${required} OR "${${required}}" STREQUAL "")
        message(FATAL_ERROR "Missing ${required} for native runtime staging")
    endif()
endforeach()
# Visual Studio can schedule downstream projects even after a dependency fails.
# Diagnose the actual missing link output before copying DLLs or calling dumpbin.
foreach(input IN ITEMS PROBE ATRAC9 PLAY)
    if(DEFINED ${input} AND NOT "${${input}}" STREQUAL "")
        if(NOT EXISTS "${${input}}" OR IS_DIRECTORY "${${input}}")
            message(FATAL_ERROR "Native build output missing (${input}): ${${input}}. Fix the preceding compilation/link failure before publishing.")
        endif()
    endif()
endforeach()
get_filename_component(destination "${PROBE}" DIRECTORY)
get_filename_component(atrac_dir "${ATRAC9}" DIRECTORY)
get_filename_component(atrac_name "${ATRAC9}" NAME)
function(native_stage_copy source target)
    file(REAL_PATH "${source}" a)
    file(REAL_PATH "${target}" b)
    if(WIN32)
        string(TOLOWER "${a}" a)
        string(TOLOWER "${b}" b)
    endif()
    if(NOT a STREQUAL b)
        file(COPY_FILE "${source}" "${target}" ONLY_IF_DIFFERENT)
    endif()
endfunction()
# The executable now links directly into x64/Release. Refresh the built
# ATRAC9 DLL before scanning so the scanner cannot select an older copy.
# Keep the original DLL beside the regression test executables as well.
native_stage_copy("${ATRAC9}" "${destination}/${atrac_name}")
set(ATRAC9 "${destination}/${atrac_name}")
if(CONFIG STREQUAL "Debug")
    set(native_bin "${PREFIX}/debug/bin")
else()
    set(native_bin "${PREFIX}/bin")
endif()
set(CMAKE_GET_RUNTIME_DEPENDENCIES_PLATFORM windows+pe)
set(CMAKE_GET_RUNTIME_DEPENDENCIES_TOOL dumpbin)
set(CMAKE_GET_RUNTIME_DEPENDENCIES_COMMAND "${DUMPBIN}")
set(native_executables "${PROBE}")
if(DEFINED PLAY AND NOT "${PLAY}" STREQUAL "")
    list(APPEND native_executables "${PLAY}")
endif()
if(DEFINED IMPORTER AND EXISTS "${IMPORTER}")
    list(APPEND native_executables "${IMPORTER}")
endif()
file(GET_RUNTIME_DEPENDENCIES EXECUTABLES ${native_executables} LIBRARIES "${ATRAC9}"
    DIRECTORIES "${atrac_dir}" "${native_bin}"
    PRE_EXCLUDE_REGEXES "^[Aa][Pp][Ii]-[Mm][Ss]-" "^[Ee][Xx][Tt]-[Mm][Ss]-"
    POST_EXCLUDE_REGEXES "[Ss][Yy][Ss][Tt][Ee][Mm]32[/\\\\]" "[Ss][Yy][Ss][Ww][Oo][Ww]64[/\\\\]"
    RESOLVED_DEPENDENCIES_VAR resolved UNRESOLVED_DEPENDENCIES_VAR unresolved
    CONFLICTING_DEPENDENCIES_PREFIX conflict)
if(unresolved OR conflict_FILENAMES)
    message(FATAL_ERROR "Unresolved/conflicting native DLLs: ${unresolved};${conflict_FILENAMES}")
endif()
set(staged_resolved)
foreach(dll IN LISTS resolved)
    get_filename_component(name "${dll}" NAME)
    string(TOLOWER "${name}" lower)
    if(lower MATCHES "^(libgcc|libstdc[+][+]|libwinpthread|libc[+][+]|msys-|cygwin)")
        message(FATAL_ERROR "Non-MSVC runtime dependency rejected: ${dll}")
    endif()
    # Do not accept a random library from another software installation.
    file(REAL_PATH "${dll}" absolute)
    set(allowed FALSE)
    foreach(dir IN ITEMS "${destination}" "${atrac_dir}" "${native_bin}")
        file(REAL_PATH "${dir}" base)
        set(candidate "${absolute}")
        if(WIN32)
            string(TOLOWER "${base}" base)
            string(TOLOWER "${candidate}" candidate)
        endif()
        cmake_path(IS_PREFIX base "${candidate}" NORMALIZE inside)
        if(inside)
            set(allowed TRUE)
        endif()
    endforeach()
    if(NOT allowed)
        message(FATAL_ERROR "DLL outside explicit native runtime locations: ${dll}")
    endif()
    native_stage_copy("${dll}" "${destination}/${name}")
    list(APPEND staged_resolved "${destination}/${name}")
endforeach()
# Publish from canonical staged paths; do not treat the same freshly copied
# DLL in the SDK/build tree and final directory as two different DLLs.
set(resolved ${staged_resolved})

# Optional conventional VS output; preserve the existing build/test locations.
if(DEFINED PUBLISH AND NOT "${PUBLISH}" STREQUAL "")
    include("${CMAKE_CURRENT_LIST_DIR}/Publish-NativeRuntime.cmake")
endif()
