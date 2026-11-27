# SPDX-License-Identifier: GPL-2.0-only
# Build every implemented native migration component and run the cumulative suite.
# This is not yet a game build and deliberately does not produce a distribution.
[CmdletBinding()]
param(
    [ValidateSet('Debug','Release','RelWithDebInfo')][string]$Configuration = 'Release',
    [switch]$BuildLauncher,
    [switch]$BuildGpuCapabilities
)
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path (Join-Path $PSScriptRoot '..\..\..')).Path
$build = Join-Path $root 'out\msvc-native'
function Invoke-Checked {
    param([string]$Tool, [string[]]$Arguments)
    & $Tool @Arguments
    if ($LASTEXITCODE -ne 0) { throw "$Tool failed ($LASTEXITCODE)." }
}
$launcher = if ($BuildLauncher) { 'ON' } else { 'OFF' }
$gpu = if ($BuildGpuCapabilities) { 'ON' } else { 'OFF' }
Invoke-Checked 'cmake' @('-S', $PSScriptRoot, '-B', $build, '-G', 'Visual Studio 18 2026', '-A', 'x64', "-DSANC_NATIVE_LAUNCHER=$launcher", "-DSANC_NATIVE_GPU_CAPABILITIES=$gpu")
Invoke-Checked 'cmake' @('--build', $build, '--config', $Configuration, '--parallel')
Invoke-Checked 'ctest' @('--test-dir', $build, '-C', $Configuration, '--output-on-failure', '--no-tests=error')
Write-Host 'Native migration suite completed. This is NOT a full playable game build.'
