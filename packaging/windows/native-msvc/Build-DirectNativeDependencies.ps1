# SPDX-License-Identifier: GPL-2.0-only
# Build dependencies directly with CMake / VS, without executing vcpkg ports.
[CmdletBinding()]
param(
    [Parameter(Mandatory=$true)][string]$FFmpegPrefix,
    [string]$BoostArchive
)
$ErrorActionPreference = 'Stop'
if (-not $env:VULKAN_SDK -or -not (Test-Path -LiteralPath (Join-Path $env:VULKAN_SDK 'Include\vulkan\vulkan.h'))) {
    throw 'Set VULKAN_SDK to the installed native x64 Vulkan SDK before provisioning.'
}
$root = (Resolve-Path (Join-Path $PSScriptRoot '..\..\..')).Path
$work = Join-Path $root 'out\native-direct'
$prefix = Join-Path $work 'sdk'
$sources = Join-Path $work 'sources'
$downloads = Join-Path $work 'downloads'
$python = Get-Command python.exe -CommandType Application -ErrorAction Stop | Select-Object -First 1
$git = Get-Command git.exe -CommandType Application -ErrorAction Stop | Select-Object -First 1
$cmake = Get-Command cmake.exe -CommandType Application -ErrorAction Stop | Select-Object -First 1
foreach ($tool in @($python, $git, $cmake)) {
    if ($tool.Source -match '(?i)(^|[\\/])(msys64|clang64|mingw64|ucrt64|cygwin64)([\\/]|$)') { throw "Non-native tool rejected: $($tool.Source)" }
}
$ffmpeg = (Resolve-Path -LiteralPath $FFmpegPrefix).Path
if ($ffmpeg -match '(?i)(^|[\\/])(msys64|clang64|mingw64|ucrt64|cygwin64)([\\/]|$)') { throw 'Use an MSVC FFmpeg SDK, not a GNU prefix.' }
New-Item -ItemType Directory -Force $prefix, $sources, $downloads | Out-Null
function Invoke-Checked {
    param([string]$Tool, [string[]]$Arguments)
    & $Tool @Arguments
    if ($LASTEXITCODE -ne 0) { throw "$Tool failed ($LASTEXITCODE)." }
}
$prepare = Join-Path $PSScriptRoot 'Prepare-DirectSdk.py'
Invoke-Checked $python.Source @($prepare, 'ffmpeg', $ffmpeg, $prefix)
if (-not $BoostArchive) {
    $BoostArchive = Join-Path $downloads 'boost_1_92_0.zip'
    if (-not (Test-Path -LiteralPath $BoostArchive -PathType Leaf)) {
        $partial = "$BoostArchive.partial"
        Invoke-WebRequest -UseBasicParsing 'https://archives.boost.io/release/1.92.0/source/boost_1_92_0.zip' -OutFile $partial
        Move-Item -LiteralPath $partial -Destination $BoostArchive
    }
}
$BoostArchive = (Resolve-Path -LiteralPath $BoostArchive).Path
Write-Host "Boost archive SHA256: $((Get-FileHash -LiteralPath $BoostArchive -Algorithm SHA256).Hash)"
Invoke-Checked $python.Source @($prepare, 'boost', $BoostArchive, $prefix)
# Versioned upstream releases; record resolved Git commits. Never update an
# existing checkout or use an unversioned branch on retry.
$versions = [ordered]@{
    'fmt' = @('https://github.com/fmtlib/fmt.git', '12.1.0')
    'sdl3' = @('https://github.com/libsdl-org/SDL.git', 'release-3.4.20')
    'robin-map' = @('https://github.com/Tessil/robin-map.git', 'v1.4.1')
    'xxhash' = @('https://github.com/Cyan4973/xxHash.git', 'v0.8.3')
    'vma' = @('https://github.com/GPUOpen-LibrariesAndSDKs/VulkanMemoryAllocator.git', 'v3.4.0')
    'zydis' = @('https://github.com/zyantific/zydis.git', 'v4.1.1')
}
$resolved = [ordered]@{}
foreach ($name in $versions.Keys) {
    $repo = Join-Path $sources $name
    $url, $tag = $versions[$name]
    if (-not (Test-Path $repo)) {
        Invoke-Checked $git.Source @('clone', '--depth', '1', '--branch', $tag, '--single-branch', '--recurse-submodules', '--shallow-submodules', $url, $repo)
    }
    $origin = (& $git.Source -C $repo remote get-url origin)
    if ($LASTEXITCODE -ne 0 -or $origin -ne $url) { throw "Unexpected source origin: $repo" }
    $head = (& $git.Source -C $repo rev-parse HEAD)
    if ($LASTEXITCODE -ne 0) { throw "Cannot read source revision: $repo" }
    $tagHead = (& $git.Source -C $repo rev-parse "refs/tags/$tag^{commit}")
    if ($LASTEXITCODE -ne 0 -or $head -ne $tagHead) { throw "Unexpected source revision: $repo" }
    $dirty = (& $git.Source -C $repo status --porcelain --untracked-files=all --ignore-submodules=none)
    if ($LASTEXITCODE -ne 0 -or $dirty) { throw "Dirty dependency checkout: $repo" }
    $resolved[$name] = $head
}
$resolved | ConvertTo-Json | Set-Content -LiteralPath (Join-Path $work 'source-revisions.json') -Encoding UTF8
function Build-Dependency {
    param([string]$Name, [string]$Source, [string[]]$Options)
    $build = Join-Path $work "build-$Name"
    $args = @('-S', $Source, '-B', $build, '-G', 'Visual Studio 18 2026', '-A', 'x64',
        "-DCMAKE_INSTALL_PREFIX=$prefix", "-DCMAKE_PREFIX_PATH=$prefix",
        '-DCMAKE_INSTALL_LIBDIR=lib', '-DCMAKE_INSTALL_BINDIR=bin', '-DCMAKE_TOOLCHAIN_FILE=',
        '-DCMAKE_POLICY_VERSION_MINIMUM=3.5', '-DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreadedDLL',
        '-DCMAKE_FIND_USE_PACKAGE_REGISTRY=OFF', '-DCMAKE_FIND_USE_SYSTEM_PACKAGE_REGISTRY=OFF',
        "-DCMAKE_PROJECT_INCLUDE=$(Join-Path $PSScriptRoot 'Require-NativeCompiler.cmake')",
        '-DFETCHCONTENT_FULLY_DISCONNECTED=ON', '-DBUILD_TESTING=OFF') + $Options
    Invoke-Checked $cmake.Source $args
    Invoke-Checked $cmake.Source @('--build', $build, '--config', 'Release', '--parallel')
    Invoke-Checked $cmake.Source @('--install', $build, '--config', 'Release')
}
Build-Dependency 'fmt' (Join-Path $sources 'fmt') @('-DBUILD_SHARED_LIBS=ON', '-DFMT_TEST=OFF', '-DFMT_DOC=OFF', '-DFMT_INSTALL=ON')
Build-Dependency 'sdl3' (Join-Path $sources 'sdl3') @('-DSDL_SHARED=ON', '-DSDL_STATIC=OFF', '-DSDL_TESTS=OFF', '-DSDL_TEST_LIBRARY=OFF', '-DSDL_EXAMPLES=OFF')
Build-Dependency 'robin-map' (Join-Path $sources 'robin-map') @('-DTSL_BUILD_TESTS=OFF')
Build-Dependency 'xxhash' (Join-Path $sources 'xxhash\cmake_unofficial') @('-DBUILD_SHARED_LIBS=ON', '-DXXHASH_BUILD_XXHSUM=OFF')
# Install pinned Zycore first; avoid an implicit submodule fetch during CMake.
Build-Dependency 'zycore' (Join-Path $sources 'zydis\dependencies\zycore') @('-DZYAN_BUILD_SHARED_LIB=OFF', '-DZYAN_BUILD_EXAMPLES=OFF', '-DZYAN_BUILD_TESTS=OFF')
Build-Dependency 'zydis' (Join-Path $sources 'zydis') @('-DZYDIS_BUILD_SHARED_LIB=ON', '-DZYAN_SYSTEM_ZYCORE=OFF', '-DZYDIS_BUILD_EXAMPLES=OFF', '-DZYDIS_BUILD_TOOLS=OFF', '-DZYDIS_BUILD_DOXYGEN=OFF', '-DZYDIS_BUILD_TESTS=OFF')
$vmaHeader = Join-Path $sources 'vma\include\vk_mem_alloc.h'
Copy-Item -LiteralPath $vmaHeader -Destination (Join-Path $prefix 'include\vk_mem_alloc.h') -Force
Invoke-Checked $python.Source @((Join-Path $PSScriptRoot 'Check-NativeDependencies.py'), '--prefix', $prefix, '--renderer', '--vulkan-sdk', $env:VULKAN_SDK)
Write-Host "Native SDK prepared: $prefix"
Write-Host 'Next: Build-Native.ps1 -GameBackend MSVC -NativeDependencyPrefix <sdk path> -SmokeGame'
