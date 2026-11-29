# SPDX-License-Identifier: GPL-2.0-only
# Restore prebuilt native packages only. FFmpeg's source recipe may acquire MSYS.
[CmdletBinding()]
param(
    [string]$VcpkgRoot = $env:VCPKG_ROOT,
    [string]$DependencyCache
)
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path (Join-Path $PSScriptRoot '..\..\..')).Path
if (-not $VcpkgRoot) {
    $vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
    if (Test-Path $vswhere) {
        $install = & $vswhere -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
        if ($install) {
            $candidate = Join-Path $install 'VC\vcpkg'
            if (Test-Path (Join-Path $candidate 'vcpkg.exe')) { $VcpkgRoot = $candidate }
        }
    }
}
if (-not $VcpkgRoot) { throw 'vcpkg not found. Supply -VcpkgRoot or install the Visual Studio vcpkg component.' }
$VcpkgRoot = (Resolve-Path $VcpkgRoot).Path
$vcpkg = Join-Path $VcpkgRoot 'vcpkg.exe'
if (-not (Test-Path $vcpkg -PathType Leaf)) { throw "No vcpkg.exe in $VcpkgRoot" }
$destination = Join-Path $root 'out\native-deps'
$manifestDir = Join-Path $root 'out\native-deps-manifest'
New-Item -ItemType Directory -Force $manifestDir | Out-Null
Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'vcpkg.json') -Destination (Join-Path $manifestDir 'vcpkg.json') -Force
$arguments = @('install', '--triplet=x64-windows', '--host-triplet=x64-windows',
    '--only-binarycaching', "--vcpkg-root=$VcpkgRoot", "--x-manifest-root=$manifestDir",
    "--x-install-root=$destination", '--binarysource=clear')
if ($DependencyCache) {
    $cache = (Resolve-Path $DependencyCache).Path
    if ($cache -match '[,;]') { throw 'Cache directory cannot contain comma or semicolon.' }
    $arguments += "--binarysource=files,$cache,read"
} else { $arguments += '--binarysource=default,read' }
# Use the selected registry as-is; never auto-update it or alter machine integration.
Write-Host "Restoring native x64 packages from binary cache only: $destination"
& $vcpkg @arguments
if ($LASTEXITCODE -ne 0) {
    throw 'Native dependency restore failed. Provide a matching prebuilt MSVC cache or -NativeDependencyPrefix. Source builds (including FFmpeg/MSYS) are not attempted.'
}
$prefix = Join-Path $destination 'x64-windows'
if (-not (Test-Path (Join-Path $prefix 'include') -PathType Container)) { throw 'Native dependency restore did not produce the expected prefix.' }
Write-Host "Native dependency prefix: $prefix"
