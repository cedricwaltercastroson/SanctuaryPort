cmake_minimum_required(VERSION 3.24)
project(NephalemMSVCPreflight LANGUAGES C CXX ASM_MASM)

# Isolated experiment. Do not add this directory to the production build.
if(NOT CMAKE_CXX_COMPILER_ID STREQUAL "MSVC" OR
   NOT CMAKE_GENERATOR MATCHES "^Visual Studio" OR
   NOT CMAKE_VS_PLATFORM_NAME STREQUAL "x64")
    message(FATAL_ERROR "Use the Visual Studio generator, MSVC toolset and -A x64.")
endif()
get_filename_component(UPSTREAM "${CMAKE_CURRENT_LIST_DIR}/../../.." ABSOLUTE)
find_package(Git REQUIRED)
execute_process(COMMAND "${GIT_EXECUTABLE}" -C "${UPSTREAM}" rev-parse --verify HEAD
    RESULT_VARIABLE head_status OUTPUT_VARIABLE head OUTPUT_STRIP_TRAILING_WHITESPACE)
execute_process(COMMAND "${GIT_EXECUTABLE}" -C "${UPSTREAM}" rev-parse --verify "refs/tags/v0.7.6^{commit}"
    RESULT_VARIABLE tag_status OUTPUT_VARIABLE tag OUTPUT_STRIP_TRAILING_WHITESPACE)
# Pin the validated release, but permit commits on the migration branch.
set(PINNED_UPSTREAM "538d1beaa1f8d4e8a8f17c83f260dc5685f0cdf5")
if(NOT head_status EQUAL 0 OR NOT tag_status EQUAL 0 OR NOT tag STREQUAL PINNED_UPSTREAM)
    message(FATAL_ERROR "Expected the official pinned v0.7.6 tag (${PINNED_UPSTREAM}).")
endif()
execute_process(COMMAND "${GIT_EXECUTABLE}" -C "${UPSTREAM}" merge-base --is-ancestor "${PINNED_UPSTREAM}" "${head}"
    RESULT_VARIABLE ancestor_status)
if(NOT ancestor_status EQUAL 0)
    message(FATAL_ERROR "HEAD must descend from the pinned v0.7.6 commit.")
endif()
message(STATUS "Pinned upstream commit: ${PINNED_UPSTREAM}")
message(STATUS "Development HEAD: ${head}")
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
enable_testing()

# These existing upstream tests do not need the game or Vulkan device.
function(preflight_test name source)
    add_executable(${name} "${UPSTREAM}/tests/${source}")
    target_include_directories(${name} PRIVATE "${UPSTREAM}" "${UPSTREAM}/gpu/shadps4")
    target_compile_options(${name} PRIVATE /UNDEBUG /W4)
    add_test(NAME ${name} COMMAND ${name})
endfunction()
preflight_test(ui-composition-test test_ui_composition.cpp)
preflight_test(movie-bars-test test_movie_bars.cpp)

add_executable(msvc-abi-probe abi_probe.cpp abi_probe.asm)
target_compile_options(msvc-abi-probe PRIVATE $<$<COMPILE_LANGUAGE:CXX>:/W4>)
add_test(NAME msvc-abi-probe COMMAND msvc-abi-probe)

# v0.7.6.2: independent fixtures, keeping all three v0.7.6.1 tests intact.
add_executable(msvc-abi-extended abi_extended.cpp abi_extended.asm)
target_compile_options(msvc-abi-extended PRIVATE $<$<COMPILE_LANGUAGE:CXX>:/W4>)
foreach(fixture IN ITEMS mixed float registers callback aggregate variadic unwind)
    add_test(NAME msvc-abi-${fixture} COMMAND msvc-abi-extended ${fixture})
endforeach()


# v0.7.6.3: the actual five libc import bodies are shared with src/runtime.c.
add_executable(msvc-runtime-abi
    "${UPSTREAM}/src/abi/native_memory_slice.cpp"
    "${UPSTREAM}/src/abi/memory_bridge.asm"
    runtime_abi_test.cpp runtime_abi_guest.asm)
target_compile_options(msvc-runtime-abi PRIVATE $<$<COMPILE_LANGUAGE:CXX>:/W4>)
foreach(fixture IN ITEMS resolver memory callbacks threads)
    add_test(NAME msvc-runtime-${fixture} COMMAND msvc-runtime-abi ${fixture})
endforeach()

# v0.7.6.4: shared production process state and initialisation contracts.
add_executable(msvc-runtime-process
    "${UPSTREAM}/src/abi/native_memory_slice.cpp"
    "${UPSTREAM}/src/abi/memory_bridge.asm"
    runtime_process_test.cpp runtime_abi_guest.asm)
target_compile_options(msvc-runtime-process PRIVATE $<$<COMPILE_LANGUAGE:CXX>:/W4>)
foreach(fixture IN ITEMS resolver process heap init)
    add_test(NAME msvc-process-${fixture} COMMAND msvc-runtime-process ${fixture})
endforeach()

# v0.7.6.5: shared dynamic TLS and static guard contracts.
add_executable(msvc-runtime-sync
    "${UPSTREAM}/src/abi/native_memory_slice.cpp"
    "${UPSTREAM}/src/abi/memory_bridge.asm"
    runtime_sync_test.cpp runtime_abi_guest.asm)
target_compile_options(msvc-runtime-sync PRIVATE $<$<COMPILE_LANGUAGE:CXX>:/W4>)
foreach(fixture IN ITEMS resolver tls-layout tls-threads guards contention)
    add_test(NAME msvc-sync-${fixture} COMMAND msvc-runtime-sync ${fixture})
    set_tests_properties(msvc-sync-${fixture} PROPERTIES TIMEOUT 30)
endforeach()
foreach(fixture IN ITEMS bad-module bad-offset bad-size recursive)
    if(fixture STREQUAL "bad-size")
        set(diagnostic "invalid TLS module size")
    elseif(fixture STREQUAL "recursive")
        set(diagnostic "recursive/concurrent static initialization")
    else()
        set(diagnostic "unsupported TLS module/offset")
    endif()
    add_test(NAME msvc-sync-${fixture} COMMAND "${CMAKE_COMMAND}"
        "-DPROGRAM=$<TARGET_FILE:msvc-runtime-sync>" "-DMODE=${fixture}"
        "-DDIAGNOSTIC=${diagnostic}" -P "${CMAKE_CURRENT_LIST_DIR}/expect_exit.cmake")
    set_tests_properties(msvc-sync-${fixture} PROPERTIES TIMEOUT 15)
endforeach()

# Common scalar bridge include, used by the unchanged v0.7.6.3–5 targets.
foreach(target IN ITEMS msvc-runtime-abi msvc-runtime-process msvc-runtime-sync)
    target_include_directories(${target} PRIVATE "${UPSTREAM}/src/abi")
    target_compile_options(${target} PRIVATE "$<$<COMPILE_LANGUAGE:ASM_MASM>:/I${UPSTREAM}/src/abi>")
endforeach()

# v0.8.0 migration candidate: real Windows helper, RTC and time source files.
add_library(nephalem-native-win-core STATIC
    "${UPSTREAM}/src/compat_win.c"
    "${UPSTREAM}/src/abi/native_recovery.asm")
set_target_properties(nephalem-native-win-core PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED ON)
target_compile_definitions(nephalem-native-win-core PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX _CRT_SECURE_NO_WARNINGS)
target_link_libraries(nephalem-native-win-core PUBLIC bcrypt)

add_executable(msvc-runtime-clock
    "${UPSTREAM}/src/abi/native_memory_slice.cpp"
    "${UPSTREAM}/src/abi/memory_bridge.asm"
    "${UPSTREAM}/src/abi/native_clock_slice.cpp"
    "${UPSTREAM}/src/abi/clock_bridge.asm"
    "${UPSTREAM}/src/runtime_rtc.c" "${UPSTREAM}/src/runtime_time.c"
    runtime_clock_test.cpp runtime_abi_guest.asm)
# CMake compiles these two shared C source files as C++ only for the native slice.
set_source_files_properties("${UPSTREAM}/src/runtime_rtc.c" "${UPSTREAM}/src/runtime_time.c"
    PROPERTIES LANGUAGE CXX)
target_compile_definitions(msvc-runtime-clock PRIVATE SANC_NATIVE_CLOCK_SLICE=1 _CRT_SECURE_NO_WARNINGS WIN32_LEAN_AND_MEAN NOMINMAX)
target_include_directories(msvc-runtime-clock PRIVATE "${UPSTREAM}/src/abi")
target_compile_options(msvc-runtime-clock PRIVATE "$<$<COMPILE_LANGUAGE:ASM_MASM>:/I${UPSTREAM}/src/abi>")
target_link_libraries(msvc-runtime-clock PRIVATE nephalem-native-win-core)
foreach(fixture IN ITEMS resolver calendar filetime clock)
    add_test(NAME msvc-clock-${fixture} COMMAND msvc-runtime-clock ${fixture})
endforeach()

add_executable(msvc-runtime-recovery runtime_recovery_test.cpp runtime_recovery_guest.asm)
target_include_directories(msvc-runtime-recovery PRIVATE "${UPSTREAM}/src")
target_compile_definitions(msvc-runtime-recovery PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(msvc-runtime-recovery PRIVATE nephalem-native-win-core)
foreach(fixture IN ITEMS roundtrip threads registers teb veh)
    add_test(NAME msvc-recovery-${fixture} COMMAND msvc-runtime-recovery ${fixture})
    set_tests_properties(msvc-recovery-${fixture} PROPERTIES TIMEOUT 30)
endforeach()

# Exercise the same CPUID source and upstream assertions under the native toolchain.
add_executable(msvc-cpu-check "${UPSTREAM}/tests/test_cpu_check.c")
set_target_properties(msvc-cpu-check PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED ON)
target_compile_options(msvc-cpu-check PRIVATE /UNDEBUG)
add_test(NAME msvc-cpu-check COMMAND msvc-cpu-check)
