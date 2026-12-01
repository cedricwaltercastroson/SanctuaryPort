cmake_minimum_required(VERSION 3.24)
project(NephalemNative LANGUAGES C CXX ASM_MASM RC)
if(NOT WIN32 OR NOT CMAKE_C_COMPILER_ID STREQUAL "MSVC" OR
   NOT CMAKE_CXX_COMPILER_ID STREQUAL "MSVC" OR
   NOT CMAKE_GENERATOR MATCHES "^Visual Studio" OR
   NOT CMAKE_VS_PLATFORM_NAME STREQUAL "x64")
    message(FATAL_ERROR "Configure with native Visual Studio MSVC x64.")
endif()
get_filename_component(ROOT "${CMAKE_CURRENT_LIST_DIR}/../../.." ABSOLUTE)
# Native project is deliberately independent of the upstream CLANG64 build.
# Do not silently produce a hybrid executable or claim the game is migrated.
if(SANC_ENABLE_CLANG64_GAME)
    message(FATAL_ERROR "CLANG64 is not supported in the native solution; clear SANC_ENABLE_CLANG64_GAME or use upstream build.sh separately.")
endif()
option(SANC_NATIVE_GAME "Link the real native MSVC game executable (experimental)" OFF)
# Native package searches must not accept MinGW import archives.
set(CMAKE_FIND_LIBRARY_SUFFIXES ".lib")
if(SANC_NATIVE_GAME)
    if(NOT IS_DIRECTORY "${SANC_NATIVE_DEPENDENCY_PREFIX}/include" OR
       NOT IS_DIRECTORY "${SANC_NATIVE_DEPENDENCY_PREFIX}/lib")
        message(FATAL_ERROR "Specify SANC_NATIVE_DEPENDENCY_PREFIX with native MSVC development libraries.")
    endif()
    set(CMAKE_FIND_USE_PACKAGE_REGISTRY FALSE)
    set(CMAKE_FIND_USE_SYSTEM_PACKAGE_REGISTRY FALSE)
    list(PREPEND CMAKE_PREFIX_PATH "${SANC_NATIVE_DEPENDENCY_PREFIX}")
    set(SANC_NATIVE_REDZONE ON)
    set(SANC_NATIVE_MULTIMEDIA ON)
    set(SANC_NATIVE_RENDERER ON)
    set(SANC_NATIVE_NGS2 ON)
    message(STATUS "Experimental production MSVC game link; no fallback compiler or test doubles.")
else()
    message(STATUS "Pure MSVC migration targets; game linking is disabled.")
endif()
enable_testing()
add_subdirectory("${ROOT}/packaging/windows/msvc-preflight" preflight)

# Optional actual GPU capability utility, not the renderer.
option(SANC_NATIVE_GPU_CAPABILITIES "Build the Vulkan capability utility (requires Vulkan SDK)" OFF)
if(SANC_NATIVE_GPU_CAPABILITIES)
    find_package(Vulkan REQUIRED)
    add_executable(sanctuary-gpu-capabilities "${ROOT}/tools/gpu_capabilities.c"
        "${ROOT}/packaging/windows/sanctuary-gpu-capabilities.rc")
    target_include_directories(sanctuary-gpu-capabilities PRIVATE "${ROOT}/gpu/shadps4" "${ROOT}/packaging/windows")
    set_target_properties(sanctuary-gpu-capabilities PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED ON)
    target_link_libraries(sanctuary-gpu-capabilities PRIVATE Vulkan::Vulkan)
endif()

# Reject obsolete native launcher cache settings rather than silently build a
# different application. The shared Rust crate is still used by the PKG importer.
if(SANC_NATIVE_LAUNCHER)
    message(FATAL_ERROR "The legacy Rust GUI target is retired. Use nephalem-launcher with SANC_NATIVE_GAME=ON.")
endif()

# Compile the actual production AppContent module against its explicit ABI bridge.
add_library(nephalem-native-content STATIC "${ROOT}/src/runtime_content.c" "${ROOT}/src/abi/content_bridge.asm")
set_target_properties(nephalem-native-content PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED ON)
target_include_directories(nephalem-native-content PRIVATE "${ROOT}/src/abi")
target_compile_definitions(nephalem-native-content PRIVATE SANC_NATIVE_CONTENT=1 WIN32_LEAN_AND_MEAN NOMINMAX _CRT_SECURE_NO_WARNINGS)
target_compile_options(nephalem-native-content PRIVATE "$<$<COMPILE_LANGUAGE:ASM_MASM>:/I${ROOT}/src/abi>")
add_executable(msvc-native-content-test content_test.cpp content_guest_test.asm)
set_target_properties(msvc-native-content-test PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON)
target_include_directories(msvc-native-content-test PRIVATE "${ROOT}/src")
target_link_libraries(msvc-native-content-test PRIVATE nephalem-native-content)
foreach(fixture IN ITEMS resolver lifecycle addons)
    add_test(NAME msvc-content-${fixture} COMMAND msvc-native-content-test ${fixture})
    set_tests_properties(msvc-content-${fixture} PROPERTIES TIMEOUT 30)
endforeach()

# Prepare the exact FSR sources without Bash or MSYS2. This target is optional;
# it does not claim to compile the renderer using MSVC.
option(SANC_PREPARE_NATIVE_FSR "Prepare pinned patched FSR sources using Python and Git" OFF)
if(SANC_PREPARE_NATIVE_FSR)
    find_package(Python3 REQUIRED COMPONENTS Interpreter)
    add_custom_target(nephalem-prepare-fsr-native ALL
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_LIST_DIR}/Prepare-Fsr.py" --root "${ROOT}" --output "${ROOT}/out/f"
        VERBATIM USES_TERMINAL)
endif()

# Production semaphore, read/write lock and JSON modules. The native targets
# use explicit guest entrypoints rather than treating Win64 as the SysV ABI.
add_library(nephalem-native-runtime-modules STATIC
    "${ROOT}/src/runtime_sema.c" "${ROOT}/src/runtime_rwlock.c"
    "${ROOT}/src/runtime_json.c" "${ROOT}/src/abi/runtime_modules_bridge.asm")
set_target_properties(nephalem-native-runtime-modules PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED ON)
target_include_directories(nephalem-native-runtime-modules PRIVATE "${ROOT}/src/abi")
target_compile_definitions(nephalem-native-runtime-modules PRIVATE
    SANC_NATIVE_SEMA=1 SANC_NATIVE_RWLOCK=1 SANC_NATIVE_JSON=1
    WIN32_LEAN_AND_MEAN NOMINMAX _CRT_SECURE_NO_WARNINGS)
target_compile_options(nephalem-native-runtime-modules PRIVATE "$<$<COMPILE_LANGUAGE:ASM_MASM>:/I${ROOT}/src/abi>")
add_executable(msvc-native-runtime-modules-test modules_test.cpp modules_guest_test.asm)
set_target_properties(msvc-native-runtime-modules-test PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON)
target_include_directories(msvc-native-runtime-modules-test PRIVATE "${ROOT}/src")
target_link_libraries(msvc-native-runtime-modules-test PRIVATE nephalem-native-runtime-modules)
foreach(fixture IN ITEMS sema-lifecycle sema-concurrent sema-posix rw-lifecycle rw-concurrent rw-timeouts json)
    add_test(NAME msvc-modules-${fixture} COMMAND msvc-native-runtime-modules-test ${fixture})
    set_tests_properties(msvc-modules-${fixture} PROPERTIES TIMEOUT 30)
endforeach()
add_test(NAME msvc-modules-sema-sixth-argument COMMAND "${CMAKE_COMMAND}"
    "-DPROGRAM=$<TARGET_FILE:msvc-native-runtime-modules-test>"
    "-DMODE=sema-sixth-argument" "-DDIAGNOSTIC=semaphore options are not implemented"
    -P "${ROOT}/packaging/windows/msvc-preflight/expect_exit.cmake")
set_tests_properties(msvc-modules-sema-sixth-argument PROPERTIES TIMEOUT 30)

# Production loader objects. These are not a linked game: the unmigrated
# runtime/renderer symbols must still be provided by real native implementations.
add_library(nephalem-native-loader STATIC
    "${ROOT}/src/probe.c" "${ROOT}/src/cpu_check.c"
    "${ROOT}/src/isa_emulate.c" "${ROOT}/src/isa_rewrite.c"
    "${ROOT}/src/abi/native_guest_call.asm" "${ROOT}/src/abi/native_loader_traps.asm"
    "${ROOT}/src/abi/native_isa_bridge.asm")
set_target_properties(nephalem-native-loader PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED ON)
target_include_directories(nephalem-native-loader PRIVATE "${ROOT}" "${ROOT}/src" "${ROOT}/src/abi")
target_compile_definitions(nephalem-native-loader PRIVATE SANC_NATIVE_LOADER=1 SANC_NATIVE_ISA=1
    WIN32_LEAN_AND_MEAN NOMINMAX _CRT_SECURE_NO_WARNINGS)
target_compile_options(nephalem-native-loader PRIVATE "$<$<COMPILE_LANGUAGE:ASM_MASM>:/I${ROOT}/src/abi>")

# The actual low-address allocator, sparse section-backed VM and GPU page hooks.
add_library(nephalem-native-vmem STATIC "${ROOT}/src/runtime_memory.c" "${ROOT}/src/abi/native_vmem_bridge.asm")
set_target_properties(nephalem-native-vmem PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED ON)
target_include_directories(nephalem-native-vmem PRIVATE "${ROOT}/src/abi")
target_compile_definitions(nephalem-native-vmem PRIVATE SANC_NATIVE_MEMORY=1
    WIN32_LEAN_AND_MEAN NOMINMAX _CRT_SECURE_NO_WARNINGS
    WINVER=0x0A00 _WIN32_WINNT=0x0A00 NTDDI_VERSION=0x0A000006)
target_compile_options(nephalem-native-vmem PRIVATE "$<$<COMPILE_LANGUAGE:ASM_MASM>:/I${ROOT}/src/abi>")
target_link_libraries(nephalem-native-vmem PUBLIC nephalem-native-win-core onecore)

# Compile the real Zydis/Xbyak red-zone patcher when a native Zydis package is
# supplied (e.g. vcpkg x64-windows). No substitute implementation is linked.
option(SANC_NATIVE_REDZONE "Build the production red-zone patcher with native Zydis" OFF)
if(SANC_NATIVE_REDZONE)
    find_package(Zydis CONFIG REQUIRED)
    add_library(nephalem-native-redzone STATIC "${ROOT}/src/redzone.cpp")
    set_target_properties(nephalem-native-redzone PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON)
    target_compile_definitions(nephalem-native-redzone PRIVATE SANC_NATIVE_LOADER=1 _CRT_SECURE_NO_WARNINGS NOMINMAX)
    target_include_directories(nephalem-native-redzone PRIVATE "${ROOT}/gpu/third_party/xbyak")
    target_link_libraries(nephalem-native-redzone PUBLIC nephalem-native-loader Zydis::Zydis)
endif()

add_executable(msvc-native-loader-test loader_test.c loader_guest_test.asm)
set_target_properties(msvc-native-loader-test PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED ON)
target_include_directories(msvc-native-loader-test PRIVATE "${ROOT}/src" "${ROOT}/src/abi")
target_compile_definitions(msvc-native-loader-test PRIVATE SANC_NATIVE_ISA=1 WIN32_LEAN_AND_MEAN NOMINMAX _CRT_SECURE_NO_WARNINGS)
target_compile_options(msvc-native-loader-test PRIVATE "$<$<COMPILE_LANGUAGE:ASM_MASM>:/I${ROOT}/src/abi>")
target_link_libraries(msvc-native-loader-test PRIVATE nephalem-native-loader nephalem-native-vmem)
target_link_options(msvc-native-loader-test PRIVATE /HIGHENTROPYVA:NO)
foreach(fixture IN ITEMS abi sse avx rewrite vmem trap)
    add_test(NAME msvc-loader-${fixture} COMMAND msvc-native-loader-test ${fixture})
    set_tests_properties(msvc-loader-${fixture} PROPERTIES TIMEOUT 60)
endforeach()
set_tests_properties(msvc-loader-avx PROPERTIES SKIP_REGULAR_EXPRESSION "SKIP: host OS does not enable AVX state")
set_tests_properties(msvc-loader-vmem PROPERTIES RESOURCE_LOCK guest_memory_pool)

# Production guest filesystem and save-data APIs. Native Win32 directory
# traversal and CRT I/O; guest-visible layouts and import names are unchanged.
add_library(nephalem-native-filesystem STATIC
    "${ROOT}/src/runtime_file.c" "${ROOT}/src/runtime_savedata.c"
    "${ROOT}/src/abi/file_bridge.asm" "${ROOT}/src/abi/savedata_bridge.asm")
set_target_properties(nephalem-native-filesystem PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED ON)
target_include_directories(nephalem-native-filesystem PRIVATE "${ROOT}/src/abi")
target_compile_definitions(nephalem-native-filesystem PRIVATE SANC_NATIVE_FILE=1 SANC_NATIVE_SAVEDATA=1
    WIN32_LEAN_AND_MEAN NOMINMAX _CRT_SECURE_NO_WARNINGS)
target_compile_options(nephalem-native-filesystem PRIVATE "$<$<COMPILE_LANGUAGE:ASM_MASM>:/I${ROOT}/src/abi>")
target_link_libraries(nephalem-native-filesystem PUBLIC nephalem-native-win-core)
add_executable(msvc-native-filesystem-test filesystem_test.cpp modules_guest_test.asm)
set_target_properties(msvc-native-filesystem-test PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON)
target_link_libraries(msvc-native-filesystem-test PRIVATE nephalem-native-filesystem)
foreach(fixture IN ITEMS files saves memory)
    add_test(NAME msvc-filesystem-${fixture} COMMAND msvc-native-filesystem-test ${fixture})
    set_tests_properties(msvc-filesystem-${fixture} PROPERTIES TIMEOUT 60)
endforeach()

# Real guest thread lifecycle and kernel services, not a second runtime stub.
add_library(nephalem-native-thread-kernel STATIC
    "${ROOT}/src/runtime_thread.c" "${ROOT}/src/runtime_kernel.c"
    "${ROOT}/src/abi/thread_bridge.asm" "${ROOT}/src/abi/kernel_bridge.asm")
set_target_properties(nephalem-native-thread-kernel PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED ON)
target_include_directories(nephalem-native-thread-kernel PRIVATE "${ROOT}/src/abi")
target_compile_definitions(nephalem-native-thread-kernel PRIVATE SANC_NATIVE_THREAD=1 SANC_NATIVE_KERNEL=1
    WIN32_LEAN_AND_MEAN NOMINMAX _CRT_SECURE_NO_WARNINGS WINVER=0x0A00 _WIN32_WINNT=0x0A00)
target_compile_options(nephalem-native-thread-kernel PRIVATE "$<$<COMPILE_LANGUAGE:ASM_MASM>:/I${ROOT}/src/abi>")
target_link_libraries(nephalem-native-thread-kernel PUBLIC nephalem-native-loader nephalem-native-win-core)
add_executable(msvc-native-thread-kernel-test thread_kernel_test.c thread_guest_test.asm modules_guest_test.asm)
set_target_properties(msvc-native-thread-kernel-test PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED ON)
target_include_directories(msvc-native-thread-kernel-test PRIVATE "${ROOT}/src")
target_link_libraries(msvc-native-thread-kernel-test PRIVATE nephalem-native-thread-kernel)
target_link_options(msvc-native-thread-kernel-test PRIVATE /HIGHENTROPYVA:NO)
foreach(fixture IN ITEMS threads clocks)
    add_test(NAME msvc-thread-kernel-${fixture} COMMAND msvc-native-thread-kernel-test ${fixture})
    set_tests_properties(msvc-thread-kernel-${fixture} PROPERTIES TIMEOUT 60)
endforeach()

# Actual production runtime dispatcher, lifecycle and clock implementations.
# The preflight slices remain separate test executables; never link both into
# the same process, since they own separate copies of guest runtime state.
add_library(nephalem-native-mutex STATIC "${ROOT}/src/runtime_mutex.c" "${ROOT}/src/abi/mutex_bridge.asm")
set_target_properties(nephalem-native-mutex PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED ON)
target_compile_definitions(nephalem-native-mutex PRIVATE SANC_NATIVE_MUTEX=1 WIN32_LEAN_AND_MEAN NOMINMAX _CRT_SECURE_NO_WARNINGS)
target_compile_options(nephalem-native-mutex PRIVATE "$<$<COMPILE_LANGUAGE:ASM_MASM>:/I${ROOT}/src/abi>")
add_library(nephalem-native-production-core STATIC
    "${ROOT}/src/runtime.c" "${ROOT}/src/abi/core_bridge.asm" "${ROOT}/src/abi/memory_bridge.asm"
    "${ROOT}/src/runtime_rtc.c" "${ROOT}/src/runtime_time.c" "${ROOT}/src/abi/clock_bridge.asm")
set_source_files_properties("${ROOT}/src/runtime_rtc.c" "${ROOT}/src/runtime_time.c" PROPERTIES
    LANGUAGE CXX COMPILE_DEFINITIONS "SANC_NATIVE_CLOCK_SLICE=1;SANC_NATIVE_PRODUCTION_CLOCK=1")
set_target_properties(nephalem-native-production-core PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED ON
    CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON)
target_compile_definitions(nephalem-native-production-core PRIVATE SANC_NATIVE_PRODUCTION=1
    WIN32_LEAN_AND_MEAN NOMINMAX _CRT_SECURE_NO_WARNINGS)
target_include_directories(nephalem-native-production-core PRIVATE "${ROOT}" "${ROOT}/src")
target_compile_options(nephalem-native-production-core PRIVATE "$<$<COMPILE_LANGUAGE:ASM_MASM>:/I${ROOT}/src/abi>")
target_link_libraries(nephalem-native-production-core PUBLIC nephalem-native-mutex nephalem-native-win-core)
# Consumers can link the migrated production libraries together. The still
# unmigrated audio, services, network and renderer symbols are intentionally
# unresolved until real implementations exist; no stubs enter this target.
add_library(nephalem-native-runtime-integrated INTERFACE)
target_link_libraries(nephalem-native-runtime-integrated INTERFACE nephalem-native-production-core
    nephalem-native-thread-kernel nephalem-native-vmem nephalem-native-content nephalem-native-runtime-modules nephalem-native-filesystem)
# A dispatcher fixture provides only the unrelated module endpoints as test
# doubles. These objects never participate in the production runtime target.
add_executable(msvc-native-production-core-test production_core_test.c production_core_fixture.c
    production_core_guest.asm "${ROOT}/src/abi/native_guest_call.asm")
set_target_properties(msvc-native-production-core-test PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED ON)
target_compile_definitions(msvc-native-production-core-test PRIVATE SANC_TEST_NATIVE_MUTEX=1 WIN32_LEAN_AND_MEAN NOMINMAX _CRT_SECURE_NO_WARNINGS)
target_include_directories(msvc-native-production-core-test PRIVATE "${ROOT}/src")
target_link_libraries(msvc-native-production-core-test PRIVATE nephalem-native-production-core)
foreach(fixture IN ITEMS resolver mutex condition)
    add_test(NAME msvc-production-core-${fixture} COMMAND msvc-native-production-core-test ${fixture})
    set_tests_properties(msvc-production-core-${fixture} PROPERTIES TIMEOUT 30)
endforeach()

# Actual production service, LAN and profile modules. The guest network remains
# disabled unless the existing SANCTUARY_LAN option is explicitly enabled.
add_library(nephalem-native-services STATIC
    "${ROOT}/src/runtime_services.c" "${ROOT}/src/runtime_net.c" "${ROOT}/src/runtime_profiles.c"
    "${ROOT}/src/abi/services_bridge.asm" "${ROOT}/src/abi/net_bridge.asm")
set_target_properties(nephalem-native-services PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED ON)
target_compile_definitions(nephalem-native-services PRIVATE SANC_NATIVE_SERVICES=1 SANC_NATIVE_NET=1 SANC_NATIVE_PROFILES=1
    WIN32_LEAN_AND_MEAN NOMINMAX _CRT_SECURE_NO_WARNINGS WINVER=0x0A00 _WIN32_WINNT=0x0A00)
target_include_directories(nephalem-native-services PRIVATE "${ROOT}")
target_compile_options(nephalem-native-services PRIVATE "$<$<COMPILE_LANGUAGE:ASM_MASM>:/I${ROOT}/src/abi>" "$<$<COMPILE_LANGUAGE:C>:/utf-8>")
target_link_libraries(nephalem-native-services PUBLIC nephalem-native-loader nephalem-native-win-core ws2_32)
target_link_libraries(nephalem-native-runtime-integrated INTERFACE nephalem-native-services)

# Existing upstream service/net contract tests use test-only renderer and
# resolver fixtures; none of those definitions are in the production targets.
add_executable(msvc-native-services-test "${ROOT}/tests/test_services.c" service_guest_test.asm
    "${ROOT}/src/abi/services_bridge.asm" "${ROOT}/src/abi/native_guest_call.asm")
set_target_properties(msvc-native-services-test PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED ON)
target_include_directories(msvc-native-services-test PRIVATE "${ROOT}")
target_compile_definitions(msvc-native-services-test PRIVATE SANC_NATIVE_SERVICES=1 WIN32_LEAN_AND_MEAN NOMINMAX _CRT_SECURE_NO_WARNINGS)
target_compile_options(msvc-native-services-test PRIVATE "$<$<COMPILE_LANGUAGE:ASM_MASM>:/I${ROOT}/src/abi>" "$<$<COMPILE_LANGUAGE:C>:/utf-8>")
target_link_libraries(msvc-native-services-test PRIVATE nephalem-native-win-core ws2_32)
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/services-fixture/out")
add_test(NAME msvc-services-contracts COMMAND msvc-native-services-test)
set_tests_properties(msvc-services-contracts PROPERTIES TIMEOUT 30 WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/services-fixture")
add_executable(msvc-native-net-test "${ROOT}/tests/test_net.c" "${ROOT}/src/abi/net_bridge.asm" "${ROOT}/src/abi/native_guest_call.asm")
set_target_properties(msvc-native-net-test PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED ON)
target_include_directories(msvc-native-net-test PRIVATE "${ROOT}")
target_compile_definitions(msvc-native-net-test PRIVATE SANC_NATIVE_NET=1 WIN32_LEAN_AND_MEAN NOMINMAX _CRT_SECURE_NO_WARNINGS WINVER=0x0A00 _WIN32_WINNT=0x0A00)
target_compile_options(msvc-native-net-test PRIVATE "$<$<COMPILE_LANGUAGE:ASM_MASM>:/I${ROOT}/src/abi>")
target_link_libraries(msvc-native-net-test PRIVATE ws2_32)
add_test(NAME msvc-net-offline COMMAND msvc-native-net-test)
set_tests_properties(msvc-net-offline PROPERTIES TIMEOUT 30 ENVIRONMENT "SANCTUARY_LAN=0")
add_test(NAME msvc-net-loopback COMMAND msvc-native-net-test)
set_tests_properties(msvc-net-loopback PROPERTIES TIMEOUT 30 ENVIRONMENT "SANCTUARY_LAN=1;SANCTUARY_LAN_IP=127.0.0.1")

# Extended production services, including event flags and the guest rwlock aliases.
add_library(nephalem-native-extra STATIC "${ROOT}/src/runtime_extra.c" "${ROOT}/src/abi/extra_bridge.asm")
set_target_properties(nephalem-native-extra PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED ON)
target_compile_definitions(nephalem-native-extra PRIVATE SANC_NATIVE_EXTRA=1 WIN32_LEAN_AND_MEAN NOMINMAX _CRT_SECURE_NO_WARNINGS)
target_include_directories(nephalem-native-extra PRIVATE "${ROOT}" "${ROOT}/src")
target_compile_options(nephalem-native-extra PRIVATE "$<$<COMPILE_LANGUAGE:ASM_MASM>:/I${ROOT}/src/abi>")
target_link_libraries(nephalem-native-extra PUBLIC nephalem-native-runtime-modules nephalem-native-loader nephalem-native-win-core)
target_link_libraries(nephalem-native-runtime-integrated INTERFACE nephalem-native-extra)
add_executable(msvc-native-extra-test extra_test.c remaining_guest_test.asm)
set_target_properties(msvc-native-extra-test PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED ON)
target_compile_definitions(msvc-native-extra-test PRIVATE SANC_TEST_REMAINING_NATIVE=1 WIN32_LEAN_AND_MEAN NOMINMAX _CRT_SECURE_NO_WARNINGS)
target_include_directories(msvc-native-extra-test PRIVATE "${ROOT}" "${ROOT}/src")
target_link_libraries(msvc-native-extra-test PRIVATE nephalem-native-extra)
add_test(NAME msvc-extra-contracts COMMAND msvc-native-extra-test)
set_tests_properties(msvc-extra-contracts PROPERTIES TIMEOUT 30)

# Native SDL3 and FFmpeg import libraries (e.g. vcpkg x64-windows). These are
# intentionally opt-in until the renderer is integrated; fail on missing real
# libraries rather than substituting dummy playback/input/decoding.
option(SANC_NATIVE_MULTIMEDIA "Build native SDL3 and FFmpeg runtime modules" OFF)
# NGS2 uses the pinned ATRAC9 sources, independently of SDL3 and FFmpeg.
option(SANC_NATIVE_NGS2 "Build the production NGS2 engine and allocator ABI" ON)
if(SANC_NATIVE_NGS2 OR SANC_NATIVE_MULTIMEDIA)
    file(GLOB SANC_ATRAC9_SOURCES CONFIGURE_DEPENDS "${ROOT}/third_party/LibAtrac9/C/src/*.c")
    if(NOT SANC_ATRAC9_SOURCES)
        message(FATAL_ERROR "Pinned LibAtrac9 source is missing; initialise the existing submodule.")
    endif()
    # The pinned LibAtrac9 MSVC header declares DLL imports/exports, so build
    # an actual DLL rather than changing the submodule or ignoring that contract.
    add_library(nephalem-native-atrac9 SHARED ${SANC_ATRAC9_SOURCES})
    set_target_properties(nephalem-native-atrac9 PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED ON
        OUTPUT_NAME sanc-native-atrac9)
    target_compile_definitions(nephalem-native-atrac9 PRIVATE COMPILING_DLL _CRT_SECURE_NO_WARNINGS)
    target_include_directories(nephalem-native-atrac9 PUBLIC "${ROOT}/third_party/LibAtrac9/C/src")
endif()
if(SANC_NATIVE_NGS2)
    file(GLOB SANC_NGS2_SOURCES CONFIGURE_DEPENDS "${ROOT}/src/ngs2/*.cpp")
    add_library(nephalem-native-ngs2 STATIC ${SANC_NGS2_SOURCES} "${ROOT}/src/abi/ngs2_bridge.asm")
    set_target_properties(nephalem-native-ngs2 PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON)
    target_compile_definitions(nephalem-native-ngs2 PRIVATE SANC_NATIVE_NGS2=1 WIN32_LEAN_AND_MEAN NOMINMAX _CRT_SECURE_NO_WARNINGS)
    target_compile_options(nephalem-native-ngs2 PRIVATE "$<$<COMPILE_LANGUAGE:ASM_MASM>:/I${ROOT}/src/abi>" "$<$<COMPILE_LANGUAGE:CXX>:/utf-8>")
    target_link_libraries(nephalem-native-ngs2 PUBLIC nephalem-native-atrac9 nephalem-native-loader)
    target_link_libraries(nephalem-native-runtime-integrated INTERFACE nephalem-native-ngs2)
    add_executable(msvc-native-ngs2-test ngs2_test.cpp ngs2_guest_test.asm remaining_guest_test.asm)
    set_target_properties(msvc-native-ngs2-test PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON)
    target_compile_definitions(msvc-native-ngs2-test PRIVATE SANC_NATIVE_NGS2=1 WIN32_LEAN_AND_MEAN NOMINMAX _CRT_SECURE_NO_WARNINGS)
    target_include_directories(msvc-native-ngs2-test PRIVATE "${ROOT}/src")
    target_compile_options(msvc-native-ngs2-test PRIVATE "$<$<COMPILE_LANGUAGE:ASM_MASM>:/I${ROOT}/src/abi>")
    target_link_libraries(msvc-native-ngs2-test PRIVATE nephalem-native-ngs2)
    add_test(NAME msvc-ngs2-allocator-lifecycle COMMAND msvc-native-ngs2-test)
    set_tests_properties(msvc-ngs2-allocator-lifecycle PROPERTIES TIMEOUT 60)
endif()
if(SANC_NATIVE_MULTIMEDIA)
    find_package(SDL3 CONFIG REQUIRED)
    find_path(SANC_FFMPEG_INCLUDE_DIR NAMES libavcodec/avcodec.h REQUIRED)
    find_library(SANC_AVCODEC_LIBRARY NAMES avcodec REQUIRED)
    find_library(SANC_AVUTIL_LIBRARY NAMES avutil REQUIRED)
    find_library(SANC_SWSCALE_LIBRARY NAMES swscale REQUIRED)
    add_library(nephalem-native-multimedia STATIC
        "${ROOT}/src/runtime_audio.c" "${ROOT}/src/runtime_pad.c" "${ROOT}/src/runtime_ajm.c"
        "${ROOT}/src/runtime_mp3.c" "${ROOT}/src/runtime_videodec.c"
        "${ROOT}/src/abi/audio_pad_bridge.asm" "${ROOT}/src/abi/ajm_bridge.asm" "${ROOT}/src/abi/videodec_bridge.asm")
    set_target_properties(nephalem-native-multimedia PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED ON)
    target_compile_definitions(nephalem-native-multimedia PRIVATE SANC_NATIVE_AUDIO=1 SANC_NATIVE_PAD=1 SANC_NATIVE_AJM=1 SANC_NATIVE_VIDEODEC=1
        WIN32_LEAN_AND_MEAN NOMINMAX _CRT_SECURE_NO_WARNINGS)
    target_include_directories(nephalem-native-multimedia PRIVATE "${ROOT}" "${SANC_FFMPEG_INCLUDE_DIR}")
    target_compile_options(nephalem-native-multimedia PRIVATE "$<$<COMPILE_LANGUAGE:ASM_MASM>:/I${ROOT}/src/abi>" "$<$<COMPILE_LANGUAGE:C>:/utf-8>")
    target_link_libraries(nephalem-native-multimedia PUBLIC SDL3::SDL3 nephalem-native-atrac9 nephalem-native-win-core
        "${SANC_AVCODEC_LIBRARY}" "${SANC_AVUTIL_LIBRARY}" "${SANC_SWSCALE_LIBRARY}")
    target_link_libraries(nephalem-native-runtime-integrated INTERFACE nephalem-native-multimedia)
    add_executable(msvc-native-ajm-bridge-test ajm_bridge_test.c ajm_guest_test.asm)
    set_target_properties(msvc-native-ajm-bridge-test PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED ON)
    target_include_directories(msvc-native-ajm-bridge-test PRIVATE "${ROOT}/src")
    target_link_libraries(msvc-native-ajm-bridge-test PRIVATE nephalem-native-multimedia)
    add_test(NAME msvc-ajm-wide-arguments COMMAND msvc-native-ajm-bridge-test)
    set_tests_properties(msvc-ajm-wide-arguments PROPERTIES TIMEOUT 30)
    # Use the chosen native package's adjacent bin directory for this test,
    # without changing the user's persistent PATH or searching MSYS2.
    get_filename_component(SANC_FFMPEG_PREFIX "${SANC_FFMPEG_INCLUDE_DIR}" DIRECTORY)
    if(IS_DIRECTORY "${SANC_FFMPEG_PREFIX}/bin")
        set_tests_properties(msvc-ajm-wide-arguments PROPERTIES
            ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:${SANC_FFMPEG_PREFIX}/bin")
    endif()
endif()

# Assemble the actual audited GPU guest entry points. The host definitions live
# in GnmDriver/VideoOut/equeue/AvPlayer; the optional renderer below links
# the actual production library, never test implementations.
add_library(nephalem-native-gpu-bridges STATIC "${ROOT}/src/abi/gpu_driver_bridge.asm")
set_target_properties(nephalem-native-gpu-bridges PROPERTIES LINKER_LANGUAGE C)
target_compile_options(nephalem-native-gpu-bridges PRIVATE "/I${ROOT}/src/abi")
add_executable(msvc-native-gpu-abi-test gpu_abi_test.cpp gpu_abi_guest.asm "${ROOT}/src/abi/native_guest_call.asm")
set_target_properties(msvc-native-gpu-abi-test PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON)
target_include_directories(msvc-native-gpu-abi-test PRIVATE "${ROOT}/gpu/shim" "${ROOT}/gpu/shadps4")
target_compile_options(msvc-native-gpu-abi-test PRIVATE "$<$<COMPILE_LANGUAGE:ASM_MASM>:/I${ROOT}/src/abi>")
add_test(NAME msvc-gpu-abi-boundaries COMMAND msvc-native-gpu-abi-test)
set_tests_properties(msvc-gpu-abi-boundaries PROPERTIES TIMEOUT 30)

# Test guest callbacks using the real AVPlayer callback types and reverse bridge.
add_executable(msvc-native-avplayer-callback-test avplayer_callback_test.cpp avplayer_callback_guest.asm
    "${ROOT}/src/abi/native_guest_call.asm")
set_target_properties(msvc-native-avplayer-callback-test PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON)
target_compile_definitions(msvc-native-avplayer-callback-test PRIVATE SANC_NATIVE_GPU_ABI=1)
target_include_directories(msvc-native-avplayer-callback-test PRIVATE "${ROOT}/gpu/shim" "${ROOT}/gpu/shadps4")
add_test(NAME msvc-avplayer-guest-callbacks COMMAND msvc-native-avplayer-callback-test)
set_tests_properties(msvc-avplayer-guest-callbacks PROPERTIES TIMEOUT 30)

# Compile the actual renderer in the same MSVC solution. The experimental
# game link below is opt-in; standalone packaging remains disabled.
option(SANC_NATIVE_RENDERER "Compile the production Vulkan renderer with native dependencies" OFF)
if(SANC_NATIVE_RENDERER)
    find_package(Python3 REQUIRED COMPONENTS Interpreter)
    execute_process(COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_LIST_DIR}/Prepare-Fsr.py"
        --root "${ROOT}" --output "${ROOT}/out/f"
        RESULT_VARIABLE fsr_result OUTPUT_VARIABLE fsr_path OUTPUT_STRIP_TRAILING_WHITESPACE)
    if(NOT fsr_result EQUAL 0 OR NOT EXISTS "${fsr_path}/CMakeLists.txt")
        message(FATAL_ERROR "Pinned FSR preparation failed")
    endif()
    set(SANCTUARY_FSR_SOURCE_DIR "${fsr_path}" CACHE PATH "Native patched FSR tree" FORCE)
    add_subdirectory("${ROOT}/gpu" renderer EXCLUDE_FROM_ALL)
    add_custom_target(nephalem-native-renderer ALL DEPENDS nephalemgpu)
endif()

# Real production executable: main is compiled directly; loader support comes from nephalem-native-loader;
# every runtime module and renderer is linked from production targets only.
# Test fixtures and the original preflight slices are deliberately excluded.
if(SANC_NATIVE_GAME)
    find_package(Vulkan REQUIRED)
    add_executable(nephalem-runtime "${ROOT}/src/probe.c" "${ROOT}/src/vulkan_smoke.c"
        "${ROOT}/packaging/windows/NephalemRuntime.rc")
    set_target_properties(nephalem-runtime PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED ON
        LINKER_LANGUAGE CXX OUTPUT_NAME NephalemRuntime
        RUNTIME_OUTPUT_DIRECTORY "${ROOT}/x64/$<CONFIG>")
    # Force the current controller implementation into the production link.
    # A stale multimedia archive cannot satisfy this marker contract.
    set(nephalem_runtime_marker "NEPHALEM_RUNTIME_UPSTREAM_0860")
    target_compile_definitions(nephalem-native-multimedia PRIVATE
        "NEPHALEM_RUNTIME_BUILD_MARKER=\"${nephalem_runtime_marker}\"")
    target_include_directories(nephalem-runtime PRIVATE "${ROOT}" "${ROOT}/src" "${ROOT}/packaging/windows")
    target_compile_definitions(nephalem-runtime PRIVATE SANC_NATIVE_LOADER=1 SANC_NATIVE_ISA=1
        WIN32_LEAN_AND_MEAN NOMINMAX _CRT_SECURE_NO_WARNINGS WINVER=0x0A00 _WIN32_WINNT=0x0A00)
    target_link_libraries(nephalem-runtime PRIVATE nephalem-native-loader nephalem-native-runtime-integrated
        nephalem-native-redzone nephalemgpu Vulkan::Vulkan onecore bcrypt ws2_32 user32)
    # The renderer can contain /GL objects; select LTCG explicitly at the final
    # link without enabling /GL for the runtime's own translation units.
    get_target_property(nephalem_gpu_ipo nephalemgpu INTERPROCEDURAL_OPTIMIZATION)
    if(nephalem_gpu_ipo)
        target_link_options(nephalem-runtime PRIVATE /LTCG)
    endif()
    # The PS4 virtual range must remain free and guest main needs a fully
    # committed stack (guest machine code does not emit Win64 stack probes).
    # The existing resource file already embeds the UTF-8/long-path manifest.
    target_link_options(nephalem-runtime PRIVATE /HIGHENTROPYVA:NO /STACK:16777216,16777216 /MANIFEST:NO
        /INCLUDE:nephalem_runtime_build_marker)
    # Keep runtime dependencies beside the actual executable. Raw FFmpeg .lib
    # dependencies are resolved from the explicit native prefix by the PE scan.
    get_filename_component(sanc_linker_dir "${CMAKE_LINKER}" DIRECTORY)
    find_program(SANC_DUMPBIN NAMES dumpbin.exe HINTS "${sanc_linker_dir}" NO_DEFAULT_PATH REQUIRED)
    find_package(Python3 REQUIRED COMPONENTS Interpreter)
    # App-local MSVC CRT from the installed x64 redistributable component.
    # Do not copy Windows system DLLs or unrelated software runtime DLLs.
    file(GLOB portable_crt_roots LIST_DIRECTORIES TRUE
        "${CMAKE_VS_INSTALLATION_PATH}/VC/Redist/MSVC/*/x64/Microsoft.VC*.CRT")
    list(SORT portable_crt_roots COMPARE NATURAL ORDER DESCENDING)
    set(portable_crt "")
    if(portable_crt_roots)
        list(GET portable_crt_roots 0 portable_crt_root)
        file(GLOB portable_crt "${portable_crt_root}/msvcp140*.dll"
            "${portable_crt_root}/vcruntime140*.dll" "${portable_crt_root}/concrt140.dll"
            "${portable_crt_root}/vccorlib140.dll")
    endif()
    configure_file("${CMAKE_CURRENT_LIST_DIR}/NephalemPython.h.in"
        "${CMAKE_CURRENT_BINARY_DIR}/NephalemPython.h" @ONLY)
    add_executable(nephalem-launcher WIN32 "${CMAKE_CURRENT_LIST_DIR}/NephalemLauncher.cpp"
        "${CMAKE_CURRENT_LIST_DIR}/NephalemLauncher.rc")
    # Link the GUI directly into its final location. F5 and Explorer must not
    # depend on a separate, potentially stale copy of Launcher.exe.
    set_target_properties(nephalem-launcher PROPERTIES OUTPUT_NAME Launcher CXX_STANDARD 17
        RUNTIME_OUTPUT_DIRECTORY "${ROOT}/x64/$<CONFIG>"
        CXX_STANDARD_REQUIRED ON MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
    target_include_directories(nephalem-launcher PRIVATE "${CMAKE_CURRENT_BINARY_DIR}" "${CMAKE_CURRENT_LIST_DIR}")
    target_compile_definitions(nephalem-launcher PRIVATE UNICODE _UNICODE
        "NEPHALEM_RUNTIME_BUILD_MARKER=\"${nephalem_runtime_marker}\"")
    # Building the startup project alone must also build the real runtime.
    add_dependencies(nephalem-launcher nephalem-runtime)
    target_link_libraries(nephalem-launcher PRIVATE user32 gdi32 shell32 comctl32 ole32 dwmapi)
    add_custom_target(nephalem-native-stage ALL
        COMMAND "${CMAKE_COMMAND}"
            "-DPROBE=$<TARGET_FILE:nephalem-runtime>"
            "-DATRAC9=$<TARGET_FILE:nephalem-native-atrac9>"
            "-DPREFIX=${SANC_NATIVE_DEPENDENCY_PREFIX}"
            "-DCONFIG=$<CONFIG>" "-DDUMPBIN=${SANC_DUMPBIN}"
            "-DPUBLISH=${ROOT}/x64/$<CONFIG>"
            "-DPLAY=$<TARGET_FILE:nephalem-launcher>"
            "-DNEPHALEM_ROOT=${ROOT}"
            "-DPORTABLE_PYTHON=${Python3_EXECUTABLE}"
            "-DPORTABLE_CRT=${portable_crt}"
            "-DRUNTIME_MARKER=${nephalem_runtime_marker}"
            "-DIMPORTER=${ROOT}/out/native-pkg/cargo/x86_64-pc-windows-msvc/release/sanctuary-native-pkg.exe"
            -P "${CMAKE_CURRENT_LIST_DIR}/Stage-NativeRuntime.cmake"
        DEPENDS nephalem-runtime nephalem-native-atrac9 nephalem-launcher VERBATIM)
    add_test(NAME msvc-game-cpu-features COMMAND nephalem-runtime --cpu-features)
    set_tests_properties(msvc-game-cpu-features PROPERTIES TIMEOUT 30)
endif()
