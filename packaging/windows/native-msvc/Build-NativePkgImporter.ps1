# One-time native Rust/MSVC helper; independent of the Visual Studio C++ graph.
[CmdletBinding()]
param()
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path (Join-Path $PSScriptRoot '..\..\..')).Path
$manifest = Join-Path $root 'launcher-rust\Cargo.toml'
$cargo = Get-Command cargo.exe -CommandType Application -All | Select-Object -First 1
if (-not $cargo) { throw 'Native Rust cargo.exe is required. Use the installed Rust MSVC toolchain.' }
if ($cargo.Source -match '(?i)(^|[\\/])(msys64|clang64|mingw64|ucrt64|cygwin64)([\\/]|$)') { throw 'Non-native cargo path' }
$target = Join-Path $root 'out\native-pkg\cargo'
Push-Location (Join-Path $root 'launcher-rust')
try {
    & $cargo.Source +stable build --locked --release --target x86_64-pc-windows-msvc --target-dir $target --manifest-path $manifest --bin sanctuary-native-pkg --jobs 1
    if ($LASTEXITCODE -ne 0) { throw "Native PKG importer build failed ($LASTEXITCODE)." }
} finally { Pop-Location }
$exe = Join-Path $target 'x86_64-pc-windows-msvc\release\sanctuary-native-pkg.exe'
if (-not (Test-Path -LiteralPath $exe -PathType Leaf)) { throw 'Native importer executable missing.' }
Write-Host "Native importer ready: $exe"
