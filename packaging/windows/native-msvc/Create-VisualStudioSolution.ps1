# One-time solution generation from the validated native build cache.
[CmdletBinding()]
param([switch]$Replace, [switch]$Open, [switch]$Relocate)
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path (Join-Path $PSScriptRoot '..\..\..')).Path
$build = Join-Path $root 'out\msvc-game'
$cache = Join-Path $build 'CMakeCache.txt'
if (-not (Test-Path $cache -PathType Leaf)) { throw 'Run the native production build first to initialise the local SDK and CMake cache.' }
$cacheText = [IO.File]::ReadAllText($cache)
foreach ($required in @('(?m)^CMAKE_GENERATOR:INTERNAL=Visual Studio 18 2026\r?$', '(?m)^CMAKE_GENERATOR_PLATFORM:INTERNAL=x64\r?$', '(?m)^SANC_NATIVE_GAME:BOOL=ON\r?$')) {
    if ($cacheText -notmatch $required) { throw "Unexpected native cache configuration: $required" }
}
if (-not $env:VULKAN_SDK) {
    $env:VULKAN_SDK = [Environment]::GetEnvironmentVariable('VULKAN_SDK', 'Machine')
    if (-not $env:VULKAN_SDK) { $env:VULKAN_SDK = [Environment]::GetEnvironmentVariable('VULKAN_SDK', 'User') }
}
if (-not $env:VULKAN_SDK) { throw 'VULKAN_SDK must be set in this PowerShell session.' }
$cmake = (Get-Command cmake.exe -CommandType Application -All | Select-Object -First 1).Source
$python = (Get-Command python.exe -CommandType Application -All | Where-Object { $_.Source -notmatch "WindowsApps" } | Select-Object -First 1).Source
foreach ($tool in @($cmake, $python, $env:VULKAN_SDK)) {
    if ($tool -match '(?i)(^|[\\/])(msys64|clang64|mingw64|ucrt64|cygwin64)([\\/]|$)') { throw "Non-native tool path: $tool" }
}
# CMake and generated vcxproj files contain absolute paths. Never reuse a
# moved cache or globally replace strings in generated build artifacts.
function Read-CacheValue([string]$Name) {
    $match = [regex]::Match($cacheText, '(?m)^' + [regex]::Escape($Name) + ':[^=\r\n]+=([^\r\n]*)\r?$')
    if ($match.Success) { return $match.Groups[1].Value }
    return ''
}
$oldSource = (Read-CacheValue 'CMAKE_HOME_DIRECTORY').Replace('/', '\')
if (-not $oldSource -or -not $oldSource.EndsWith('\packaging\windows\native-msvc', [StringComparison]::OrdinalIgnoreCase)) {
    throw 'Cannot identify the original native workspace from CMakeCache.txt.'
}
$moved = -not [string]::Equals($oldSource, $PSScriptRoot, [StringComparison]::OrdinalIgnoreCase)
$configure = @('-S', $PSScriptRoot, '-B', $build, '-DCMAKE_SUPPRESS_REGENERATION=ON', '-DCMAKE_CONFIGURATION_TYPES=Release', '-DSANC_NATIVE_LAUNCHER=OFF', '-DSANC_ENABLE_CLANG64_GAME=OFF')
if ($moved) {
    if (-not $Relocate) { throw 'Workspace moved. Close Visual Studio and rerun this script with -Relocate -Replace.' }
    $oldRoot = $oldSource.Substring(0, $oldSource.Length - '\packaging\windows\native-msvc'.Length)
    function Rebase-LocalPath([string]$Value) {
        $path = $Value.Replace('/', '\')
        if ($path.StartsWith($oldRoot + '\', [StringComparison]::OrdinalIgnoreCase)) {
            return (Join-Path $root ($path.Substring($oldRoot.Length + 1)))
        }
        return $path
    }
    $prefix = Rebase-LocalPath (Read-CacheValue 'SANC_NATIVE_DEPENDENCY_PREFIX')
    if (-not $prefix -or -not (Test-Path (Join-Path $prefix 'include') -PathType Container) -or
        -not (Test-Path (Join-Path $prefix 'lib') -PathType Container)) {
        throw "Relocated native SDK not found: $prefix. Old build left untouched."
    }
    $configure += @('-G', 'Visual Studio 18 2026', '-A', 'x64', '-DSANC_NATIVE_GAME=ON',
        "-DSANC_NATIVE_DEPENDENCY_PREFIX=$prefix", "-DCMAKE_PREFIX_PATH=$prefix")
    foreach ($name in @('SANC_NATIVE_GPU_CAPABILITIES', 'SANC_PREPARE_NATIVE_FSR',
                         'SANC_NATIVE_REDZONE', 'SANC_NATIVE_MULTIMEDIA', 'SANC_NATIVE_RENDERER', 'SANC_NATIVE_NGS2',
                         'SANCTUARY_LTO')) {
        $value = Read-CacheValue $name
        if ($value -match '^(ON|OFF)$') { $configure += "-D$name=$value" }
    }
    # Retain the complete old tree, including any user-specific settings or saves.
    # Copy the active saves to their original relative location before configuring.
    $backup = $build + '-before-relocation-' + [Guid]::NewGuid().ToString('N')
    Move-Item -LiteralPath $build -Destination $backup
    Write-Host "Previous build preserved at: $backup"
    New-Item -ItemType Directory -Path $build | Out-Null
    $oldSaves = Join-Path $backup 'test-user'
    if (Test-Path $oldSaves -PathType Container) {
        Copy-Item -LiteralPath $oldSaves -Destination (Join-Path $build 'test-user') -Recurse -Force
    }
    Write-Host 'Regenerating native projects at the new workspace path. SDK, PKGs and import cache are untouched.'
}
# No dependency restoration or compilation; retain explicit custom targets.
& $cmake @configure
if ($LASTEXITCODE -ne 0) { throw "Native solution generation failed ($LASTEXITCODE)." }
$argsList = @((Join-Path $PSScriptRoot 'Create-VisualStudioSolution.py'))
if ($Replace) { $argsList += '--replace' }
& $python @argsList
if ($LASTEXITCODE -ne 0) { throw "Solution export failed ($LASTEXITCODE)." }
$solution = Join-Path $root 'Nephalem.sln'
Write-Host 'Production solution: Release | x64. Close Visual Studio, the game and launcher, then run .\Rebuild-Nephalem.ps1 from the repository root.'
Write-Host 'Regression targets remain available in the original generated CMake solution.'
if ($Open) { Start-Process -FilePath $solution }
