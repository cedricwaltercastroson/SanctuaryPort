# SPDX-License-Identifier: GPL-2.0-only
# Build native MSVC targets only. Do not use MSYS2, MinGW, Clang or Bash.
[CmdletBinding()]
param(
    [ValidateSet('Debug','Release','RelWithDebInfo')][string]$Configuration = 'Release',
    [switch]$BuildLauncher,
    [switch]$BuildGpuCapabilities,
    [switch]$PrepareFsr,
    [switch]$BuildRedZone,
    [switch]$BuildMultimedia,
    [switch]$BuildRenderer,
    [string]$NativeDependencyPrefix,
    [switch]$RestoreDependencies,
    [string]$VcpkgRoot,
    [string]$DependencyCache,
    [string]$VulkanSdk,
    [ValidateSet('None','MSVC','Clang64')][string]$GameBackend = 'None',
    [switch]$Package,
    [switch]$SmokePackage,
    [switch]$SmokeGame
)
$ErrorActionPreference = 'Stop'
if ($GameBackend -eq 'Clang64') { throw 'The hybrid native backend is retired. Use the separate upstream build.sh only if explicitly desired.' }
if ($BuildLauncher) { throw 'The legacy Rust GUI target is retired. Use -GameBackend MSVC for the NEPHALEM launcher.' }
if ($Package -or $SmokePackage) { throw 'Standalone packaging remains disabled until the native game link and execution are validated.' }
if ($SmokeGame -and $GameBackend -ne 'MSVC') { throw '-SmokeGame requires -GameBackend MSVC.' }
$game = $GameBackend -eq 'MSVC'
$root = (Resolve-Path (Join-Path $PSScriptRoot '..\..\..')).Path
$needsDependencies = $game -or $BuildRenderer -or $BuildMultimedia -or $BuildRedZone
if ($needsDependencies -and $Configuration -eq 'Debug') { throw 'Native dependency-consuming targets currently require Release or RelWithDebInfo (raw FFmpeg imports use release libraries).' }
if ($VulkanSdk) { $env:VULKAN_SDK = (Resolve-Path $VulkanSdk).Path }
if ($game -or $BuildRenderer) {
    if (-not $env:VULKAN_SDK -or -not (Test-Path (Join-Path $env:VULKAN_SDK 'Bin\glslangValidator.exe'))) {
        throw 'Install the native x64 Vulkan SDK (with glslangValidator.exe), then set VULKAN_SDK or reopen PowerShell.'
    }
}
if ($RestoreDependencies) {
    if (-not $needsDependencies -or $NativeDependencyPrefix) { throw '-RestoreDependencies requires a dependency-consuming target and no explicit -NativeDependencyPrefix.' }
    $restoreArgs = @{}
    if ($VcpkgRoot) { $restoreArgs.VcpkgRoot = $VcpkgRoot }
    if ($DependencyCache) { $restoreArgs.DependencyCache = $DependencyCache }
    & (Join-Path $PSScriptRoot 'Restore-NativeDependencies.ps1') @restoreArgs
    $NativeDependencyPrefix = Join-Path $root 'out\native-deps\x64-windows'
}
if ($needsDependencies) {
    if (-not $NativeDependencyPrefix) { $NativeDependencyPrefix = $env:SANC_NATIVE_DEPENDENCY_PREFIX }
    if (-not $NativeDependencyPrefix) {
        $candidate = Join-Path $root 'out\native-deps\x64-windows'
        if (Test-Path (Join-Path $candidate 'include') -PathType Container) { $NativeDependencyPrefix = $candidate }
    }
    if (-not $NativeDependencyPrefix -and $env:VCPKG_ROOT) {
        $candidate = Join-Path $env:VCPKG_ROOT 'installed\x64-windows'
        if (Test-Path $candidate -PathType Container) { $NativeDependencyPrefix = $candidate }
    }
    if (-not $NativeDependencyPrefix) { throw 'Supply -NativeDependencyPrefix pointing to a native x64 MSVC development prefix (include, lib, bin, package configs). See packaging/windows/README.md.' }
    $NativeDependencyPrefix = (Resolve-Path $NativeDependencyPrefix).Path
    if ($NativeDependencyPrefix -match '(?i)(^|[\\/])(msys64|clang64|mingw64|ucrt64)([\\/]|$)') { throw 'A GNU/MSYS2 prefix is not allowed.' }
    if (-not (Test-Path (Join-Path $NativeDependencyPrefix 'include') -PathType Container) -or -not (Test-Path (Join-Path $NativeDependencyPrefix 'lib') -PathType Container)) { throw 'Native dependency prefix must contain include and lib.' }
}

$build = Join-Path $root $(if ($game) { 'out\msvc-game' } else { 'out\msvc-native' })
function Invoke-Checked {
    param([string]$Tool, [string[]]$Arguments)
    & $Tool @Arguments
    if ($LASTEXITCODE -ne 0) { throw "$Tool failed ($LASTEXITCODE)." }
}
if ($needsDependencies) {
    $python = Get-Command python.exe -CommandType Application -ErrorAction SilentlyContinue | Select-Object -First 1
    if (-not $python) { throw 'Install native Python 3 x64 for dependency checks and renderer generation.' }
    $checkArgs = @((Join-Path $PSScriptRoot 'Check-NativeDependencies.py'), '--prefix', $NativeDependencyPrefix)
    if ($game -or $BuildRenderer) { $checkArgs += @('--renderer', '--vulkan-sdk', $env:VULKAN_SDK) }
    if ($game -or $BuildMultimedia) { $checkArgs += '--media' }
    if ($game -or $BuildRedZone) { $checkArgs += '--redzone' }
    Invoke-Checked -Tool $python.Source -Arguments $checkArgs
}
$gpu = if ($BuildGpuCapabilities) { 'ON' } else { 'OFF' }
$fsr = if ($PrepareFsr) { 'ON' } else { 'OFF' }
$redzone = if ($BuildRedZone) { 'ON' } else { 'OFF' }
$media = if ($BuildMultimedia) { 'ON' } else { 'OFF' }
$renderer = if ($BuildRenderer -or $game) { 'ON' } else { 'OFF' }
$nativeGame = if ($game) { 'ON' } else { 'OFF' }
$configure = @('-S', $PSScriptRoot, '-B', $build, '-G', 'Visual Studio 18 2026', '-A', 'x64',
    '-DSANC_NATIVE_LAUNCHER=OFF', "-DSANC_NATIVE_GPU_CAPABILITIES=$gpu",
    '-DSANC_ENABLE_CLANG64_GAME=OFF', "-DSANC_PREPARE_NATIVE_FSR=$fsr", "-DSANC_NATIVE_REDZONE=$redzone", "-DSANC_NATIVE_MULTIMEDIA=$media", "-DSANC_NATIVE_RENDERER=$renderer", "-DSANC_NATIVE_GAME=$nativeGame")
if ($NativeDependencyPrefix) {
    $prefix = (Resolve-Path $NativeDependencyPrefix).Path
    $configure += @("-DCMAKE_PREFIX_PATH=$prefix", "-DSANC_NATIVE_DEPENDENCY_PREFIX=$prefix")
}
# Avoid stale package locations from a previous SDK prefix.
if ($needsDependencies) { $configure = @('--fresh') + $configure }
Invoke-Checked 'cmake' $configure
Invoke-Checked 'cmake' @('--build', $build, '--config', $Configuration, '--parallel', '1')
$savedPath = $env:Path
try {
    if ($NativeDependencyPrefix) {
        $bin = if ($Configuration -eq 'Debug') { 'debug\bin' } else { 'bin' }
        $env:Path = (Join-Path $NativeDependencyPrefix $bin) + ';' + $savedPath
    }
    Invoke-Checked 'ctest' @('--test-dir', $build, '-C', $Configuration, '--output-on-failure', '--no-tests=error')
    if ($game) {
        $probe = Join-Path $root "x64\$Configuration\NephalemRuntime.exe"
        if (-not (Test-Path $probe -PathType Leaf)) { throw 'Native production executable is missing.' }
        if ($SmokeGame) { Invoke-Checked $probe @('--vulkan-only') }
        Write-Host "Native game executable linked: $probe. Gameplay and packaging are not validated."
    } else { Write-Host 'Pure MSVC migration targets completed. No game executable or standalone distribution generated.' }
} finally { $env:Path = $savedPath }
