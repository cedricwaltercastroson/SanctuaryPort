cmake_minimum_required(VERSION 3.24)
project(SanctuaryPortMSVCPreflight LANGUAGES CXX ASM_MASM)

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
