cmake_minimum_required(VERSION 3.24)
project(SanctuaryPortNativeMigration LANGUAGES C CXX ASM_MASM RC)
if(NOT WIN32 OR NOT CMAKE_C_COMPILER_ID STREQUAL "MSVC" OR
   NOT CMAKE_CXX_COMPILER_ID STREQUAL "MSVC" OR
   NOT CMAKE_GENERATOR MATCHES "^Visual Studio" OR
   NOT CMAKE_VS_PLATFORM_NAME STREQUAL "x64")
    message(FATAL_ERROR "Configure with native Visual Studio MSVC x64.")
endif()
get_filename_component(ROOT "${CMAKE_CURRENT_LIST_DIR}/../../.." ABSOLUTE)
# This is the consolidated native migration solution, NOT a full game build.
# Do not reuse the upstream probe target or silently substitute Clang.
message(STATUS "Native migration targets only: the full game loader/renderer is not yet portable to MSVC.")
enable_testing()
add_subdirectory("${ROOT}/packaging/windows/msvc-preflight" preflight)

# Build the existing shortcut executable with the native Windows SDK and MSVC.
add_executable(sanctuary-play WIN32 "${ROOT}/packaging/windows/play.c" "${ROOT}/packaging/windows/play.rc")
set_target_properties(sanctuary-play PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED ON)
target_include_directories(sanctuary-play PRIVATE "${ROOT}/packaging/windows")
target_link_libraries(sanctuary-play PRIVATE user32)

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

# Cargo's MSVC target is separate from the original GNU launcher build. The
# existing Cargo.lock is authoritative. No dependency upgrades or network use
# at game runtime are introduced. This target is opt-in, never a fake game build.
option(SANC_NATIVE_LAUNCHER "Build the existing Rust launcher for the MSVC target" OFF)
if(SANC_NATIVE_LAUNCHER)
    find_program(CARGO_EXECUTABLE cargo REQUIRED)
    add_custom_target(sanctuary-launcher-msvc ALL
        COMMAND "${CARGO_EXECUTABLE}" build --locked --release --target x86_64-pc-windows-msvc
            --manifest-path "${ROOT}/launcher-rust/Cargo.toml" --bin sanctuaryport-launcher
            --target-dir "${CMAKE_BINARY_DIR}/cargo"
        WORKING_DIRECTORY "${ROOT}/launcher-rust" VERBATIM USES_TERMINAL)
endif()
