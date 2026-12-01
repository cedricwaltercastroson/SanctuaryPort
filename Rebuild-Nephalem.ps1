# Full native production rebuild; preserve runtime optimisation and local settings.
[CmdletBinding()]
param(
    [ValidateRange(1, 1024)][int]$CompilerLimit = 8,
    [string]$MSBuildPath
)
$ErrorActionPreference = 'Stop'
$root = $PSScriptRoot
$solution = Join-Path $root 'Nephalem.sln'
if (-not (Test-Path -LiteralPath $solution -PathType Leaf)) {
    throw 'Generate Nephalem.sln first using packaging/windows/native-msvc/Create-VisualStudioSolution.ps1.'
}
if (-not $MSBuildPath) {
    $vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
    if (Test-Path -LiteralPath $vswhere -PathType Leaf) {
        $MSBuildPath = & $vswhere -latest -products '*' -version '[18.0,19.0)' -requires Microsoft.Component.MSBuild -find 'MSBuild\Current\Bin\amd64\MSBuild.exe' | Select-Object -First 1
    }
    if (-not $MSBuildPath) {
        $MSBuildPath = Join-Path $env:ProgramFiles 'Microsoft Visual Studio\18\Community\MSBuild\Current\Bin\amd64\MSBuild.exe'
    }
}
if (-not (Test-Path -LiteralPath $MSBuildPath -PathType Leaf)) {
    throw 'Native x64 MSBuild not found. Supply -MSBuildPath to the Visual Studio 2026 amd64 MSBuild.exe.'
}
$MSBuildPath = (Resolve-Path -LiteralPath $MSBuildPath).Path
if ($MSBuildPath -notmatch '(?i)[\\/]amd64[\\/]MSBuild\.exe$') {
    throw 'Use the native amd64 MSBuild.exe, not the x86 host.'
}
# Existing generated projects suppress CMake regeneration. Refresh the generated
# build graph once when upgrading from a version without portable packaging.
$stageProject = Join-Path $root 'out\msvc-game\nephalem-native-stage.vcxproj'
if (-not (Test-Path -LiteralPath $stageProject -PathType Leaf) -or
    -not (Select-String -LiteralPath $stageProject -Pattern 'PORTABLE_PYTHON' -Quiet)) {
    $solutionBackup = Join-Path $root ('out\Nephalem-before-portability-' + [Guid]::NewGuid().ToString('N') + '.sln')
    Copy-Item -LiteralPath $solution -Destination $solutionBackup
    & (Join-Path $root 'packaging\windows\native-msvc\Create-VisualStudioSolution.ps1') -Replace
    if (-not (Test-Path -LiteralPath $stageProject -PathType Leaf) -or
        -not (Select-String -LiteralPath $stageProject -Pattern 'PORTABLE_PYTHON' -Quiet)) {
        throw 'Portable release build graph was not generated.'
    }
}
# The portable Release includes the existing native importer. Build it only if absent.
$importer = Join-Path $root 'out\native-pkg\cargo\x86_64-pc-windows-msvc\release\sanctuary-native-pkg.exe'
if (-not (Test-Path -LiteralPath $importer -PathType Leaf)) {
    & (Join-Path $root 'packaging\windows\native-msvc\Build-NativePkgImporter.ps1')
}
$log = Join-Path $root 'BuildErrors.log'
Write-Host "Full Release x64 rebuild: one project, up to $CompilerLimit compiler processes."
& $MSBuildPath $solution '/m:1' '/t:Rebuild' '/p:Configuration=Release' '/p:Platform=x64' '/p:PreferredToolArchitecture=x64' "/p:NephalemCompilerLimit=$CompilerLimit" '/nr:false' '/fl' "/flp:logfile=$log;errorsonly"
if ($LASTEXITCODE -ne 0) {
    throw "NEPHALEM rebuild failed ($LASTEXITCODE). See $log."
}
